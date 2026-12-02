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
  setWindowTitle(tr("Automatic backup"));

  auto* form = new QFormLayout;

  QString what;
  if (items.size() == 1) what = first.localPath;
  else what = tr("%1 items selected").arg(items.size());
  auto* source = new QLabel(what);
  source->setTextInteractionFlags(Qt::TextSelectableByMouse);
  source->setWordWrap(true);
  form->addRow(tr("Source:"), source);

  m_Account = new QComboBox;
  m_Account->addItems(accounts);
  m_Account->setCurrentText(first.account);
  form->addRow(tr("Drive account:"), m_Account);

  m_RemoteDir = new QLineEdit(first.remoteDir);
  m_RemoteDir->setPlaceholderText(tr("My Drive root"));
  auto* browse = new QPushButton(tr("Choose…"));
  auto* dirRow = new QHBoxLayout;
  dirRow->addWidget(m_RemoteDir, 1);
  dirRow->addWidget(browse);
  form->addRow(tr("Drive folder:"), dirRow);
  // destino final, já com o nome da pasta acrescentado (evita ".config/.config")
  auto* preview = new QLabel;
  preview->setTextFormat(Qt::RichText);
  preview->setWordWrap(true);
  preview->setMinimumWidth(380);
  auto* fixDup = new QPushButton(tr("Fix"));
  fixDup->setToolTip(tr("Use the parent folder as the destination"));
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
  m_Mode->addItem(tr("Copy: uploads new and changed files, never deletes on Drive"));
  m_Mode->addItem(tr("Mirror: whatever is deleted here goes to the Drive trash"));
  m_Mode->addItem(tr("Archive (.tar.zst): everything in one compressed file, keeps permissions"));
  m_Mode->setCurrentIndex(first.mode == BackupItem::Mode::Mirror ? 1 : (first.mode == BackupItem::Mode::Archive ? 2 : 0));
  form->addRow(tr("Mode:"), m_Mode);

  // chaves públicas com uso de criptografia, válidas
  m_Gpg = new QComboBox;
  m_Gpg->addItem(tr("Don't encrypt"), QString());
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
  if (gpgIdx < 0 && !first.gpgKey.isEmpty()) m_Gpg->addItem(tr("Key %1 (not found)").arg(first.gpgKey.right(16)), first.gpgKey);
  m_Gpg->setCurrentIndex(std::max(0, m_Gpg->findData(first.gpgKey)));
  m_Gpg->setToolTip(tr("Only the public key is used, so backups never ask for a passphrase. To open one:\ngpg -d "
                       "file.tar.zst.gpg | tar --zstd -xf -\nKeep the private key outside Drive — without it the backup "
                       "cannot be opened."));
  form->addRow(tr("Encrypt with PGP:"), m_Gpg);

  m_Dated = new QCheckBox;
  m_Dated->setChecked(first.datedName);
  m_KeepLast = new QSpinBox;
  m_KeepLast->setRange(0, 9999);
  m_KeepLast->setSpecialValueText(tr("all"));
  m_KeepLast->setValue(first.keepLast);
  m_KeepLast->setToolTip(tr("Older ones go to the Drive trash. Without a date in the name, Drive keeps previous versions "
                            "for 30 days."));
  auto* keepRow = new QHBoxLayout;
  keepRow->addWidget(m_Dated, 1);
  keepRow->addWidget(new QLabel(tr("Keep the last:")));
  keepRow->addWidget(m_KeepLast);
  form->addRow(tr("Archive name:"), keepRow);
  auto updateDatedText = [this, first]()
  {
    BackupItem sample = first;
    sample.datedName = true;
    sample.gpgKey = m_Gpg->currentData().toString();
    m_Dated->setText(tr("Date and time in the name (%1)").arg(sample.ArchiveName(QDateTime::currentDateTime().toString("yyyyMMddHHmmss"))));
    m_KeepLast->setEnabled(m_Dated->isEnabled() && m_Dated->isChecked());
  };
  connect(m_Gpg, &QComboBox::currentIndexChanged, this, updateDatedText);
  connect(m_Dated, &QCheckBox::toggled, this, updateDatedText);
  updateDatedText();
  auto* gpgHint = new QLabel(tr("<small>Encryption only applies in Archive mode (copy/mirror compare file by file with "
                                "Drive).</small>"));
  gpgHint->setTextFormat(Qt::RichText);
  gpgHint->setWordWrap(true);
  gpgHint->setMinimumWidth(380);
  form->addRow(QString(), gpgHint);

  m_Admin = new QCheckBox(tr("Read as administrator (asks for the password on every backup)"));
  m_Admin->setChecked(first.admin);
  m_Admin->setToolTip(tr("For system folders only root can read (e.g. /etc). Uploads a single .tar.zst file that keeps "
                         "owner and permissions; each backup becomes a version of it on Drive."));
  form->addRow(QString(), m_Admin);
  auto* adminHint = new QLabel(tr("<small>Warning: the archive may contain sensitive system files (e.g. hashed passwords in "
                                  "/etc/shadow), and they will be stored in your Google Drive.</small>"));
  adminHint->setWordWrap(true);
  adminHint->setTextFormat(Qt::RichText);
  adminHint->setMinimumWidth(380); // rótulo com quebra de linha encolhe demais no QFormLayout
  adminHint->setVisible(first.admin);
  form->addRow(QString(), adminHint);

  m_Auto = new QCheckBox(tr("Upload automatically when something changes"));
  m_Auto->setChecked(first.autoBackup);
  form->addRow(QString(), m_Auto);

  m_Interval = new QSpinBox;
  m_Interval->setRange(0, 7 * 24 * 60);
  m_Interval->setSuffix(tr(" min"));
  m_Interval->setSpecialValueText(tr("on changes only"));
  m_Interval->setValue(first.intervalMin);
  m_Interval->setToolTip(tr("Besides the detected changes, checks everything at this interval."));
  form->addRow(tr("Check every:"), m_Interval);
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
    m_Auto->setText(admin ? tr("Back up automatically (at the interval below)")
                          : tr("Upload automatically when something changes"));
    if (admin && m_Interval->value() == 0) m_Interval->setValue(24 * 60);
  };
  connect(m_Admin, &QCheckBox::toggled, this, adminChanged);
  adminChanged(first.admin);

  m_Excludes = new QPlainTextEdit(first.excludes.join('\n'));
  m_Excludes->setPlaceholderText(tr("One pattern per line, e.g.:\n*.tmp\nnode_modules/**\n.cache/**"));
  m_Excludes->setMaximumHeight(130);
  m_Excludes->setEnabled(anyFolder);
  m_Excludes->setToolTip(tr("As administrator, the patterns are passed to tar (--exclude)."));
  if (items.size() == 1 && QDir::cleanPath(first.localPath) == "/etc")
  {
    auto* sensitive = new QPushButton(tr("Add filters for sensitive files"));
    sensitive->setToolTip(tr("User passwords, private keys, Wi-Fi/VPN passwords and service credentials. Only adds what is "
                             "missing."));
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
  form->addRow(tr("Exclude:"), m_Excludes);

  // "Incluir só": dentro da pasta escolhida, só estes caminhos entram no backup
  m_Includes = new QPlainTextEdit(first.includes.join('\n'));
  m_Includes->setPlaceholderText(tr("Empty = the whole folder. One path per line, relative to the folder, e.g.:\nbspwm\nsxhkd\nkdeglobals"));
  m_Includes->setMaximumHeight(110);
  m_Includes->setEnabled(anyFolder && items.size() == 1);
  auto* pickIncludes = new QPushButton(tr("Choose…"));
  pickIncludes->setEnabled(anyFolder && items.size() == 1);
  auto* incRow = new QHBoxLayout;
  incRow->addWidget(m_Includes, 1);
  incRow->addWidget(pickIncludes, 0, Qt::AlignTop);
  form->addRow(tr("Include only:"), incRow);
  connect(pickIncludes, &QPushButton::clicked, this, [this, root = first.localPath]()
  {
    QDir dir(root);
    const QFileInfoList entries =
      dir.entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot | QDir::System, QDir::DirsFirst | QDir::IgnoreCase);
    if (entries.isEmpty())
    {
      QMessageBox::information(this, tr("Include only"),
                               tr("Could not list %1 (empty or no permission). Type the paths in the field.").arg(root));
      return;
    }
    QStringList current;
    for (const QString& line : m_Includes->toPlainText().split('\n'))
      if (!line.trimmed().isEmpty()) current << line.trimmed();

    QDialog dlg(this);
    dlg.setWindowTitle(tr("Include only — %1").arg(root));
    auto* filter = new QLineEdit;
    filter->setPlaceholderText(tr("Filter…"));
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
    layout->addWidget(new QLabel(tr("Check what goes into the backup:")));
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
      preview->setText(tr("<small>Each item goes into the folder above, inside a folder with its own name.</small>"));
      fixDup->hide();
      return;
    }
    BackupItem sample = items.first();
    ApplyTo(sample);
    QString text = tr("<small>Goes to: <b>%1</b></small>").arg(sample.DestinationText().toHtmlEscaped());
    // pasta (não pacote) com destino que já termina no próprio nome: ficaria duplicada
    const QString name = QFileInfo(QDir::cleanPath(sample.localPath)).fileName();
    const QStringList parts = sample.remoteDir.split('/', Qt::SkipEmptyParts);
    const bool dup = !sample.isFile && !sample.IsArchive() && !parts.isEmpty() && parts.last() == name;
    if (dup)
      text += tr("<br><small><span style=\"color:#b06000\">The folder would be nested twice (…/%1/%1). To use the "
                 "%1 folder that already exists on Drive, the destination must be its parent "
                 "folder.</span></small>")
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
  setWindowTitle(tr("Choose a Drive folder (%1)").arg(account));
  m_Tree = new QTreeWidget;
  m_Tree->setHeaderHidden(true);
  m_Path = new QLineEdit(start);
  m_Path->setPlaceholderText(tr("My Drive root (new folders are created on upload)"));

  auto* root = new QTreeWidgetItem(m_Tree, { tr("My Drive") });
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
  layout->addWidget(new QLabel(tr("Folder:")));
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
  auto* loading = new QTreeWidgetItem(parent, { tr("loading…") });
  loading->setDisabled(true);
  QJsonObject params{ { "fs", m_Account + ":" }, { "remote", path }, { "opt", QJsonObject{ { "dirsOnly", true } } } };
  m_Rc->Call("operations/list", params, this, [parent, loading](bool ok, const QJsonObject& res, const QString& err)
  {
    delete loading;
    if (!ok)
    {
      auto* e = new QTreeWidgetItem(parent, { QObject::tr("error: %1").arg(err) });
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
  setWindowTitle(tr("Own client ID for \"%1\"").arg(account));

  auto* who = new QLabel(email.isEmpty()
    ? tr("Remote <b>%1</b>. In the browser, sign in with the Google account this remote should use.").arg(account.toHtmlEscaped())
    : tr("Remote <b>%1</b>, currently connected to <b>%2</b>. In the browser, sign in with <b>that same "
         "account</b> — a different account would make this remote point to it instead.").arg(account.toHtmlEscaped(), email.toHtmlEscaped()));
  who->setWordWrap(true);
  who->setTextFormat(Qt::RichText);
  who->setStyleSheet("QLabel { background: #e8f0fe; color: #174ea6; padding: 8px; border-radius: 4px; }");

  auto* help = new QLabel(tr(
    "<p>Without its own client ID, rclone uses an ID shared by thousands of people, and Google "
    "throttles it heavily (403 errors). With your own, the quota is yours alone.</p><ol><li>Open <a "
    "href=\"https://console.cloud.google.com/apis/library/drive.googleapis.com\">the Google Drive API "
    "in Google Cloud</a>, create a project and click <b>Enable</b>.</li><li>In <a "
    "href=\"https://console.cloud.google.com/auth/overview\">Google Auth Platform</a>: type "
    "<b>External</b>, fill in the name and email.</li><li>In <a "
    "href=\"https://console.cloud.google.com/auth/branding\">Branding</a> → <b>App domain</b> "
    "(without it the \"Publish app\" button stays greyed out):<ul><li>Application home page: "
    "<code>https://alexandreafz.github.io/rclone-drive/</code></li><li>Application privacy policy "
    "link: "
    "<code>https://alexandreafz.github.io/rclone-drive/privacidade.html</code></li><li>Authorized "
    "domains → Add domain: <code>alexandreafz.github.io</code></li></ul>and click "
    "<b>Save</b>.</li><li>In <a href=\"https://console.cloud.google.com/auth/audience\">Audience</a> "
    "click <b>Publish app</b> → Confirm (\"In production\"). <i>Don't leave it in \"Testing\": in that "
    "mode Google cuts off access every 7 days.</i> Personal use needs no verification.</li><li>In "
    "<a href=\"https://console.cloud.google.com/auth/clients\">Clients</a>: <b>Create client</b> → "
    "type <b>Desktop app</b>.</li><li>Paste the generated ID and secret below.</li></ol><p>Then a "
    "terminal opens to authorize again in the browser. Since the app is not verified, Google shows "
    "a warning: click <b>Advanced → Go to … (unsafe)</b>; this only happens once.</p>"));
  help->setWordWrap(true);
  help->setOpenExternalLinks(true);
  help->setTextFormat(Qt::RichText);

  m_Id = new QLineEdit;
  m_Id->setPlaceholderText("123456789-xxxx.apps.googleusercontent.com");
  m_Secret = new QLineEdit;
  m_Secret->setPlaceholderText("GOCSPX-…");

  auto* form = new QFormLayout;
  form->addRow(tr("Client ID:"), m_Id);
  form->addRow(tr("Client secret:"), m_Secret);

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
  setWindowTitle(tr("Version history — %1").arg(QFileInfo(path).fileName()));

  m_List = new QTreeWidget;
  m_List->setHeaderLabels({ tr("Version from"), tr("Size"), tr("Uploaded by"), tr("Note") });
  m_List->setRootIsDecorated(false);
  m_List->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
  m_List->header()->setSectionResizeMode(2, QHeaderView::Stretch);
  m_Status = new QLabel(tr("Loading…"));
  m_Status->setWordWrap(true);

  auto* hint = new QLabel(tr("Google Drive keeps previous versions for 30 days (or up to 100 versions). Restoring uploads "
                             "the chosen version as the newest one; no version is deleted."));
  hint->setWordWrap(true);
  hint->setEnabled(false);

  auto* download = new QPushButton(tr("Download this version…"));
  auto* restore = new QPushButton(tr("Restore this version"));
  auto* web = new QPushButton(tr("Open in browser"));
  auto* close = new QPushButton(tr("Close"));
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
      m_Status->setText(tr("Could not read the history: %1").arg(err));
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
      if (i == list.size() - 1) notes << tr("current version");
      if (r["keepForever"].toBool()) notes << tr("kept forever");
      item->setText(3, notes.join(", "));
      if (i == list.size() - 1)
      {
        QFont f = item->font(0);
        f.setBold(true);
        for (int c = 0; c < 4; ++c) item->setFont(c, f);
      }
    }
    if (m_List->topLevelItemCount() > 0) m_List->setCurrentItem(m_List->topLevelItem(0));
    m_Status->setText(tr("%n version(s).", nullptr, int(list.size())));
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
  const QString dst = QFileDialog::getSaveFileName(this, tr("Save version as"), suggestion);
  if (dst.isEmpty()) return;
  m_Status->setText(tr("Downloading…"));
  QJsonObject params{ { "command", "getrevision" }, { "fs", m_Account + ":" }, { "arg", QJsonArray{ m_Path, id, dst } } };
  m_Rc->Call(
    "backend/command", params, this,
    [this, dst](bool ok, const QJsonObject&, const QString& err)
    {
      m_Status->setText(ok ? tr("Saved to %1").arg(dst) : tr("Error: %1").arg(err));
    },
    0);
}

void VersionsDialog::RestoreSelected()
{
  QTreeWidgetItem* item = m_List->currentItem();
  if (!item) return;
  if (m_List->indexOfTopLevelItem(item) == 0)
  {
    m_Status->setText(tr("That is already the current version."));
    return;
  }
  if (QMessageBox::question(this, tr("Restore version"),
                            tr("Upload the version from %1 as the current version of \"%2\"?\n\nThe current version stays in the "
                               "history.")
                              .arg(item->text(0), QFileInfo(m_Path).fileName())) != QMessageBox::Yes)
    return;

  // baixa a versão para um arquivo temporário e a envia por cima do atual
  const QString dir = AppSettings::CacheDir() + "/restaurar/" + item->data(0, Qt::UserRole).toString().left(32);
  QDir().mkpath(dir);
  const QString name = QFileInfo(m_Path).fileName();
  const QString tmp = dir + "/" + name;
  m_Status->setText(tr("Downloading the version…"));
  QJsonObject get{ { "command", "getrevision" }, { "fs", m_Account + ":" }, { "arg", QJsonArray{ m_Path, SelectedId(), tmp } } };
  m_Rc->Call(
    "backend/command", get, this,
    [this, dir, name](bool ok, const QJsonObject&, const QString& err)
    {
      if (!ok)
      {
        m_Status->setText(tr("Error: %1").arg(err));
        return;
      }
      m_Status->setText(tr("Uploading as the current version…"));
      QJsonObject copy{ { "srcFs", dir }, { "srcRemote", name }, { "dstFs", m_Account + ":" }, { "dstRemote", m_Path } };
      m_Rc->Call(
        "operations/copyfile", copy, this,
        [this, dir](bool ok, const QJsonObject&, const QString& err)
        {
          QDir(dir).removeRecursively();
          if (!ok)
          {
            m_Status->setText(tr("Error: %1").arg(err));
            return;
          }
          emit Restored();
          Load();
          m_Status->setText(tr("Version restored."));
        },
        0);
    },
    0);
}
