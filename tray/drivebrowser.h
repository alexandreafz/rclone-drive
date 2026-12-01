// drivebrowser.h - aba "Arquivos do Drive": navegar, baixar, excluir
#pragma once

#include <QHash>
#include <QJsonArray>
#include <QStringList>
#include <QWidget>

class BackupManager;
class QLabel;
class QLineEdit;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;
class RcloneService;

class DriveBrowser : public QWidget
{
  Q_OBJECT

public:
  DriveBrowser(RcloneService* service, BackupManager* backups, QWidget* parent = nullptr);

  void SetAccount(const QString& account);
  QString Account() const { return m_Account; }
  QString CurrentPath() const { return m_Path; }
  void UploadHere(const QStringList& paths);
  void OnServiceReady();

protected:
  void showEvent(QShowEvent* event) override;

private:
  struct Entry
  {
    QString path;
    QString name;
    QString id;
    bool isDir = false;
  };

  void Navigate(const QString& path, bool useCache = true, bool addHistory = true);
  void Reload();
  void Populate(const QJsonArray& list);
  void ApplyFilter();
  QList<Entry> Selected() const;
  static Entry EntryOf(const QTreeWidgetItem* item);

  void OpenItem(QTreeWidgetItem* item);
  void DownloadSelected();
  void DeleteSelected();
  void RenameSelected();
  void NewFolder();
  void UploadDialog();
  void OpenInBrowser();
  void ShowVersions();
  void ShowContextMenu(const QPoint& pos);
  void InvalidateAndReload();

  RcloneService* m_Service;
  BackupManager* m_Backups;
  QString m_Account;
  QString m_Path;
  QStringList m_History;
  QHash<QString, QJsonArray> m_Cache; // listagens já carregadas, por pasta
  int m_LoadSeq = 0;
  bool m_Loaded = false;
  QString m_LastDownloadDir;

  QToolButton* m_Back = nullptr;
  QToolButton* m_Up = nullptr;
  QToolButton* m_Refresh = nullptr;
  QLineEdit* m_PathEdit = nullptr;
  QLineEdit* m_Filter = nullptr;
  QTreeWidget* m_List = nullptr;
  QLabel* m_Status = nullptr;
};
