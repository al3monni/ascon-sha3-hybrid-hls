@echo off
rem ============================================================================
rem b13_worker.bat - B-13 (LOG-017): the whole flow of ONE design label, in-band IP, T_HLS = 10 ns
rem Location : <repo>\scripts\hls\b13_worker.bat
rem Usage    : b13_worker.bat <DESIGN> [<VARIANT>]     (started by run_b13.bat, one per design)
rem            DESIGN  b13-s1 .. b13-s4 (step flag from common.tcl)
rem            VARIANT Hybrid-Test (default) | Sha-Test | Ascon-Test
rem
rem   1. run_point.tcl     csim (KAT + robustness), csynth @ 10 ns, KAT cosim, Vivado OOC @ 10 ns
rem   2. run_cosim.tcl     throughput cosim, one vitis-run per configuration of B13_ALGOS
rem   3. collect.tcl       results\hls\<DESIGN>\summary.csv (f_impl = first Fmax probe)
rem   4. fmax_search.tcl   bisection on the fixed RTL (same method as LOG-016)
rem   5. collect.tcl, tp_analysis.tcl -> results\fmax\<DESIGN>\<VARIANT>-ib\tp_sweep.*
rem
rem   Restartable: a step whose output exists is skipped (fmax_search resumes from points.csv).
rem   A failing step is logged and the steps that need its output are skipped.
rem   Always ends by writing logs\b13\<DESIGN>\done.flag (read by run_b13.bat).
rem   No goto / call :label (safe with LF line endings, as run_fmax_night.bat).
rem
rem Optional environment: B13_ALGOS (default: per variant, below), B13_MAX_RUNS [12],
rem                       B13_F_START, B13_FSTEP [OPT] B-15b (Fmax search started high, see below)
rem Progress : logs\b13\<DESIGN>\progress.txt     Logs: logs\b13\<DESIGN>\*.log
rem ============================================================================
setlocal EnableDelayedExpansion
call "%~dp0..\clean_env.bat"
rem every vitis-run runs in its own cmd with delayed expansion OFF (cmd /v:off), as in LOG-016

rem Adjust if Vitis is installed elsewhere
set "VITIS_RUN=C:\Xilinx\2025.1.1\Vitis\bin\vitis-run.bat"

cd /d "%~dp0..\.."

set "D=%~1"
set "V=%~2"
if "%V%"=="" set "V=Hybrid-Test"
set "LG=logs\b13\%D%"
if not exist "%LG%" mkdir "%LG%"
set "PROG=%LG%\progress.txt"
set "FLAG=%LG%\done.flag"
if exist "%FLAG%" del /q "%FLAG%"

if not exist "%VITIS_RUN%" (
    echo [!date! !time!] ERROR vitis-run not found: %VITIS_RUN%>>"%PROG%"
    echo failed> "%FLAG%"
    exit /b 1
)

rem default throughput configurations per variant (names of TP_CFG in <VARIANT>\main.cpp)
if not defined B13_ALGOS (
    if "%V%"=="Hybrid-Test" set "B13_ALGOS=sha3-256 sha3-512 ascon sha3-256v sha3-512v"
    if "%V%"=="Sha-Test"    set "B13_ALGOS=sha3-256 sha3-512 sha3-256v sha3-512v"
    if "%V%"=="Ascon-Test"  set "B13_ALGOS=ascon"
)
if not defined B13_MAX_RUNS set "B13_MAX_RUNS=12"

rem Environment read by the Tcl scripts (common.tcl, run_point, run_cosim, fmax_search)
set "DESIGN=%D%"
set "VARIANT=%V%"
set "CTRL=ib"
set "T_HLS=10"
set "STEPS="
set "ALGOS="
set "F_VIVADO="
rem fmax_search.tcl: bisection (empty F_LIST), resume on, 25 MHz up then 5 MHz (LOG-016)
rem [WAS] F_START empty (first probe = OOC frequency at 10 ns), STEP_UP 25, no step down
rem [OPT] B-15b: optional start near the expected Fmax: B13_F_START [MHz] = first probe,
rem       B13_FSTEP [MHz] = step up while all pass AND step down while all fail, then
rem       bisection to RES (about 4 probes instead of 10 when the guess is within one step)
set "F_LIST="
set "F_START="
if defined B13_F_START set "F_START=%B13_F_START%"
set "RESUME=1"
set "STEP_UP=25"
set "STEP_DOWN=0"
if defined B13_FSTEP set "STEP_UP=%B13_FSTEP%"
if defined B13_FSTEP set "STEP_DOWN=%B13_FSTEP%"
set "RES=5"
set "MAX_RUNS=%B13_MAX_RUNS%"

set "PT=build\hls\%D%\%V%-ib\T_10"
echo [!date! !time!] ===== %D% %V%-ib start =====>>"%PROG%"

rem ---------------------------------------------------------------------------
rem 1. HLS point: csim, csynth, KAT cosim, Vivado OOC @ 10 ns
rem ---------------------------------------------------------------------------
if exist "%PT%\hls\impl\report\verilog\export_impl.rpt" (
    echo [!date! !time!] run_point: already done, skipped>>"%PROG%"
) else (
    echo [!date! !time!] run_point: start>>"%PROG%"
    cmd /d /v:off /c "%VITIS_RUN% --mode hls --tcl scripts\hls\run_point.tcl" > "%LG%\point.log" 2>&1
    if exist "%PT%\hls\impl\report\verilog\export_impl.rpt" (
        echo [!date! !time!] run_point: done>>"%PROG%"
    ) else (
        echo [!date! !time!] run_point: FAILED, see %LG%\point.log>>"%PROG%"
    )
)

rem ---------------------------------------------------------------------------
rem 2. throughput cosim (needs csynth)
rem ---------------------------------------------------------------------------
if exist "%PT%\hls\syn\report\csynth.rpt" (
    for %%A in (%B13_ALGOS%) do (
        if exist "%PT%\cosim\%%A.rpt" (
            echo [!date! !time!] cosim %%A: already done>>"%PROG%"
        ) else (
            set "ALGOS=%%A"
            cmd /d /v:off /c "%VITIS_RUN% --mode hls --tcl scripts\hls\run_cosim.tcl" > "%LG%\cosim_%%A.log" 2>&1
            if exist "%PT%\cosim\%%A.rpt" (
                echo [!date! !time!] cosim %%A: done>>"%PROG%"
            ) else (
                echo [!date! !time!] cosim %%A: FAILED, see %LG%\cosim_%%A.log>>"%PROG%"
            )
            set "ALGOS="
        )
    )
) else (
    echo [!date! !time!] cosim: skipped, no csynth>>"%PROG%"
)

rem ---------------------------------------------------------------------------
rem 3. collect (summary.csv: f_impl of the point = first probe of the Fmax search)
rem ---------------------------------------------------------------------------
cmd /d /v:off /c "%VITIS_RUN% --mode hls --tcl scripts\hls\collect.tcl" > "%LG%\collect_1.log" 2>&1
echo [!date! !time!] collect: done>>"%PROG%"

rem ---------------------------------------------------------------------------
rem 4. Fmax search on the fixed RTL (needs the csynth Verilog and the OOC run at 10 ns)
rem ---------------------------------------------------------------------------
if exist "%PT%\hls\impl\report\verilog\export_impl.rpt" (
    echo [!date! !time!] fmax_search: start>>"%PROG%"
    cmd /d /v:off /c "%VITIS_RUN% --mode hls --tcl scripts\hls\fmax_search.tcl" > "%LG%\fmax.log" 2>&1
    if exist "results\fmax\%D%\%V%-ib\T_10\fmax.txt" (
        echo [!date! !time!] fmax_search: done>>"%PROG%"
    ) else (
        echo [!date! !time!] fmax_search: FAILED, see %LG%\fmax.log>>"%PROG%"
    )
) else (
    echo [!date! !time!] fmax_search: skipped, no OOC run at 10 ns>>"%PROG%"
)

rem ---------------------------------------------------------------------------
rem 5. analysis
rem ---------------------------------------------------------------------------
cmd /d /v:off /c "%VITIS_RUN% --mode hls --tcl scripts\hls\collect.tcl" > "%LG%\collect_2.log" 2>&1
cmd /d /v:off /c "%VITIS_RUN% --mode hls --tcl scripts\hls\tp_analysis.tcl" > "%LG%\tp_analysis.log" 2>&1
echo [!date! !time!] ===== %D% %V%-ib done: results\fmax\%D%\%V%-ib\tp_sweep.txt =====>>"%PROG%"

echo done> "%FLAG%"
endlocal
exit /b 0
