#!/usr/bin/env bash
set -euo pipefail

LOG="${1:-journal.csv}"
OUT_DIR="${2:-stats_out}"
MD="$OUT_DIR/synthese.md"
PDF="$OUT_DIR/synthese.pdf"

if [ ! -f "$LOG" ]; then
  echo "Fichier $LOG introuvable"; exit 1
fi
mkdir -p "$OUT_DIR"

# 1) Points finaux par joueur (dernière ligne SCORES)
awk -F',' '
$2=="SCORES" { last=$0 }
END {
  if (last!="") {
    split(last, a, "val=")
    if (length(a)>=2) {
      val=a[2]
      sub(/\r/,"",val); sub(/\n/,"",val)
      n=split(val, arr, " ")
      for (i=1;i<=n;i++){
        split(arr[i], kv, ":")
        if (length(kv)>=2) print kv[1], kv[2]
      }
    }
  }
}' "$LOG" | sort -k2,2n > "$OUT_DIR/points_finaux.txt"

# 2) Nombre de prises (TAKE) par joueur
awk -F',' '
$2=="TAKE" { p=$3; take[p]++ }
END { for (k in take) print k, take[k] }' "$LOG" | sort > "$OUT_DIR/prises_par_joueur.txt"

# 3) Classement
awk '{print $1, $2}' "$OUT_DIR/points_finaux.txt" | sort -k2,2n > "$OUT_DIR/classement.txt"

# 4) Moyenne
awk '{s+=$2; n++} END{ if(n) printf("Points moyens: %.2f\n", s/n); }' "$OUT_DIR/points_finaux.txt" > "$OUT_DIR/moyenne.txt"

# 5) Markdown de synthèse
{
  echo "# Synthèse des statistiques"
  echo
  echo "## Points finaux (du plus faible au plus élevé)"
  awk '{printf("- %s : %s points\n", $1, $2)}' "$OUT_DIR/points_finaux.txt"
  echo
  echo "## Nombre de prises (TAKE) par joueur"
  if [ -s "$OUT_DIR/prises_par_joueur.txt" ]; then
    awk '{printf("- %s : %s prises\n", $1, $2)}' "$OUT_DIR/prises_par_joueur.txt"
  else
    echo "_Aucune prise enregistrée._"
  fi
  echo
  echo "## Classement"
  nl -ba "$OUT_DIR/classement.txt" | awk '{printf("%d) %s %s points\n", $1, $2, $3)}'
  echo
  echo "## Moyenne"
  cat "$OUT_DIR/moyenne.txt"
  echo
  echo "## Journal utilisé"
  echo "\`$LOG\`"
} > "$MD"

# 6) 
if command -v pandoc >/dev/null 2>&1; then
  pandoc "$MD" -o "$PDF"
  echo "PDF généré: $PDF"
else
  echo "Pandoc non trouvé — PDF non généré. Le Markdown est dans $MD"
fi

echo "OK. Dossier stats: $OUT_DIR"
