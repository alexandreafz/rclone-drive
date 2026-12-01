// settings.h - preferências do drive-tray (~/.config/rclone-drive/drive-tray.conf)
#pragma once

#include <QString>

struct AppSettings
{
  QString account;            // nome do remote do Drive no rclone.conf (sem ":")
  bool startMinimized = true; // abrir só na bandeja, sem janela
  bool autostart = false;     // iniciar junto com a sessão
  bool notifySuccess = true;  // avisar quando um envio manual terminar
  int transfers = 8;
  int checkers = 16;
  int chunkMiB = 64;
  QString bwlimit;            // vazio = sem limite (ex.: "10M")
  QString uploadDir = "Enviados";
  int defaultIntervalMin = 60;
  bool mountEnabled = false;
  QString mountPath;
  int cacheMaxGB = 5; // limite do cache da pasta montada
  QString trayIcon = "color"; // color, theme, black, white ou custom
  QString trayIconFile;       // imagem do estilo custom

  static AppSettings Load();
  void Save() const;

  static QString ConfigDir();
  static QString CacheDir();
  static QString LogPath();

  // Na primeira execução, cria ~/.config/rclone-drive/rclone.conf com só as
  // contas do Google Drive do rclone.conf comum (que não é alterado).
  // Devolve os nomes copiados.
  static QStringList MigrateRcloneConfig();

  // cria/remove ~/.config/autostart/drive-tray.desktop
  static void ApplyAutostart(bool enabled);
};
