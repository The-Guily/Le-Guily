#!/bin/bash
# =============================================================================
#  Télécharge Zephyr et ses modules dans le workspace.
#  Lancé par "make init", À L'INTÉRIEUR du conteneur Docker.
#  Usage : zephyr_init.sh <révision Zephyr> "<modules>"   ("all" = tous)
#  Peut être relancé sans risque (par ex. après un changement de version).
# =============================================================================
set -euo pipefail

REV="$1"
MODULES="$2"

echo "==> Zephyr ${REV}"
if [ ! -d zephyr/.git ]; then
    git init -q zephyr
    git -C zephyr remote add origin https://github.com/zephyrproject-rtos/zephyr.git
fi
git -C zephyr fetch --depth 1 origin "$REV"
git -C zephyr checkout -q FETCH_HEAD

if [ ! -d .west ]; then
    west init -l zephyr
fi

if [ "$MODULES" = "all" ]; then
    west config -d manifest.project-filter 2>/dev/null || true
else
    FILTER="-.*"
    for m in $MODULES; do
        FILTER="${FILTER},+${m}"
    done
    west config manifest.project-filter -- "$FILTER"
fi

echo "==> Modules : ${MODULES}"
west update --narrow -o=--depth=1

echo "✅ Zephyr prêt dans $(pwd)"
