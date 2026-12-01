// log.cpp - registro do drive-tray no mesmo arquivo de log do rclone-drive

#include "log.h"

#include <QDateTime>
#include <QFile>

#include "settings.h"

void Log(LogLevel level, const QString& text)
{
  // O_APPEND: o rcd escreve no mesmo arquivo; linhas curtas não se misturam
  QFile f(AppSettings::LogPath());
  if (!f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) return;
  const char* name = level == LogLevel::Error ? "ERROR" : (level == LogLevel::Notice ? "NOTICE" : "INFO ");
  const QString stamp = QDateTime::currentDateTime().toString("yyyy/MM/dd HH:mm:ss");
  QByteArray out;
  for (const QString& line : text.split('\n'))
  {
    if (line.trimmed().isEmpty()) continue;
    out += QString("%1 %2 : drive-tray: %3\n").arg(stamp, name, line).toUtf8();
  }
  f.write(out);
}
