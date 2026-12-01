// watcher.h - observa pastas (recursivamente) e arquivos via inotify
#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QVector>

class QSocketNotifier;

class Watcher : public QObject
{
  Q_OBJECT

public:
  struct Root
  {
    QString id;
    QString path;
    bool isFile = false;
  };

  explicit Watcher(QObject* parent = nullptr);
  ~Watcher() override;

  // substitui todos os itens observados
  void SetRoots(const QVector<Root>& roots);

signals:
  void Changed(const QString& rootId);
  void LimitReached();

private:
  void AddDir(const QString& dir, bool recursive);
  void OnReadable();
  void Clear();

  int m_Fd = -1;
  QSocketNotifier* m_Notifier = nullptr;
  QHash<int, QString> m_DirByWd;
  QVector<Root> m_Roots;
  bool m_LimitWarned = false;
};
