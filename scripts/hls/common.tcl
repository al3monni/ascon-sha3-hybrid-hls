# =============================================================================
# common.tcl - Settings shared by the Tcl HLS scripts (sourced, not launched)
#
# Defines:
#   env_or   proc: environment variable or default
#   ROOT     repo root
#   DESIGN   design version label, namespaces the outputs:
#              build/hls/<DESIGN>/<VARIANT>/T_<ns>/    (gitignored)
#              results/hls/<DESIGN>/<VARIANT>/T_<ns>/  (tracked)
#            Read from scripts/hls/design.txt (tracked, so the label travels
#            with the git branch); the DESIGN environment variable overrides it.
# =============================================================================

proc env_or {name default} {
    if {[info exists ::env($name)] && $::env($name) ne ""} { return $::env($name) }
    return $default
}

# common.tcl -> scripts/hls -> scripts -> repo root
set ROOT [file dirname [file dirname [file dirname [file normalize [info script]]]]]

# First non-empty, non-comment line of design.txt
proc read_design {root} {
    set path [file join $root scripts hls design.txt]
    if {![file exists $path]} { error "Missing $path (one line: design label, e.g. baseline)" }
    set fh [open $path r]
    set txt [read $fh]
    close $fh
    foreach line [split $txt "\n"] {
        set line [string trim $line]
        if {$line ne "" && [string index $line 0] ne "#"} { return $line }
    }
    error "No design label in $path"
}

set DESIGN_FILE [read_design $ROOT]
set DESIGN [env_or DESIGN $DESIGN_FILE]
if {![regexp {^[A-Za-z0-9_-]+$} $DESIGN]} { error "Invalid DESIGN label: '$DESIGN'" }

# [OPT] a DESIGN left set in the shell silently redirects every output to another
#       design (it happened once: a b01 run landed in build/hls/baseline/) -> say it loudly
if {$DESIGN ne $DESIGN_FILE} {
    puts "WARNING: DESIGN overridden by the environment: '$DESIGN' (scripts/hls/design.txt: '$DESIGN_FILE')"
}

# -----------------------------------------------------------------------------
# [OPT] B-04: control version of the IP and its identity (shared by the HLS scripts and by
#       scripts/vivado/build_bd.tcl, which sources this file: one place for paths and VLNVs)
#
#   CTRL  lite  AXI4-Lite control, ap_ctrl_hs (b03 interface)        build/hls/<D>/<VARIANT>/
#         ib    in-band: -DHASH_INBAND, ap_ctrl_none, header beat     build/hls/<D>/<VARIANT>-ib/
#               + status beat (see <VARIANT>/hash.h)
#   VLNV  unica.it:hls:hash_<hybrid|sha3|ascon>_<lite|ib>:1.0
# -----------------------------------------------------------------------------

set CTRL [env_or CTRL lite]
if {$CTRL ni {lite ib}} { error "CTRL must be lite or ib: '$CTRL'" }
set CTRL_CFLAGS [expr {$CTRL eq "ib" ? "-DHASH_INBAND" : ""}]

# -----------------------------------------------------------------------------
# [OPT] B-13: optimization step of the sources, selected by the design label
#   b13-s1 ... b13-s4  ->  -DB13_STEP=1 ... 4   (see <VARIANT>/hash.h)
#   one label per step: every step gets its own build/ and results/ folders, so the four
#   steps can run side by side (scripts/hls/run_b13.bat) and none overwrites another.
#   Other labels: no flag (b04 and earlier sources do not know B13_STEP; b13 sources then
#   build their default, the last step).
#   The flag goes with CTRL_CFLAGS to synthesis, csim and cosim alike (add_src in run_point.tcl).
# -----------------------------------------------------------------------------

set STEP_CFLAGS ""
if {[regexp {^b13-s([1-4])$} $DESIGN -> b13_step]} { set STEP_CFLAGS "-DB13_STEP=$b13_step" }
# [OPT] B-15 (LOG-020): B-15 control on the B-13 step 2 configuration, Ascon 1 or 2 rounds/cycle
#   b15     ->  -DB13_STEP=2 -DASCON_RPC=1 -DB15_BUF_IDX=0
#   b15-a2  ->  -DB13_STEP=2 -DASCON_RPC=2 -DB15_BUF_IDX=0
#   Note: from B-15 on the sources have the new control; the b13-s* labels still select the
#   B-13 steps, but with that control. The b13-s* results of LOG-017 come from commit cd17a9c.
# [OPT] B-15b (LOG-020): b15 with the rate buffer bookkept by 5-bit indices (hash.h)
#   b15b    ->  -DB13_STEP=2 -DASCON_RPC=1 -DB15_BUF_IDX=1
#   [WAS] b15 / b15-a2 without -DB15_BUF_IDX (default 0: same build)
if {$DESIGN eq "b15"}    { set STEP_CFLAGS "-DB13_STEP=2 -DASCON_RPC=1 -DB15_BUF_IDX=0" }
if {$DESIGN eq "b15-a2"} { set STEP_CFLAGS "-DB13_STEP=2 -DASCON_RPC=2 -DB15_BUF_IDX=0" }
if {$DESIGN eq "b15b"}   { set STEP_CFLAGS "-DB13_STEP=2 -DASCON_RPC=1 -DB15_BUF_IDX=1" }
# [WAS] CTRL_CFLAGS = -DHASH_INBAND (ib) or empty (lite)
# [OPT] B-13: + the step flag
set CTRL_CFLAGS [string trim "$CTRL_CFLAGS $STEP_CFLAGS"]

set IP_VENDOR  unica.it
set IP_LIBRARY hls
# [WAS] set IP_VERSION 1.0
# [OPT] B-13 (LOG-017): one version per design generation (rule: bump ip.version after every
#       logic change of the IP), so that a block design cannot mix up the IPs:
#       1.0 = b04 and earlier, 2.0 = b13-* (one-round-per-cycle core). The IPs packaged by the
#       B-13 run of 26-27/11 still carry 1.0: re-package them before using them in Vivado.
# [OPT] B-15 (LOG-020): 3.0 = b15* (B-15 control, Ascon 1 or 2 rounds/cycle)
set IP_VERSION [expr {[string match b15* $DESIGN] ? "3.0" : ([string match b13-* $DESIGN] ? "2.0" : "1.0")}]

# Hybrid-Test -> hybrid, Sha-Test -> sha3, Ascon-Test -> ascon
proc variant_short {variant} {
    set m [dict create Hybrid-Test hybrid Sha-Test sha3 Ascon-Test ascon]
    if {![dict exists $m $variant]} { error "Unknown VARIANT: '$variant'" }
    return [dict get $m $variant]
}

# Build / results folder of a variant: the in-band version gets the -ib suffix
proc variant_dir {variant ctrl} {
    variant_short $variant                ;# validates the name
    return [expr {$ctrl eq "ib" ? "$variant-ib" : $variant}]
}

proc ip_name {variant ctrl} {
    return "hash_[variant_short $variant]_$ctrl"
}

proc ip_display_name {variant ctrl} {
    set n [dict get [dict create Hybrid-Test "Hybrid SHA-3/Ascon" Sha-Test "SHA-3" Ascon-Test "Ascon-Hash256"] $variant]
    return [expr {$ctrl eq "ib" ? "$n hash (AXIS, in-band control)" : "$n hash (AXIS + AXI-Lite)"}]
}

proc ip_vlnv {variant ctrl} {
    return "$::IP_VENDOR:$::IP_LIBRARY:[ip_name $variant $ctrl]:$::IP_VERSION"
}
