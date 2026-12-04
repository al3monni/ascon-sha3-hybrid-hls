#!/usr/bin/env bash
# =============================================================================
# B-13 (LOG-017), B-15 (LOG-020): functional differential test of the one-round-per-cycle FSM
# Location : <repo>/tests/b13_diff/run.sh        Usage: bash tests/b13_diff/run.sh
# Needs    : g++, python3 (no Vitis: shim/ holds minimal stand-ins of hls_stream.h,
#            ap_axi_sdata.h and ap_int.h, functional C only - pragmas and timing are NOT checked)
#
#   1. gen_ref.py   reference digests, independent of the repo's C code: hashlib (SHA3-224/
#                   256/384/512) and an Ascon-Hash256 written from SP 800-232, which checks
#                   itself on the KAT of main.cpp before printing anything
#   2. an instrumented copy of Hybrid-Test/hash.cpp: g_cyc++ once per fsm_loop iteration
#      (= one clock cycle of the FSM); the repo source is not touched
#   3. harness.cpp, for B13_STEP = 1..4, ASCON_RPC = 1, 2 (B-15), B15_BUF_IDX = 0, 1 (B-15b)
#      and the ib / lite versions:
#        - every (algorithm, length 0..700, 2 messages) of the reference, protocol checked
#          (TKEEP, TLAST, status beat, nothing left in the streams)
#        - the same with random DMA bubbles (read_nb fails with p = 0.4) and, [B-15], with
#          random back-pressure on the output too (write_nb fails with p = 0.4)
#        - two messages back to back in one stream; unsupported mdlen (status 2)
#        - cycles per block at steady state and latency of a 64-byte message
# =============================================================================
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../Hybrid-Test" && pwd)
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

python3 "$HERE/gen_ref.py" > "$OUT/ref.txt"

sed 's/^\(\s*\)#pragma HLS PIPELINE II=1$/&\n\1g_cyc++;   \/\/ test instrumentation (copy only)/' "$SRC/hash.cpp" \
  | sed '0,/#include "hash.h"/s//#include "hash.h"\nextern long g_cyc;/' > "$OUT/hash_instr.cpp"
grep -q "g_cyc++" "$OUT/hash_instr.cpp" || { echo "instrumentation failed"; exit 1; }

rc=0
for s in 1 2 3 4; do
 for a in 1 2; do
  for bi in 0 1; do
   for v in ib lite; do
    F="-DB13_STEP=$s -DASCON_RPC=$a -DB15_BUF_IDX=$bi"; [ "$v" = ib ] && F="$F -DHASH_INBAND"
    g++ -O2 -w $F -I"$HERE/shim" -I"$SRC" "$OUT/hash_instr.cpp" "$HERE/harness.cpp" -o "$OUT/t"
    echo "=== step $s, Ascon $a round(s)/cycle, buffer $([ $bi = 1 ] && echo indexed || echo masks), $v"
    "$OUT/t" "$OUT/ref.txt" 0 0         || rc=1
    "$OUT/t" "$OUT/ref.txt" 0.4 0.4 | head -1 || rc=1
   done
  done
 done
done
[ $rc -eq 0 ] && echo "ALL OK" || echo "FAILURES (see above)"
exit $rc
