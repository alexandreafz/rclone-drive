// rcclient.cpp - cliente HTTP da API "rc" do rclone-drive

#include "rcclient.h"

#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QUrl>

RcClient::RcClient(QObject* parent)
  : QObject(parent)
  , m_Net(new QNetworkAccessManager(this))
{
}

void RcClient::SetEndpoint(int port, const QString& user, const QString& pass)
{
  m_Port = port;
  m_Auth = "Basic " + (user + ":" + pass).toUtf8().toBase64();
}

void RcClient::Call(const QString& method, const QJsonObject& params)
{
  Call(method, params, this, nullptr);
}

void RcClient::Call(const QString& method, const QJsonObject& params, QObject* context, Callback callback,
                    int timeoutMs)
{
  QNetworkRequest req(QUrl(QString("http://127.0.0.1:%1/%2").arg(m_Port).arg(method)));
  req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
  req.setRawHeader("Authorization", m_Auth);
  req.setTransferTimeout(timeoutMs);

  QNetworkReply* reply = m_Net->post(req, QJsonDocument(params).toJson(QJsonDocument::Compact));
  QPointer<QObject> guard(context);
  connect(reply, &QNetworkReply::finished, this, [reply, guard, callback]()
  {
    reply->deleteLater();
    if (!callback || !guard) return;

    const QByteArray body = reply->readAll();
    const QJsonObject obj = QJsonDocument::fromJson(body).object();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() == QNetworkReply::NoError && status == 200)
    {
      callback(true, obj, QString());
      return;
    }

    QString error = obj.value("error").toString();
    if (error.isEmpty()) error = reply->errorString();
    callback(false, obj, error);
  });
}
