// dialogs.h - diálogos: item de backup, pasta do Drive, client ID
#pragma once

#include <QDialog>

#include "backupmanager.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;
class QTreeWidget;
class QTreeWidgetItem;
class RcClient;

// edita um item (ou vários: os campos valem para todos)
class BackupItemDialog : public QDialog
{
  Q_OBJECT

public:
  BackupItemDialog(const QList<BackupItem>& items, const QStringList& accounts, RcClient* rc, QWidget* parent);

  // aplica os valores do diálogo sobre "item"
  void ApplyTo(BackupItem& item) const;

private:
  RcClient* m_Rc;
  QComboBox* m_Account;
  QLineEdit* m_RemoteDir;
  QComboBox* m_Mode;
  QComboBox* m_Gpg;
  QCheckBox* m_Dated;
  QSpinBox* m_KeepLast;
  QCheckBox* m_Auto;
  QCheckBox* m_Admin;
  QSpinBox* m_Interval;
  QPlainTextEdit* m_Excludes;
  QPlainTextEdit* m_Includes;
};

// navega pelas pastas do Drive
class RemoteFolderDialog : public QDialog
{
  Q_OBJECT

public:
  RemoteFolderDialog(RcClient* rc, const QString& account, const QString& start, QWidget* parent);
  QString SelectedPath() const;

private:
  void LoadChildren(QTreeWidgetItem* parent, const QString& path);

  RcClient* m_Rc;
  QString m_Account;
  QTreeWidget* m_Tree;
  QLineEdit* m_Path;
};

// orienta a criar um client ID próprio no Google Cloud
class ClientIdDialog : public QDialog
{
  Q_OBJECT

public:
  ClientIdDialog(const QString& account, const QString& email, QWidget* parent);
  QString ClientId() const;
  QString ClientSecret() const;

private:
  QLineEdit* m_Id;
  QLineEdit* m_Secret;
};

// histórico de versões de um arquivo do Drive
class VersionsDialog : public QDialog
{
  Q_OBJECT

public:
  VersionsDialog(RcClient* rc, const QString& account, const QString& path, const QString& fileId, QWidget* parent);

signals:
  void Restored();

private:
  void Load();
  QString SelectedId() const;
  void DownloadSelected();
  void RestoreSelected();

  RcClient* m_Rc;
  QString m_Account;
  QString m_Path;
  QTreeWidget* m_List;
  QLabel* m_Status;
};
