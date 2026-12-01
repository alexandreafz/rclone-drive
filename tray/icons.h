// icons.h - ícones desenhados em código (nuvem com estado)
#pragma once

#include <QIcon>

enum class TrayState { Idle, Syncing, Paused, Error, Offline };

// aparência do ícone da bandeja (drive-tray.conf: trayIcon / trayIconFile)
// "color" (padrão), "theme" (cor do texto do tema), "black", "white", "custom"
void SetTrayIconStyle(const QString& style, const QString& file);

QIcon MakeTrayIcon(TrayState state, int frame = 0);
QIcon MakeAppIcon();
