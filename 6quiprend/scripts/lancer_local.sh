#!/usr/bin/env bash
set -euo pipefail
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")"/.. && pwd)"
SOCK="/tmp/6q.sock"
NB="${1:-3}"

rm -f "$SOCK"
make -C "$DIR"

"$DIR/bin/gestionnaire_jeu" "$SOCK" "$NB" &
SERVER=$!
sleep 0.2

for i in $(seq 1 $((NB-1))); do
  "$DIR/bin/joueur_robot" "$SOCK" "Bot$i" &
done

echo "Pour jouer en humain, lance dans un autre terminal :"
echo "$DIR/bin/joueur_humain" "$SOCK" Alice

wait $SERVER
