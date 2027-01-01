#!/usr/bin/env bash
# Runs every experiment the report needs, with the REAL 10^8 points,
# and saves everything into results/ so you can copy it into the report.
#
# Usage:  ./scripts/run_experiments.sh [repeat]     (default repeat = 5)
#
# Tip: close other heavy programs (browser, IDE indexing) while it runs.

set -e
REPEAT=${1:-5}
BIN=./pi_estimator
OUT=results
STAMP=$(date +%Y%m%d_%H%M%S)

[ -x "$BIN" ] || make
mkdir -p "$OUT"

echo "== 1. Machine information -> $OUT/system_info_$STAMP.txt"
{
    echo "Date: $(date)"
    echo; echo "--- uname -a";     uname -a
    echo; echo "--- OS";           (lsb_release -a 2>/dev/null || cat /etc/os-release)
    echo; echo "--- lscpu";        lscpu
    echo; echo "--- nproc";        nproc
    echo; echo "--- free -h";      free -h
    echo; echo "--- gcc";          gcc --version | head -1
    echo; echo "--- virtualization"; (systemd-detect-virt 2>/dev/null || echo "unknown")
} > "$OUT/system_info_$STAMP.txt"

echo "== 2. Amdahl measurement (3 separate runs) -> $OUT/amdahl_$STAMP.txt"
for i in 1 2 3; do
    echo "######## Amdahl run $i ########"
    $BIN --mode amdahl
    echo
done | tee "$OUT/amdahl_$STAMP.txt"

echo "== 3. Full benchmark, median of $REPEAT runs -> $OUT/benchmark_$STAMP.txt/.csv"
$BIN --mode benchmark --repeat "$REPEAT" --csv "$OUT/benchmark_$STAMP.csv" \
    | tee "$OUT/benchmark_$STAMP.txt"

echo
echo "Done. Files saved in $OUT/ :"
ls -1 "$OUT" | grep "$STAMP"
# make clean && make
# ./scripts/run_experiments.sh 5
# make test