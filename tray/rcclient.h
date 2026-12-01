// rcclient.h - cliente HTTP da API "rc" do rclone-drive
#pragma once

#include <QJsonObject>
#include <QObject>
#include <QString>

#include <functional>

class QNetworkAccessManager;

class RcClient : public QObject
{
  Q_OBJECT

public:
  // ok=false: error traz a mensagem (do rclone ou da rede)
  using Callback = std::function<void(bool ok, const QJsonObject& result, const QString& error)>;

  explicit RcClient(QObject* parent = nullptr);

  void SetEndpoint(int port, const QString& user, const QString& pass);

  // Chama "method" com "params". O callback só roda se "context" ainda existir.
  // timeoutMs = 0: sem limite (downloads e exclusões grandes)
  void Call(const QString& method, const QJsonObject& params, QObject* context, Callback callback,
            int timeoutMs = 5 * 60 * 1000);
  void Call(const QString& method, const QJsonObject& params = {});

private:
  QNetworkAccessManager* m_Net = nullptr;
  int m_Port = 0;
  QByteArray m_Auth;
};
