// mainwindow.cpp - janela do drive-tray e ícone na bandeja

#include "mainwindow.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QDragEnterEvent>
#include <QEventLoop>
#include <QFileDialog>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QThreadPool>
#include <QtConcurrent/QtConcurrentRun>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSet>
#include <QSpinBox>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTabWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include <memory>

#include <sys/stat.h>
#include <unistd.h>

#include "backupmanager.h"
#include "dialogs.h"
#include "drivebrowser.h"
#include "log.h"
#include "rcclient.h"
#include "service.h"

static QString FormatBytes(double bytes)
{
  return QLocale().formattedDataSize(qint64(bytes), 1, QLocale::DataSizeSIFormat);
}

static QString FormatEta(qint64 secs)
{
  if (secs <= 0) return QString();
  if (secs < 60) return QObject::tr("%1 s").arg(secs);
  if (secs < 3600) return QObject::tr("%1 min").arg((secs + 59) / 60);
  return QObject::tr("%1 h %2 min").arg(secs / 3600).arg((secs % 3600) / 60);
}

// pasta de destino de uma transferência: destino do job + subpasta do arquivo
static QString DestinationOf(const QJsonObject& t)
{
  QString dst = t["dstFs"].toString();
  // "gdrive{ruz-T}:" -> "gdrive:" (o sufixo marca opções próprias da chamada no rclone)
  static const QRegularExpression suffix("^([^/:{]+)\\{[^}]*\\}:");
  dst.replace(suffix, "\\1:");
  if (dst.isEmpty()) return QString();
  const QString name = t["name"].toString();
  const int slash = name.lastIndexOf('/');
  if (slash > 0) dst += (dst.endsWith(':') || dst.endsWith('/') ? "" : "/") + name.left(slash);
  if (dst.startsWith('/')) return dst; // download: pasta local
  // "Conta:caminho" -> "Conta: caminho" (raiz = Meu Drive)
  const int colon = dst.indexOf(':');
  const QString path = dst.mid(colon + 1);
  return dst.left(colon) + ": " + (path.isEmpty() ? QObject::tr("Meu Drive") : path);
}

static QString ShellQuote(const QString& s)
{
  return "'" + QString(s).replace("'", "'\\''") + "'";
}

MainWindow::MainWindow(RcloneService* service, BackupManager* backups, QWidget* parent)
  : QWidget(parent)
  , m_Service(service)
  , m_Backups(backups)
  , m_Settings(AppSettings::Load())
{
  setWindowTitle(tr("Drive Tray"));
  setWindowIcon(MakeAppIcon());
  setAcceptDrops(true);
  resize(820, 580);

  m_Tabs = new QTabWidget;
  m_Browser = new DriveBrowser(m_Service, m_Backups);
  m_BackupsTab = BuildBackupsTab();
  m_Tabs->addTab(BuildActivityTab(), tr("Atividade"));
  m_Tabs->addTab(m_Browser, tr("Arquivos do Drive"));
  m_Tabs->addTab(m_BackupsTab, tr("Backups automáticos"));
  m_Tabs->addTab(BuildSettingsTab(), tr("Configurações"));
  auto* layout = new QVBoxLayout(this);
  layout->addWidget(m_Tabs);

  SetTrayIconStyle(m_Settings.trayIcon, m_Settings.trayIconFile);
  BuildTray();
  LoadSettingsIntoForm();
  m_Backups->SetDefaultInterval(m_Settings.defaultIntervalMin);

  m_StatsTimer = new QTimer(this);
  m_StatsTimer->setInterval(1000);
  connect(m_StatsTimer, &QTimer::timeout, this, &MainWindow::PollStats);

  m_AnimTimer = new QTimer(this);
  m_AnimTimer->setInterval(350);
  connect(m_AnimTimer, &QTimer::timeout, this, [this]()
  {
    ++m_AnimFrame;
    m_Tray->setIcon(MakeTrayIcon(TrayState::Syncing, m_AnimFrame));
  });

  auto* aboutTimer = new QTimer(this);
  aboutTimer->setInterval(10 * 60 * 1000);
  connect(aboutTimer, &QTimer::timeout, this, &MainWindow::RefreshAbout);
  aboutTimer->start();

  m_HealthTimer = new QTimer(this);
  // DRIVE_TRAY_HEALTH_SECS: intervalo menor só para testes
  const int healthSecs = qEnvironmentVariableIntValue("DRIVE_TRAY_HEALTH_SECS");
  m_HealthTimer->setInterval((healthSecs > 0 ? healthSecs : 5 * 60) * 1000);
  connect(m_HealthTimer, &QTimer::timeout, this, &MainWindow::CheckConnections);

  connect(m_Service, &RcloneService::Ready, this, &MainWindow::OnServiceReady);
  connect(m_Service, &RcloneService::StateChanged, this, &MainWindow::OnServiceStateChanged);
  connect(m_Backups, &BackupManager::ItemsChanged, this, &MainWindow::RefreshBackupList);
  connect(m_Backups, &BackupManager::BusyChanged, this, &MainWindow::UpdateTray);
  connect(m_Backups, &BackupManager::Notify, this, &MainWindow::ShowNotification);
  connect(m_Backups, &BackupManager::WatchLimitReached, this, [this]()
  {
    ShowNotification(tr("Muitas pastas para observar"),
                     tr("O limite do inotify foi atingido; mudanças em algumas pastas só serão "
                        "enviadas no intervalo de conferência."),
                     true);
  });

  RefreshBackupList();
  UpdateTray();
}

// ---------------------------------------------------------------- abas

QWidget* MainWindow::BuildActivityTab()
{
  auto* w = new QWidget;

  m_ActiveAccount = new QLabel;
  m_ActiveAccount->setTextFormat(Qt::RichText);
  m_AccountDetails = new QLabel;
  m_AccountDetails->setTextFormat(Qt::RichText);
  m_AccountDetails->setWordWrap(true);
  connect(m_AccountDetails, &QLabel::linkActivated, this, [this](const QString& link)
  {
    const QString account = m_Settings.account;
    if (link.startsWith("http")) QDesktopServices::openUrl(QUrl(link));
    else if (link == "#clientid") OpenClientIdDialog(account);
    else if (link == "#reconnect")
      RunInTerminal(tr("Reconectar %1").arg(account),
                    QString("%1 config reconnect %2").arg(ShellQuote(RcloneService::BinaryPath()), ShellQuote(account + ":")),
                    account);
  });
  m_Quota = new QProgressBar;
  m_Quota->setTextVisible(true);
  m_Quota->setFormat(tr("espaço: carregando…"));
  m_Quota->setRange(0, 1000);
  m_Quota->setValue(0);

  m_ClientIdWarning = new QLabel;
  m_ClientIdWarning->setWordWrap(true);
  m_ClientIdWarning->setTextFormat(Qt::RichText);
  m_ClientIdWarning->setStyleSheet("QLabel { background: #fff4ce; color: #4d3800; padding: 8px; border-radius: 4px; }");
  m_ClientIdWarning->setText(tr(
    "<b>Esta conta usa o client ID compartilhado do rclone</b>, que o Google limita muito "
    "(é a causa mais comum de envio lento). <a href=\"#clientid\">Configurar client ID próprio…</a>"));
  m_ClientIdWarning->hide();
  connect(m_ClientIdWarning, &QLabel::linkActivated, this, [this]() { OpenClientIdDialog(m_Settings.account); });

  m_Status = new QLabel(tr("Iniciando…"));
  QFont f = m_Status->font();
  f.setPointSizeF(f.pointSizeF() * 1.15);
  f.setBold(true);
  m_Status->setFont(f);

  m_Transfers = new QTreeWidget;
  m_Transfers->setHeaderLabels({ tr("Transferindo agora"), tr("Para"), tr("Progresso"), tr("Velocidade"), tr("Falta") });
  m_Transfers->setRootIsDecorated(false);
  // nome com largura própria; "Para" ocupa o resto
  m_Transfers->setColumnWidth(0, 230);
  m_Transfers->header()->setSectionResizeMode(1, QHeaderView::Stretch);
  m_Transfers->setColumnWidth(2, 170);
  m_Transfers->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(m_Transfers, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint& pos)
  {
    QTreeWidgetItem* item = m_Transfers->itemAt(pos);
    if (!item) return;
    // o rclone interrompe por job ("job/N"): cancela o arquivo e o resto do mesmo lote
    const QString group = item->data(0, Qt::UserRole).toString();
    if (!group.startsWith("job/")) return;
    const qint64 jobId = group.mid(4).toLongLong();
    QMenu menu(this);
    menu.addAction(tr("Cancelar este envio"), this, [this, jobId]() { m_Backups->CancelJob(jobId); });
    menu.exec(m_Transfers->viewport()->mapToGlobal(pos));
  });

  m_Done = new QTreeWidget;
  m_Done->setHeaderLabels({ tr("Concluídos recentemente"), tr("Para"), tr("Tamanho"), tr("Quando"), tr("Situação") });
  m_Done->setColumnWidth(0, 230);
  m_Done->setRootIsDecorated(false);
  m_Done->header()->setSectionResizeMode(1, QHeaderView::Stretch);

  auto* cancelAll = new QPushButton(tr("Cancelar tudo"));
  cancelAll->setToolTip(tr("Interrompe as transferências em andamento e esvazia a fila"));
  connect(cancelAll, &QPushButton::clicked, this, [this]()
  {
    if (!m_Backups->IsBusy()) return;
    if (QMessageBox::question(this, tr("Cancelar"),
                              tr("Interromper todas as transferências em andamento e esvaziar a fila?\n\n"
                                 "Os backups automáticos tentam de novo no próximo ciclo.")) == QMessageBox::Yes)
      m_Backups->CancelAll();
  });
  m_PauseButton = new QPushButton(tr("Pausar backups"));
  connect(m_PauseButton, &QPushButton::clicked, this, [this]() { m_Backups->SetPaused(!m_Backups->IsPaused()); });
  auto* sendFiles = new QPushButton(tr("Enviar arquivos…"));
  connect(sendFiles, &QPushButton::clicked, this, [this]() { PickAndUpload(false); });
  auto* sendFolder = new QPushButton(tr("Enviar pasta…"));
  connect(sendFolder, &QPushButton::clicked, this, [this]() { PickAndUpload(true); });
  auto* openWeb = new QPushButton(tr("Abrir o Drive no navegador"));
  connect(openWeb, &QPushButton::clicked, this, []() { QDesktopServices::openUrl(QUrl("https://drive.google.com/")); });

  auto* top = new QHBoxLayout;
  top->addWidget(new QLabel(tr("Conta:")));
  top->addWidget(m_ActiveAccount);
  top->addWidget(m_Quota, 1);

  auto* buttons = new QHBoxLayout;
  buttons->addWidget(sendFiles);
  buttons->addWidget(sendFolder);
  buttons->addStretch(1);
  buttons->addWidget(openWeb);
  buttons->addWidget(m_PauseButton);
  buttons->addWidget(cancelAll);

  auto* hint = new QLabel(tr("Dica: arraste arquivos ou pastas para esta janela para enviá-los ao Drive "
                             "(na aba Arquivos do Drive, vão para a pasta aberta)."));
  hint->setEnabled(false);

  auto* layout = new QVBoxLayout(w);
  layout->addLayout(top);
  layout->addWidget(m_Status);
  layout->addWidget(m_Transfers, 3);
  layout->addWidget(m_Done, 2);
  layout->addWidget(hint);
  layout->addLayout(buttons);
  return w;
}

QWidget* MainWindow::BuildBackupsTab()
{
  auto* w = new QWidget;

  m_BackupList = new QTreeWidget;
  m_BackupList->setHeaderLabels(
    { tr("Item"), tr("Tamanho"), tr("Destino no Drive"), tr("Modo"), tr("Automático"), tr("Último backup"), tr("Situação") });
  m_BackupList->setRootIsDecorated(false);
  m_BackupList->setSelectionMode(QAbstractItemView::ExtendedSelection);
  m_BackupList->header()->setSectionResizeMode(QHeaderView::Interactive);
  m_BackupList->setColumnWidth(0, 190);
  m_BackupList->setColumnWidth(1, 90);
  m_BackupList->setColumnWidth(2, 200);
  m_BackupList->setColumnWidth(3, 130);
  m_BackupList->setColumnWidth(4, 110);
  m_BackupList->setColumnWidth(5, 120);

  // uma varredura de cada vez: várias em paralelo só disputariam o disco
  m_SizePool = new QThreadPool(this);
  m_SizePool->setMaxThreadCount(1);
  auto* sizeTimer = new QTimer(this);
  sizeTimer->setInterval(30 * 60 * 1000);
  connect(sizeTimer, &QTimer::timeout, this, &MainWindow::UpdateSizes);
  sizeTimer->start();
  connect(m_BackupList, &QTreeWidget::itemDoubleClicked, this, &MainWindow::EditSelectedBackups);

  auto* addFolder = new QPushButton(tr("Adicionar pasta…"));
  connect(addFolder, &QPushButton::clicked, this, [this]()
  {
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Pasta para backup automático"), QDir::homePath());
    if (!dir.isEmpty()) AddBackup({ dir });
  });
  auto* addFiles = new QPushButton(tr("Adicionar arquivos…"));
  connect(addFiles, &QPushButton::clicked, this, [this]()
  {
    const QStringList files = QFileDialog::getOpenFileNames(this, tr("Arquivos para backup automático"), QDir::homePath());
    if (!files.isEmpty()) AddBackup(files);
  });
  auto* edit = new QPushButton(tr("Editar…"));
  connect(edit, &QPushButton::clicked, this, &MainWindow::EditSelectedBackups);
  auto* remove = new QPushButton(tr("Remover"));
  connect(remove, &QPushButton::clicked, this, &MainWindow::RemoveSelectedBackups);
  auto* runSel = new QPushButton(tr("Fazer backup agora"));
  connect(runSel, &QPushButton::clicked, this, &MainWindow::RunSelectedBackups);
  auto* runAll = new QPushButton(tr("Todos agora"));
  connect(runAll, &QPushButton::clicked, this, [this]() { m_Backups->RunAll(true); });

  auto* buttons = new QHBoxLayout;
  buttons->addWidget(addFolder);
  buttons->addWidget(addFiles);
  buttons->addWidget(edit);
  buttons->addWidget(remove);
  buttons->addStretch(1);
  buttons->addWidget(runSel);
  buttons->addWidget(runAll);

  auto* hint = new QLabel(tr(
    "As mudanças são enviadas automaticamente alguns segundos depois de acontecerem, e tudo é conferido "
    "de novo no intervalo de cada item. Arraste pastas ou arquivos para esta aba para adicioná-los."));
  hint->setWordWrap(true);
  hint->setEnabled(false);

  auto* layout = new QVBoxLayout(w);
  layout->addWidget(m_BackupList, 1);
  layout->addWidget(hint);
  layout->addLayout(buttons);
  return w;
}

QWidget* MainWindow::BuildSettingsTab()
{
  auto* w = new QWidget;

  // conta
  m_AccountCombo = new QComboBox;
  auto* addAccount = new QPushButton(tr("Adicionar conta…"));
  auto* reconnect = new QPushButton(tr("Reconectar"));
  auto* clientId = new QPushButton(tr("Client ID próprio…"));
  auto* accRow = new QHBoxLayout;
  accRow->addWidget(m_AccountCombo, 1);
  // a conta escolhida aqui passa a ser a ativa na hora
  connect(m_AccountCombo, &QComboBox::activated, this, [this]()
  {
    SwitchAccount(m_AccountCombo->currentData().toString());
  });
  accRow->addWidget(addAccount);
  accRow->addWidget(reconnect);
  accRow->addWidget(clientId);
  auto* deleteAccount = new QPushButton(tr("Excluir conta…"));
  accRow->addWidget(deleteAccount);
  connect(deleteAccount, &QPushButton::clicked, this, [this]()
  {
    DeleteAccount(m_AccountCombo->currentData().toString());
  });
  m_UploadDir = new QLineEdit;
  m_UploadDir->setPlaceholderText(tr("raiz do Meu Drive"));
  auto* browseUpload = new QPushButton(tr("Escolher…"));
  auto* upRow = new QHBoxLayout;
  upRow->addWidget(m_UploadDir, 1);
  upRow->addWidget(browseUpload);

  auto* accBox = new QGroupBox(tr("Google Drive"));
  auto* accLayout = new QVBoxLayout(accBox);
  auto* accForm = new QFormLayout;
  accForm->addRow(tr("Conta:"), accRow);
  accLayout->addLayout(accForm);
  // fora do QFormLayout: rótulos com quebra de linha ficam cortados dentro dele
  accLayout->addWidget(m_AccountDetails);
  accLayout->addWidget(m_ClientIdWarning);
  auto* upForm = new QFormLayout;
  upForm->addRow(tr("Envios avulsos para:"), upRow);
  accLayout->addLayout(upForm);

  connect(browseUpload, &QPushButton::clicked, this, [this]()
  {
    RemoteFolderDialog dlg(m_Service->Rc(), m_AccountCombo->currentData().toString(), m_UploadDir->text(), this);
    if (dlg.exec() == QDialog::Accepted) m_UploadDir->setText(dlg.SelectedPath());
  });
  connect(addAccount, &QPushButton::clicked, this, [this]()
  {
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Adicionar conta"),
                                               tr("Nome para a conta (sem espaços, ex.: Pessoal):"),
                                               QLineEdit::Normal, QString(), &ok)
                           .trimmed();
    if (!ok || name.isEmpty()) return;
    if (name.contains(QRegularExpression("[^A-Za-z0-9_.-]")))
    {
      QMessageBox::warning(this, tr("Nome inválido"), tr("Use só letras, números, ponto, hífen ou sublinhado."));
      return;
    }
    QString extra;
    if (QMessageBox::question(this, tr("Client ID próprio"),
                              tr("Quer usar um client ID próprio do Google Cloud? É o que deixa o envio "
                                 "rápido (recomendado).")) == QMessageBox::Yes)
    {
      ClientIdDialog dlg(name, QString(), this);
      if (dlg.exec() != QDialog::Accepted) return;
      extra = QString(" client_id=%1 client_secret=%2").arg(ShellQuote(dlg.ClientId()), ShellQuote(dlg.ClientSecret()));
    }
    RunInTerminal(tr("Adicionar conta %1").arg(name),
                  QString("%1 config create %2 drive scope=drive%3")
                    .arg(ShellQuote(RcloneService::BinaryPath()), ShellQuote(name), extra),
                  name);
  });
  connect(reconnect, &QPushButton::clicked, this, [this]()
  {
    const QString account = m_AccountCombo->currentData().toString();
    if (account.isEmpty()) return;
    RunInTerminal(tr("Reconectar %1").arg(account),
                  QString("%1 config reconnect %2").arg(ShellQuote(RcloneService::BinaryPath()), ShellQuote(account + ":")),
                  account);
  });
  connect(clientId, &QPushButton::clicked, this, [this]()
  {
    OpenClientIdDialog(m_AccountCombo->currentData().toString());
  });

  // inicialização
  m_Autostart = new QCheckBox(tr("Iniciar junto com o sistema (direto na bandeja)"));
  m_StartMinimized = new QCheckBox(tr("Ao abrir, ficar só na bandeja (sem mostrar a janela)"));
  m_NotifySuccess = new QCheckBox(tr("Avisar quando um envio manual terminar"));
  auto* startBox = new QGroupBox(tr("Inicialização e avisos"));
  auto* startLayout = new QVBoxLayout(startBox);
  startLayout->addWidget(m_Autostart);
  startLayout->addWidget(m_StartMinimized);
  startLayout->addWidget(m_NotifySuccess);

  // ícone da bandeja
  m_TrayIconStyle = new QComboBox;
  m_TrayIconStyle->addItem(tr("Colorido (nuvem azul)"), "color");
  m_TrayIconStyle->addItem(tr("Monocromático, na cor do tema (como os outros ícones)"), "theme");
  m_TrayIconStyle->addItem(tr("Monocromático preto"), "black");
  m_TrayIconStyle->addItem(tr("Monocromático branco"), "white");
  m_TrayIconStyle->addItem(tr("Imagem personalizada"), "custom");
  m_TrayIconFile = new QLineEdit;
  m_TrayIconFile->setPlaceholderText(tr("arquivo .png ou .svg"));
  auto* pickIcon = new QPushButton(tr("Escolher imagem…"));
  auto* iconFileRow = new QHBoxLayout;
  iconFileRow->addWidget(m_TrayIconFile, 1);
  iconFileRow->addWidget(pickIcon);
  auto* iconBox = new QGroupBox(tr("Ícone da bandeja"));
  auto* iconForm = new QFormLayout(iconBox);
  iconForm->addRow(tr("Estilo:"), m_TrayIconStyle);
  iconForm->addRow(tr("Imagem:"), iconFileRow);
  auto updateIconFile = [this, pickIcon]()
  {
    const bool custom = m_TrayIconStyle->currentData().toString() == "custom";
    m_TrayIconFile->setEnabled(custom);
    pickIcon->setEnabled(custom);
  };
  connect(m_TrayIconStyle, &QComboBox::currentIndexChanged, this, updateIconFile);
  connect(pickIcon, &QPushButton::clicked, this, [this]()
  {
    const QString file = QFileDialog::getOpenFileName(this, tr("Imagem do ícone"), QDir::homePath(),
                                                      tr("Imagens (*.png *.svg *.svgz *.jpg *.ico *.xpm)"));
    if (!file.isEmpty()) m_TrayIconFile->setText(file);
  });

  // desempenho
  m_Transfers_ = new QSpinBox;
  m_Transfers_->setRange(1, 64);
  m_Checkers = new QSpinBox;
  m_Checkers->setRange(1, 128);
  m_Chunk = new QComboBox;
  for (int mib : { 8, 16, 32, 64, 128, 256 }) m_Chunk->addItem(QString("%1 MiB").arg(mib), mib);
  m_Bwlimit = new QLineEdit;
  m_Bwlimit->setPlaceholderText(tr("sem limite (ex.: 5M = 5 MB/s)"));
  m_DefaultInterval = new QSpinBox;
  m_DefaultInterval->setRange(0, 7 * 24 * 60);
  m_DefaultInterval->setSuffix(tr(" min"));
  m_DefaultInterval->setSpecialValueText(tr("só por mudanças"));
  auto* perfBox = new QGroupBox(tr("Desempenho"));
  auto* perfForm = new QFormLayout(perfBox);
  perfForm->addRow(tr("Arquivos em paralelo:"), m_Transfers_);
  perfForm->addRow(tr("Verificações em paralelo:"), m_Checkers);
  perfForm->addRow(tr("Tamanho do pedaço:"), m_Chunk);
  perfForm->addRow(tr("Limite de banda:"), m_Bwlimit);
  perfForm->addRow(tr("Conferência padrão dos backups:"), m_DefaultInterval);
  auto* perfHint = new QLabel(tr("Pedaços maiores enviam arquivos grandes mais rápido; cada envio em "
                                 "andamento usa um pedaço de memória."));
  perfHint->setWordWrap(true);
  perfHint->setEnabled(false);
  perfForm->addRow(perfHint);

  // montagem
  m_MountEnabled = new QCheckBox(tr("Mostrar o Drive como uma pasta (arquivos baixados sob demanda)"));
  m_MountPath = new QLineEdit;
  auto* mountBox = new QGroupBox(tr("Pasta do Drive"));
  auto* mountForm = new QFormLayout(mountBox);
  mountForm->addRow(m_MountEnabled);
  mountForm->addRow(tr("Local:"), m_MountPath);
  m_CacheMax = new QSpinBox;
  m_CacheMax->setRange(1, 1000);
  m_CacheMax->setSuffix(" GB");
  m_CacheUsage = new QLabel;
  auto* clearCache = new QPushButton(tr("Limpar cache"));
  auto* cacheRow = new QHBoxLayout;
  cacheRow->addWidget(m_CacheMax);
  cacheRow->addWidget(m_CacheUsage, 1);
  cacheRow->addWidget(clearCache);
  mountForm->addRow(tr("Espaço máximo do cache:"), cacheRow);
  auto* cacheHint = new QLabel(tr(
    "Nada é baixado ao montar: só os arquivos que algum programa abre (inclusive para gerar miniaturas) "
    "vão para o cache, e só as partes lidas. Acima do limite, os menos usados saem primeiro; um arquivo "
    "aberto ou ainda sendo enviado nunca é removido, então um arquivo maior que o limite funciona, e o "
    "cache volta ao limite quando ele é fechado. O cache também nunca deixa o disco com menos de 2 GB livres."));
  cacheHint->setWordWrap(true);
  cacheHint->setEnabled(false);
  mountForm->addRow(cacheHint);
  connect(clearCache, &QPushButton::clicked, this, [this]()
  {
    if (m_Mounted)
    {
      QMessageBox::information(this, tr("Limpar cache"),
                               tr("Desmarque \"Mostrar o Drive como uma pasta\" e salve antes de limpar o cache."));
      return;
    }
    QDir(AppSettings::CacheDir() + "/vfs").removeRecursively();
    QDir(AppSettings::CacheDir() + "/vfsMeta").removeRecursively();
    UpdateCacheUsage();
  });

  auto* save = new QPushButton(tr("Salvar"));
  save->setDefault(true);
  connect(save, &QPushButton::clicked, this, &MainWindow::ApplySettings);
  auto* revert = new QPushButton(tr("Desfazer alterações"));
  connect(revert, &QPushButton::clicked, this, &MainWindow::LoadSettingsIntoForm);
  auto* log = new QPushButton(tr("Ver log"));
  connect(log, &QPushButton::clicked, this, []() { QDesktopServices::openUrl(QUrl::fromLocalFile(AppSettings::LogPath())); });
  auto* buttons = new QHBoxLayout;
  buttons->addWidget(log);
  buttons->addStretch(1);
  buttons->addWidget(revert);
  buttons->addWidget(save);

  // conteúdo rolável: com a janela baixa, os grupos não ficam espremidos
  auto* content = new QWidget;
  auto* contentLayout = new QVBoxLayout(content);
  contentLayout->setContentsMargins(0, 0, 0, 0);
  contentLayout->addWidget(accBox);
  contentLayout->addWidget(startBox);
  contentLayout->addWidget(iconBox);
  contentLayout->addWidget(perfBox);
  contentLayout->addWidget(mountBox);
  contentLayout->addStretch(1);
  auto* scroll = new QScrollArea;
  scroll->setWidget(content);
  scroll->setWidgetResizable(true);
  scroll->setFrameShape(QFrame::NoFrame);
  scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

  auto* layout = new QVBoxLayout(w);
  layout->addWidget(scroll, 1);
  layout->addLayout(buttons);
  return w;
}

void MainWindow::BuildTray()
{
  m_Tray = new QSystemTrayIcon(MakeTrayIcon(TrayState::Offline), this);
  m_TrayMenu = new QMenu(this);

  m_StatusAction = m_TrayMenu->addAction(tr("Iniciando…"));
  m_StatusAction->setEnabled(false);
  m_TrayMenu->addSeparator();
  m_TrayMenu->addAction(tr("Abrir painel"), this, &MainWindow::ShowAndRaise);
  m_TrayMenu->addAction(tr("Enviar arquivos…"), this, [this]() { PickAndUpload(false); });
  m_TrayMenu->addAction(tr("Enviar pasta…"), this, [this]() { PickAndUpload(true); });
  m_TrayMenu->addAction(tr("Fazer todos os backups agora"), this, [this]() { m_Backups->RunAll(true); });
  m_PauseAction = m_TrayMenu->addAction(tr("Pausar backups"), this, [this]() { m_Backups->SetPaused(!m_Backups->IsPaused()); });
  m_TrayMenu->addSeparator();
  m_OpenMountAction = m_TrayMenu->addAction(tr("Abrir pasta do Drive"), this, [this]()
  {
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_Settings.mountPath));
  });
  m_OpenMountAction->setVisible(false);
  m_TrayMenu->addAction(tr("Abrir o Drive no navegador"), this, []()
  {
    QDesktopServices::openUrl(QUrl("https://drive.google.com/"));
  });
  m_TrayMenu->addSeparator();
  m_ReconnectAction = m_TrayMenu->addAction(QString(), this, [this]() { Reconnect(m_NotifiedAccount); });
  m_ReconnectAction->setVisible(false);
  m_TrayMenu->addAction(tr("Sair"), this, &MainWindow::Quit);
  // clique no aviso de conexão: abre as Configurações (onde está o Reconectar)
  connect(m_Tray, &QSystemTrayIcon::messageClicked, this, [this]()
  {
    if (m_NotifiedAccount.isEmpty() || m_Health.value(m_NotifiedAccount).kind == AccountHealth::Kind::Ok) return;
    ShowAndRaise();
    m_Tabs->setCurrentIndex(m_Tabs->count() - 1);
    if (m_Health.value(m_NotifiedAccount).kind == AccountHealth::Kind::Auth) Reconnect(m_NotifiedAccount);
  });

  m_Tray->setContextMenu(m_TrayMenu);
  connect(m_Tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason)
  {
    if (reason != QSystemTrayIcon::Trigger) return;
    if (isVisible() && isActiveWindow()) hide();
    else ShowAndRaise();
  });
  m_Tray->show();
}

// ---------------------------------------------------------------- janela

void MainWindow::ShowAndRaise()
{
  if (isMinimized()) showNormal();
  show();
  raise();
  activateWindow();
}

void MainWindow::showEvent(QShowEvent* event)
{
  QWidget::showEvent(event);
  PollTransferred();
  UpdateCacheUsage();
}

void MainWindow::changeEvent(QEvent* event)
{
  QWidget::changeEvent(event);
  // tema claro/escuro trocado: o ícone "cor do tema" acompanha
  if (event->type() == QEvent::ApplicationPaletteChange || event->type() == QEvent::PaletteChange)
    if (m_Tray && m_Settings.trayIcon == "theme") m_Tray->setIcon(MakeTrayIcon(m_TrayState, m_AnimFrame));
}

void MainWindow::closeEvent(QCloseEvent* event)
{
  if (m_Quitting)
  {
    event->accept();
    return;
  }
  // fechar a janela só esconde: o programa continua na bandeja
  event->ignore();
  hide();
}

void MainWindow::Quit()
{
  if (m_Backups->IsBusy() &&
      QMessageBox::question(this, tr("Sair"),
                            tr("Há envios em andamento. Eles serão interrompidos e retomados na próxima vez. Sair mesmo assim?")) !=
        QMessageBox::Yes)
  {
    return;
  }
  m_Quitting = true;
  if (m_Mounted)
  {
    // desmonta antes de parar o serviço, para não deixar a pasta "presa"
    QEventLoop loop;
    m_Service->Rc()->Call("mount/unmountall", {}, this, [&loop](bool, const QJsonObject&, const QString&) { loop.quit(); });
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    loop.exec();
  }
  m_Tray->hide();
  m_Service->Stop();
  qApp->quit();
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
  if (event->mimeData()->hasUrls()) event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* event)
{
  QStringList paths;
  for (const QUrl& url : event->mimeData()->urls())
    if (url.isLocalFile()) paths << url.toLocalFile();
  if (paths.isEmpty()) return;
  event->acceptProposedAction();
  if (m_Tabs->currentWidget() == m_BackupsTab) AddBackup(paths);
  else if (m_Tabs->currentWidget() == m_Browser) m_Browser->UploadHere(paths);
  else UploadPaths(paths);
}

// ---------------------------------------------------------------- serviço

void MainWindow::OnServiceReady()
{
  m_StatsTimer->start();
  m_HealthTimer->start();
  QTimer::singleShot(3000, this, &MainWindow::CheckConnections);
  RefreshAccounts();
  m_Backups->OnServiceReady();
}

void MainWindow::OnServiceStateChanged()
{
  if (m_Service->GetState() != RcloneService::State::Ready)
  {
    m_StatsTimer->stop();
    m_Mounted = false;
    m_OpenMountAction->setVisible(false);
  }
  UpdateTray();
}

void MainWindow::CheckConnections()
{
  if (m_Service->GetState() != RcloneService::State::Ready) return;
  // a conta ativa e as usadas pelos backups
  QSet<QString> accounts;
  if (!m_Settings.account.isEmpty()) accounts.insert(m_Settings.account);
  for (const BackupItem& b : m_Backups->Items())
    if (m_Accounts.contains(b.account)) accounts.insert(b.account);

  for (const QString& account : std::as_const(accounts))
  {
    // userinfo é uma chamada leve que obriga a renovar o token se preciso
    // uma tentativa só: sem rede, as novas tentativas com espera crescente levariam minutos
    QJsonObject params{ { "command", "userinfo" }, { "fs", account + ":" },
                        { "_config", QJsonObject{ { "LowLevelRetries", 1 } } } };
    m_Service->Rc()->Call("backend/command", params, this, [this, account](bool ok, const QJsonObject&, const QString& err)
    {
      OnHealthResult(account, ok, err);
    }, 45 * 1000);

    // aviso antecipado: acesso de app em modo Teste expira em 7 dias
    const QDateTime when = QDateTime::fromString(m_Info.value(account).refreshExpiry, Qt::ISODate);
    AccountHealth& h = m_Health[account];
    const QDateTime now = QDateTime::currentDateTime();
    if (when.isValid() && when > now && now.secsTo(when) < 24 * 3600 &&
        (!h.expiryWarnedAt.isValid() || h.expiryWarnedAt.secsTo(now) > 6 * 3600))
    {
      h.expiryWarnedAt = now;
      m_NotifiedAccount = account;
      TrayMessage(tr("O acesso ao Google vai expirar"),
                          tr("A conta \"%1\" perde o acesso em %2. Clique para reconectar (e publique o app no "
                             "Google Cloud para não expirar mais).")
                            .arg(account, QLocale().toString(when.toLocalTime(), QLocale::ShortFormat)),
                          QSystemTrayIcon::Warning, 15000);
    }
  }
}

void MainWindow::OnHealthResult(const QString& account, bool ok, const QString& error)
{
  AccountHealth& h = m_Health[account];
  const AccountHealth::Kind before = h.kind;
  const bool wasNotified = h.notifiedAt.isValid();
  if (ok)
  {
    h.kind = AccountHealth::Kind::Ok;
    h.failures = 0;
    h.message.clear();
    h.notifiedAt = QDateTime();
    if (before != AccountHealth::Kind::Ok && wasNotified)
      TrayMessage(tr("Conexão com o Google restabelecida"), tr("A conta \"%1\" voltou a funcionar.").arg(account),
                          QSystemTrayIcon::Information, 5000);
    UpdateTray();
    return;
  }

  const QString e = error.toLower();
  if (e.contains("invalid_grant") || e.contains("token expired") || e.contains("token has been expired") ||
      e.contains("revoked") || e.contains("config reconnect") || e.contains("unauthorized_client") ||
      e.contains("invalid_client") || e.contains("empty token"))
    h.kind = AccountHealth::Kind::Auth;
  else if (e.contains("dial tcp") || e.contains("no such host") || e.contains("timeout") || e.contains("unreachable") ||
           e.contains("connection refused") || e.contains("connection reset") || e.contains("tls handshake") ||
           e.contains("proxyconnect") || e.contains("eof") || e.contains("operation canceled"))
    h.kind = AccountHealth::Kind::Network;
  else
    h.kind = AccountHealth::Kind::Other;
  h.message = error;
  ++h.failures;

  // queda curta de rede não merece aviso; problema de acesso, sim, na hora
  const bool serious = h.kind != AccountHealth::Kind::Network || h.failures >= 2;
  const QDateTime now = QDateTime::currentDateTime();
  if (serious && (h.kind != before || !h.notifiedAt.isValid() || h.notifiedAt.secsTo(now) > 6 * 3600))
  {
    h.notifiedAt = now;
    m_NotifiedAccount = account;
    Log(LogLevel::Error, QString("conexão da conta %1: %2").arg(account, error));
    QString title, text;
    switch (h.kind)
    {
      case AccountHealth::Kind::Auth:
        title = tr("Acesso ao Google expirou");
        text = tr("A conta \"%1\" precisa ser reconectada. Os backups estão parados. Clique aqui para reconectar.").arg(account);
        break;
      case AccountHealth::Kind::Network:
        title = tr("Sem conexão com o Google");
        text = tr("Não foi possível falar com o Google Drive (conta \"%1\"). Os backups continuam quando a conexão voltar.")
                 .arg(account);
        break;
      default:
        title = tr("Problema com o Google Drive");
        text = tr("Conta \"%1\": %2").arg(account, error.left(200));
        break;
    }
    TrayMessage(title, text, QSystemTrayIcon::Critical, 20000);
  }
  UpdateTray();
}

QString MainWindow::ConnectionProblemText() const
{
  for (auto it = m_Health.cbegin(); it != m_Health.cend(); ++it)
  {
    const AccountHealth& h = it.value();
    if (h.kind == AccountHealth::Kind::Auth) return tr("Acesso expirado: reconecte a conta \"%1\"").arg(it.key());
    if (h.kind == AccountHealth::Kind::Network && h.failures >= 2) return tr("Sem conexão com o Google");
    if (h.kind == AccountHealth::Kind::Other) return tr("Problema na conta \"%1\"").arg(it.key());
  }
  return QString();
}

void MainWindow::Reconnect(const QString& account)
{
  if (account.isEmpty()) return;
  RunInTerminal(tr("Reconectar %1").arg(account),
                QString("%1 config reconnect %2").arg(ShellQuote(RcloneService::BinaryPath()), ShellQuote(account + ":")),
                account);
}

void MainWindow::RefreshAccounts()
{
  m_Service->Rc()->Call("config/listremotes", {}, this, [this](bool ok, const QJsonObject& res, const QString&)
  {
    if (!ok) return;
    const QJsonArray remotes = res["remotes"].toArray();
    auto pending = std::make_shared<int>(remotes.size());
    auto found = std::make_shared<QStringList>();
    auto finish = [this, found]()
    {
      found->sort(Qt::CaseInsensitive);
      m_Accounts = *found;
      if ((m_Settings.account.isEmpty() || !m_Accounts.contains(m_Settings.account)) && !m_Accounts.isEmpty())
      {
        m_Settings.account = m_Accounts.first();
        m_Settings.Save();
      }
      UpdateAccountViews();
      m_Browser->SetAccount(m_Settings.account);
      m_Browser->OnServiceReady();
      RefreshAbout();
      ApplyMount();
      for (const QString& account : std::as_const(m_Accounts)) FetchUserInfo(account);
    };
    if (remotes.isEmpty())
    {
      finish();
      return;
    }
    for (const QJsonValue& v : remotes)
    {
      const QString name = v.toString();
      m_Service->Rc()->Call("config/get", { { "name", name } }, this,
                            [this, name, pending, found, finish](bool ok, const QJsonObject& section, const QString&)
      {
        // DRIVE_TRAY_ALLOW_LOCAL=1: testes da interface sem o Drive real
        static const bool allowLocal = qEnvironmentVariableIntValue("DRIVE_TRAY_ALLOW_LOCAL") == 1;
        const QString type = section["type"].toString();
        if (ok && (type == "drive" || (allowLocal && type == "local")))
        {
          *found << name;
          AccountInfo& info = m_Info[name];
          info.clientId = section["client_id"].toString();
          info.hasClientId = !info.clientId.isEmpty();
          info.refreshExpiry = section["token_refresh_expiry"].toString();
        }
        if (--*pending == 0) finish();
      });
    }
  });
}

void MainWindow::FetchUserInfo(const QString& account)
{
  QJsonObject params{ { "command", "userinfo" }, { "fs", account + ":" } };
  m_Service->Rc()->Call("backend/command", params, this, [this, account](bool ok, const QJsonObject& res, const QString& err)
  {
    AccountInfo& info = m_Info[account];
    const QString before = m_EmailBeforeAuth.take(account);
    if (!ok)
    {
      // sem e-mail o seletor mostra só o nome do remote; o erro fica no log
      info.email.clear();
      info.name.clear();
      qWarning("userinfo %s: %s", qPrintable(account), qPrintable(err));
      UpdateAccountViews();
      return;
    }
    const QJsonObject user = res["result"].toObject();
    info.email = user["Email"].toString();
    info.name = user["Name"].toString();
    UpdateAccountViews();

    // reautorizar com outra conta Google troca, sem aviso, o dono do remote
    if (!before.isEmpty() && !info.email.isEmpty() && before.compare(info.email, Qt::CaseInsensitive) != 0)
    {
      QMessageBox::warning(this, tr("Conta Google trocada"),
                           tr("O remote \"%1\" agora está conectado a <b>%2</b> (antes era <b>%3</b>).<br><br>"
                              "Se não era isso, use <b>Reconectar</b> e, no navegador, entre com %3.")
                             .arg(account.toHtmlEscaped(), info.email.toHtmlEscaped(), before.toHtmlEscaped()));
    }
  });
}

QString MainWindow::AccountText(const QString& account, bool withClient) const
{
  const AccountInfo info = m_Info.value(account);
  QString text = account;
  if (!info.email.isEmpty()) text += " — " + info.email;
  else if (!info.name.isEmpty()) text += " — " + info.name;
  if (withClient) text += info.hasClientId ? tr("  · ✓ client próprio") : tr("  · client compartilhado");
  return text;
}

void MainWindow::UpdateAccountViews()
{
  {
    const QSignalBlocker block(m_AccountCombo);
    m_AccountCombo->clear();
    for (const QString& account : std::as_const(m_Accounts)) m_AccountCombo->addItem(AccountText(account, true), account);
    m_AccountCombo->setCurrentIndex(m_AccountCombo->findData(m_Settings.account));
  }
  {
    const AccountInfo active = m_Info.value(m_Settings.account);
    QString text = m_Settings.account.isEmpty() ? tr("nenhuma") : "<b>" + m_Settings.account.toHtmlEscaped() + "</b>";
    if (!active.email.isEmpty()) text += " — " + active.email.toHtmlEscaped();
    m_ActiveAccount->setText(text);
  }

  const QString account = m_Settings.account;
  if (account.isEmpty())
  {
    m_AccountDetails->setText(tr("Nenhuma conta do Google Drive configurada — use <b>Adicionar conta</b> nas Configurações."));
    m_ClientIdWarning->hide();
    return;
  }

  const AccountInfo info = m_Info.value(account);
  QStringList parts;
  if (info.hasClientId)
    parts << tr("<span style=\"color:#188038\"><b>✓ client ID próprio</b></span> <span title=\"%1\"><tt>%2…</tt></span> "
                "(<a href=\"https://console.cloud.google.com/auth/clients\">conferir no Google Cloud</a>)")
               .arg(info.clientId.toHtmlEscaped(), info.clientId.left(20).toHtmlEscaped());
  else parts << tr("<span style=\"color:#b06000\"><b>client ID compartilhado do rclone</b></span> "
                   "(lento; o rclone vai desativá-lo em 2026)");

  const QString exp = info.refreshExpiry;
  const QDateTime when = QDateTime::fromString(exp, Qt::ISODate);
  if (exp == "never")
  {
    parts << tr("<span style=\"color:#188038\">acesso sem prazo de validade</span>");
  }
  else if (when.isValid() && when <= QDateTime::currentDateTime())
  {
    parts << tr("<span style=\"color:#d93025\"><b>acesso expirou em %1</b></span>")
               .arg(QLocale().toString(when.toLocalTime(), QLocale::ShortFormat));
  }
  else if (when.isValid())
  {
    parts << tr("<span style=\"color:#b06000\"><b>acesso expira em %1</b></span> (app em modo <i>Teste</i> "
                "no Google Cloud: publique o app lá e reconecte aqui)")
               .arg(QLocale().toString(when.toLocalTime(), QLocale::ShortFormat));
  }
  else if (info.hasClientId)
  {
    parts << tr("validade do acesso ainda desconhecida (aparece na próxima renovação do token, em até 1 h)");
  }
  parts << tr("<a href=\"#reconnect\">Reconectar</a>");
  if (!info.hasClientId) parts << tr("<a href=\"#clientid\">Usar client ID próprio…</a>");
  m_AccountDetails->setText(parts.join(" · "));
  m_ClientIdWarning->setVisible(!info.hasClientId);
}

void MainWindow::SwitchAccount(const QString& account)
{
  if (account.isEmpty() || account == m_Settings.account) return;
  const bool remount = m_Mounted && m_Settings.mountEnabled;
  if (remount)
  {
    m_Settings.mountEnabled = false;
    ApplyMount();
    m_Settings.mountEnabled = true;
  }
  m_Settings.account = account;
  m_Settings.Save();
  UpdateAccountViews();
  m_Browser->SetAccount(account);
  RefreshAbout();
  if (remount) QTimer::singleShot(1500, this, &MainWindow::ApplyMount);
}

void MainWindow::DeleteAccount(const QString& account)
{
  if (account.isEmpty()) return;
  const QString email = m_Info.value(account).email;
  QStringList usedBy;
  for (const BackupItem& b : m_Backups->Items())
    if (b.account == account) usedBy << b.id;

  QString text = tr("Remover a conta <b>%1</b>%2 do Drive Tray?")
                   .arg(account.toHtmlEscaped(), email.isEmpty() ? QString() : " (" + email.toHtmlEscaped() + ")");
  text += "<br><br>" + tr("Nada é apagado no Google Drive: só a autorização guardada neste computador "
                          "(em %1/rclone.conf).").arg(AppSettings::ConfigDir().toHtmlEscaped());
  if (!usedBy.isEmpty())
    text += "<br><br>" + tr("<b>%n backup(s) automático(s)</b> usam esta conta e também serão removidos "
                            "(os arquivos continuam no computador e no Drive).", nullptr, int(usedBy.size()));
  text += "<br><br>" + tr("Para cortar o acesso também do lado do Google, depois remova o app em "
                          "<a href=\"https://myaccount.google.com/permissions\">myaccount.google.com/permissions</a>.");
  QMessageBox box(QMessageBox::Warning, tr("Excluir conta"), text, QMessageBox::Yes | QMessageBox::No, this);
  box.setTextFormat(Qt::RichText);
  box.setTextInteractionFlags(Qt::TextBrowserInteraction);
  box.setDefaultButton(QMessageBox::No);
  if (box.exec() != QMessageBox::Yes) return;

  for (const QString& id : usedBy) m_Backups->RemoveItem(id);
  if (account == m_Settings.account && m_Mounted)
  {
    m_Settings.mountEnabled = false;
    ApplyMount();
    m_Settings.mountEnabled = true;
  }
  m_Service->Rc()->Call("config/delete", { { "name", account } }, this, [this, account](bool ok, const QJsonObject&, const QString& err)
  {
    if (!ok)
    {
      QMessageBox::warning(this, tr("Excluir conta"), err);
      return;
    }
    m_Info.remove(account);
    if (m_Settings.account == account)
    {
      m_Settings.account.clear(); // RefreshAccounts escolhe outra, se houver
      m_Settings.Save();
    }
    RefreshAccounts();
    ShowNotification(tr("Conta removida"), tr("\"%1\" foi removida do Drive Tray.").arg(account), false);
  });
}

void MainWindow::OpenClientIdDialog(const QString& account)
{
  if (account.isEmpty()) return;
  ClientIdDialog dlg(account, m_Info.value(account).email, this);
  if (dlg.exec() != QDialog::Accepted) return;
  RunInTerminal(tr("Autorizar %1").arg(account),
                QString("%1 config update %2 client_id=%3 client_secret=%4 config_refresh_token=true")
                  .arg(ShellQuote(RcloneService::BinaryPath()), ShellQuote(account), ShellQuote(dlg.ClientId()),
                       ShellQuote(dlg.ClientSecret())),
                account);
}

void MainWindow::RefreshAbout()
{
  if (m_Settings.account.isEmpty() || m_Service->GetState() != RcloneService::State::Ready) return;
  m_Service->Rc()->Call("operations/about", { { "fs", m_Settings.account + ":" } }, this,
                        [this](bool ok, const QJsonObject& res, const QString& err)
  {
    if (!ok)
    {
      m_Quota->setFormat(tr("espaço: erro (%1)").arg(err.left(80)));
      return;
    }
    const double total = res["total"].toDouble();
    const double used = res["used"].toDouble() + res["other"].toDouble() + res["trashed"].toDouble();
    if (total > 0)
    {
      m_Quota->setValue(int(1000 * used / total));
      m_Quota->setFormat(tr("%1 de %2 usados").arg(FormatBytes(used), FormatBytes(total)));
    }
    else
    {
      m_Quota->setValue(0);
      m_Quota->setFormat(tr("%1 usados").arg(FormatBytes(used)));
    }
  });
}

void MainWindow::UpdateCacheUsage()
{
  // espaço realmente ocupado: o cache usa arquivos esparsos (só as partes lidas)
  qint64 bytes = 0;
  QDirIterator it(AppSettings::CacheDir() + "/vfs", QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
  while (it.hasNext())
  {
    struct stat st;
    if (::stat(QFile::encodeName(it.next()).constData(), &st) == 0) bytes += qint64(st.st_blocks) * 512;
  }
  m_CacheUsage->setText(tr("em uso agora: %1").arg(FormatBytes(double(bytes))));
}

void MainWindow::ApplyMount()
{
  if (m_Service->GetState() != RcloneService::State::Ready) return;
  if (m_Settings.mountEnabled && !m_Mounted && !m_Settings.account.isEmpty())
  {
    QDir().mkpath(m_Settings.mountPath);
    QJsonObject params{
      { "fs", m_Settings.account + ":" },
      { "mountPoint", m_Settings.mountPath },
      { "vfs_cache_mode", "full" },
      { "vfs_cache_max_size", QString("%1G").arg(m_Settings.cacheMaxGB) },
      { "vfs_cache_min_free_space", "2G" },
      { "volname", "Google Drive" },
    };
    m_Service->Rc()->Call("mount/mount", params, this, [this](bool ok, const QJsonObject&, const QString& err)
    {
      m_Mounted = ok;
      m_OpenMountAction->setVisible(ok);
      if (!ok) ShowNotification(tr("Não foi possível montar o Drive"), err, true);
    });
  }
  else if (!m_Settings.mountEnabled && m_Mounted)
  {
    m_Service->Rc()->Call("mount/unmountall", {}, this, [this](bool ok, const QJsonObject&, const QString& err)
    {
      if (ok)
      {
        m_Mounted = false;
        m_OpenMountAction->setVisible(false);
      }
      else
      {
        ShowNotification(tr("Não foi possível desmontar o Drive"), err, true);
      }
    });
  }
}

// ---------------------------------------------------------------- estatísticas

void MainWindow::PollStats()
{
  m_Service->Rc()->Call("core/stats", {}, this, [this](bool ok, const QJsonObject& res, const QString&)
  {
    if (!ok) return;
    const QJsonArray list = res["transferring"].toArray();
    double speed = 0;
    qint64 eta = 0;

    if (isVisible())
    {
      m_Transfers->setUpdatesEnabled(false);
      while (m_Transfers->topLevelItemCount() > list.size()) delete m_Transfers->takeTopLevelItem(0);
      while (m_Transfers->topLevelItemCount() < list.size())
      {
        auto* item = new QTreeWidgetItem(m_Transfers);
        auto* bar = new QProgressBar;
        bar->setRange(0, 100);
        m_Transfers->setItemWidget(item, 2, bar);
      }
    }
    for (int i = 0; i < list.size(); ++i)
    {
      const QJsonObject t = list[i].toObject();
      const double s = t["speedAvg"].toDouble(t["speed"].toDouble());
      speed += s;
      eta = std::max(eta, qint64(t["eta"].toDouble()));
      if (!isVisible()) continue;
      QTreeWidgetItem* item = m_Transfers->topLevelItem(i);
      item->setText(0, t["name"].toString());
      item->setToolTip(0, t["name"].toString());
      item->setData(0, Qt::UserRole, t["group"].toString());
      item->setText(1, DestinationOf(t));
      item->setToolTip(1, item->text(1));
      if (auto* bar = qobject_cast<QProgressBar*>(m_Transfers->itemWidget(item, 2)))
      {
        bar->setValue(t["percentage"].toInt());
        bar->setFormat(QString("%p% de %1").arg(FormatBytes(t["size"].toDouble())));
      }
      item->setText(3, FormatBytes(s) + "/s");
      item->setText(4, FormatEta(qint64(t["eta"].toDouble())));
    }
    if (isVisible()) m_Transfers->setUpdatesEnabled(true);

    m_Transferring = !list.isEmpty();
    if (m_Transferring)
    {
      m_StatusText = tr("Transferindo %n arquivo(s) — %1/s", nullptr, int(list.size())).arg(FormatBytes(speed));
      if (eta > 0) m_StatusText += tr(" — falta %1").arg(FormatEta(eta));
    }
    UpdateTray();

    static int tick = 0;
    if (isVisible() && ++tick % 3 == 0) PollTransferred();
  });
}

void MainWindow::PollTransferred()
{
  if (m_Service->GetState() != RcloneService::State::Ready) return;
  m_Service->Rc()->Call("core/transferred", {}, this, [this](bool ok, const QJsonObject& res, const QString&)
  {
    if (!ok) return;
    QJsonArray list = res["transferred"].toArray();
    m_Done->setUpdatesEnabled(false);
    m_Done->clear();
    // mais recentes primeiro; "checked" são só conferências, não envios
    for (int i = list.size() - 1; i >= 0; --i)
    {
      const QJsonObject t = list[i].toObject();
      if (t["checked"].toBool()) continue;
      const QString err = t["error"].toString();
      const QDateTime when = QDateTime::fromString(t["completed_at"].toString(), Qt::ISODateWithMs);
      auto* item = new QTreeWidgetItem(m_Done);
      item->setText(0, t["name"].toString());
      item->setToolTip(0, t["name"].toString());
      item->setText(1, DestinationOf(t));
      item->setToolTip(1, item->text(1));
      item->setText(2, FormatBytes(t["size"].toDouble()));
      item->setText(3, when.isValid() ? QLocale().toString(when.toLocalTime(), QLocale::ShortFormat) : QString());
      const bool download = t["dstFs"].toString().startsWith('/');
      item->setText(4, !err.isEmpty() ? tr("erro: %1").arg(err) : (download ? tr("✓ baixado") : tr("✓ enviado")));
      if (!err.isEmpty()) item->setToolTip(4, err);
      if (m_Done->topLevelItemCount() >= 200) break;
    }
    m_Done->setUpdatesEnabled(true);
  });
}

void MainWindow::UpdateTray()
{
  TrayState state = TrayState::Idle;
  QString text;
  const bool anyFailed = std::any_of(m_Backups->Items().begin(), m_Backups->Items().end(),
                                     [](const BackupItem& b) { return !b.lastOk; });

  switch (m_Service->GetState())
  {
    case RcloneService::State::Stopped:
    case RcloneService::State::Starting:
      state = TrayState::Offline;
      text = tr("Iniciando…");
      break;
    case RcloneService::State::Failed:
      state = TrayState::Error;
      text = m_Service->LastError();
      break;
    case RcloneService::State::Ready:
      if (!ConnectionProblemText().isEmpty())
      {
        state = TrayState::Error;
        text = ConnectionProblemText();
      }
      else if (m_Backups->IsPaused())
      {
        state = TrayState::Paused;
        text = tr("Backups pausados");
        if (m_Transferring) text += " — " + m_StatusText;
      }
      else if (m_Transferring)
      {
        state = TrayState::Syncing;
        text = m_StatusText;
      }
      else if (m_Backups->IsBusy())
      {
        state = TrayState::Syncing;
        text = tr("Verificando alterações…");
      }
      else if (anyFailed)
      {
        state = TrayState::Error;
        text = tr("Algum backup falhou — veja a aba Backups");
      }
      else
      {
        state = TrayState::Idle;
        text = tr("Tudo em dia");
      }
      break;
  }

  if (state == TrayState::Syncing && !m_AnimTimer->isActive()) m_AnimTimer->start();
  if (state != TrayState::Syncing) m_AnimTimer->stop();
  if (state != m_TrayState || state != TrayState::Syncing) m_Tray->setIcon(MakeTrayIcon(state, m_AnimFrame));
  m_TrayState = state;

  // menu da bandeja: atalho para reconectar a conta com acesso expirado
  QString authAccount;
  for (auto it = m_Health.cbegin(); it != m_Health.cend(); ++it)
    if (it.value().kind == AccountHealth::Kind::Auth) authAccount = it.key();
  if (!authAccount.isEmpty()) m_NotifiedAccount = authAccount;
  m_ReconnectAction->setText(tr("Reconectar \"%1\"…").arg(authAccount));
  m_ReconnectAction->setVisible(!authAccount.isEmpty());

  m_Tray->setToolTip(tr("Drive Tray — %1").arg(text));
  m_StatusAction->setText(text);
  m_Status->setText(text);
  const QString pauseText = m_Backups->IsPaused() ? tr("Retomar backups") : tr("Pausar backups");
  m_PauseAction->setText(pauseText);
  m_PauseButton->setText(pauseText);
}

// ---------------------------------------------------------------- backups

void MainWindow::RefreshBackupList()
{
  const QStringList selected = SelectedBackupIds();
  QFileIconProvider icons;
  m_BackupList->setUpdatesEnabled(false);
  m_BackupList->clear();
  for (const BackupItem& b : m_Backups->Items())
  {
    auto* item = new QTreeWidgetItem(m_BackupList);
    item->setData(0, Qt::UserRole, b.id);
    item->setText(0, b.DisplayName());
    item->setToolTip(0, b.localPath);
    item->setIcon(0, icons.icon(b.isFile ? QFileIconProvider::File : QFileIconProvider::Folder));
    item->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
    item->setText(2, b.DestinationText());
    item->setToolTip(2, b.DestinationText());
    QString mode;
    if (b.IsArchive()) mode = b.admin ? tr("Pacote, admin") : tr("Pacote");
    else mode = b.isFile ? tr("Arquivo") : (b.mode == BackupItem::Mode::Mirror ? tr("Espelhar") : tr("Copiar"));
    if (!b.gpgKey.isEmpty()) mode += tr(" + PGP");
    item->setText(3, mode);
    QString autoText = tr("Não");
    if (b.autoBackup) autoText = b.intervalMin > 0 ? tr("Sim, + a cada %1 min").arg(b.intervalMin) : tr("Sim");
    item->setText(4, autoText);
    item->setText(5, b.lastRun.isValid() ? QLocale().toString(b.lastRun, QLocale::ShortFormat) : tr("nunca"));

    QString status;
    if (m_Backups->IsRunning(b.id)) status = tr("Enviando…");
    else if (m_Backups->IsQueued(b.id)) status = tr("Na fila");
    else if (!b.lastRun.isValid()) status = QString();
    else status = b.lastOk ? tr("✓ %1").arg(b.lastMessage) : tr("✗ %1").arg(b.lastMessage);
    item->setText(6, status);
    item->setToolTip(6, b.lastMessage);
    if (!b.lastOk) item->setForeground(6, QColor("#d93025"));
    if (selected.contains(b.id)) item->setSelected(true);
  }
  m_BackupList->setUpdatesEnabled(true);
  for (const BackupItem& b : m_Backups->Items()) ShowSize(b.id);
  UpdateSizes();
  UpdateTray();
}

void MainWindow::UpdateSizes()
{
  const QDateTime now = QDateTime::currentDateTime();
  for (const BackupItem& b : m_Backups->Items())
  {
    const QString sig = SizeSignature(b);
    const bool fresh = m_SizeSig.value(b.id) == sig && m_SizeAt.value(b.id).isValid() &&
                       m_SizeAt.value(b.id).secsTo(now) < 30 * 60;
    if (fresh || m_SizeRunning.contains(b.id)) continue;
    m_SizeRunning.insert(b.id);
    ShowSize(b.id);
    auto* watcher = new QFutureWatcher<SizeResult>(this);
    connect(watcher, &QFutureWatcher<SizeResult>::finished, this, [this, watcher, id = b.id, sig]()
    {
      watcher->deleteLater();
      m_SizeRunning.remove(id);
      m_Sizes[id] = watcher->result();
      m_SizeSig[id] = sig;
      m_SizeAt[id] = QDateTime::currentDateTime();
      ShowSize(id);
    });
    watcher->setFuture(QtConcurrent::run(m_SizePool, ScanItemSize, b));
  }
}

void MainWindow::ShowSize(const QString& id)
{
  for (int i = 0; i < m_BackupList->topLevelItemCount(); ++i)
  {
    QTreeWidgetItem* item = m_BackupList->topLevelItem(i);
    if (item->data(0, Qt::UserRole).toString() != id) continue;
    if (!m_Sizes.contains(id))
    {
      item->setText(1, m_SizeRunning.contains(id) ? tr("calculando…") : QString());
      return;
    }
    const SizeResult r = m_Sizes.value(id);
    QString text = FormatBytes(double(r.bytes));
    QString tip = tr("%n arquivo(s) no computador, já descontando o que é ignorado", nullptr, int(std::min<qint64>(r.files, INT_MAX)));
    if (r.unreadable > 0)
    {
      text = "≥ " + text;
      tip += "\n" + tr("%n pasta(s) sem permissão de leitura não entraram na conta (o backup como "
                        "administrador as lê)", nullptr, r.unreadable);
    }
    if (m_SizeRunning.contains(id)) tip += "\n" + tr("recalculando…");
    item->setText(1, text);
    item->setToolTip(1, tip);
    return;
  }
}

QStringList MainWindow::SelectedBackupIds() const
{
  QStringList ids;
  for (QTreeWidgetItem* item : m_BackupList->selectedItems()) ids << item->data(0, Qt::UserRole).toString();
  return ids;
}

void MainWindow::AddBackup(const QStringList& paths)
{
  if (m_Accounts.isEmpty())
  {
    QMessageBox::warning(this, tr("Sem conta"), tr("Configure uma conta do Google Drive primeiro (aba Configurações)."));
    return;
  }
  QList<BackupItem> items;
  for (const QString& path : paths)
  {
    const QString clean = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
    const bool exists = std::any_of(m_Backups->Items().begin(), m_Backups->Items().end(),
                                    [&](const BackupItem& b) { return b.localPath == clean; });
    if (exists || !QFileInfo::exists(clean)) continue;
    BackupItem b;
    b.localPath = clean;
    const QFileInfo fi(clean);
    b.isFile = fi.isFile();
    // pasta/arquivo de outro dono ou ilegível: sugere ler como administrador
    b.admin = fi.ownerId() != getuid() || !fi.isReadable() || (fi.isDir() && !fi.isExecutable());
    b.account = m_Settings.account;
    b.remoteDir = "Backups/" + QSysInfo::machineHostName();
    b.intervalMin = m_Settings.defaultIntervalMin;
    b.datedName = true; // pacotes novos: etc.AAAAMMDDHHMMSS.tar.zst, um por backup
    if (clean == "/etc") b.excludes = EtcSensitiveExcludes();
    items << b;
  }
  if (items.isEmpty()) return;

  BackupItemDialog dlg(items, m_Accounts, m_Service->Rc(), this);
  if (dlg.exec() != QDialog::Accepted) return;
  for (BackupItem& b : items)
  {
    dlg.ApplyTo(b);
    m_Backups->AddItem(b);
  }
  m_Tabs->setCurrentWidget(m_BackupsTab);
}

void MainWindow::EditSelectedBackups()
{
  const QStringList ids = SelectedBackupIds();
  if (ids.isEmpty()) return;
  QList<BackupItem> items;
  for (const QString& id : ids)
  {
    const int idx = m_Backups->IndexOf(id);
    if (idx >= 0) items << m_Backups->Items()[idx];
  }
  BackupItemDialog dlg(items, m_Accounts, m_Service->Rc(), this);
  if (dlg.exec() != QDialog::Accepted) return;
  for (BackupItem& b : items)
  {
    dlg.ApplyTo(b);
    m_Backups->UpdateItem(b);
  }
}

void MainWindow::RemoveSelectedBackups()
{
  const QStringList ids = SelectedBackupIds();
  if (ids.isEmpty()) return;
  if (QMessageBox::question(this, tr("Remover"),
                            tr("Parar o backup automático de %n item(ns)? Nada é apagado do Drive nem do computador.",
                               nullptr, int(ids.size()))) != QMessageBox::Yes)
    return;
  for (const QString& id : ids) m_Backups->RemoveItem(id);
}

void MainWindow::RunSelectedBackups()
{
  const QStringList ids = SelectedBackupIds();
  if (ids.isEmpty())
  {
    m_Backups->RunAll(true);
    return;
  }
  for (const QString& id : ids) m_Backups->RunItem(id, true);
}

// ---------------------------------------------------------------- envios avulsos

void MainWindow::UploadPaths(const QStringList& paths)
{
  if (m_Settings.account.isEmpty())
  {
    QMessageBox::warning(this, tr("Sem conta"), tr("Configure uma conta do Google Drive primeiro (aba Configurações)."));
    return;
  }
  m_Backups->Upload(paths, m_Settings.account, m_Settings.uploadDir);
  const QString dest = m_Settings.uploadDir.isEmpty() ? tr("Meu Drive") : m_Settings.uploadDir;
  TrayMessage(tr("Enviando para o Drive"), tr("%n item(ns) para \"%1\"", nullptr, int(paths.size())).arg(dest),
                      MakeAppIcon(), 3000);
}

void MainWindow::PickAndUpload(bool folders)
{
  QStringList paths;
  if (folders)
  {
    const QString dir = QFileDialog::getExistingDirectory(nullptr, tr("Enviar pasta para o Drive"), QDir::homePath());
    if (!dir.isEmpty()) paths << dir;
  }
  else
  {
    paths = QFileDialog::getOpenFileNames(nullptr, tr("Enviar arquivos para o Drive"), QDir::homePath());
  }
  if (!paths.isEmpty()) UploadPaths(paths);
}

// ---------------------------------------------------------------- configurações

void MainWindow::LoadSettingsIntoForm()
{
  m_AccountCombo->setCurrentIndex(m_AccountCombo->findData(m_Settings.account));
  m_UploadDir->setText(m_Settings.uploadDir);
  m_Autostart->setChecked(m_Settings.autostart);
  m_StartMinimized->setChecked(m_Settings.startMinimized);
  m_NotifySuccess->setChecked(m_Settings.notifySuccess);
  m_Transfers_->setValue(m_Settings.transfers);
  m_Checkers->setValue(m_Settings.checkers);
  const int chunkIdx = m_Chunk->findData(m_Settings.chunkMiB);
  m_Chunk->setCurrentIndex(chunkIdx >= 0 ? chunkIdx : m_Chunk->findData(64));
  m_Bwlimit->setText(m_Settings.bwlimit);
  m_DefaultInterval->setValue(m_Settings.defaultIntervalMin);
  m_MountEnabled->setChecked(m_Settings.mountEnabled);
  m_MountPath->setText(m_Settings.mountPath);
  m_CacheMax->setValue(m_Settings.cacheMaxGB);
  m_TrayIconStyle->setCurrentIndex(std::max(0, m_TrayIconStyle->findData(m_Settings.trayIcon)));
  m_TrayIconFile->setText(m_Settings.trayIconFile);
  m_TrayIconFile->setEnabled(m_Settings.trayIcon == "custom");
  UpdateCacheUsage();
}

void MainWindow::ApplySettings()
{
  AppSettings next = m_Settings;
  // a conta muda direto pelo seletor (SwitchAccount), não pelo Salvar
  next.uploadDir = m_UploadDir->text().trimmed();
  next.autostart = m_Autostart->isChecked();
  next.startMinimized = m_StartMinimized->isChecked();
  next.notifySuccess = m_NotifySuccess->isChecked();
  next.transfers = m_Transfers_->value();
  next.checkers = m_Checkers->value();
  next.chunkMiB = m_Chunk->currentData().toInt();
  next.bwlimit = m_Bwlimit->text().trimmed();
  next.defaultIntervalMin = m_DefaultInterval->value();
  next.mountEnabled = m_MountEnabled->isChecked();
  next.mountPath = m_MountPath->text().trimmed().isEmpty() ? QDir::homePath() + "/GoogleDrive" : m_MountPath->text().trimmed();

  const bool needRestart = next.transfers != m_Settings.transfers || next.checkers != m_Settings.checkers ||
                           next.chunkMiB != m_Settings.chunkMiB;
  const bool bwChanged = next.bwlimit != m_Settings.bwlimit;
  next.cacheMaxGB = m_CacheMax->value();
  next.trayIcon = m_TrayIconStyle->currentData().toString();
  next.trayIconFile = m_TrayIconFile->text().trimmed();
  if (next.trayIcon == "custom" && !QFileInfo::exists(next.trayIconFile))
  {
    QMessageBox::warning(this, tr("Ícone da bandeja"), tr("Escolha um arquivo de imagem que exista."));
    return;
  }
  const bool mountChanged = next.mountPath != m_Settings.mountPath || next.account != m_Settings.account ||
                            next.cacheMaxGB != m_Settings.cacheMaxGB;

  if (needRestart && m_Backups->IsBusy() &&
      QMessageBox::question(this, tr("Reiniciar envios"),
                            tr("Para aplicar o desempenho, os envios em andamento serão reiniciados. Continuar?")) !=
        QMessageBox::Yes)
    return;

  // troca de local/conta da pasta montada: desmonta a antiga primeiro
  if (mountChanged && m_Mounted)
  {
    m_Settings.mountEnabled = false;
    ApplyMount();
  }

  const bool accountChanged = next.account != m_Settings.account;
  m_Settings = next;
  m_Settings.Save();
  AppSettings::ApplyAutostart(m_Settings.autostart);
  SetTrayIconStyle(m_Settings.trayIcon, m_Settings.trayIconFile);
  m_Tray->setIcon(MakeTrayIcon(m_TrayState, m_AnimFrame));
  m_Backups->SetDefaultInterval(m_Settings.defaultIntervalMin);

  if (needRestart)
  {
    m_Service->Restart(m_Settings);
    return; // Ready -> RefreshAccounts -> ApplyMount
  }
  if (bwChanged)
    m_Service->Rc()->Call("core/bwlimit", { { "rate", m_Settings.bwlimit.isEmpty() ? "off" : m_Settings.bwlimit } });
  if (accountChanged)
  {
    UpdateAccountViews();
    m_Browser->SetAccount(m_Settings.account);
    RefreshAbout();
  }
  if (mountChanged && m_Mounted)
    QTimer::singleShot(1500, this, &MainWindow::ApplyMount); // espera a desmontagem
  else
    ApplyMount();
}

void MainWindow::RunInTerminal(const QString& title, const QString& script, const QString& account)
{
  // para avisar se a autorização trocar a conta Google por trás do remote
  if (!account.isEmpty()) m_EmailBeforeAuth[account] = m_Info.value(account).email;
  const QString full = script + "; echo; echo 'Pode fechar esta janela (Enter).'; read _";
  QString program;
  QStringList args;
  if (!QStandardPaths::findExecutable("konsole").isEmpty())
  {
    program = "konsole";
    args << "--nofork" << "-p" << "tabtitle=" + title << "-e" << "sh" << "-c" << full;
  }
  else
  {
    program = "x-terminal-emulator";
    args << "-e" << "sh" << "-c" << full;
  }
  auto* proc = new QProcess(this);
  connect(proc, &QProcess::finished, this, [this, proc]()
  {
    proc->deleteLater();
    // o rclone.conf mudou: reinicia o serviço para usar o token novo
    m_Service->Restart(m_Settings);
  });
  proc->start(program, args);
}

void MainWindow::TrayMessage(const QString& title, const QString& text, QSystemTrayIcon::MessageIcon icon, int msecs)
{
  const LogLevel level = icon == QSystemTrayIcon::Critical ? LogLevel::Error
                         : icon == QSystemTrayIcon::Warning ? LogLevel::Notice : LogLevel::Info;
  Log(level, QString("aviso: %1 — %2").arg(title, text));
  m_Tray->showMessage(title, text, icon, msecs);
}

void MainWindow::TrayMessage(const QString& title, const QString& text, const QIcon& icon, int msecs)
{
  Log(LogLevel::Info, QString("aviso: %1 — %2").arg(title, text));
  m_Tray->showMessage(title, text, icon, msecs);
}

void MainWindow::ShowNotification(const QString& title, const QString& text, bool error)
{
  if (!error && !m_Settings.notifySuccess) return;
  TrayMessage(title, text, error ? QSystemTrayIcon::Critical : QSystemTrayIcon::Information, error ? 10000 : 4000);
}
