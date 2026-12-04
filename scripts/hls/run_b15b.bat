@echo off
rem ============================================================================
rem run_b15b.bat - B-15b (LOG-020): unattended flow of b15b, then one table with all B-15 designs
rem Location : <repo>\scripts\hls\run_b15b.bat
rem Usage    : scripts\hls\run_b15b.bat           (from any folder; no argument)
rem
rem   b15b    b15 with the rate buffer bookkept by 5-bit indices (indexed write buf[w] = dw,
rem           k < w, k == pw) instead of the lane bit masks of b15 (-DB15_BUF_IDX=1)
rem
rem   Same flow as run_b15.bat / run_b13.bat (LOG-017): csim -> csynth @ T_HLS = 10 ns ->
rem   KAT cosim -> Vivado OOC @ 10 ns -> 5 throughput cosims -> Fmax search -> tp_analysis.
rem   One design: one worker.
rem   [WAS] Fmax search from the OOC frequency at 10 ns, +25 MHz until a fail (b15: 10 probes)
rem   [OPT] started high: first probe 340 MHz (Fmax of b15, same round datapath), 20 MHz up
rem   while it passes / down while it fails, then bisection to 5 MHz (about 4 probes).
rem   At the end: results\fmax\b15b_compare_Hybrid-Test-ib.{txt,csv}, against b04, b13-s2,
rem   b15 and b15-a2 (already in results\).
rem
rem   Restartable: launch it again after an interruption, the done steps are skipped.
rem Progress : logs\b13\progress.txt, logs\b13\b15b\progress.txt, logs\fmax\b15b\
rem ============================================================================
setlocal
set "B13_DESIGNS=b15b"
set "B13_VARIANT=Hybrid-Test"
set "B13_CMP=b04 b13-s2 b15 b15-a2 b15b"
set "B13_TAG=b15b"
if not defined B13_JOBS set "B13_JOBS=1"
if not defined B13_F_START set "B13_F_START=340"
if not defined B13_FSTEP set "B13_FSTEP=20"
call "%~dp0run_b13.bat"
endlocal
