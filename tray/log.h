// log.h - registro do drive-tray no mesmo arquivo de log do rclone-drive
#pragma once

#include <QString>

enum class LogLevel { Info, Notice, Error };

// Acrescenta "AAAA/MM/DD HH:MM:SS NIVEL : drive-tray: texto" ao log (uma linha por
// linha de "text"), no formato do rclone para ficar tudo numa leitura só.
void Log(LogLevel level, const QString& text);
