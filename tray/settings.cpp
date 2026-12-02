// settings.cpp - preferências do drive-tray

#include "settings.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>

QString AppSettings::ConfigDir()
{
  const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/rclone-drive";
  QDir().mkpath(dir);
  return dir;
}

QString AppSettings::CacheDir()
{
  const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + "/rclone-drive";
  QDir().mkpath(dir);
  return dir;
}

QString AppSettings::LogPath()
{
  return CacheDir() + "/rclone-drive.log";
}

AppSettings AppSettings::Load()
{
  QSettings s(ConfigDir() + "/drive-tray.conf", QSettings::IniFormat);
  AppSettings a;
  a.account = s.value("account").toString();
  a.startMinimized = s.value("startMinimized", a.startMinimized).toBool();
  a.autostart = s.value("autostart", a.autostart).toBool();
  a.notifySuccess = s.value("notifySuccess", a.notifySuccess).toBool();
  a.transfers = s.value("transfers", a.transfers).toInt();
  a.checkers = s.value("checkers", a.checkers).toInt();
  a.chunkMiB = s.value("chunkMiB", a.chunkMiB).toInt();
  a.bwlimit = s.value("bwlimit").toString();
  a.uploadDir = s.value("uploadDir", a.uploadDir).toString();
  a.defaultIntervalMin = s.value("defaultIntervalMin", a.defaultIntervalMin).toInt();
  a.mountEnabled = s.value("mountEnabled", a.mountEnabled).toBool();
  a.mountPath = s.value("mountPath", QDir::homePath() + "/GoogleDrive").toString();
  a.cacheMaxGB = s.value("cacheMaxGB", a.cacheMaxGB).toInt();
  a.trayIcon = s.value("trayIcon", a.trayIcon).toString();
  a.trayIconFile = s.value("trayIconFile").toString();
  return a;
}

void AppSettings::Save() const
{
  QSettings s(ConfigDir() + "/drive-tray.conf", QSettings::IniFormat);
  s.setValue("account", account);
  s.setValue("startMinimized", startMinimized);
  s.setValue("autostart", autostart);
  s.setValue("notifySuccess", notifySuccess);
  s.setValue("transfers", transfers);
  s.setValue("checkers", checkers);
  s.setValue("chunkMiB", chunkMiB);
  s.setValue("bwlimit", bwlimit);
  s.setValue("uploadDir", uploadDir);
  s.setValue("defaultIntervalMin", defaultIntervalMin);
  s.setValue("mountEnabled", mountEnabled);
  s.setValue("mountPath", mountPath);
  s.setValue("cacheMaxGB", cacheMaxGB);
  s.setValue("trayIcon", trayIcon);
  s.setValue("trayIconFile", trayIconFile);
}

QStringList AppSettings::MigrateRcloneConfig()
{
  // RCLONE_CONFIG definido (testes, uso avançado): não mexe em nada
  if (qEnvironmentVariableIsSet("RCLONE_CONFIG")) return {};
  const QString target = ConfigDir() + "/rclone.conf";
  if (QFile::exists(target)) return {};
  const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
  QFile src(base + "/rclone/rclone.conf");
  if (!src.open(QIODevice::ReadOnly | QIODevice::Text)) return {};

  // copia seções inteiras, linha a linha, das que têm "type = drive"
  static const QRegularExpression header("^\\s*\\[(.+)\\]\\s*$");
  static const QRegularExpression typeDrive("^\\s*type\\s*=\\s*drive\\s*$");
  QStringList copied;
  QString out, block, name;
  bool isDrive = false;
  auto flush = [&]()
  {
    if (!name.isEmpty() && isDrive)
    {
      out += block.trimmed() + "\n\n";
      copied << name;
    }
  };
  const QStringList lines = QString::fromUtf8(src.readAll()).split('\n');
  for (const QString& line : lines)
  {
    const auto m = header.match(line);
    if (m.hasMatch())
    {
      flush();
      name = m.captured(1);
      block.clear();
      isDrive = false;
    }
    if (typeDrive.match(line).hasMatch()) isDrive = true;
    block += line + "\n";
  }
  flush();
  if (copied.isEmpty()) return {};

  QFile dst(target);
  if (!dst.open(QIODevice::WriteOnly | QIODevice::NewOnly)) return {};
  dst.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner); // tem tokens
  dst.write(out.toUtf8());
  return copied;
}

void AppSettings::ApplyAutostart(bool enabled)
{
  const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/autostart";
  const QString path = dir + "/drive-tray.desktop";
  if (!enabled)
  {
    QFile::remove(path);
    return;
  }

  QDir().mkpath(dir);
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
  f.write(QString(
            "[Desktop Entry]\n"
            "Type=Application\n"
            "Name=Drive Tray\n"
            "Comment=Backup and upload to Google Drive\n"
            "Comment[pt_BR]=Backup e envio para o Google Drive\n"
            "Exec=\"%1\" --tray\n"
            "Icon=drive-tray\n"
            "X-GNOME-Autostart-enabled=true\n"
            "X-KDE-autostart-after=panel\n")
            .arg(QCoreApplication::applicationFilePath())
            .toUtf8());
}
