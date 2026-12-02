// main.cpp - drive-tray: backup e envio para o Google Drive na bandeja

#include <QApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMessageBox>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QTranslator>

#include <unistd.h>

#include "backupmanager.h"
#include "icons.h"
#include "mainwindow.h"
#include "service.h"
#include "settings.h"

int main(int argc, char* argv[])
{
  QApplication app(argc, argv);
  // interface in English; translated to the system language when there is a translation (pt_BR)
  QTranslator qtTranslator, appTranslator;
  if (qtTranslator.load(QLocale(), "qtbase", "_", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
    QApplication::installTranslator(&qtTranslator);
  if (appTranslator.load(QLocale(), "drive-tray", "_", ":/i18n"))
    QApplication::installTranslator(&appTranslator);
  QApplication::setApplicationName("drive-tray");
  QApplication::setApplicationDisplayName("Drive Tray");
  QApplication::setDesktopFileName("drive-tray");
  QApplication::setWindowIcon(MakeAppIcon());
  // fechar a janela não encerra: o programa vive na bandeja
  QApplication::setQuitOnLastWindowClosed(false);

  // usado pelo empacotamento para gerar o ícone do menu
  if (app.arguments().size() == 3 && app.arguments().at(1) == "--write-icon")
    return MakeAppIcon().pixmap(256, 256).save(app.arguments().at(2)) ? 0 : 1;

  const bool trayOnly = app.arguments().contains("--tray");

  // instância única: uma segunda execução só mostra a janela da primeira
  // por usuário e por pasta de configuração (XDG_CONFIG_HOME)
  const QString socketName =
    QString("drive-tray-%1-%2").arg(getuid()).arg(qHash(AppSettings::ConfigDir()), 0, 16);
  {
    QLocalSocket probe;
    probe.connectToServer(socketName);
    if (probe.waitForConnected(500))
    {
      probe.write(trayOnly ? "tray" : "show");
      probe.waitForBytesWritten(500);
      return 0;
    }
  }
  QLocalServer::removeServer(socketName);
  QLocalServer server;
  server.listen(socketName);

  if (!QSystemTrayIcon::isSystemTrayAvailable())
  {
    // o painel pode ainda não ter subido no login: tenta de novo por um tempo
    for (int i = 0; i < 30 && !QSystemTrayIcon::isSystemTrayAvailable(); ++i)
    {
      QEventLoop loop;
      QTimer::singleShot(1000, &loop, &QEventLoop::quit);
      loop.exec();
    }
  }

  const QStringList migrated = AppSettings::MigrateRcloneConfig();
  const AppSettings settings = AppSettings::Load();
  if (!migrated.isEmpty())
    qInfo("accounts copied to %s/rclone.conf: %s", qPrintable(AppSettings::ConfigDir()), qPrintable(migrated.join(", ")));
  RcloneService service;
  BackupManager backups(&service);
  MainWindow window(&service, &backups);

  QObject::connect(&server, &QLocalServer::newConnection, &window, [&]()
  {
    QLocalSocket* sock = server.nextPendingConnection();
    QObject::connect(sock, &QLocalSocket::readyRead, &window, [&window, sock]()
    {
      if (sock->readAll() == "show") window.ShowAndRaise();
      sock->deleteLater();
    });
  });

  const bool firstRun = settings.account.isEmpty() && backups.Items().isEmpty();
  if (firstRun || (!trayOnly && !settings.startMinimized)) window.ShowAndRaise();

  // logout/encerramento da sessão: para o serviço de forma limpa
  QObject::connect(&app, &QApplication::aboutToQuit, &service, &RcloneService::Stop);

  service.Start(settings);
  return app.exec();
}
