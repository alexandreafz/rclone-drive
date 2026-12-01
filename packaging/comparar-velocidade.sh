#!/bin/sh
# Compara o tempo de envio ao Google Drive: rclone do sistema x rclone-drive.
# Cria uma pasta temporária "rclone-drive-teste-<hora>" no Drive e a apaga no fim
# (direto, sem passar pela lixeira). Uso: packaging/comparar-velocidade.sh CONTA [MB_GRANDE] [N_PEQUENOS]
# CONTA = nome do remote do Google Drive no rclone.conf (ex.: gdrive)
set -e
REMOTE=${1:?Uso: $0 CONTA [MB_GRANDE] [N_PEQUENOS]}
BIG_MB=${2:-300}
SMALL=${3:-100}
NEW=$(command -v rclone-drive || echo "$(dirname "$0")/../rclone-master/rclone-drive")
OLD=/usr/bin/rclone
TMP=$(mktemp -d)
DEST="$REMOTE:rclone-drive-teste-$(date +%H%M%S)"
trap 'rm -rf "$TMP"' EXIT

echo "Gerando dados de teste em $TMP: 1 arquivo de ${BIG_MB} MB + $SMALL arquivos de 100 KB..."
mkdir -p "$TMP/dados/pequenos"
head -c "${BIG_MB}M" /dev/urandom > "$TMP/dados/grande.bin"
i=0; while [ $i -lt "$SMALL" ]; do head -c 100K /dev/urandom > "$TMP/dados/pequenos/f$i.bin"; i=$((i+1)); done

medir() { # rótulo binário destino
  s=$(date +%s.%N)
  "$2" copy "$TMP/dados" "$3" --stats-one-line --stats 5s -q
  e=$(date +%s.%N)
  printf '%-28s %6.1f s\n' "$1" "$(echo "$e - $s" | bc)"
}

echo "Destino: $DEST"
medir "rclone do sistema ($($OLD version | head -1 | cut -d' ' -f2))" "$OLD" "$DEST/antigo"
medir "rclone-drive" "$NEW" "$DEST/novo"

echo "Apagando $DEST..."
"$NEW" purge "$DEST" --drive-use-trash=false -q
echo "Pronto."
