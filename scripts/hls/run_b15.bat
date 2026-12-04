@echo off
rem ============================================================================
rem run_b15.bat - B-15 (LOG-020): unattended flow of the two B-15 designs, then one table
rem Location : <repo>\scripts\hls\run_b15.bat
rem Usage    : scripts\hls\run_b15.bat            (from any folder; no argument)
rem
rem   b15     B-13 step 2 + B-15 control (exact widths, lane bit masks, flags computed one
rem           beat ahead, registered non-blocking output), Ascon 1 round/cycle
rem   b15-a2  b15 + Ascon 2 rounds/cycle on rows 0 and 1 of the chi
rem
rem   Same flow as run_b13.bat (LOG-017), which it calls: for each design csim -> csynth
rem   @ T_HLS = 10 ns -> KAT cosim -> Vivado OOC @ 10 ns -> 5 throughput cosims -> Fmax
rem   search (25 MHz steps, then 5 MHz) -> tp_analysis; both designs in parallel.
rem   At the end: results\fmax\b15_compare_Hybrid-Test-ib.{txt,csv}, against b04 and
rem   b13-s2 (results of LOG-016 / LOG-017, already in the repo).
rem
rem   Restartable: launch it again after an interruption, the done steps are skipped.
rem Progress : logs\b13\progress.txt, logs\b13\<DESIGN>\progress.txt, logs\fmax\<DESIGN>\
rem ============================================================================
setlocal
set "B13_DESIGNS=b15 b15-a2"
set "B13_VARIANT=Hybrid-Test"
set "B13_CMP=b04 b13-s2 b15 b15-a2"
set "B13_TAG=b15"
if not defined B13_JOBS set "B13_JOBS=2"
call "%~dp0run_b13.bat"
endlocal
