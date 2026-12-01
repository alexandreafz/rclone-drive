// service.h - processo "rclone-drive rcd" em segundo plano
#pragma once

#include <QObject>
#include <QProcess>

#include "settings.h"

class RcClient;
class QTimer;

class RcloneService : public QObject
{
  Q_OBJECT

public:
  enum class State { Stopped, Starting, Ready, Failed };

  explicit RcloneService(QObject* parent = nullptr);
  ~RcloneService() override;

  RcClient* Rc() const { return m_Rc; }
  State GetState() const { return m_State; }
  QString LastError() const { return m_LastError; }

  static QString BinaryPath();

  void Start(const AppSettings& settings);
  void Stop(); // bloqueia até o processo terminar (usado ao sair)
  void Restart(const AppSettings& settings);

signals:
  void Ready();
  void StateChanged();

private:
  void SetState(State state, const QString& error = QString());
  void Probe();
  void OnFinished(int exitCode, QProcess::ExitStatus status);

  RcClient* m_Rc = nullptr;
  QProcess* m_Proc = nullptr;
  QTimer* m_ProbeTimer = nullptr;
  State m_State = State::Stopped;
  QString m_LastError;
  AppSettings m_Settings;
  int m_Probes = 0;
  int m_Crashes = 0;
  bool m_Stopping = false;
};
