@echo off
rem ============================================================================
rem run_b13.bat - B-13 (LOG-017): unattended flow of the four optimization steps of the
rem   one-round-per-cycle core, then one comparison table. Start it and leave it running.
rem Location : <repo>\scripts\hls\run_b13.bat
rem Usage    : scripts\hls\run_b13.bat            (from any folder; no argument)
rem
rem   For every design label of B13_DESIGNS, b13_worker.bat runs the whole flow
rem   (csim -> csynth -> KAT cosim -> Vivado OOC -> throughput cosim -> Fmax search ->
rem   tp_analysis). At most B13_JOBS workers run at the same time (job pool): each worker
rem   runs one tool at a time, so B13_JOBS = 3 means at most 3 Vivado / Vitis processes
rem   (about 2-3 GB of RAM each; 3 fits in 9 GB free).
rem   When every worker has finished: b13_compare.tcl -> results\fmax\b13_compare_<VARIANT>-ib.{txt,csv}
rem
rem   Restartable: launch it again after an interruption, the done steps are skipped.
rem   No goto / call :label: safe with LF line endings (as run_fmax_night.bat).
rem
rem Optional environment (defaults in brackets):
rem   B13_DESIGNS  [b13-s1 b13-s2 b13-s3 b13-s4]
rem   B13_VARIANT  [Hybrid-Test]           Sha-Test / Ascon-Test for the standalone runs
rem   B13_JOBS     [3]                     workers in parallel
rem   B13_WAIT_MIN [900]                   longest wait for the whole pool [min]
rem   B13_ALGOS, B13_MAX_RUNS              passed to b13_worker.bat
rem   B13_F_START, B13_FSTEP               [OPT] B-15b: Fmax search started high (b13_worker.bat)
rem   B13_CMP      [b04 + B13_DESIGNS]     [OPT] B-15: designs of the final comparison table
rem   B13_TAG      [b13]                   [OPT] B-15: name of the table, <TAG>_compare_<V>-ib.*
rem
rem Progress : logs\b13\progress.txt                (pool: start / end of every worker)
rem            logs\b13\<DESIGN>\progress.txt       (one line per step of that design)
rem            logs\fmax\<DESIGN>\progress_*.txt    (one line per Fmax probe)
rem ============================================================================
setlocal EnableDelayedExpansion
call "%~dp0..\clean_env.bat"

set "VITIS_RUN=C:\Xilinx\2025.1.1\Vitis\bin\vitis-run.bat"
if not exist "%VITIS_RUN%" (
    echo [ERROR] vitis-run not found: %VITIS_RUN%
    exit /b 1
)

cd /d "%~dp0..\.."

if not defined B13_DESIGNS  set "B13_DESIGNS=b13-s1 b13-s2 b13-s3 b13-s4"
if not defined B13_VARIANT  set "B13_VARIANT=Hybrid-Test"
if not defined B13_JOBS     set "B13_JOBS=3"
if not defined B13_WAIT_MIN set "B13_WAIT_MIN=900"

set "LB=logs\b13"
if not exist "%LB%" mkdir "%LB%"
set "PROG=%LB%\progress.txt"
rem 30 s per poll
set /a POLLS=%B13_WAIT_MIN% * 2

rem flags of a previous run would look like finished workers
for %%D in (%B13_DESIGNS%) do if exist "%LB%\%%D\done.flag" del /q "%LB%\%%D\done.flag"

echo [!date! !time!] ===== b13 start: %B13_VARIANT%-ib, designs %B13_DESIGNS%, %B13_JOBS% in parallel =====>>"%PROG%"
echo Progress in %CD%\%PROG%

set "QUEUE=%B13_DESIGNS%"
set "STARTED="
set "ALLDONE=0"

rem ---------------------------------------------------------------------------
rem Job pool: every 30 s count the running workers, start new ones up to B13_JOBS
rem ---------------------------------------------------------------------------
for /l %%i in (1,1,%POLLS%) do (
    if "!ALLDONE!"=="0" (
        set /a RUN=0
        for %%S in (!STARTED!) do if not exist "%LB%\%%S\done.flag" set /a RUN+=1
        for /l %%j in (1,1,%B13_JOBS%) do (
            if !RUN! LSS %B13_JOBS% if defined QUEUE (
                for /f "tokens=1*" %%a in ("!QUEUE!") do (
                    set "NEXT=%%a"
                    set "QUEUE=%%b"
                )
                start "b13 !NEXT!" /min cmd /d /c ""%~dp0b13_worker.bat" !NEXT! %B13_VARIANT%"
                set "STARTED=!STARTED! !NEXT!"
                set /a RUN+=1
                echo [!date! !time!] worker !NEXT! started>>"%PROG%"
                rem stagger the starts by 20 s (csim / csynth of two workers do not start together)
                ping -n 21 127.0.0.1 >nul
            )
        )
        if not defined QUEUE if !RUN! EQU 0 set "ALLDONE=1"
        if "!ALLDONE!"=="0" ping -n 31 127.0.0.1 >nul
    )
)

if "!ALLDONE!"=="1" (
    echo [!date! !time!] all workers done>>"%PROG%"
) else (
    echo [!date! !time!] TIMEOUT after %B13_WAIT_MIN% min, comparing what is there>>"%PROG%"
)

rem ---------------------------------------------------------------------------
rem Comparison of the steps (and of b04, the previous design)
rem ---------------------------------------------------------------------------
set "DESIGN="
set "VARIANT=%B13_VARIANT%"
set "CTRL=ib"
rem [WAS] set "CMP_DESIGNS=b04 %B13_DESIGNS%"
rem [OPT] B-15: designs and name of the table from B13_CMP / B13_TAG when set (run_b15.bat)
if not defined B13_TAG set "B13_TAG=b13"
if defined B13_CMP (
    set "CMP_DESIGNS=%B13_CMP%"
) else (
    set "CMP_DESIGNS=b04 %B13_DESIGNS%"
)
set "CMP_TAG=%B13_TAG%"
cmd /d /v:off /c "%VITIS_RUN% --mode hls --tcl scripts\hls\b13_compare.tcl" > "%LB%\compare_%B13_TAG%.log" 2>&1
rem [WAS] results\fmax\b13_compare.txt (name in the message only; the file has the variant in its name)
echo [!date! !time!] ===== %B13_TAG% done: results\fmax\%B13_TAG%_compare_%B13_VARIANT%-ib.txt =====>>"%PROG%"
echo Done: results\fmax\%B13_TAG%_compare_%B13_VARIANT%-ib.txt
endlocal
