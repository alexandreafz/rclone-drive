// drivebrowser.cpp - aba "Arquivos do Drive": navegar, baixar, excluir

#include "drivebrowser.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileIconProvider>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QStandardPaths>
#include <QToolButton>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include <memory>

#include "backupmanager.h"
#include "dialogs.h"
#include "rcclient.h"
#include "service.h"
#include "settings.h"

namespace
{
enum Role
{
  PathRole = Qt::UserRole,
  IdRole,
  IsDirRole,
  SizeRole,
  TimeRole,
};

// pastas primeiro; tamanho e data comparados pelo valor, não pelo texto
class EntryItem : public QTreeWidgetItem
{
public:
  using QTreeWidgetItem::QTreeWidgetItem;

  bool operator<(const QTreeWidgetItem& other) const override
  {
    const bool dirA = data(0, IsDirRole).toBool(), dirB = other.data(0, IsDirRole).toBool();
    const Qt::SortOrder order = treeWidget() ? treeWidget()->header()->sortIndicatorOrder() : Qt::AscendingOrder;
    if (dirA != dirB) return order == Qt::AscendingOrder ? dirA : dirB;
    const int col = treeWidget() ? treeWidget()->sortColumn() : 0;
    if (col == 1) return data(0, SizeRole).toLongLong() < other.data(0, SizeRole).toLongLong();
    if (col == 2) return data(0, TimeRole).toLongLong() < other.data(0, TimeRole).toLongLong();
    return QString::localeAwareCompare(text(col), other.text(col)) < 0;
  }
};

QString JoinPath(const QString& dir, const QString& name)
{
  return dir.isEmpty() ? name : dir + "/" + name;
}

QString ParentPath(const QString& path)
{
  const int slash = path.lastIndexOf('/');
  return slash < 0 ? QString() : path.left(slash);
}
} // namespace

DriveBrowser::DriveBrowser(RcloneService* service, BackupManager* backups, QWidget* parent)
  : QWidget(parent)
  , m_Service(service)
  , m_Backups(backups)
  , m_LastDownloadDir(QStandardPaths::writableLocation(QStandardPaths::DownloadLocation))
{
  auto tool = [this](QStyle::StandardPixmap icon, const QString& tip)
  {
    auto* b = new QToolButton;
    b->setIcon(style()->standardIcon(icon));
    b->setToolTip(tip);
    b->setAutoRaise(true);
    return b;
  };
  m_Back = tool(QStyle::SP_ArrowBack, tr("Voltar"));
  m_Up = tool(QStyle::SP_ArrowUp, tr("Pasta acima (Backspace)"));
  m_Refresh = tool(QStyle::SP_BrowserReload, tr("Atualizar (F5)"));
  m_PathEdit = new QLineEdit;
  m_PathEdit->setPlaceholderText(tr("Meu Drive"));
  m_PathEdit->setToolTip(tr("Digite um caminho e tecle Enter"));
  m_Filter = new QLineEdit;
  m_Filter->setPlaceholderText(tr("Filtrar nesta pasta…"));
  m_Filter->setClearButtonEnabled(true);
  m_Filter->setMaximumWidth(220);

  connect(m_Back, &QToolButton::clicked, this, [this]()
  {
    if (m_History.isEmpty()) return;
    Navigate(m_History.takeLast(), true, false);
  });
  connect(m_Up, &QToolButton::clicked, this, [this]() { if (!m_Path.isEmpty()) Navigate(ParentPath(m_Path)); });
  connect(m_Refresh, &QToolButton::clicked, this, &DriveBrowser::InvalidateAndReload);
  connect(m_PathEdit, &QLineEdit::returnPressed, this, [this]()
  {
    Navigate(m_PathEdit->text().split('/', Qt::SkipEmptyParts).join('/'));
  });
  connect(m_Filter, &QLineEdit::textChanged, this, &DriveBrowser::ApplyFilter);

  m_List = new QTreeWidget;
  m_List->setHeaderLabels({ tr("Nome"), tr("Tamanho"), tr("Modificado"), tr("Tipo") });
  m_List->setRootIsDecorated(false);
  m_List->setUniformRowHeights(true); // listas grandes rolam rápido
  m_List->setSelectionMode(QAbstractItemView::ExtendedSelection);
  m_List->setSortingEnabled(true);
  m_List->sortByColumn(0, Qt::AscendingOrder);
  m_List->setContextMenuPolicy(Qt::CustomContextMenu);
  m_List->header()->setSectionResizeMode(0, QHeaderView::Stretch);
  m_List->setColumnWidth(1, 100);
  m_List->setColumnWidth(2, 140);
  m_List->setColumnWidth(3, 160);
  connect(m_List, &QTreeWidget::itemActivated, this, &DriveBrowser::OpenItem);
  connect(m_List, &QTreeWidget::customContextMenuRequested, this, &DriveBrowser::ShowContextMenu);

  auto shortcut = [this](const QKeySequence& key, auto fn)
  {
    auto* sc = new QShortcut(key, m_List, nullptr, nullptr, Qt::WidgetShortcut);
    connect(sc, &QShortcut::activated, this, fn);
  };
  shortcut(QKeySequence::Delete, [this]() { DeleteSelected(); });
  shortcut(Qt::Key_Backspace, [this]() { if (!m_Path.isEmpty()) Navigate(ParentPath(m_Path)); });
  shortcut(Qt::Key_F5, [this]() { InvalidateAndReload(); });
  shortcut(Qt::Key_F2, [this]() { RenameSelected(); });

  auto* download = new QPushButton(tr("Baixar…"));
  connect(download, &QPushButton::clicked, this, &DriveBrowser::DownloadSelected);
  auto* remove = new QPushButton(tr("Excluir"));
  connect(remove, &QPushButton::clicked, this, &DriveBrowser::DeleteSelected);
  auto* newFolder = new QPushButton(tr("Nova pasta"));
  connect(newFolder, &QPushButton::clicked, this, &DriveBrowser::NewFolder);
  auto* upload = new QPushButton(tr("Enviar para cá…"));
  connect(upload, &QPushButton::clicked, this, &DriveBrowser::UploadDialog);
  auto* web = new QPushButton(tr("Abrir no navegador"));
  connect(web, &QPushButton::clicked, this, &DriveBrowser::OpenInBrowser);
  auto* versions = new QPushButton(tr("Versões…"));
  versions->setToolTip(tr("Histórico de versões do arquivo selecionado"));
  connect(versions, &QPushButton::clicked, this, &DriveBrowser::ShowVersions);

  m_Status = new QLabel;
  m_Status->setEnabled(false);

  auto* nav = new QHBoxLayout;
  nav->addWidget(m_Back);
  nav->addWidget(m_Up);
  nav->addWidget(m_Refresh);
  nav->addWidget(m_PathEdit, 1);
  nav->addWidget(m_Filter);

  auto* buttons = new QHBoxLayout;
  buttons->addWidget(download);
  buttons->addWidget(remove);
  buttons->addWidget(newFolder);
  buttons->addWidget(upload);
  buttons->addWidget(versions);
  buttons->addStretch(1);
  buttons->addWidget(web);

  auto* layout = new QVBoxLayout(this);
  layout->addLayout(nav);
  layout->addWidget(m_List, 1);
  layout->addWidget(m_Status);
  layout->addLayout(buttons);

  // depois de um envio, a pasta atual pode ter itens novos
  connect(m_Backups, &BackupManager::TransferFinished, this, [this]()
  {
    m_Cache.clear();
    if (isVisible()) Navigate(m_Path, false, false);
  });
}

void DriveBrowser::SetAccount(const QString& account)
{
  if (account == m_Account) return;
  m_Account = account;
  m_Cache.clear();
  m_History.clear();
  m_Path.clear();
  m_Loaded = false;
  m_List->clear();
  if (isVisible()) Navigate(QString(), false, false);
}

void DriveBrowser::OnServiceReady()
{
  m_Cache.clear();
  if (isVisible()) Navigate(m_Path, false, false);
}

void DriveBrowser::showEvent(QShowEvent* event)
{
  QWidget::showEvent(event);
  if (!m_Loaded) Navigate(m_Path, true, false);
}

void DriveBrowser::Navigate(const QString& path, bool useCache, bool addHistory)
{
  if (m_Account.isEmpty() || m_Service->GetState() != RcloneService::State::Ready)
  {
    m_Status->setText(tr("Aguardando o serviço…"));
    return;
  }
  if (addHistory && path != m_Path) m_History << m_Path;
  m_Path = path;
  m_Loaded = true;
  m_PathEdit->setText(path);
  m_Back->setEnabled(!m_History.isEmpty());
  m_Up->setEnabled(!path.isEmpty());
  m_Filter->clear();

  if (useCache && m_Cache.contains(path))
  {
    Populate(m_Cache.value(path));
    return;
  }

  m_List->clear();
  m_Status->setText(tr("Carregando…"));
  const int seq = ++m_LoadSeq;
  QJsonObject params{ { "fs", m_Account + ":" }, { "remote", path } };
  m_Service->Rc()->Call("operations/list", params, this, [this, seq, path](bool ok, const QJsonObject& res, const QString& err)
  {
    if (seq != m_LoadSeq) return; // o usuário já foi para outra pasta
    if (!ok)
    {
      m_Status->setText(tr("Erro: %1").arg(err));
      return;
    }
    const QJsonArray list = res["list"].toArray();
    m_Cache.insert(path, list);
    Populate(list);
  });
}

void DriveBrowser::Populate(const QJsonArray& list)
{
  QFileIconProvider icons;
  const QIcon folderIcon = icons.icon(QFileIconProvider::Folder);
  const QIcon fileIcon = icons.icon(QFileIconProvider::File);
  const QLocale locale;

  m_List->setUpdatesEnabled(false);
  m_List->setSortingEnabled(false);
  m_List->clear();
  QList<QTreeWidgetItem*> items;
  items.reserve(list.size());
  qint64 total = 0;
  int dirs = 0;
  for (const QJsonValue& v : list)
  {
    const QJsonObject o = v.toObject();
    const bool isDir = o["IsDir"].toBool();
    const qint64 size = qint64(o["Size"].toDouble());
    const QDateTime when = QDateTime::fromString(o["ModTime"].toString(), Qt::ISODateWithMs);
    auto* item = new EntryItem;
    item->setText(0, o["Name"].toString());
    item->setIcon(0, isDir ? folderIcon : fileIcon);
    item->setData(0, PathRole, o["Path"].toString());
    item->setData(0, IdRole, o["ID"].toString());
    item->setData(0, IsDirRole, isDir);
    item->setData(0, SizeRole, isDir ? -1 : size);
    item->setData(0, TimeRole, when.toMSecsSinceEpoch());
    // Docs/Planilhas do Google não têm tamanho (são exportados ao baixar)
    item->setText(1, isDir ? QString() : (size < 0 ? QStringLiteral("—") : locale.formattedDataSize(size, 1, QLocale::DataSizeSIFormat)));
    item->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
    item->setText(2, when.isValid() ? locale.toString(when.toLocalTime(), QLocale::ShortFormat) : QString());
    item->setText(3, isDir ? tr("Pasta") : o["MimeType"].toString());
    items << item;
    if (isDir) ++dirs;
    else if (size > 0) total += size;
  }
  m_List->addTopLevelItems(items);
  m_List->setSortingEnabled(true);
  m_List->setUpdatesEnabled(true);
  m_Status->setText(tr("%1 pastas, %2 arquivos (%3)")
                      .arg(dirs)
                      .arg(list.size() - dirs)
                      .arg(locale.formattedDataSize(total, 1, QLocale::DataSizeSIFormat)));
}

void DriveBrowser::ApplyFilter()
{
  const QString text = m_Filter->text().trimmed();
  for (int i = 0; i < m_List->topLevelItemCount(); ++i)
  {
    QTreeWidgetItem* item = m_List->topLevelItem(i);
    item->setHidden(!text.isEmpty() && !item->text(0).contains(text, Qt::CaseInsensitive));
  }
}

DriveBrowser::Entry DriveBrowser::EntryOf(const QTreeWidgetItem* item)
{
  Entry e;
  e.path = item->data(0, PathRole).toString();
  e.name = item->text(0);
  e.id = item->data(0, IdRole).toString();
  e.isDir = item->data(0, IsDirRole).toBool();
  return e;
}

QList<DriveBrowser::Entry> DriveBrowser::Selected() const
{
  QList<Entry> out;
  for (QTreeWidgetItem* item : m_List->selectedItems()) out << EntryOf(item);
  return out;
}

void DriveBrowser::InvalidateAndReload()
{
  m_Cache.clear();
  Navigate(m_Path, false, false);
}

void DriveBrowser::OpenItem(QTreeWidgetItem* item)
{
  if (!item) return;
  const Entry e = EntryOf(item);
  if (e.isDir)
  {
    Navigate(e.path);
    return;
  }

  // baixa para o cache e abre com o programa padrão
  const QString dir = AppSettings::CacheDir() + "/abertos/" + (e.id.isEmpty() ? QString("sem-id") : e.id);
  QDir().mkpath(dir);
  m_Status->setText(tr("Baixando \"%1\" para abrir…").arg(e.name));
  QJsonObject params{
    { "srcFs", m_Account + ":" },
    { "srcRemote", e.path },
    { "dstFs", dir },
    { "dstRemote", e.name },
  };
  m_Service->Rc()->Call(
    "operations/copyfile", params, this,
    [this, dir, e](bool ok, const QJsonObject&, const QString& err)
    {
      if (!ok)
      {
        m_Status->setText(tr("Erro ao baixar \"%1\": %2").arg(e.name, err));
        return;
      }
      // Docs do Google chegam com extensão de exportação (.docx, .xlsx…)
      QString local = dir + "/" + e.name;
      if (!QFile::exists(local))
      {
        const QStringList found = QDir(dir).entryList(QDir::Files, QDir::Time);
        if (!found.isEmpty()) local = dir + "/" + found.first();
      }
      m_Status->setText(tr("Aberto: %1").arg(e.name));
      QDesktopServices::openUrl(QUrl::fromLocalFile(local));
    },
    0);
}

void DriveBrowser::DownloadSelected()
{
  const QList<Entry> sel = Selected();
  if (sel.isEmpty()) return;
  const QString dir = QFileDialog::getExistingDirectory(this, tr("Baixar para…"), m_LastDownloadDir);
  if (dir.isEmpty()) return;
  m_LastDownloadDir = dir;

  for (const Entry& e : sel)
  {
    const QString done = tr("\"%1\" baixado em %2").arg(e.name, dir);
    if (e.isDir)
    {
      m_Backups->Transfer(e.name, done, "sync/copy",
                          { { "srcFs", m_Account + ":" + e.path }, { "dstFs", dir + "/" + e.name }, { "createEmptySrcDirs", true } });
    }
    else
    {
      m_Backups->Transfer(e.name, done, "operations/copyfile",
                          { { "srcFs", m_Account + ":" }, { "srcRemote", e.path }, { "dstFs", dir }, { "dstRemote", e.name } });
    }
  }
  m_Status->setText(tr("%n item(ns) na fila para baixar — acompanhe na aba Atividade.", nullptr, int(sel.size())));
}

void DriveBrowser::DeleteSelected()
{
  const QList<Entry> sel = Selected();
  if (sel.isEmpty()) return;
  const int dirs = int(std::count_if(sel.begin(), sel.end(), [](const Entry& e) { return e.isDir; }));
  QString what = sel.size() == 1 ? QString("\"%1\"").arg(sel.first().name) : tr("%n itens", nullptr, int(sel.size()));
  QString text = tr("Mover %1 para a lixeira do Google Drive?").arg(what);
  if (dirs > 0) text += "\n\n" + tr("Pastas vão com todo o conteúdo.");
  text += "\n" + tr("Dá para recuperar pela lixeira do Drive por 30 dias.");
  if (QMessageBox::question(this, tr("Excluir"), text) != QMessageBox::Yes) return;

  m_Status->setText(tr("Excluindo…"));
  auto pending = std::make_shared<int>(sel.size());
  auto errors = std::make_shared<QStringList>();
  for (const Entry& e : sel)
  {
    // com use_trash (padrão do Drive), purge e deletefile mandam para a lixeira
    const QString method = e.isDir ? "operations/purge" : "operations/deletefile";
    m_Service->Rc()->Call(
      method, { { "fs", m_Account + ":" }, { "remote", e.path } }, this,
      [this, e, pending, errors](bool ok, const QJsonObject&, const QString& err)
      {
        if (!ok) *errors << QString("%1: %2").arg(e.name, err);
        if (--*pending > 0) return;
        InvalidateAndReload();
        if (!errors->isEmpty()) QMessageBox::warning(this, tr("Excluir"), errors->join("\n"));
      },
      0);
  }
}

void DriveBrowser::RenameSelected()
{
  const QList<Entry> sel = Selected();
  if (sel.size() != 1) return;
  const Entry e = sel.first();
  bool ok = false;
  const QString name = QInputDialog::getText(this, tr("Renomear"), tr("Novo nome:"), QLineEdit::Normal, e.name, &ok).trimmed();
  if (!ok || name.isEmpty() || name == e.name || name.contains('/')) return;
  const QString target = JoinPath(ParentPath(e.path), name);

  auto done = [this](bool ok, const QJsonObject&, const QString& err)
  {
    if (!ok) QMessageBox::warning(this, tr("Renomear"), err);
    InvalidateAndReload();
  };
  if (e.isDir)
    m_Service->Rc()->Call("sync/move", { { "srcFs", m_Account + ":" + e.path }, { "dstFs", m_Account + ":" + target } }, this,
                          done, 0);
  else
    m_Service->Rc()->Call("operations/movefile",
                          { { "srcFs", m_Account + ":" }, { "srcRemote", e.path }, { "dstFs", m_Account + ":" }, { "dstRemote", target } },
                          this, done, 0);
}

void DriveBrowser::NewFolder()
{
  bool ok = false;
  const QString name = QInputDialog::getText(this, tr("Nova pasta"), tr("Nome:"), QLineEdit::Normal, QString(), &ok).trimmed();
  if (!ok || name.isEmpty() || name.contains('/')) return;
  m_Service->Rc()->Call("operations/mkdir", { { "fs", m_Account + ":" }, { "remote", JoinPath(m_Path, name) } }, this,
                        [this](bool ok, const QJsonObject&, const QString& err)
  {
    if (!ok) QMessageBox::warning(this, tr("Nova pasta"), err);
    InvalidateAndReload();
  });
}

void DriveBrowser::UploadHere(const QStringList& paths)
{
  if (m_Account.isEmpty() || paths.isEmpty()) return;
  m_Backups->Upload(paths, m_Account, m_Path);
  m_Status->setText(tr("Enviando %n item(ns) para esta pasta — acompanhe na aba Atividade.", nullptr, int(paths.size())));
}

void DriveBrowser::UploadDialog()
{
  const QStringList files = QFileDialog::getOpenFileNames(this, tr("Enviar para \"%1\"").arg(m_Path.isEmpty() ? tr("Meu Drive") : m_Path),
                                                          QDir::homePath());
  UploadHere(files);
}

void DriveBrowser::OpenInBrowser()
{
  const QList<Entry> sel = Selected();
  QString url = "https://drive.google.com/drive/my-drive";
  if (sel.size() == 1 && !sel.first().id.isEmpty())
  {
    const Entry& e = sel.first();
    url = e.isDir ? "https://drive.google.com/drive/folders/" + e.id : "https://drive.google.com/file/d/" + e.id + "/view";
  }
  else if (!m_Path.isEmpty())
  {
    // pasta atual: o ID dela está na listagem da pasta-mãe, se já carregada
    for (const QJsonValue& v : m_Cache.value(ParentPath(m_Path)))
      if (v["Path"].toString() == m_Path) url = "https://drive.google.com/drive/folders/" + v["ID"].toString();
  }
  QDesktopServices::openUrl(QUrl(url));
}

void DriveBrowser::ShowVersions()
{
  const QList<Entry> sel = Selected();
  if (sel.size() != 1 || sel.first().isDir)
  {
    m_Status->setText(tr("Selecione um arquivo para ver o histórico de versões."));
    return;
  }
  auto* dlg = new VersionsDialog(m_Service->Rc(), m_Account, sel.first().path, sel.first().id, this);
  dlg->setAttribute(Qt::WA_DeleteOnClose);
  connect(dlg, &VersionsDialog::Restored, this, &DriveBrowser::InvalidateAndReload);
  dlg->show();
}

void DriveBrowser::ShowContextMenu(const QPoint& pos)
{
  QMenu menu(this);
  QTreeWidgetItem* item = m_List->itemAt(pos);
  if (item)
  {
    menu.addAction(EntryOf(item).isDir ? tr("Abrir pasta") : tr("Abrir"), this, [this, item]() { OpenItem(item); });
    menu.addAction(tr("Baixar…"), this, &DriveBrowser::DownloadSelected);
    if (!EntryOf(item).isDir) menu.addAction(tr("Histórico de versões…"), this, &DriveBrowser::ShowVersions);
    menu.addAction(tr("Abrir no navegador"), this, &DriveBrowser::OpenInBrowser);
    menu.addSeparator();
    if (m_List->selectedItems().size() == 1) menu.addAction(tr("Renomear… (F2)"), this, &DriveBrowser::RenameSelected);
    menu.addAction(tr("Excluir (Del)"), this, &DriveBrowser::DeleteSelected);
    menu.addSeparator();
  }
  menu.addAction(tr("Nova pasta…"), this, &DriveBrowser::NewFolder);
  menu.addAction(tr("Enviar para cá…"), this, &DriveBrowser::UploadDialog);
  menu.addAction(tr("Atualizar (F5)"), this, &DriveBrowser::InvalidateAndReload);
  menu.exec(m_List->viewport()->mapToGlobal(pos));
}
