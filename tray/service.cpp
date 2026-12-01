// service.cpp - processo "rclone-drive rcd" em segundo plano

#include "service.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTimer>

#include <csignal>
#include <sys/prctl.h>

#include "log.h"
#include "rcclient.h"

RcloneService::RcloneService(QObject* parent)
  : QObject(parent)
  , m_Rc(new RcClient(this))
  , m_ProbeTimer(new QTimer(this))
{
  m_ProbeTimer->setInterval(200);
  connect(m_ProbeTimer, &QTimer::timeout, this, &RcloneService::Probe);
}

RcloneService::~RcloneService()
{
  Stop();
}

QString RcloneService::BinaryPath()
{
  // instalado ao lado do drive-tray (/opt/rclone-drive) ou no build
  const QString appDir = QCoreApplication::applicationDirPath();
  for (const QString& candidate : { appDir + "/rclone-drive", appDir + "/../rclone-master/rclone-drive" })
  {
    if (QFileInfo(candidate).isExecutable()) return QFileInfo(candidate).canonicalFilePath();
  }
  return QStandardPaths::findExecutable("rclone-drive");
}

static int FreePort()
{
  QTcpServer server;
  if (!server.listen(QHostAddress::LocalHost, 0)) return 0;
  return server.serverPort();
}

static QString RandomToken()
{
  static const char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
  QString s;
  for (int i = 0; i < 32; ++i) s += chars[QRandomGenerator::system()->bounded(int(sizeof(chars) - 1))];
  return s;
}

void RcloneService::Start(const AppSettings& settings)
{
  if (m_Proc) return;
  m_Settings = settings;

  const QString bin = BinaryPath();
  if (bin.isEmpty())
  {
    SetState(State::Failed, tr("Programa rclone-drive não encontrado."));
    return;
  }

  const int port = FreePort();
  const QString user = "drivetray";
  const QString pass = RandomToken();
  m_Rc->SetEndpoint(port, user, pass);

  QStringList args = {
    "rcd",
    "--rc-addr", QString("127.0.0.1:%1").arg(port),
    "--log-file", AppSettings::LogPath(),
    "--log-level", "INFO",
    "--transfers", QString::number(settings.transfers),
    "--checkers", QString::number(settings.checkers),
    "--drive-chunk-size", QString("%1M").arg(settings.chunkMiB),
    "--drive-upload-cutoff", QString("%1M").arg(settings.chunkMiB),
    // jobs terminados ficam consultáveis tempo suficiente para o polling
    "--rc-job-expire-duration", "10m",
  };
  if (!settings.bwlimit.trimmed().isEmpty()) args << "--bwlimit" << settings.bwlimit.trimmed();

  // credenciais por ambiente: não aparecem em "ps"
  QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
  env.insert("RCLONE_RC_USER", user);
  env.insert("RCLONE_RC_PASS", pass);

  m_Proc = new QProcess(this);
  m_Proc->setProcessEnvironment(env);
  m_Proc->setProcessChannelMode(QProcess::ForwardedChannels);
  // se o drive-tray morrer de repente, o rcd não fica órfão
  m_Proc->setChildProcessModifier([]() { prctl(PR_SET_PDEATHSIG, SIGTERM); });
  connect(m_Proc, &QProcess::finished, this, &RcloneService::OnFinished);
  connect(m_Proc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError err)
  {
    if (err == QProcess::FailedToStart)
    {
      SetState(State::Failed, tr("Falha ao iniciar o rclone-drive."));
      m_Proc->deleteLater();
      m_Proc = nullptr;
      m_ProbeTimer->stop();
    }
  });

  m_Stopping = false;
  m_Probes = 0;
  SetState(State::Starting);
  m_Proc->start(bin, args);
  m_ProbeTimer->start();
}

void RcloneService::Probe()
{
  if (++m_Probes > 150) // ~30 s
  {
    m_ProbeTimer->stop();
    SetState(State::Failed, tr("O rclone-drive não respondeu."));
    return;
  }
  m_Rc->Call("rc/noop", {}, this, [this](bool ok, const QJsonObject&, const QString&)
  {
    if (!ok || m_State != State::Starting) return;
    m_ProbeTimer->stop();
    m_Crashes = 0;
    SetState(State::Ready);
    emit Ready();
  });
}

void RcloneService::OnFinished(int exitCode, QProcess::ExitStatus status)
{
  m_ProbeTimer->stop();
  if (m_Proc) m_Proc->deleteLater();
  m_Proc = nullptr;
  if (m_Stopping)
  {
    SetState(State::Stopped);
    return;
  }

  // caiu sozinho: reinicia com espera crescente
  SetState(State::Failed, tr("O rclone-drive terminou (código %1%2). Veja o log.")
                            .arg(exitCode)
                            .arg(status == QProcess::CrashExit ? ", falha" : ""));
  const int delay = std::min(60, 2 << std::min(m_Crashes++, 5));
  QTimer::singleShot(delay * 1000, this, [this]()
  {
    if (!m_Proc && !m_Stopping) Start(m_Settings);
  });
}

void RcloneService::Stop()
{
  if (!m_Proc) return;
  m_Stopping = true;
  m_ProbeTimer->stop();
  QProcess* proc = m_Proc;
  // SIGTERM faz o rclone desmontar e encerrar transferências de forma limpa
  proc->terminate();
  if (!proc->waitForFinished(8000))
  {
    proc->kill();
    proc->waitForFinished(2000);
  }
  if (m_Proc)
  {
    m_Proc->deleteLater();
    m_Proc = nullptr;
  }
  SetState(State::Stopped);
}

void RcloneService::Restart(const AppSettings& settings)
{
  Stop();
  Start(settings);
}

void RcloneService::SetState(State state, const QString& error)
{
  if (state == State::Failed) Log(LogLevel::Error, "serviço: " + error);
  else if (state == State::Ready) Log(LogLevel::Info, "serviço pronto");
  m_State = state;
  m_LastError = error;
  emit StateChanged();
}
