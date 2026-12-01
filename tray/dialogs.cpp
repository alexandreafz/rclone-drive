// dialogs.cpp - diálogos: item de backup, pasta do Drive, client ID

#include "dialogs.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QLocale>
#include <QMessageBox>
#include <QUrl>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "rcclient.h"
#include "settings.h"

BackupItemDialog::BackupItemDialog(const QList<BackupItem>& items, const QStringList& accounts, RcClient* rc,
                                   QWidget* parent)
  : QDialog(parent)
  , m_Rc(rc)
{
  const BackupItem& first = items.first();
  const bool anyFolder = std::any_of(items.begin(), items.end(), [](const BackupItem& b) { return !b.isFile; });
  setWindowTitle(tr("Backup automático"));

  auto* form = new QFormLayout;

  QString what;
  if (items.size() == 1) what = first.localPath;
  else what = tr("%1 itens selecionados").arg(items.size());
  auto* source = new QLabel(what);
  source->setTextInteractionFlags(Qt::TextSelectableByMouse);
  source->setWordWrap(true);
  form->addRow(tr("Origem:"), source);

  m_Account = new QComboBox;
  m_Account->addItems(accounts);
  m_Account->setCurrentText(first.account);
  form->addRow(tr("Conta do Drive:"), m_Account);

  m_RemoteDir = new QLineEdit(first.remoteDir);
  m_RemoteDir->setPlaceholderText(tr("raiz do Meu Drive"));
  auto* browse = new QPushButton(tr("Escolher…"));
  auto* dirRow = new QHBoxLayout;
  dirRow->addWidget(m_RemoteDir, 1);
  dirRow->addWidget(browse);
  form->addRow(tr("Pasta no Drive:"), dirRow);
  // destino final, já com o nome da pasta acrescentado (evita ".config/.config")
  auto* preview = new QLabel;
  preview->setTextFormat(Qt::RichText);
  preview->setWordWrap(true);
  preview->setMinimumWidth(380);
  auto* fixDup = new QPushButton(tr("Corrigir"));
  fixDup->setToolTip(tr("Usar a pasta de cima como destino"));
  auto* previewRow = new QHBoxLayout;
  previewRow->addWidget(preview, 1);
  previewRow->addWidget(fixDup, 0, Qt::AlignTop);
  form->addRow(QString(), previewRow);
  connect(fixDup, &QPushButton::clicked, this, [this]()
  {
    QStringList parts = m_RemoteDir->text().split('/', Qt::SkipEmptyParts);
    if (!parts.isEmpty()) parts.removeLast();
    m_RemoteDir->setText(parts.join('/'));
  });
  connect(browse, &QPushButton::clicked, this, [this]()
  {
    RemoteFolderDialog dlg(m_Rc, m_Account->currentText(), m_RemoteDir->text(), this);
    if (dlg.exec() == QDialog::Accepted) m_RemoteDir->setText(dlg.SelectedPath());
  });

  m_Mode = new QComboBox;
  m_Mode->addItem(tr("Copiar: envia novos e alterados, nunca apaga no Drive"));
  m_Mode->addItem(tr("Espelhar: o que for apagado aqui vai para a lixeira do Drive"));
  m_Mode->addItem(tr("Pacote (.tar.zst): tudo num arquivo compactado, preserva permissões"));
  m_Mode->setCurrentIndex(first.mode == BackupItem::Mode::Mirror ? 1 : (first.mode == BackupItem::Mode::Archive ? 2 : 0));
  form->addRow(tr("Modo:"), m_Mode);

  // chaves públicas com uso de criptografia, válidas
  m_Gpg = new QComboBox;
  m_Gpg->addItem(tr("Não criptografar"), QString());
  {
    QProcess gpg;
    gpg.start("gpg", { "--list-keys", "--with-colons" });
    if (gpg.waitForFinished(5000))
    {
      QString fpr, uid, caps, validity;
      bool wantFpr = false;
      auto flush = [&]()
      {
        if (!fpr.isEmpty() && caps.contains('E') && !QString("rei").contains(validity))
          m_Gpg->addItem(QString("%1 — %2").arg(uid, fpr.right(16)), fpr);
        fpr.clear();
        uid.clear();
      };
      for (const QString& line : QString::fromUtf8(gpg.readAllStandardOutput()).split('\n'))
      {
        const QStringList f = line.split(':');
        if (f.value(0) == "pub")
        {
          flush();
          validity = f.value(1);
          caps = f.value(11);
          wantFpr = true;
        }
        else if (f.value(0) == "fpr" && wantFpr)
        {
          fpr = f.value(9);
          wantFpr = false;
        }
        else if (f.value(0) == "uid" && uid.isEmpty())
        {
          uid = f.value(9);
        }
      }
      flush();
    }
  }
  const int gpgIdx = m_Gpg->findData(first.gpgKey);
  if (gpgIdx < 0 && !first.gpgKey.isEmpty()) m_Gpg->addItem(tr("Chave %1 (não encontrada)").arg(first.gpgKey.right(16)), first.gpgKey);
  m_Gpg->setCurrentIndex(std::max(0, m_Gpg->findData(first.gpgKey)));
  m_Gpg->setToolTip(tr("Só a chave pública é usada: não pede senha no backup. Para abrir:\n"
                       "gpg -d arquivo.tar.zst.gpg | tar --zstd -xf -\n"
                       "Guarde a chave privada fora do Drive — sem ela o backup não abre."));
  form->addRow(tr("Criptografar com PGP:"), m_Gpg);

  m_Dated = new QCheckBox;
  m_Dated->setChecked(first.datedName);
  m_KeepLast = new QSpinBox;
  m_KeepLast->setRange(0, 9999);
  m_KeepLast->setSpecialValueText(tr("todos"));
  m_KeepLast->setValue(first.keepLast);
  m_KeepLast->setToolTip(tr("Os mais antigos vão para a lixeira do Drive. Sem data no nome, o Drive guarda as "
                            "versões anteriores por 30 dias."));
  auto* keepRow = new QHBoxLayout;
  keepRow->addWidget(m_Dated, 1);
  keepRow->addWidget(new QLabel(tr("Manter os últimos:")));
  keepRow->addWidget(m_KeepLast);
  form->addRow(tr("Nome do pacote:"), keepRow);
  auto updateDatedText = [this, first]()
  {
    BackupItem sample = first;
    sample.datedName = true;
    sample.gpgKey = m_Gpg->currentData().toString();
    m_Dated->setText(tr("Data e hora no nome (%1)").arg(sample.ArchiveName(QDateTime::currentDateTime().toString("yyyyMMddHHmmss"))));
    m_KeepLast->setEnabled(m_Dated->isEnabled() && m_Dated->isChecked());
  };
  connect(m_Gpg, &QComboBox::currentIndexChanged, this, updateDatedText);
  connect(m_Dated, &QCheckBox::toggled, this, updateDatedText);
  updateDatedText();
  auto* gpgHint = new QLabel(tr("<small>A criptografia só vale no modo Pacote (copiar/espelhar comparam arquivo por arquivo "
                                "com o Drive).</small>"));
  gpgHint->setTextFormat(Qt::RichText);
  gpgHint->setWordWrap(true);
  gpgHint->setMinimumWidth(380);
  form->addRow(QString(), gpgHint);

  m_Admin = new QCheckBox(tr("Ler como administrador (pede a senha a cada backup)"));
  m_Admin->setChecked(first.admin);
  m_Admin->setToolTip(tr("Para pastas do sistema que só o root lê (ex.: /etc). Envia um único arquivo "
                         ".tar.zst que preserva dono e permissões; cada backup vira uma versão dele no Drive."));
  form->addRow(QString(), m_Admin);
  auto* adminHint = new QLabel(tr("<small>Atenção: o pacote pode conter arquivos sensíveis do sistema (ex.: senhas "
                                  "criptografadas em /etc/shadow), e eles ficarão no seu Google Drive.</small>"));
  adminHint->setWordWrap(true);
  adminHint->setTextFormat(Qt::RichText);
  adminHint->setMinimumWidth(380); // rótulo com quebra de linha encolhe demais no QFormLayout
  adminHint->setVisible(first.admin);
  form->addRow(QString(), adminHint);

  m_Auto = new QCheckBox(tr("Enviar automaticamente quando houver mudanças"));
  m_Auto->setChecked(first.autoBackup);
  form->addRow(QString(), m_Auto);

  m_Interval = new QSpinBox;
  m_Interval->setRange(0, 7 * 24 * 60);
  m_Interval->setSuffix(tr(" min"));
  m_Interval->setSpecialValueText(tr("só por mudanças"));
  m_Interval->setValue(first.intervalMin);
  m_Interval->setToolTip(tr("Além das mudanças detectadas, confere tudo nesse intervalo."));
  form->addRow(tr("Conferir a cada:"), m_Interval);
  connect(m_Auto, &QCheckBox::toggled, m_Interval, &QWidget::setEnabled);
  m_Interval->setEnabled(first.autoBackup);

  // administrador: sem detecção de mudanças (não dá para observar), só intervalo; sem modo
  auto modeChanged = [this, gpgHint]()
  {
    const bool archive = m_Admin->isChecked() || m_Mode->currentIndex() == 2;
    m_Gpg->setEnabled(archive);
    m_Dated->setEnabled(archive);
    m_KeepLast->setEnabled(archive && m_Dated->isChecked());
    gpgHint->setVisible(!archive);
  };
  connect(m_Mode, &QComboBox::currentIndexChanged, this, modeChanged);
  auto adminChanged = [this, adminHint, modeChanged](bool admin)
  {
    adminHint->setVisible(admin);
    // administrador é sempre pacote
    if (admin) m_Mode->setCurrentIndex(2);
    m_Mode->setEnabled(!admin);
    modeChanged();
    m_Auto->setText(admin ? tr("Fazer backup automaticamente (no intervalo abaixo)")
                          : tr("Enviar automaticamente quando houver mudanças"));
    if (admin && m_Interval->value() == 0) m_Interval->setValue(24 * 60);
  };
  connect(m_Admin, &QCheckBox::toggled, this, adminChanged);
  adminChanged(first.admin);

  m_Excludes = new QPlainTextEdit(first.excludes.join('\n'));
  m_Excludes->setPlaceholderText(tr("Um padrão por linha, ex.:\n*.tmp\nnode_modules/**\n.cache/**"));
  m_Excludes->setMaximumHeight(130);
  m_Excludes->setEnabled(anyFolder);
  m_Excludes->setToolTip(tr("Com administrador, os padrões vão para o tar (--exclude)."));
  if (items.size() == 1 && QDir::cleanPath(first.localPath) == "/etc")
  {
    auto* sensitive = new QPushButton(tr("Inserir filtros de arquivos sensíveis"));
    sensitive->setToolTip(tr("Senhas de usuários, chaves privadas, senhas de Wi-Fi/VPN e credenciais de "
                             "serviços. Só acrescenta o que faltar."));
    form->addRow(QString(), sensitive);
    connect(sensitive, &QPushButton::clicked, this, [this]()
    {
      QStringList lines;
      for (const QString& line : m_Excludes->toPlainText().split('\n'))
        if (!line.trimmed().isEmpty()) lines << line.trimmed();
      for (const QString& pattern : EtcSensitiveExcludes())
        if (!lines.contains(pattern)) lines << pattern;
      m_Excludes->setPlainText(lines.join('\n'));
    });
  }
  form->addRow(tr("Ignorar:"), m_Excludes);

  // "Incluir só": dentro da pasta escolhida, só estes caminhos entram no backup
  m_Includes = new QPlainTextEdit(first.includes.join('\n'));
  m_Includes->setPlaceholderText(tr("Vazio = a pasta inteira. Um caminho por linha, relativo à pasta, ex.:\nbspwm\nsxhkd\nkdeglobals"));
  m_Includes->setMaximumHeight(110);
  m_Includes->setEnabled(anyFolder && items.size() == 1);
  auto* pickIncludes = new QPushButton(tr("Escolher…"));
  pickIncludes->setEnabled(anyFolder && items.size() == 1);
  auto* incRow = new QHBoxLayout;
  incRow->addWidget(m_Includes, 1);
  incRow->addWidget(pickIncludes, 0, Qt::AlignTop);
  form->addRow(tr("Incluir só:"), incRow);
  connect(pickIncludes, &QPushButton::clicked, this, [this, root = first.localPath]()
  {
    QDir dir(root);
    const QFileInfoList entries =
      dir.entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot | QDir::System, QDir::DirsFirst | QDir::IgnoreCase);
    if (entries.isEmpty())
    {
      QMessageBox::information(this, tr("Incluir só"),
                               tr("Não foi possível listar %1 (vazia ou sem permissão). Digite os caminhos no campo.").arg(root));
      return;
    }
    QStringList current;
    for (const QString& line : m_Includes->toPlainText().split('\n'))
      if (!line.trimmed().isEmpty()) current << line.trimmed();

    QDialog dlg(this);
    dlg.setWindowTitle(tr("Incluir só — %1").arg(root));
    auto* filter = new QLineEdit;
    filter->setPlaceholderText(tr("Filtrar…"));
    filter->setClearButtonEnabled(true);
    auto* list = new QListWidget;
    QFileIconProvider icons;
    for (const QFileInfo& fi : entries)
    {
      auto* it = new QListWidgetItem(icons.icon(fi), fi.fileName(), list);
      it->setFlags(it->flags() | Qt::ItemIsUserCheckable);
      it->setCheckState(current.contains(fi.fileName()) ? Qt::Checked : Qt::Unchecked);
    }
    connect(filter, &QLineEdit::textChanged, &dlg, [list](const QString& text)
    {
      for (int i = 0; i < list->count(); ++i)
        list->item(i)->setHidden(!text.isEmpty() && !list->item(i)->text().contains(text, Qt::CaseInsensitive));
    });
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    auto* layout = new QVBoxLayout(&dlg);
    layout->addWidget(new QLabel(tr("Marque o que deve entrar no backup:")));
    layout->addWidget(filter);
    layout->addWidget(list, 1);
    layout->addWidget(buttons);
    dlg.resize(420, 520);
    if (dlg.exec() != QDialog::Accepted) return;

    // o que foi digitado e não está na lista (caminho mais fundo, ou que ainda não
    // existe) continua; o que está na lista vem das marcas
    QStringList listed;
    for (int i = 0; i < list->count(); ++i) listed << list->item(i)->text();
    QStringList lines;
    for (const QString& line : current)
      if (!listed.contains(line)) lines << line;
    for (int i = 0; i < list->count(); ++i)
      if (list->item(i)->checkState() == Qt::Checked) lines << list->item(i)->text();
    m_Includes->setPlainText(lines.join('\n'));
  });

  auto updatePreview = [this, preview, fixDup, items]()
  {
    if (items.size() != 1)
    {
      preview->setText(tr("<small>Cada item vai para a pasta acima, dentro de uma pasta com o nome dele.</small>"));
      fixDup->hide();
      return;
    }
    BackupItem sample = items.first();
    ApplyTo(sample);
    QString text = tr("<small>Vai para: <b>%1</b></small>").arg(sample.DestinationText().toHtmlEscaped());
    // pasta (não pacote) com destino que já termina no próprio nome: ficaria duplicada
    const QString name = QFileInfo(QDir::cleanPath(sample.localPath)).fileName();
    const QStringList parts = sample.remoteDir.split('/', Qt::SkipEmptyParts);
    const bool dup = !sample.isFile && !sample.IsArchive() && !parts.isEmpty() && parts.last() == name;
    if (dup)
      text += tr("<br><small><span style=\"color:#b06000\">A pasta ficaria duplicada (…/%1/%1). Para usar a "
                 "pasta %1 que já existe no Drive, o destino deve ser a pasta de cima.</span></small>")
                .arg(name.toHtmlEscaped());
    preview->setText(text);
    fixDup->setVisible(dup);
  };
  connect(m_RemoteDir, &QLineEdit::textChanged, this, updatePreview);
  connect(m_Account, &QComboBox::currentIndexChanged, this, updatePreview);
  connect(m_Mode, &QComboBox::currentIndexChanged, this, updatePreview);
  connect(m_Admin, &QCheckBox::toggled, this, updatePreview);
  connect(m_Gpg, &QComboBox::currentIndexChanged, this, updatePreview);
  connect(m_Dated, &QCheckBox::toggled, this, updatePreview);
  updatePreview();

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

  auto* layout = new QVBoxLayout(this);
  layout->addLayout(form);
  layout->addWidget(buttons);
  resize(560, sizeHint().height());
}

void BackupItemDialog::ApplyTo(BackupItem& item) const
{
  item.account = m_Account->currentText();
  item.remoteDir = m_RemoteDir->text().trimmed();
  const BackupItem before = item;
  switch (m_Mode->currentIndex())
  {
    case 1: item.mode = item.isFile ? BackupItem::Mode::Copy : BackupItem::Mode::Mirror; break;
    case 2: item.mode = BackupItem::Mode::Archive; break;
    default: item.mode = BackupItem::Mode::Copy; break;
  }
  item.autoBackup = m_Auto->isChecked();
  item.admin = m_Admin->isChecked();
  if (item.admin) item.mode = BackupItem::Mode::Archive;
  item.gpgKey = item.IsArchive() ? m_Gpg->currentData().toString() : QString();
  item.datedName = m_Dated->isChecked();
  item.keepLast = m_KeepLast->value();
  // outro formato/arquivo no Drive: o próximo backup precisa enviar

  item.intervalMin = m_Interval->value();
  if (!item.isFile)
  {
    item.excludes.clear();
    for (const QString& line : m_Excludes->toPlainText().split('\n'))
      if (!line.trimmed().isEmpty()) item.excludes << line.trimmed();
    if (m_Includes->isEnabled())
    {
      item.includes.clear();
      for (QString line : m_Includes->toPlainText().split('\n'))
      {
        // relativo à pasta: sem "/" nas pontas nem "./" na frente
        line = line.trimmed();
        while (line.startsWith("./")) line = line.mid(2);
        while (line.startsWith('/')) line = line.mid(1);
        while (line.endsWith('/')) line.chop(1);
        if (!line.isEmpty() && !item.includes.contains(line)) item.includes << line;
      }
    }
  }
  // outro formato ou conteúdo no Drive: o próximo backup precisa enviar
  if (item.gpgKey != before.gpgKey || item.IsArchive() != before.IsArchive() || item.excludes != before.excludes ||
      item.datedName != before.datedName || item.includes != before.includes)
    item.lastArchiveHash.clear();
}

RemoteFolderDialog::RemoteFolderDialog(RcClient* rc, const QString& account, const QString& start, QWidget* parent)
  : QDialog(parent)
  , m_Rc(rc)
  , m_Account(account)
{
  setWindowTitle(tr("Escolher pasta no Drive (%1)").arg(account));
  m_Tree = new QTreeWidget;
  m_Tree->setHeaderHidden(true);
  m_Path = new QLineEdit(start);
  m_Path->setPlaceholderText(tr("raiz do Meu Drive (pastas novas são criadas no envio)"));

  auto* root = new QTreeWidgetItem(m_Tree, { tr("Meu Drive") });
  root->setData(0, Qt::UserRole, QString());
  root->setChildIndicatorPolicy(QTreeWidgetItem::ShowIndicator);

  connect(m_Tree, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem* item)
  {
    if (item->data(0, Qt::UserRole + 1).toBool()) return;
    item->setData(0, Qt::UserRole + 1, true);
    LoadChildren(item, item->data(0, Qt::UserRole).toString());
  });
  connect(m_Tree, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* item)
  {
    if (item) m_Path->setText(item->data(0, Qt::UserRole).toString());
  });

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

  auto* layout = new QVBoxLayout(this);
  layout->addWidget(m_Tree, 1);
  layout->addWidget(new QLabel(tr("Pasta:")));
  layout->addWidget(m_Path);
  layout->addWidget(buttons);
  resize(480, 520);
  root->setExpanded(true);
}

QString RemoteFolderDialog::SelectedPath() const
{
  return m_Path->text().trimmed();
}

void RemoteFolderDialog::LoadChildren(QTreeWidgetItem* parent, const QString& path)
{
  auto* loading = new QTreeWidgetItem(parent, { tr("carregando…") });
  loading->setDisabled(true);
  QJsonObject params{ { "fs", m_Account + ":" }, { "remote", path }, { "opt", QJsonObject{ { "dirsOnly", true } } } };
  m_Rc->Call("operations/list", params, this, [parent, loading](bool ok, const QJsonObject& res, const QString& err)
  {
    delete loading;
    if (!ok)
    {
      auto* e = new QTreeWidgetItem(parent, { QObject::tr("erro: %1").arg(err) });
      e->setDisabled(true);
      return;
    }
    QList<QPair<QString, QString>> dirs;
    for (const QJsonValue& v : res["list"].toArray())
      dirs << qMakePair(v["Name"].toString(), v["Path"].toString());
    std::sort(dirs.begin(), dirs.end(), [](const auto& a, const auto& b)
    {
      return QString::localeAwareCompare(a.first, b.first) < 0;
    });
    for (const auto& d : dirs)
    {
      auto* item = new QTreeWidgetItem(parent, { d.first });
      item->setData(0, Qt::UserRole, d.second);
      item->setChildIndicatorPolicy(QTreeWidgetItem::ShowIndicator);
    }
    if (dirs.isEmpty()) parent->setChildIndicatorPolicy(QTreeWidgetItem::DontShowIndicatorWhenChildless);
  });
}

ClientIdDialog::ClientIdDialog(const QString& account, const QString& email, QWidget* parent)
  : QDialog(parent)
{
  setWindowTitle(tr("Client ID próprio para \"%1\"").arg(account));

  auto* who = new QLabel(email.isEmpty()
    ? tr("Remote <b>%1</b>. No navegador, entre com a conta Google que este remote deve usar.").arg(account.toHtmlEscaped())
    : tr("Remote <b>%1</b>, conectado hoje a <b>%2</b>. No navegador, entre com <b>essa mesma conta</b> "
         "— outra conta faria este remote passar a apontar para ela.").arg(account.toHtmlEscaped(), email.toHtmlEscaped()));
  who->setWordWrap(true);
  who->setTextFormat(Qt::RichText);
  who->setStyleSheet("QLabel { background: #e8f0fe; color: #174ea6; padding: 8px; border-radius: 4px; }");

  auto* help = new QLabel(tr(
    "<p>Sem client ID próprio, o rclone usa um ID compartilhado por milhares de "
    "pessoas e o Google limita fortemente a velocidade (erros 403). "
    "Com o seu, a cota é só sua.</p>"
    "<ol>"
    "<li>Abra <a href=\"https://console.cloud.google.com/apis/library/drive.googleapis.com\">"
    "a API do Google Drive no Google Cloud</a>, crie um projeto e clique em <b>Ativar</b>.</li>"
    "<li>Em <a href=\"https://console.cloud.google.com/auth/overview\">Google Auth Platform</a>: "
    "tipo <b>Externo</b>, preencha nome e e-mail.</li>"
    "<li>Em <a href=\"https://console.cloud.google.com/auth/branding\">Branding</a> → "
    "<b>Domínio do app</b> (sem isso o botão \"Publicar app\" fica cinza):"
    "<ul>"
    "<li>Página inicial: <code>https://alexandreafz.github.io/rclone-drive/</code></li>"
    "<li>Política de privacidade: <code>https://alexandreafz.github.io/rclone-drive/privacidade.html</code></li>"
    "<li>Domínios autorizados → Adicionar domínio: <code>alexandreafz.github.io</code></li>"
    "</ul>"
    "e clique em <b>Salvar</b>.</li>"
    "<li>Em <a href=\"https://console.cloud.google.com/auth/audience\">Público-alvo</a> clique em "
    "<b>Publicar app</b> → Confirmar (\"Em produção\"). <i>Não deixe em \"Teste\": nesse modo o Google "
    "corta o acesso a cada 7 dias.</i> Não precisa pedir verificação para uso pessoal.</li>"
    "<li>Em <a href=\"https://console.cloud.google.com/auth/clients\">Clientes</a>: "
    "<b>Criar cliente</b> → tipo <b>App para computador</b>.</li>"
    "<li>Cole abaixo o ID e a chave secreta gerados.</li>"
    "</ol>"
    "<p>Depois, um terminal abre para autorizar de novo no navegador. Como o app não é "
    "verificado, o Google mostra um aviso: clique em <b>Avançado → Acessar (não seguro)</b>; "
    "isso só acontece uma vez.</p>"));
  help->setWordWrap(true);
  help->setOpenExternalLinks(true);
  help->setTextFormat(Qt::RichText);

  m_Id = new QLineEdit;
  m_Id->setPlaceholderText("123456789-xxxx.apps.googleusercontent.com");
  m_Secret = new QLineEdit;
  m_Secret->setPlaceholderText("GOCSPX-…");

  auto* form = new QFormLayout;
  form->addRow(tr("Client ID:"), m_Id);
  form->addRow(tr("Chave secreta:"), m_Secret);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  buttons->button(QDialogButtonBox::Ok)->setEnabled(false);
  auto validate = [this, buttons]()
  {
    buttons->button(QDialogButtonBox::Ok)->setEnabled(!ClientId().isEmpty() && !ClientSecret().isEmpty());
  };
  connect(m_Id, &QLineEdit::textChanged, this, validate);
  connect(m_Secret, &QLineEdit::textChanged, this, validate);
  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

  auto* layout = new QVBoxLayout(this);
  layout->addWidget(who);
  layout->addWidget(help);
  layout->addLayout(form);
  layout->addWidget(buttons);
  resize(620, sizeHint().height());
}

QString ClientIdDialog::ClientId() const
{
  return m_Id->text().trimmed();
}

QString ClientIdDialog::ClientSecret() const
{
  return m_Secret->text().trimmed();
}

VersionsDialog::VersionsDialog(RcClient* rc, const QString& account, const QString& path, const QString& fileId,
                               QWidget* parent)
  : QDialog(parent)
  , m_Rc(rc)
  , m_Account(account)
  , m_Path(path)
{
  setWindowTitle(tr("Histórico de versões — %1").arg(QFileInfo(path).fileName()));

  m_List = new QTreeWidget;
  m_List->setHeaderLabels({ tr("Versão de"), tr("Tamanho"), tr("Enviada por"), tr("Observação") });
  m_List->setRootIsDecorated(false);
  m_List->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
  m_List->header()->setSectionResizeMode(2, QHeaderView::Stretch);
  m_Status = new QLabel(tr("Carregando…"));
  m_Status->setWordWrap(true);

  auto* hint = new QLabel(tr("O Google Drive guarda as versões anteriores por 30 dias (ou até 100 versões). "
                             "Restaurar envia a versão escolhida como a mais nova; nenhuma versão é apagada."));
  hint->setWordWrap(true);
  hint->setEnabled(false);

  auto* download = new QPushButton(tr("Baixar esta versão…"));
  auto* restore = new QPushButton(tr("Restaurar esta versão"));
  auto* web = new QPushButton(tr("Abrir no navegador"));
  auto* close = new QPushButton(tr("Fechar"));
  connect(download, &QPushButton::clicked, this, &VersionsDialog::DownloadSelected);
  connect(restore, &QPushButton::clicked, this, &VersionsDialog::RestoreSelected);
  connect(web, &QPushButton::clicked, this, [fileId]()
  {
    QDesktopServices::openUrl(QUrl("https://drive.google.com/file/d/" + fileId + "/view"));
  });
  web->setEnabled(!fileId.isEmpty());
  connect(close, &QPushButton::clicked, this, &QDialog::accept);

  auto* buttons = new QHBoxLayout;
  buttons->addWidget(download);
  buttons->addWidget(restore);
  buttons->addStretch(1);
  buttons->addWidget(web);
  buttons->addWidget(close);

  auto* layout = new QVBoxLayout(this);
  layout->addWidget(new QLabel(QString("<b>%1</b>").arg(path.toHtmlEscaped())));
  layout->addWidget(m_List, 1);
  layout->addWidget(m_Status);
  layout->addWidget(hint);
  layout->addLayout(buttons);
  resize(680, 420);
  Load();
}

void VersionsDialog::Load()
{
  m_List->clear();
  QJsonObject params{ { "command", "revisions" }, { "fs", m_Account + ":" }, { "arg", QJsonArray{ m_Path } } };
  m_Rc->Call("backend/command", params, this, [this](bool ok, const QJsonObject& res, const QString& err)
  {
    if (!ok)
    {
      m_Status->setText(tr("Não foi possível ler o histórico: %1").arg(err));
      return;
    }
    const QJsonArray list = res["result"].toArray();
    const QLocale locale;
    // mais recente primeiro
    for (int i = list.size() - 1; i >= 0; --i)
    {
      const QJsonObject r = list[i].toObject();
      const QDateTime when = QDateTime::fromString(r["modTime"].toString(), Qt::ISODateWithMs).toLocalTime();
      auto* item = new QTreeWidgetItem(m_List);
      item->setData(0, Qt::UserRole, r["id"].toString());
      item->setData(0, Qt::UserRole + 1, r["modTime"].toString());
      item->setText(0, locale.toString(when, QLocale::ShortFormat));
      item->setText(1, locale.formattedDataSize(qint64(r["size"].toDouble()), 1, QLocale::DataSizeSIFormat));
      item->setText(2, r["user"].toString());
      QStringList notes;
      if (i == list.size() - 1) notes << tr("versão atual");
      if (r["keepForever"].toBool()) notes << tr("guardada para sempre");
      item->setText(3, notes.join(", "));
      if (i == list.size() - 1)
      {
        QFont f = item->font(0);
        f.setBold(true);
        for (int c = 0; c < 4; ++c) item->setFont(c, f);
      }
    }
    if (m_List->topLevelItemCount() > 0) m_List->setCurrentItem(m_List->topLevelItem(0));
    m_Status->setText(tr("%n versão(ões).", nullptr, int(list.size())));
  });
}

QString VersionsDialog::SelectedId() const
{
  QTreeWidgetItem* item = m_List->currentItem();
  return item ? item->data(0, Qt::UserRole).toString() : QString();
}

void VersionsDialog::DownloadSelected()
{
  const QString id = SelectedId();
  if (id.isEmpty()) return;
  const QFileInfo fi(m_Path);
  const QString stamp = m_List->currentItem()->data(0, Qt::UserRole + 1).toString().left(16).replace(':', 'h').replace('T', '_');
  const QString suggestion = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation) + "/" +
                             fi.completeBaseName() + " (" + stamp + ")" + (fi.suffix().isEmpty() ? "" : "." + fi.suffix());
  const QString dst = QFileDialog::getSaveFileName(this, tr("Salvar versão como"), suggestion);
  if (dst.isEmpty()) return;
  m_Status->setText(tr("Baixando…"));
  QJsonObject params{ { "command", "getrevision" }, { "fs", m_Account + ":" }, { "arg", QJsonArray{ m_Path, id, dst } } };
  m_Rc->Call(
    "backend/command", params, this,
    [this, dst](bool ok, const QJsonObject&, const QString& err)
    {
      m_Status->setText(ok ? tr("Salva em %1").arg(dst) : tr("Erro: %1").arg(err));
    },
    0);
}

void VersionsDialog::RestoreSelected()
{
  QTreeWidgetItem* item = m_List->currentItem();
  if (!item) return;
  if (m_List->indexOfTopLevelItem(item) == 0)
  {
    m_Status->setText(tr("Essa já é a versão atual."));
    return;
  }
  if (QMessageBox::question(this, tr("Restaurar versão"),
                            tr("Enviar a versão de %1 como a versão atual de \"%2\"?\n\n"
                               "A versão atual continua no histórico.")
                              .arg(item->text(0), QFileInfo(m_Path).fileName())) != QMessageBox::Yes)
    return;

  // baixa a versão para um arquivo temporário e a envia por cima do atual
  const QString dir = AppSettings::CacheDir() + "/restaurar/" + item->data(0, Qt::UserRole).toString().left(32);
  QDir().mkpath(dir);
  const QString name = QFileInfo(m_Path).fileName();
  const QString tmp = dir + "/" + name;
  m_Status->setText(tr("Baixando a versão…"));
  QJsonObject get{ { "command", "getrevision" }, { "fs", m_Account + ":" }, { "arg", QJsonArray{ m_Path, SelectedId(), tmp } } };
  m_Rc->Call(
    "backend/command", get, this,
    [this, dir, name](bool ok, const QJsonObject&, const QString& err)
    {
      if (!ok)
      {
        m_Status->setText(tr("Erro: %1").arg(err));
        return;
      }
      m_Status->setText(tr("Enviando como versão atual…"));
      QJsonObject copy{ { "srcFs", dir }, { "srcRemote", name }, { "dstFs", m_Account + ":" }, { "dstRemote", m_Path } };
      m_Rc->Call(
        "operations/copyfile", copy, this,
        [this, dir](bool ok, const QJsonObject&, const QString& err)
        {
          QDir(dir).removeRecursively();
          if (!ok)
          {
            m_Status->setText(tr("Erro: %1").arg(err));
            return;
          }
          emit Restored();
          Load();
          m_Status->setText(tr("Versão restaurada."));
        },
        0);
    },
    0);
}
