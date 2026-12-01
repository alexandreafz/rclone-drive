// backupmanager.cpp - itens de backup automático e fila de envios

#include "backupmanager.h"

#include <algorithm>
#include <memory>

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMap>
#include <QProcess>
#include <QSaveFile>
#include <QStorageInfo>
#include <QRegularExpression>
#include <QTimer>
#include <QUuid>

#include "log.h"
#include "rcclient.h"
#include "service.h"
#include "settings.h"
#include "watcher.h"

// espera sem novas mudanças antes de enviar (evita mandar arquivo pela metade)
static constexpr int kQuietSecs = 15;

static QString JoinRemote(const QString& account, const QString& dir, const QString& name = QString())
{
  QStringList parts;
  for (const QString& p : { dir, name })
  {
    const QString t = QString(p).replace('\\', '/').split('/', Qt::SkipEmptyParts).join('/');
    if (!t.isEmpty()) parts << t;
  }
  return account + ":" + parts.join('/');
}

// escapa caracteres especiais dos padrões de filtro do rclone
static QString EscapeGlob(const QString& name)
{
  QString out;
  for (const QChar c : name)
  {
    if (QStringLiteral("\\*?[]{}").contains(c)) out += '\\';
    out += c;
  }
  return out;
}

// caminho do cache do programa relativo a "root", se estiver dentro dele (senão vazio)
static QString CacheRelativeTo(const QString& root)
{
  const QString cache = QDir::cleanPath(AppSettings::CacheDir());
  if (root == "/") return cache.mid(1);
  if (cache.startsWith(root + "/")) return cache.mid(root.size() + 1);
  return QString();
}

// primeira linha de erro útil (a última do tar costuma ser só "Exiting with failure status")
static QString FirstErrorLine(const QString& stderrText)
{
  QString fallback;
  for (const QString& raw : stderrText.split('\n'))
  {
    const QString line = raw.trimmed();
    if (line.isEmpty()) continue;
    if (fallback.isEmpty()) fallback = line;
    // resumos finais do tar, em inglês e em português: não dizem qual foi o problema
    if (line.contains("Exiting with failure status") || line.contains("Error is not recoverable") ||
        line.contains("Saindo com status de falha") || line.contains("erro não é recuperável"))
      continue;
    return line;
  }
  return fallback;
}

QStringList EtcSensitiveExcludes()
{
  return {
    // senhas de usuários e grupos
    "etc/shadow", "etc/shadow-", "etc/gshadow", "etc/gshadow-", "etc/security/opasswd",
    // chaves privadas (as .pub continuam no backup)
    "etc/ssh/ssh_host_*_key", "etc/ssl/private", "etc/letsencrypt",
    // senhas de rede: Wi-Fi, VPN, discada
    "etc/NetworkManager/system-connections", "etc/wpa_supplicant/*.conf", "etc/wireguard", "etc/openvpn",
    "etc/ipsec.secrets", "etc/ppp/chap-secrets", "etc/ppp/pap-secrets",
    // credenciais de serviços
    "etc/krb5.keytab", "etc/mysql/debian.cnf", "etc/exim4/passwd.client", "etc/postfix/sasl_passwd*",
    "etc/davfs2/secrets", "etc/apt/auth.conf", "etc/apt/auth.conf.d", "etc/docker/key.json",
    // segredos do systemd, libvirt e chaves de discos criptografados
    "etc/credstore", "etc/credstore.encrypted", "etc/libvirt/secrets", "etc/cryptsetup-keys.d",
  };
}

QString BackupItem::DisplayName() const
{
  const QString name = QFileInfo(localPath).fileName();
  return name.isEmpty() ? localPath : name;
}

QString BackupItem::DestinationText() const
{
  if (IsArchive()) return JoinRemote(account, remoteDir, ArchiveName());
  return JoinRemote(account, remoteDir, isFile ? QString() : QFileInfo(localPath).fileName());
}

QString BackupItem::ArchiveBase() const
{
  QString name = QFileInfo(QDir::cleanPath(localPath)).fileName();
  // ".config" viraria um pacote oculto ao ser baixado
  while (name.startsWith('.')) name.remove(0, 1);
  return name.isEmpty() ? QString("raiz") : name;
}

QString BackupItem::ArchiveName(const QString& stamp) const
{
  const QString dated = datedName ? "." + (stamp.isEmpty() ? QString("AAAAMMDDHHMMSS") : stamp) : QString();
  return ArchiveBase() + dated + ".tar.zst" + (gpgKey.isEmpty() ? "" : ".gpg");
}

QJsonObject BackupItem::ToJson() const
{
  QJsonObject o;
  o["id"] = id;
  o["localPath"] = localPath;
  o["isFile"] = isFile;
  o["account"] = account;
  o["remoteDir"] = remoteDir;
  o["mode"] = mode == Mode::Mirror ? "mirror" : (mode == Mode::Archive ? "archive" : "copy");
  o["gpgKey"] = gpgKey;
  o["lastArchiveHash"] = lastArchiveHash;
  o["datedName"] = datedName;
  o["keepLast"] = keepLast;
  o["auto"] = autoBackup;
  o["admin"] = admin;
  o["intervalMin"] = intervalMin;
  o["excludes"] = QJsonArray::fromStringList(excludes);
  o["includes"] = QJsonArray::fromStringList(includes);
  o["lastRun"] = lastRun.isValid() ? lastRun.toString(Qt::ISODate) : QString();
  o["lastOk"] = lastOk;
  o["lastMessage"] = lastMessage;
  return o;
}

BackupItem BackupItem::FromJson(const QJsonObject& o)
{
  BackupItem b;
  b.id = o["id"].toString();
  b.localPath = o["localPath"].toString();
  b.isFile = o["isFile"].toBool();
  b.account = o["account"].toString();
  b.remoteDir = o["remoteDir"].toString();
  const QString mode = o["mode"].toString();
  b.mode = mode == "mirror" ? Mode::Mirror : (mode == "archive" ? Mode::Archive : Mode::Copy);
  b.gpgKey = o["gpgKey"].toString();
  b.lastArchiveHash = o["lastArchiveHash"].toString();
  b.datedName = o["datedName"].toBool(false);
  b.keepLast = o["keepLast"].toInt(10);
  b.autoBackup = o["auto"].toBool(true);
  b.admin = o["admin"].toBool(false);
  b.intervalMin = o["intervalMin"].toInt(60);
  for (const QJsonValue& v : o["excludes"].toArray()) b.excludes << v.toString();
  for (const QJsonValue& v : o["includes"].toArray()) b.includes << v.toString();
  b.lastRun = QDateTime::fromString(o["lastRun"].toString(), Qt::ISODate);
  b.lastOk = o["lastOk"].toBool(true);
  b.lastMessage = o["lastMessage"].toString();
  return b;
}

BackupManager::BackupManager(RcloneService* service, QObject* parent)
  : QObject(parent)
  , m_Service(service)
  , m_Watcher(new Watcher(this))
  , m_PollTimer(new QTimer(this))
  , m_TickTimer(new QTimer(this))
{
  connect(m_Watcher, &Watcher::Changed, this, [this](const QString& id)
  {
    m_LastEvent[id] = QDateTime::currentDateTime();
  });
  connect(m_Watcher, &Watcher::LimitReached, this, [this]()
  {
    Log(LogLevel::Notice, "limite do inotify atingido: algumas pastas só são conferidas no intervalo");
    emit WatchLimitReached();
  });

  m_PollTimer->setInterval(1000);
  connect(m_PollTimer, &QTimer::timeout, this, &BackupManager::Poll);
  m_TickTimer->setInterval(5000);
  connect(m_TickTimer, &QTimer::timeout, this, &BackupManager::Tick);
  m_TickTimer->start();

  Load();
  RefreshWatches();
}

int BackupManager::IndexOf(const QString& id) const
{
  for (int i = 0; i < m_Items.size(); ++i)
    if (m_Items[i].id == id) return i;
  return -1;
}

void BackupManager::AddItem(BackupItem item)
{
  if (item.id.isEmpty()) item.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
  m_Items << item;
  Save();
  RefreshWatches();
  emit ItemsChanged();
  if (item.autoBackup) RunItem(item.id, false);
}

void BackupManager::UpdateItem(const BackupItem& item)
{
  const int idx = IndexOf(item.id);
  if (idx < 0) return;
  m_Items[idx] = item;
  // pedido ainda na fila: refaz com a configuração nova (ex.: "Incluir só" preenchido depois)
  for (Request& r : m_Queue)
    if (r.itemId == item.id) r = MakeRequest(item, r.manual);
  Save();
  RefreshWatches();
  emit ItemsChanged();
}

void BackupManager::RemoveItem(const QString& id)
{
  const int idx = IndexOf(id);
  if (idx < 0) return;
  m_Items.removeAt(idx);
  m_Queue.erase(std::remove_if(m_Queue.begin(), m_Queue.end(), [&](const Request& r) { return r.itemId == id; }),
                m_Queue.end());
  for (const Job& job : std::as_const(m_Jobs))
    if (job.req.itemId == id) m_Service->Rc()->Call("job/stop", { { "jobid", job.jobId } });
  m_LastEvent.remove(id);
  m_PendingWhilePaused.remove(id);
  Save();
  RefreshWatches();
  emit ItemsChanged();
}

bool BackupManager::IsRunning(const QString& id) const
{
  return std::any_of(m_Jobs.begin(), m_Jobs.end(), [&](const Job& j) { return j.req.itemId == id; });
}

bool BackupManager::IsQueued(const QString& id) const
{
  return std::any_of(m_Queue.begin(), m_Queue.end(), [&](const Request& r) { return r.itemId == id; });
}

BackupManager::Request BackupManager::MakeRequest(const BackupItem& item, bool manual) const
{
  Request req;
  req.itemId = item.id;
  req.label = item.DisplayName();
  req.manual = manual;

  if (item.IsArchive())
  {
    // um arquivo só, enviado por cima do anterior: cada backup vira uma versão no
    // Drive; o tar preserva dono e permissões (essencial para pastas do sistema)
    const QString clean = QDir::cleanPath(item.localPath);
    const QFileInfo fi(clean);
    const QString dir = AppSettings::CacheDir() + "/pacotes/" + item.id;
    QStringList tar{ "--zstd", "-cpf", "-", "--one-file-system" };
    for (const QString& pattern : item.excludes) tar << "--exclude=" + pattern;
    // o pacote é gerado em ~/.cache/rclone-drive: se ele estiver dentro da pasta, ficaria
    // empacotando a si mesmo até encher o disco
    const QString rel = CacheRelativeTo(clean);
    if (!rel.isEmpty())
      tar << "--exclude=" + (fi.fileName().isEmpty() ? rel : fi.fileName() + "/" + rel);
    const QString base = fi.fileName().isEmpty() ? QString(".") : fi.fileName();
    tar << "-C" << (fi.fileName().isEmpty() ? QString("/") : fi.absolutePath());
    if (item.isFile || item.includes.isEmpty())
    {
      tar << base;
    }
    else
    {
      // só as subpastas escolhidas; uma que não exista mais não derruba o backup
      tar.insert(tar.indexOf("-C"), "--ignore-failed-read");
      for (const QString& inc : item.includes) tar << base + "/" + inc;
    }
    req.admin = item.admin;
    req.archiveProgram = item.admin ? "pkexec" : "/usr/bin/tar";
    req.archiveArgs = item.admin ? QStringList{ "/usr/bin/tar" } + tar : tar;
    req.gpgKey = item.gpgKey;
    // mesmo padrão dos backups locais: .AAAAMMDDHHMMSS
    const QString name = item.ArchiveName(QDateTime::currentDateTime().toString("yyyyMMddHHmmss"));
    req.tempFile = dir + "/" + name;
    req.method = "operations/copyfile";
    req.params["srcFs"] = dir;
    req.params["srcRemote"] = name;
    req.params["dstFs"] = JoinRemote(item.account, item.remoteDir);
    req.params["dstRemote"] = name;
    return req;
  }

  // regras numa ordem só (--filter): ignorar, depois incluir, depois "o resto fica de fora";
  // misturar --include e --exclude deixaria a ordem indefinida
  QJsonArray rules;
  if (!item.isFile)
  {
    const QString rel = CacheRelativeTo(QDir::cleanPath(item.localPath));
    if (!rel.isEmpty()) rules << "- /" + EscapeGlob(rel) + "/**";
  }
  for (const QString& pattern : item.excludes) rules << "- " + pattern;
  if (!item.isFile && !item.includes.isEmpty())
  {
    for (const QString& inc : item.includes)
    {
      const QString e = "/" + EscapeGlob(inc);
      rules << "+ " + e << "+ " + e + "/**"; // serve tanto para arquivo quanto para pasta
    }
    rules << "- **";
  }
  QJsonObject filter;
  if (!rules.isEmpty()) filter["FilterRule"] = rules;

  if (item.isFile)
  {
    // copia só este arquivo: a pasta dele como origem, filtrada pelo nome
    const QFileInfo fi(item.localPath);
    filter["IncludeRule"] = QJsonArray{ "/" + EscapeGlob(fi.fileName()) };
    req.method = "sync/copy";
    req.params["srcFs"] = fi.absolutePath();
    req.params["dstFs"] = JoinRemote(item.account, item.remoteDir);
  }
  else
  {
    req.method = item.mode == BackupItem::Mode::Mirror ? "sync/sync" : "sync/copy";
    req.params["srcFs"] = item.localPath;
    req.params["dstFs"] = JoinRemote(item.account, item.remoteDir, QFileInfo(item.localPath).fileName());
    req.params["createEmptySrcDirs"] = true;
  }
  if (!filter.isEmpty()) req.params["_filter"] = filter;
  return req;
}

void BackupManager::RunItem(const QString& id, bool manual)
{
  const int idx = IndexOf(id);
  if (idx < 0) return;
  m_LastEvent.remove(id);
  if (IsQueued(id)) return;
  if (m_Paused && !manual)
  {
    m_PendingWhilePaused.insert(id);
    return;
  }
  const BackupItem& item = m_Items[idx];
  // itens de administrador podem estar em pastas que este usuário nem consegue ver
  if (!item.admin && !QFileInfo::exists(item.localPath))
  {
    m_Items[idx].lastRun = QDateTime::currentDateTime();
    m_Items[idx].lastOk = false;
    m_Items[idx].lastMessage = tr("Origem não encontrada");
    emit ItemsChanged();
    return;
  }
  // se já está rodando, enfileira de novo para pegar o que mudou nesse meio-tempo
  Enqueue(MakeRequest(item, manual));
}

void BackupManager::RunAll(bool manual)
{
  for (const BackupItem& item : std::as_const(m_Items)) RunItem(item.id, manual);
}

void BackupManager::Upload(const QStringList& paths, const QString& account, const QString& remoteDir)
{
  // arquivos da mesma pasta vão num único job (transferências em paralelo)
  QMap<QString, QStringList> filesByDir;
  for (const QString& path : paths)
  {
    const QFileInfo fi(path);
    if (fi.isDir())
    {
      Request req;
      req.label = fi.fileName();
      req.manual = true;
      req.method = "sync/copy";
      req.params["srcFs"] = fi.absoluteFilePath();
      req.params["dstFs"] = JoinRemote(account, remoteDir, fi.fileName());
      req.params["createEmptySrcDirs"] = true;
      Enqueue(req);
    }
    else if (fi.isFile())
    {
      filesByDir[fi.absolutePath()] << fi.fileName();
    }
  }
  for (auto it = filesByDir.cbegin(); it != filesByDir.cend(); ++it)
  {
    QJsonArray rules;
    for (const QString& name : it.value()) rules << "/" + EscapeGlob(name);
    Request req;
    req.label = it.value().size() == 1 ? it.value().first() : tr("%1 arquivos").arg(it.value().size());
    req.manual = true;
    req.method = "sync/copy";
    req.params["srcFs"] = it.key();
    req.params["dstFs"] = JoinRemote(account, remoteDir);
    req.params["_filter"] = QJsonObject{ { "IncludeRule", rules } };
    Enqueue(req);
  }
}

void BackupManager::Transfer(const QString& label, const QString& doneText, const QString& method,
                             const QJsonObject& params)
{
  Request req;
  req.label = label;
  req.doneText = doneText;
  req.manual = true;
  req.method = method;
  req.params = params;
  Enqueue(req);
}

void BackupManager::CancelAll()
{
  // a fila some; o que já roda é interrompido
  m_Queue.clear();
  const QList<Job> jobs = m_Jobs;
  for (const Job& job : jobs)
  {
    if (job.jobId > 0)
    {
      CancelJob(job.jobId);
    }
    else
    {
      // pacote ainda sendo gerado: o tar termina sozinho e o resultado é descartado
      const auto it = std::find_if(m_Jobs.begin(), m_Jobs.end(), [&](const Job& j) { return j.jobId == job.jobId; });
      if (it == m_Jobs.end()) continue;
      const Job j = *it;
      m_Jobs.erase(it);
      m_Cancelled.insert(j.jobId);
      Finish(j, false, QString());
    }
  }
  emit ItemsChanged();
  emit BusyChanged();
}

void BackupManager::CancelJob(qint64 jobId)
{
  m_Cancelled.insert(jobId);
  m_Service->Rc()->Call("job/stop", { { "jobid", jobId } });
}

void BackupManager::SetPaused(bool paused)
{
  if (m_Paused == paused) return;
  m_Paused = paused;
  if (paused)
  {
    // interrompe o que está em andamento; será refeito ao retomar
    for (const Job& job : std::as_const(m_Jobs))
    {
      if (!job.req.itemId.isEmpty()) m_PendingWhilePaused.insert(job.req.itemId);
      m_Service->Rc()->Call("job/stop", { { "jobid", job.jobId } });
    }
    for (const Request& r : std::as_const(m_Queue))
      if (!r.itemId.isEmpty()) m_PendingWhilePaused.insert(r.itemId);
    m_Queue.erase(std::remove_if(m_Queue.begin(), m_Queue.end(), [](const Request& r) { return !r.itemId.isEmpty(); }),
                  m_Queue.end());
  }
  else
  {
    const QSet<QString> pending = m_PendingWhilePaused;
    m_PendingWhilePaused.clear();
    for (const QString& id : pending) RunItem(id, false);
    StartNext();
  }
  emit BusyChanged();
}

void BackupManager::Enqueue(const Request& req)
{
  m_Queue << req;
  emit BusyChanged();
  emit ItemsChanged();
  StartNext();
}

void BackupManager::StartNext()
{
  if (m_Service->GetState() != RcloneService::State::Ready) return;
  while (!m_Queue.isEmpty() && m_Jobs.size() + m_Starting < kMaxJobs)
  {
    // não roda o mesmo item duas vezes ao mesmo tempo
    int pick = -1;
    for (int i = 0; i < m_Queue.size(); ++i)
    {
      if (m_Queue[i].itemId.isEmpty() || !IsRunning(m_Queue[i].itemId))
      {
        pick = i;
        break;
      }
    }
    if (pick < 0) return;

    Request req = m_Queue.takeAt(pick);
    if (m_Paused && !req.manual && !req.itemId.isEmpty())
    {
      m_PendingWhilePaused.insert(req.itemId);
      continue;
    }
    if (!req.archiveProgram.isEmpty())
    {
      StartArchive(req);
      continue;
    }
    QJsonObject params = req.params;
    params["_async"] = true;
    Log(LogLevel::Info, QString("%1: iniciando %2 → %3")
                          .arg(req.label, req.method, req.params["dstFs"].toString().isEmpty() ? req.params["dstRemote"].toString()
                                                                                                : req.params["dstFs"].toString()));
    ++m_Starting;
    m_Service->Rc()->Call(req.method, params, this, [this, req](bool ok, const QJsonObject& res, const QString& err)
    {
      --m_Starting;
      if (!ok)
      {
        Finish(Job{ req, 0 }, false, err);
        StartNext();
        return;
      }
      m_Jobs << Job{ req, res["jobid"].toInteger() };
      m_PollTimer->start();
      emit ItemsChanged();
      emit BusyChanged();
    });
  }
}

void BackupManager::StartArchive(const Request& req)
{
  // id provisório negativo enquanto o pacote é gerado (ainda não é um job do rclone)
  static qint64 seq = 0;
  const qint64 tempId = -(++seq);
  m_Jobs << Job{ req, tempId };
  emit ItemsChanged();
  emit BusyChanged();

  // o pacote pode conter arquivos só do root: pasta e arquivo só do dono
  const QString dir = QFileInfo(req.tempFile).absolutePath();
  QDir().mkpath(dir);
  QFile::setPermissions(dir, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
  auto out = std::make_shared<QFile>(req.tempFile);
  out->open(QIODevice::WriteOnly | QIODevice::Truncate);
  out->setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);

  auto hash = std::make_shared<QCryptographicHash>(QCryptographicHash::Sha256);
  auto* tar = new QProcess(this);
  QProcess* gpg = nullptr;
  if (!req.gpgKey.isEmpty())
  {
    // criptografa no caminho: o pacote em claro nunca vai para o disco
    out->close();
    gpg = new QProcess(this);
    gpg->start("gpg", { "--batch", "--yes", "--no-tty", "--trust-model", "always", "--compress-algo", "none",
                        "--encrypt", "--recipient", req.gpgKey, "--output", req.tempFile });
  }

  // tar e gpg terminam em ordem; "pending" conta quantos ainda faltam
  auto pending = std::make_shared<int>(gpg ? 2 : 1);
  auto failure = std::make_shared<QString>();
  auto done = [this, req, tempId, hash, out, pending, failure]()
  {
    if (--*pending > 0) return;
    out->close();
    const auto it = std::find_if(m_Jobs.begin(), m_Jobs.end(), [&](const Job& j) { return j.jobId == tempId; });
    if (it == m_Jobs.end())
    {
      QFile::remove(req.tempFile);
      return;
    }
    if (!failure->isEmpty())
    {
      const Job job = *it;
      m_Jobs.erase(it);
      Finish(job, false, *failure);
      StartNext();
      return;
    }
    // mesmo conteúdo do último envio: não reenvia (a criptografia muda o arquivo toda vez)
    const QString digest = QString::fromLatin1(hash->result().toHex());
    const int idx = IndexOf(req.itemId);
    if (idx >= 0 && m_Items[idx].lastOk && m_Items[idx].lastArchiveHash == digest)
    {
      const Job job = *it;
      m_Jobs.erase(it);
      Finish(job, true, QString(), tr("Sem mudanças"));
      StartNext();
      return;
    }
    it->req.archiveHash = digest;
    QJsonObject params = req.params;
    params["_async"] = true;
    m_Service->Rc()->Call(req.method, params, this, [this, tempId](bool ok, const QJsonObject& res, const QString& err)
    {
      const auto it = std::find_if(m_Jobs.begin(), m_Jobs.end(), [&](const Job& j) { return j.jobId == tempId; });
      if (it == m_Jobs.end()) return;
      if (!ok)
      {
        const Job job = *it;
        m_Jobs.erase(it);
        Finish(job, false, err);
        StartNext();
        return;
      }
      it->jobId = res["jobid"].toInteger();
      m_PollTimer->start();
    });
  };

  // FIXME: se o gpg for mais lento que o tar, os dados se acumulam na memória;
  // tudo bem para pastas como /etc, não para pacotes de muitos GB
  // trava de disco cheio: confere o espaço livre a cada 64 MB gravados
  auto written = std::make_shared<qint64>(0);
  auto checked = std::make_shared<qint64>(0);
  auto pump = [tar, gpg, out, hash, written, checked, failure, dir]()
  {
    const QByteArray data = tar->readAllStandardOutput();
    if (data.isEmpty() || !failure->isEmpty()) return;
    hash->addData(data);
    if (gpg) gpg->write(data);
    else out->write(data);
    *written += data.size();
    if (*written - *checked < 64 * 1024 * 1024) return;
    *checked = *written;
    // DRIVE_TRAY_MIN_FREE_MB: outro limite, só para testes
    static const qint64 minFree = qEnvironmentVariableIntValue("DRIVE_TRAY_MIN_FREE_MB") > 0
                                    ? qint64(qEnvironmentVariableIntValue("DRIVE_TRAY_MIN_FREE_MB")) * 1024 * 1024
                                    : 2LL * 1024 * 1024 * 1024;
    const qint64 freeBytes = QStorageInfo(dir).bytesAvailable();
    if (freeBytes >= 0 && freeBytes < minFree)
    {
      *failure = QObject::tr("disco quase cheio (menos de 2 GB livres) com o pacote em %1 MB; empacotamento interrompido "
                             "— confira o que entra no backup (Incluir só / Ignorar)")
                   .arg(*written / (1024 * 1024));
      Log(LogLevel::Error, *failure);
      // fechar a leitura derruba o tar mesmo quando ele roda como root (pkexec)
      tar->closeReadChannel(QProcess::StandardOutput);
      tar->kill();
    }
  };
  connect(tar, &QProcess::readyReadStandardOutput, this, pump);
  connect(tar, &QProcess::finished, this, [tar, gpg, req, pump, failure, done](int code, QProcess::ExitStatus status)
  {
    pump();
    tar->deleteLater();
    const QString stderrText = QString::fromLocal8Bit(tar->readAllStandardError());
    QString err = FirstErrorLine(stderrText);
    for (const QString& prefix : { QString("/usr/bin/tar: "), QString("tar: ") })
      if (err.startsWith(prefix)) err = err.mid(prefix.size());
    // pkexec: 126 = senha cancelada/negada, 127 = não autorizado; tar: 1 = arquivo mudou durante a leitura
    if (!failure->isEmpty()) {} // já explicado (ex.: trava de disco cheio)
    else if (status != QProcess::NormalExit) *failure = tr("o empacotamento foi interrompido");
    else if (req.admin && (code == 126 || code == 127)) *failure = tr("senha de administrador cancelada ou negada");
    else if (code > 1)
    {
      *failure = tr("tar: %1").arg(err.isEmpty() ? tr("código %1").arg(code) : err);
      if (err.contains("Permission denied") || err.contains("Permissão negada"))
        *failure += tr(" — coloque esse caminho em Ignorar ou marque \"Ler como administrador\"");
    }
    // saída completa no log (até 200 linhas): no item só cabe uma
    QStringList lines = stderrText.trimmed().split('\n', Qt::SkipEmptyParts);
    if (lines.size() > 200) lines = lines.mid(0, 200) << QString("… (+%1 linhas)").arg(lines.size() - 200);
    if (!failure->isEmpty())
      Log(LogLevel::Error, QString("%1: empacotamento falhou (código %2): %3\n%4").arg(req.label).arg(code).arg(*failure, lines.join('\n')));
    else if (!lines.isEmpty())
      Log(LogLevel::Notice, QString("%1: avisos do tar (código %2):\n%3").arg(req.label).arg(code).arg(lines.join('\n')));
    if (gpg) gpg->closeWriteChannel();
    done();
  });
  connect(tar, &QProcess::errorOccurred, this, [tar, failure, done](QProcess::ProcessError e)
  {
    if (e != QProcess::FailedToStart) return;
    *failure = tr("não foi possível iniciar %1").arg(tar->program());
    done();
  });
  if (gpg)
  {
    connect(gpg, &QProcess::finished, this, [gpg, failure, done](int code, QProcess::ExitStatus status)
    {
      gpg->deleteLater();
      const QString stderrText = QString::fromLocal8Bit(gpg->readAllStandardError());
      const QString err = FirstErrorLine(stderrText);
      if (failure->isEmpty() && (status != QProcess::NormalExit || code != 0))
      {
        *failure = tr("gpg: %1").arg(err.isEmpty() ? tr("código %1").arg(code) : err);
        Log(LogLevel::Error, QString("criptografia falhou (código %1): %2\n%3").arg(code).arg(*failure, stderrText.trimmed()));
      }
      done();
    });
    connect(gpg, &QProcess::errorOccurred, this, [gpg, failure, done](QProcess::ProcessError e)
    {
      if (e != QProcess::FailedToStart) return;
      gpg->deleteLater();
      *failure = tr("gpg não encontrado");
      done();
    });
  }
  Log(LogLevel::Info, QString("%1: gerando pacote %2%3 (%4 %5)")
                        .arg(req.label, QFileInfo(req.tempFile).fileName(), req.gpgKey.isEmpty() ? QString() : QString(" com PGP"),
                             req.archiveProgram, req.archiveArgs.join(' ')));
  tar->start(req.archiveProgram, req.archiveArgs);
}

void BackupManager::PruneArchives(const BackupItem& item)
{
  // só os pacotes deste item: base.AAAAMMDDHHMMSS.tar.zst[.gpg]
  const QRegularExpression re("^" + QRegularExpression::escape(item.ArchiveBase()) + "\\.(\\d{14})\\.tar\\.zst(\\.gpg)?$");
  const QString fsName = JoinRemote(item.account, item.remoteDir);
  const int keep = item.keepLast;
  m_Service->Rc()->Call("operations/list", { { "fs", fsName }, { "remote", "" }, { "opt", QJsonObject{ { "filesOnly", true } } } },
                        this, [this, re, fsName, keep](bool ok, const QJsonObject& res, const QString&)
  {
    if (!ok) return;
    QList<QPair<QString, QString>> found; // (carimbo, nome)
    for (const QJsonValue& v : res["list"].toArray())
    {
      const QString name = v["Name"].toString();
      const auto m = re.match(name);
      if (m.hasMatch()) found << qMakePair(m.captured(1), name);
    }
    // os mais antigos vão para a lixeira do Drive
    std::sort(found.begin(), found.end());
    for (int i = 0; i < found.size() - keep; ++i)
    {
      Log(LogLevel::Info, QString("manter os últimos %1: %2 vai para a lixeira do Drive").arg(keep).arg(found[i].second));
      m_Service->Rc()->Call("operations/deletefile", { { "fs", fsName }, { "remote", found[i].second } }, this,
                            [name = found[i].second](bool ok, const QJsonObject&, const QString& err)
      {
        if (!ok) Log(LogLevel::Error, QString("não foi possível apagar %1: %2").arg(name, err));
      });
    }
  });
}

void BackupManager::Poll()
{
  if (m_Jobs.isEmpty())
  {
    m_PollTimer->stop();
    return;
  }
  if (m_Polling) return;
  m_Polling = true;

  const int polled = int(std::count_if(m_Jobs.begin(), m_Jobs.end(), [](const Job& j) { return j.jobId > 0; }));
  if (polled == 0)
  {
    m_Polling = false;
    return;
  }
  auto remaining = std::make_shared<int>(polled);
  for (const Job& job : std::as_const(m_Jobs))
  {
    if (job.jobId <= 0) continue; // tar de administrador ainda rodando
    const qint64 jobId = job.jobId;
    m_Service->Rc()->Call("job/status", { { "jobid", jobId } }, this,
                          [this, jobId, remaining](bool ok, const QJsonObject& res, const QString& err)
    {
      if (--*remaining == 0) m_Polling = false;
      const auto it = std::find_if(m_Jobs.begin(), m_Jobs.end(), [&](const Job& j) { return j.jobId == jobId; });
      if (it == m_Jobs.end()) return;
      if (!ok)
      {
        // job sumiu (serviço reiniciou): OnServiceReady cuida da retomada
        if (err.contains("job not found"))
        {
          const Job job = *it;
          m_Jobs.erase(it);
          Finish(job, false, tr("interrompido"));
        }
        return;
      }
      if (!res["finished"].toBool()) return;
      const Job job = *it;
      m_Jobs.erase(it);
      Finish(job, res["success"].toBool(), res["error"].toString());
      StartNext();
    });
  }
}

void BackupManager::Finish(const Job& job, bool ok, const QString& error, const QString& okMessage)
{
  if (m_Cancelled.remove(job.jobId))
  {
    Log(LogLevel::Notice, QString("%1: cancelado").arg(job.req.label));
    if (!job.req.tempFile.isEmpty()) QFile::remove(job.req.tempFile);
    const int idx = IndexOf(job.req.itemId);
    if (idx >= 0)
    {
      // não é falha: o próximo ciclo automático tenta de novo
      m_Items[idx].lastRun = QDateTime::currentDateTime();
      m_Items[idx].lastOk = true;
      m_Items[idx].lastMessage = tr("Cancelado");
      Save();
    }
    if (job.req.itemId.isEmpty()) emit TransferFinished(false);
    emit ItemsChanged();
    emit BusyChanged();
    return;
  }
  if (!job.req.tempFile.isEmpty()) QFile::remove(job.req.tempFile);
  const QString msg = ok ? (okMessage.isEmpty() ? tr("Concluído") : okMessage) : (error.isEmpty() ? tr("Falhou") : error);
  if (ok) Log(LogLevel::Info, QString("%1: %2").arg(job.req.label, msg));
  else Log(LogLevel::Error, QString("%1: falhou: %2").arg(job.req.label, msg));
  const int idx = IndexOf(job.req.itemId);
  if (idx >= 0)
  {
    m_Items[idx].lastRun = QDateTime::currentDateTime();
    m_Items[idx].lastOk = ok;
    m_Items[idx].lastMessage = msg;
    if (ok && !job.req.archiveHash.isEmpty())
    {
      m_Items[idx].lastArchiveHash = job.req.archiveHash;
      if (m_Items[idx].datedName && m_Items[idx].keepLast > 0) PruneArchives(m_Items[idx]);
    }
    Save();
  }

  // interrupção por pausa não é erro
  const bool stoppedByPause = m_Paused && !ok && !job.req.itemId.isEmpty();
  if (!ok && !stoppedByPause)
    emit Notify(tr("Falha em \"%1\"").arg(job.req.label), msg, true);
  else if (ok && job.req.manual && !job.req.doneText.isEmpty())
    emit Notify(tr("Transferência concluída"), job.req.doneText, false);
  else if (ok && job.req.manual)
    emit Notify(tr("Envio concluído"), tr("\"%1\" está no Google Drive.").arg(job.req.label), false);
  if (job.req.itemId.isEmpty()) emit TransferFinished(ok);

  emit ItemsChanged();
  emit BusyChanged();
}

void BackupManager::Tick()
{
  const QDateTime now = QDateTime::currentDateTime();
  // mudanças locais, depois de um período sem novas alterações
  for (auto it = m_LastEvent.begin(); it != m_LastEvent.end();)
  {
    if (it.value().secsTo(now) >= kQuietSecs)
    {
      const QString id = it.key();
      it = m_LastEvent.erase(it);
      const int idx = IndexOf(id);
      if (idx >= 0 && m_Items[idx].autoBackup) RunItem(id, false);
    }
    else
    {
      ++it;
    }
  }
  // intervalo: pega o que o inotify não vê (ex.: discos externos, limites)
  for (const BackupItem& item : std::as_const(m_Items))
  {
    if (!item.autoBackup || item.intervalMin <= 0 || IsQueued(item.id) || IsRunning(item.id)) continue;
    if (!item.lastRun.isValid() || item.lastRun.secsTo(now) >= item.intervalMin * 60) RunItem(item.id, false);
  }
}

void BackupManager::OnServiceReady()
{
  // jobs perdidos num reinício do serviço voltam para a fila
  // (o tar de administrador em andamento não depende do serviço e continua)
  QList<Request> lost;
  QList<Job> keep;
  for (const Job& job : std::as_const(m_Jobs))
  {
    if (job.jobId > 0) lost << job.req;
    else keep << job;
  }
  m_Jobs = keep;
  m_Starting = 0;
  m_Polling = false;
  m_Queue = lost + m_Queue;

  // ao iniciar, envia o que mudou enquanto o programa estava fechado
  static bool first = true;
  if (first)
  {
    first = false;
    // itens de administrador pedem senha: não rodam no login, só no intervalo
    for (const BackupItem& item : std::as_const(m_Items))
      if (item.autoBackup && !item.admin) RunItem(item.id, false);
  }
  StartNext();
  emit BusyChanged();
}

void BackupManager::RefreshWatches()
{
  QVector<Watcher::Root> roots;
  for (const BackupItem& item : std::as_const(m_Items))
  {
    if (!item.autoBackup || item.admin) continue;
    const QString root = QDir::cleanPath(item.localPath);
    if (item.isFile || item.includes.isEmpty())
    {
      roots.push_back({ item.id, root, item.isFile });
      continue;
    }
    // só as partes escolhidas: o vaivém do resto (ex.: caches em ~/.config) não dispara backup
    for (const QString& inc : item.includes)
    {
      const QString path = root + "/" + inc;
      roots.push_back({ item.id, path, QFileInfo(path).isFile() });
    }
  }
  m_Watcher->SetRoots(roots);
}

void BackupManager::Load()
{
  QFile f(AppSettings::ConfigDir() + "/backups.json");
  if (!f.open(QIODevice::ReadOnly)) return;
  for (const QJsonValue& v : QJsonDocument::fromJson(f.readAll()).array())
  {
    BackupItem item = BackupItem::FromJson(v.toObject());
    if (!item.id.isEmpty()) m_Items << item;
  }
}

void BackupManager::Save() const
{
  QJsonArray arr;
  for (const BackupItem& item : m_Items) arr << item.ToJson();
  // QSaveFile: só troca o arquivo se tudo foi gravado (disco cheio não zera a lista)
  QSaveFile f(AppSettings::ConfigDir() + "/backups.json");
  if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(arr).toJson()) < 0 || !f.commit())
    Log(LogLevel::Error, "não foi possível gravar backups.json: " + f.errorString());
}
