#!/usr/bin/env bash
# Quick correctness tests with SMALL point counts (runs in a few seconds).
# These are NOT the report measurements - use scripts/run_experiments.sh for those.
#
# Usage: ./tests/run_tests.sh   (from the repository root, after `make`)

BIN=./pi_estimator
PTS=2000000          # 2 million points: error should be well under 0.01
pass=0
fail=0

ok()   { echo "  PASS  $1"; pass=$((pass + 1)); }
bad()  { echo "  FAIL  $1"; fail=$((fail + 1)); }

[ -x "$BIN" ] || { echo "Build first: make"; exit 1; }

# Extract a field like "pi=3.14..." or "inside=123" from one output line
field() { echo "$1" | grep -o "$2=[0-9.]*" | head -1 | cut -d= -f2; }

pi_close() {  # pi_close VALUE -> success if |VALUE - pi| < 0.01
    awk -v v="$1" 'BEGIN { d = v - 3.14159265; if (d < 0) d = -d; exit !(d < 0.01) }'
}

echo "1) Every mode gives pi close to 3.14159"
for mode in sequential process thread; do
    for n in 1 2 3 4 7 8 16; do
        [ "$mode" = sequential ] && [ "$n" != 1 ] && continue
        out=$($BIN --mode $mode --workers $n --points $PTS) || { bad "$mode N=$n exited with error"; continue; }
        pi=$(field "$out" pi)
        if pi_close "$pi"; then ok "$mode N=$n  pi=$pi"; else bad "$mode N=$n  pi=$pi"; fi
    done
done

echo "2) Same fixed seed -> same result (reproducible)"
a=$(field "$($BIN --mode sequential --points $PTS --seed 42)" inside)
b=$(field "$($BIN --mode sequential --points $PTS --seed 42)" inside)
[ -n "$a" ] && [ "$a" = "$b" ] && ok "sequential repeat: $a" || bad "sequential repeat: $a vs $b"

echo "3) Processes and threads do exactly the same work for the same seed"
#    (same worker ids -> same seeds -> same per-worker counts -> same total)
for n in 2 3 4 8 16; do
    p=$(field "$($BIN --mode process --workers $n --points $PTS --seed 7)" inside)
    t=$(field "$($BIN --mode thread  --workers $n --points $PTS --seed 7)" inside)
    [ -n "$p" ] && [ "$p" = "$t" ] && ok "N=$n inside=$p" || bad "N=$n process=$p thread=$t"
done

echo "4) Workers get different seeds (no duplicated work)"
#    With 1 worker and N workers the totals must differ; if every worker
#    used the same seed, N=2 with even split would give exactly 2x the half count.
h=$(field "$($BIN --mode thread --workers 1 --points $((PTS / 2)) --seed 9)" inside)
f=$(field "$($BIN --mode thread --workers 2 --points $PTS --seed 9)" inside)
[ -n "$f" ] && [ -n "$h" ] && [ "$f" != "$((2 * h))" ] && ok "2 workers are not copies of each other" || bad "workers look identical"

echo "5) Uneven split: total is not divisible by N"
out=$($BIN --mode thread --workers 7 --points 1000003)
[ $? -eq 0 ] && ok "1000003 points / 7 workers runs" || bad "uneven split failed"

echo "6) Bad arguments are rejected"
for args in "--workers 0" "--workers -3" "--workers abc" "--points 0" "--mode banana" "--repeat 0" "extra"; do
    if $BIN $args >/dev/null 2>&1; then bad "accepted: $args"; else ok "rejected: $args"; fi
done

echo "7) Benchmark and Amdahl modes run"
$BIN --mode benchmark --points $PTS >/dev/null && ok "benchmark" || bad "benchmark"
$BIN --mode amdahl    --points $PTS >/dev/null && ok "amdahl"    || bad "amdahl"

echo
echo "Passed: $pass   Failed: $fail"
[ "$fail" -eq 0 ]
