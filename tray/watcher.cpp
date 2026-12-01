// watcher.cpp - observa pastas (recursivamente) e arquivos via inotify

#include "watcher.h"

#include <QDirIterator>
#include <QFileInfo>
#include <QSocketNotifier>

#include <cerrno>
#include <sys/inotify.h>
#include <unistd.h>

static constexpr uint32_t kMask = IN_CLOSE_WRITE | IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO |
                                  IN_DELETE_SELF | IN_MOVE_SELF | IN_ATTRIB;

Watcher::Watcher(QObject* parent)
  : QObject(parent)
{
  m_Fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
  if (m_Fd < 0) return;
  m_Notifier = new QSocketNotifier(m_Fd, QSocketNotifier::Read, this);
  connect(m_Notifier, &QSocketNotifier::activated, this, &Watcher::OnReadable);
}

Watcher::~Watcher()
{
  if (m_Fd >= 0) close(m_Fd);
}

void Watcher::Clear()
{
  for (auto it = m_DirByWd.cbegin(); it != m_DirByWd.cend(); ++it) inotify_rm_watch(m_Fd, it.key());
  m_DirByWd.clear();
}

void Watcher::SetRoots(const QVector<Root>& roots)
{
  if (m_Fd < 0) return;
  Clear();
  m_Roots = roots;
  m_LimitWarned = false;
  for (const Root& root : roots)
  {
    if (root.isFile)
    {
      // observa a pasta do arquivo: editores costumam salvar via renomeação
      AddDir(QFileInfo(root.path).absolutePath(), false);
    }
    else
    {
      AddDir(root.path, true);
    }
  }
}

void Watcher::AddDir(const QString& dir, bool recursive)
{
  const int wd = inotify_add_watch(m_Fd, QFile::encodeName(dir).constData(), kMask | IN_ONLYDIR);
  if (wd < 0)
  {
    if (errno == ENOSPC && !m_LimitWarned)
    {
      m_LimitWarned = true;
      emit LimitReached();
    }
    return;
  }
  m_DirByWd.insert(wd, dir);
  if (!recursive) return;

  QDirIterator it(dir, QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden | QDir::NoSymLinks);
  while (it.hasNext()) AddDir(it.next(), true);
}

void Watcher::OnReadable()
{
  alignas(inotify_event) char buf[64 * 1024];
  for (;;)
  {
    const ssize_t len = read(m_Fd, buf, sizeof(buf));
    if (len <= 0) break;

    for (char* p = buf; p < buf + len;)
    {
      const auto* ev = reinterpret_cast<const inotify_event*>(p);
      p += sizeof(inotify_event) + ev->len;

      if (ev->mask & IN_IGNORED)
      {
        m_DirByWd.remove(ev->wd);
        continue;
      }
      const QString dir = m_DirByWd.value(ev->wd);
      if (dir.isEmpty()) continue;
      const QString name = ev->len ? QFile::decodeName(ev->name) : QString();
      const QString full = name.isEmpty() ? dir : dir + "/" + name;

      for (const Root& root : std::as_const(m_Roots))
      {
        bool hit = false;
        if (root.isFile)
        {
          hit = (full == root.path);
        }
        else if (dir == root.path || dir.startsWith(root.path + "/"))
        {
          hit = true;
          // subpasta nova: passa a ser observada também
          if ((ev->mask & (IN_CREATE | IN_MOVED_TO)) && (ev->mask & IN_ISDIR)) AddDir(full, true);
        }
        if (hit) emit Changed(root.id);
      }
    }
  }
}
