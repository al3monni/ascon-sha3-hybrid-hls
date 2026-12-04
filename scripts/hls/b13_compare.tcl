# =============================================================================
# b13_compare.tcl - B-13 (LOG-017): one table for the optimization steps of a variant
# Location : <repo>/scripts/hls/b13_compare.tcl
# Usage    : vitis-run --mode hls --tcl scripts/hls/b13_compare.tcl   (or plain tclsh)
#            run by run_b13.bat at the end; no tool is run, results only
# Environment: CMP_DESIGNS (default "b04 b13-s1 b13-s2 b13-s3 b13-s4"),
#              VARIANT (default Hybrid-Test), CTRL (default ib),
#              CMP_TAG (default b13) [OPT] B-15: name of the table (b13, b15, ...)
#
# Inputs, per design D (T_HLS = 10 ns, the RTL of every step):
#   results/hls/<D>/summary.csv              csynth estimates, OOC @ 10 ns (collect.tcl)
#   results/hls/<D>/<VDIR>/T_10/csynth.rpt   II of fsm_loop (B-13 designs only)
#   results/fmax/<D>/<VDIR>/tp_sweep.csv     Fmax, area at Fmax, C_blk, TP, TP/kLUT (tp_analysis.tcl)
#
# Output : results/fmax/<TAG>_compare_<VDIR>.txt   readable table
#          results/fmax/<TAG>_compare_<VDIR>.csv   same values
#          ([WAS] always b13_compare_*: a B-15 run would overwrite the table of LOG-017)
#
# Column prefixes, as in collect.tcl - never mix them up in the thesis:
#   csyn_  Vitis HLS csynth ESTIMATE      everything else: Vivado OOC post-route + cosim cycles
# =============================================================================

if {![info exists ::env(CTRL)] || $::env(CTRL) eq ""} { set ::env(CTRL) ib }
source [file join [file dirname [file normalize [info script]]] common.tcl]

set VARIANT [env_or VARIANT Hybrid-Test]
set VDIR    [variant_dir $VARIANT $CTRL]
set DESIGNS [env_or CMP_DESIGNS "b04 b13-s1 b13-s2 b13-s3 b13-s4"]
set OUTDIR  [file join $ROOT results fmax]
set TAG     [env_or CMP_TAG b13]
file mkdir $OUTDIR

proc rd {path} {
    if {![file exists $path]} { return "" }
    set fh [open $path r]; set t [read $fh]; close $fh
    return $t
}

# csv -> list of dicts (header = keys)
proc csv_rows {path} {
    set lines [split [string trim [rd $path]] "\n"]
    if {[llength $lines] < 2} { return {} }
    set hdr [split [string trim [lindex $lines 0]] ,]
    set out {}
    foreach line [lrange $lines 1 end] {
        set v [split [string trim $line] ,]
        if {[llength $v] != [llength $hdr]} { continue }
        set d [dict create]
        foreach k $hdr x $v { dict set d $k $x }
        lappend out $d
    }
    return $out
}

proc get {d k} { if {[dict exists $d $k] && [dict get $d $k] ne ""} { return [dict get $d $k] }; return NA }

# II and "Pipelined" of fsm_loop in the csynth report (columns of the Performance table:
# name | type | slack | latency cycles | latency ns | iteration latency | interval | trip count | pipelined)
proc fsm_ii {rpt} {
    foreach line [split [rd $rpt] "\n"] {
        if {[regexp {^\s*\|\s*o\s+fsm_loop\s*\|} $line]} {
            set c [lmap x [split $line |] {string trim $x}]
            return [list [lindex $c 7] [lindex $c 9]]
        }
    }
    return {NA NA}
}

set algos {}
set rows {}
foreach D $DESIGNS {
    set r [dict create design $D]
    # summary.csv (row of this variant at 10 ns)
    foreach s [csv_rows [file join $ROOT results hls $D summary.csv]] {
        if {[get $s variant] eq $VDIR && [get $s T_hls_ns] == 10} {
            foreach k {csim cosim csyn_fmax_est_MHz csyn_LUT csyn_FF f_impl_MHz} { dict set r $k [get $s $k] }
        }
    }
    lassign [fsm_ii [file join $ROOT results hls $D $VDIR T_10 csynth.rpt]] ii pip
    dict set r fsm_II $ii
    dict set r fsm_pipelined $pip
    # tp_sweep.csv (row T_10)
    foreach t [csv_rows [file join $OUTDIR $D $VDIR tp_sweep.csv]] {
        if {[get $t T_hls_ns] == 10} {
            dict for {k v} $t {
                if {$k ni {T_hls_ns rank reference fmax_stop}} { dict set r $k $v }
                if {[regexp {^c_blk_(.+)$} $k -> a] && $a ni $algos} { lappend algos $a }
            }
        }
    }
    lappend rows $r
}

# --- csv ---
set cols {design csim cosim fsm_II fsm_pipelined csyn_fmax_est_MHz csyn_LUT csyn_FF f_impl_MHz fmax_MHz LUT FF DSP BRAM}
foreach a $algos { lappend cols c_blk_$a tp_${a}_Mbps tpa_${a}_Mbps_kLUT }
lappend cols score_geomean_tpa
set fh [open [file join $OUTDIR ${TAG}_compare_$VDIR.csv] w]
puts $fh [join $cols ,]
foreach r $rows { puts $fh [join [lmap c $cols {get $r $c}] ,] }
close $fh

# --- readable table ---
set fh [open [file join $OUTDIR ${TAG}_compare_$VDIR.txt] w]
puts $fh "[string toupper $TAG] - $VDIR, T_HLS = 10 ns, every RTL at its own Fmax (Vivado OOC post-route)"
puts $fh "generated: [clock format [clock seconds] -format {%Y-%m-%d %H:%M}]"
puts $fh ""
# [WAS] if {$TAG eq "b15"}   [OPT] B-15b: tags b15 and b15b
if {[string match b15* $TAG]} {
    puts $fh "Designs: b13-s2 = B-13 step 2 (LOG-017, the reference), b15 = b13-s2 + B-15 control"
    puts $fh "         (exact widths, lane bit masks, flags, registered non-blocking output),"
    puts $fh "         b15-a2 = b15 + Ascon 2 rounds/cycle on rows 0 and 1 of the chi (LOG-020)."
    if {$TAG eq "b15b"} {
        puts $fh "         b15b = b15 with the rate buffer bookkept by 5-bit indices (indexed write,"
        puts $fh "         k < w) instead of lane bit masks (LOG-020, B-15b)."
    }
} else {
    puts $fh "Steps: s1 = 1 round/cycle + shared chi + rate buffer, s2 = + overlap load/permutation,"
    puts $fh "       s3 = + precomputed Ascon initial state, s4 = + absorb XOR fused into round 0."
}
puts $fh "b04 = previous design (rolled rounds, LOG-016)."
puts $fh ""
puts $fh "1) Checks and HLS estimates (csyn_ = Vitis HLS ESTIMATE, not to be reported as area)"
puts $fh [format "%-8s %-5s %-5s %-6s %-9s %-10s %-9s %-9s %-10s" design csim cosim fsm_II pipelined csyn_f_MHz csyn_LUT csyn_FF f@10ns_MHz]
foreach r $rows {
    puts $fh [format "%-8s %-5s %-5s %-6s %-9s %-10s %-9s %-9s %-10s" [get $r design] [get $r csim] [get $r cosim] \
        [get $r fsm_II] [get $r fsm_pipelined] [get $r csyn_fmax_est_MHz] [get $r csyn_LUT] [get $r csyn_FF] [get $r f_impl_MHz]]
}
puts $fh ""
puts $fh "2) Post-route at Fmax + cosim cycles per block (steady state, main.cpp TP_CFG)"
set hdr [format "%-8s %-6s %-6s %-6s" design Fmax LUT FF]
foreach a $algos { append hdr [format " | %-28s" "$a: C_blk TP_Mbps TP/kLUT"] }
append hdr " | score"
puts $fh $hdr
foreach r $rows {
    set line [format "%-8s %-6s %-6s %-6s" [get $r design] [get $r fmax_MHz] [get $r LUT] [get $r FF]]
    foreach a $algos {
        append line [format " | %-28s" "[get $r c_blk_$a] [get $r tp_${a}_Mbps] [get $r tpa_${a}_Mbps_kLUT]"]
    }
    append line " | [get $r score_geomean_tpa]"
    puts $fh $line
}
puts $fh ""
puts $fh "Expected C_blk from the csim of the FSM (cycles per block, SHA3-256 / SHA3-512 / Ascon):"
if {[string match b15* $TAG]} {
    puts $fh "  b13-s2 25 / 25 / 13   b15 25 / 25 / 13   b15-a2 25 / 25 / 7   b15b 25 / 25 / 13"
} else {
    puts $fh "  s1 42 / 34 / 14   s2 25 / 25 / 13   s3 25 / 25 / 13   s4 24 / 24 / 12"
}
puts $fh "fsm_II must be 1 in every B-13 / B-15 design: II = 2 would double every cycle count."
puts $fh "score = geometric mean of TP/kLUT over the algorithms (tp_analysis.tcl)."
close $fh

puts [rd [file join $OUTDIR ${TAG}_compare_$VDIR.txt]]
exit
