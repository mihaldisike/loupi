#!/bin/sh
# Fetch this month's DB-IP Lite databases (country + ASN) for the member app's
# sign-up checks. Free under CC BY 4.0: the register page credits "IP data by DB-IP".
# Run monthly (deploy/systemd/loupi-geoip.timer). Files are replaced atomically;
# the app notices the new files by their modification time.
set -eu
DIR="${1:-$(dirname "$0")/../data/geoip}"
MONTH="$(date -u +%Y-%m)"
PREV="$(date -u -d "$(date -u +%Y-%m-01) -1 month" +%Y-%m)"
mkdir -p "$DIR"
for KIND in country asn; do
    OUT="$DIR/dbip-$KIND-lite.mmdb"
    TMP="$OUT.download"
    for M in "$MONTH" "$PREV"; do # early in the month the new file may not be out yet
        if curl -fsSL --max-time 300 "https://download.db-ip.com/free/dbip-$KIND-lite-$M.mmdb.gz" -o "$TMP.gz"; then
            gunzip -f "$TMP.gz"
            mv -f "$TMP" "$OUT"
            echo "dbip-$KIND-lite $M -> $OUT"
            break
        fi
    done
done
