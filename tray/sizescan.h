// sizescan.h - quanto ocupa no computador o que um item de backup seleciona
#pragma once

#include <QString>

#include "backupmanager.h"

struct SizeResult
{
  qint64 bytes = 0;
  qint64 files = 0;
  int unreadable = 0; // pastas que este usuário não consegue ler (ex.: partes do /etc)
};

// Varre o disco respeitando "Incluir só" e "Ignorar" (como o backup faria).
// Pode demorar: rodar fora da thread da interface.
SizeResult ScanItemSize(const BackupItem& item);

// Assinatura do que influencia o tamanho (muda -> recalcular)
QString SizeSignature(const BackupItem& item);
