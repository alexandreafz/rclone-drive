// mainwindow.h - janela do drive-tray e ícone na bandeja
#pragma once

#include <QDateTime>
#include <QHash>
#include <QSet>
#include <QSystemTrayIcon>
#include <QWidget>

#include "icons.h"
#include "settings.h"
#include "sizescan.h"

class BackupManager;
class DriveBrowser;
class QAction;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QMenu;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QTabWidget;
class QThreadPool;
class QTimer;
class QTreeWidget;
class RcloneService;

// resultado da última verificação de conexão de uma conta
struct AccountHealth
{
  enum class Kind { Ok, Auth, Network, Other };
  Kind kind = Kind::Ok;
  QString message;
  int failures = 0;          // falhas seguidas (rede só avisa a partir da 2ª)
  QDateTime notifiedAt;      // último aviso deste problema
  QDateTime expiryWarnedAt;  // último aviso de "acesso vai expirar"
};

struct AccountInfo
{
  QString email;
  QString name;
  bool hasClientId = false;
  QString clientId;
  QString refreshExpiry; // RFC3339, "never" ou vazio (ainda desconhecido)
};

class MainWindow : public QWidget
{
  Q_OBJECT

public:
  MainWindow(RcloneService* service, BackupManager* backups, QWidget* parent = nullptr);

  void ShowAndRaise();
  void Quit();

protected:
  void closeEvent(QCloseEvent* event) override;
  void dragEnterEvent(QDragEnterEvent* event) override;
  void dropEvent(QDropEvent* event) override;
  void showEvent(QShowEvent* event) override;
  void changeEvent(QEvent* event) override;

private:
  QWidget* BuildActivityTab();
  QWidget* BuildBackupsTab();
  QWidget* BuildSettingsTab();
  void BuildTray();

  void OnServiceReady();
  void CheckConnections();
  void OnHealthResult(const QString& account, bool ok, const QString& error);
  QString ConnectionProblemText() const;
  void Reconnect(const QString& account);
  void OnServiceStateChanged();
  void RefreshAccounts();
  void FetchUserInfo(const QString& account);
  void UpdateAccountViews();
  QString AccountText(const QString& account, bool withClient) const;
  void SwitchAccount(const QString& account);
  void OpenClientIdDialog(const QString& account);
  void DeleteAccount(const QString& account);
  void RefreshAbout();
  void PollStats();
  void PollTransferred();
  void UpdateTray();
  void RefreshBackupList();
  void UpdateSizes();
  void ShowSize(const QString& id);
  void LoadSettingsIntoForm();
  void ApplySettings();
  void ApplyMount();
  void UpdateCacheUsage();

  void AddBackup(const QStringList& paths);
  void EditSelectedBackups();
  void RemoveSelectedBackups();
  void RunSelectedBackups();
  QStringList SelectedBackupIds() const;

  void UploadPaths(const QStringList& paths);
  void PickAndUpload(bool folders);
  void RunInTerminal(const QString& title, const QString& script, const QString& account);
  void ShowNotification(const QString& title, const QString& text, bool error);
  // notificação da bandeja que também vai para o log
  void TrayMessage(const QString& title, const QString& text, QSystemTrayIcon::MessageIcon icon, int msecs);
  void TrayMessage(const QString& title, const QString& text, const QIcon& icon, int msecs);

  RcloneService* m_Service;
  BackupManager* m_Backups;
  AppSettings m_Settings;
  QStringList m_Accounts;
  QHash<QString, AccountInfo> m_Info;
  QHash<QString, QString> m_EmailBeforeAuth; // conta -> e-mail antes de reautorizar
  QHash<QString, AccountHealth> m_Health;
  QTimer* m_HealthTimer = nullptr;
  QAction* m_ReconnectAction = nullptr;
  QString m_NotifiedAccount; // conta do último aviso de conexão (para o clique)

  QSystemTrayIcon* m_Tray = nullptr;
  QMenu* m_TrayMenu = nullptr;
  QAction* m_StatusAction = nullptr;
  QAction* m_PauseAction = nullptr;
  QAction* m_OpenMountAction = nullptr;
  QTimer* m_StatsTimer = nullptr;
  QTimer* m_AnimTimer = nullptr;
  int m_AnimFrame = 0;
  TrayState m_TrayState = TrayState::Offline;
  QString m_StatusText;
  bool m_Transferring = false;
  bool m_Quitting = false;
  bool m_Mounted = false;

  QTabWidget* m_Tabs = nullptr;
  DriveBrowser* m_Browser = nullptr;
  QWidget* m_BackupsTab = nullptr;
  // atividade
  QLabel* m_ActiveAccount = nullptr;
  QLabel* m_AccountDetails = nullptr;
  QProgressBar* m_Quota = nullptr;
  QLabel* m_ClientIdWarning = nullptr;
  QLabel* m_Status = nullptr;
  QTreeWidget* m_Transfers = nullptr;
  QTreeWidget* m_Done = nullptr;
  QPushButton* m_PauseButton = nullptr;
  // backups
  QTreeWidget* m_BackupList = nullptr;
  // tamanho de cada item no computador (calculado em segundo plano)
  QHash<QString, SizeResult> m_Sizes;
  QHash<QString, QString> m_SizeSig;
  QHash<QString, QDateTime> m_SizeAt;
  QSet<QString> m_SizeRunning;
  QThreadPool* m_SizePool = nullptr;
  // configurações
  QComboBox* m_AccountCombo = nullptr;
  QLineEdit* m_UploadDir = nullptr;
  QCheckBox* m_Autostart = nullptr;
  QCheckBox* m_StartMinimized = nullptr;
  QCheckBox* m_NotifySuccess = nullptr;
  QSpinBox* m_Transfers_ = nullptr;
  QSpinBox* m_Checkers = nullptr;
  QComboBox* m_Chunk = nullptr;
  QLineEdit* m_Bwlimit = nullptr;
  QSpinBox* m_DefaultInterval = nullptr;
  QCheckBox* m_MountEnabled = nullptr;
  QLineEdit* m_MountPath = nullptr;
  QSpinBox* m_CacheMax = nullptr;
  QLabel* m_CacheUsage = nullptr;
  QComboBox* m_TrayIconStyle = nullptr;
  QLineEdit* m_TrayIconFile = nullptr;
};
