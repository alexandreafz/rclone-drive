// sizescan.cpp - quanto ocupa no computador o que um item de backup seleciona

#include "sizescan.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>

#include "settings.h"

// padrão do Ignorar (glob do rclone/tar) -> expressão regular sobre o caminho relativo
static QRegularExpression GlobToRegex(QString pattern)
{
  bool anchored = pattern.startsWith('/');
  if (anchored) pattern.remove(0, 1);
  if (pattern.endsWith('/')) pattern += "**"; // "dir/" = a pasta e o que tem dentro
  QString re;
  for (int i = 0; i < pattern.size(); ++i)
  {
    const QChar c = pattern[i];
    if (c == '*' && i + 1 < pattern.size() && pattern[i + 1] == '*')
    {
      re += ".*";
      ++i;
    }
    else if (c == '*') re += "[^/]*";
    else if (c == '?') re += "[^/]";
    else if (c == '\\' && i + 1 < pattern.size()) re += QRegularExpression::escape(QString(pattern[++i]));
    else re += QRegularExpression::escape(QString(c));
  }
  // sem "/" no início: vale em qualquer nível, sempre a partir de um nome inteiro
  return QRegularExpression(QRegularExpression::anchoredPattern((anchored ? QString() : QString("(?:.*/)?")) + re));
}

namespace
{
struct Scanner
{
  QList<QRegularExpression> excludes;
  QString cacheDir;
  SizeResult result;

  bool Excluded(const QString& rel, bool isDir) const
  {
    for (const QRegularExpression& re : excludes)
    {
      if (re.match(rel).hasMatch()) return true;
      if (isDir && re.match(rel + "/").hasMatch()) return true; // "x/**" corta a pasta x
    }
    return false;
  }

  void Walk(const QString& abs, const QString& rel)
  {
    // o temporário dos pacotes nunca entra no backup
    if (abs == cacheDir) return;
    // sem leitura ou sem "x" não dá para medir o que tem dentro
    const QFileInfo self(abs);
    if (!self.isReadable() || !self.isExecutable())
    {
      ++result.unreadable;
      return;
    }
    const QFileInfoList entries =
      QDir(abs).entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
    for (const QFileInfo& fi : entries)
    {
      const QString childRel = rel.isEmpty() ? fi.fileName() : rel + "/" + fi.fileName();
      if (fi.isSymLink())
      {
        ++result.files; // o link entra (no pacote), não o conteúdo
        continue;
      }
      if (fi.isDir())
      {
        if (!Excluded(childRel, true)) Walk(fi.absoluteFilePath(), childRel);
      }
      else if (!Excluded(childRel, false))
      {
        result.bytes += fi.size();
        ++result.files;
      }
    }
  }
};
} // namespace

SizeResult ScanItemSize(const BackupItem& item)
{
  Scanner s;
  for (const QString& p : item.excludes) s.excludes << GlobToRegex(p);
  s.cacheDir = QDir::cleanPath(AppSettings::CacheDir());
  const QString root = QDir::cleanPath(item.localPath);
  const QFileInfo rootInfo(root);

  if (item.isFile || rootInfo.isFile())
  {
    if (rootInfo.exists()) s.result = { rootInfo.size(), 1, 0 };
    else s.result.unreadable = 1;
    return s.result;
  }
  if (item.includes.isEmpty())
  {
    s.Walk(root, QString());
    return s.result;
  }
  for (const QString& inc : item.includes)
  {
    const QFileInfo fi(root + "/" + inc);
    if (fi.isSymLink()) ++s.result.files;
    else if (fi.isDir())
    {
      if (!s.Excluded(inc, true)) s.Walk(fi.absoluteFilePath(), inc);
    }
    else if (fi.exists() && !s.Excluded(inc, false))
    {
      s.result.bytes += fi.size();
      ++s.result.files;
    }
  }
  return s.result;
}

QString SizeSignature(const BackupItem& item)
{
  return QStringList{ item.localPath, item.includes.join('\n'), item.excludes.join('\n'), item.isFile ? "f" : "d" }.join('\x1f');
}
