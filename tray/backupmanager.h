// backupmanager.h - itens de backup automático e fila de envios
#pragma once

#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QSet>
#include <QStringList>

class RcloneService;
class Watcher;
class QTimer;

struct BackupItem
{
  enum class Mode { Copy, Mirror, Archive }; // Archive: um .tar.zst por backup

  QString id;
  QString localPath;
  bool isFile = false;
  QString account;   // remote do Drive (sem ":")
  QString remoteDir; // pasta de destino no Drive; o item vai dentro dela
  Mode mode = Mode::Copy;
  bool autoBackup = true;
  bool admin = false; // lido como root (pkexec); sempre em modo pacote
  QString gpgKey;     // impressão digital da chave PGP do destinatário (vazio = sem criptografia)
  QString lastArchiveHash; // SHA-256 do último pacote enviado (para não reenviar igual)
  bool datedName = false;  // pacote com data no nome (etc.AAAAMMDDHHMMSS.tar.zst): um arquivo por backup
  int keepLast = 10;       // com datedName: quantos pacotes manter no Drive (0 = todos)
  int intervalMin = 60;
  QStringList excludes;
  // pasta: só estes caminhos relativos (subpastas/arquivos) entram; vazio = tudo
  QStringList includes;

  QDateTime lastRun;
  bool lastOk = true;
  QString lastMessage;

  QString DisplayName() const;
  QString DestinationText() const;
  bool IsArchive() const { return admin || mode == Mode::Archive; }
  QString ArchiveBase() const; // "etc"
  // nome do pacote no Drive; com datedName leva o carimbo AAAAMMDDHHMMSS
  QString ArchiveName(const QString& stamp = QString()) const;
  QJsonObject ToJson() const;
  static BackupItem FromJson(const QJsonObject& obj);
};

// padrões (tar --exclude) dos arquivos com segredos num backup de /etc; vale
// mesmo para os que não existem nesta máquina
QStringList EtcSensitiveExcludes();

class BackupManager : public QObject
{
  Q_OBJECT

public:
  BackupManager(RcloneService* service, QObject* parent = nullptr);

  const QList<BackupItem>& Items() const { return m_Items; }
  int IndexOf(const QString& id) const;
  void AddItem(BackupItem item);
  void UpdateItem(const BackupItem& item);
  void RemoveItem(const QString& id);

  bool IsRunning(const QString& id) const;
  bool IsQueued(const QString& id) const;
  bool IsBusy() const { return !m_Jobs.isEmpty() || !m_Queue.isEmpty(); }
  bool IsPaused() const { return m_Paused; }

  void RunItem(const QString& id, bool manual);
  void RunAll(bool manual);
  void Upload(const QStringList& paths, const QString& account, const QString& remoteDir);
  // transferência avulsa qualquer (ex.: download), na mesma fila e com aviso ao terminar
  void Transfer(const QString& label, const QString& doneText, const QString& method, const QJsonObject& params);
  void SetPaused(bool paused);
  // interrompe tudo (em andamento e na fila), ou só o job do rclone "jobId"
  void CancelAll();
  void CancelJob(qint64 jobId);
  void SetDefaultInterval(int minutes) { m_DefaultInterval = minutes; }

  // chamado quando o serviço (re)fica pronto: retoma o que foi interrompido
  void OnServiceReady();

signals:
  void ItemsChanged();
  void BusyChanged();
  void TransferFinished(bool ok);
  void Notify(const QString& title, const QString& text, bool error);
  void WatchLimitReached();

private:
  struct Request
  {
    QString itemId; // vazio = envio avulso
    QString label;
    QString method;
    QJsonObject params;
    bool manual = false;
    QString doneText; // aviso ao concluir (vazio = padrão de envio)
    // pacote: roda archiveProgram (tar, ou pkexec tar) e grava tempFile, criptografado se gpgKey
    QString archiveProgram;
    QStringList archiveArgs;
    QString gpgKey;
    QString tempFile;
    QString archiveHash; // preenchido ao gerar o pacote
    bool admin = false;
  };
  struct Job
  {
    Request req;
    qint64 jobId = 0;
  };

  void Enqueue(const Request& req);
  void StartNext();
  void StartArchive(const Request& req);
  void PruneArchives(const BackupItem& item);
  void Poll();
  void Tick();
  void Finish(const Job& job, bool ok, const QString& error, const QString& okMessage = QString());
  Request MakeRequest(const BackupItem& item, bool manual) const;
  void Load();
  void Save() const;
  void RefreshWatches();

  RcloneService* m_Service = nullptr;
  Watcher* m_Watcher = nullptr;
  QTimer* m_PollTimer = nullptr;
  QTimer* m_TickTimer = nullptr;
  QList<BackupItem> m_Items;
  QList<Request> m_Queue;
  QList<Job> m_Jobs;
  int m_Starting = 0; // pedidos enviados ao rc aguardando jobid
  QHash<QString, QDateTime> m_LastEvent; // mudanças locais ainda não enviadas
  QSet<QString> m_PendingWhilePaused;
  QSet<qint64> m_Cancelled; // jobs interrompidos pelo usuário (não são erro)
  bool m_Paused = false;
  bool m_Polling = false;
  int m_DefaultInterval = 60;
  static constexpr int kMaxJobs = 2;
};
