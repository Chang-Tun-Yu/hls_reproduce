# Generic vitis-run HLS driver. Params come from HLS_* env vars (vitis-run
# cannot pass Tcl argv). Driven by run_hls.sh.
#   HLS_KERNEL    -> src/<kernel>.cpp                 (required)
#   HLS_TASK      csim|syn|cosim|toCosim|all|pnr      (default: syn)
#   HLS_TOP       top function                         (default: forward)
#   HLS_PART      FPGA part                            (default: xcvu47p-fsvh2892-2-e)
#   HLS_PERIOD_NS clock period ns                      (default: 4.0)
#   HLS_SRC_DIR   dir holding src/                     (required)
proc env_req {name} {
    if {![info exists ::env($name)] || [string length $::env($name)] == 0} {
        puts "ERROR: missing env var $name"; exit 1
    }
    return $::env($name)
}
proc env_def {name default} {
    if {![info exists ::env($name)] || [string length $::env($name)] == 0} { return $default }
    return $::env($name)
}
set kernel  [env_req HLS_KERNEL]
set task    [env_def HLS_TASK      syn]
set top     [env_def HLS_TOP       forward]
set part    [env_def HLS_PART      xcvu47p-fsvh2892-2-e]
set period  [env_def HLS_PERIOD_NS 4.0]
set src_dir [env_req HLS_SRC_DIR]
# Flow target: 'vivado' = classic HLS IP flow (default; what scalehls/HIDA + allo need).
# 'vitis' = Vitis kernel mode, which requires all s_axilite ports in ONE bundle — scalehls/HIDA
# emit multiple bundles (ctrl + control) and fail csynth under it. Override via HLS_FLOW.
set flow    [env_def HLS_FLOW      vivado]
cd $src_dir
puts "== HLS: kernel=$kernel task=$task top=$top part=$part period=${period}ns =="
open_project -reset hls_$kernel
set_top $top
add_files [file normalize $src_dir/src/$kernel.cpp] -cflags "-std=c++14 -I$src_dir/src"
if {$task in {csim csimsyn cosim toCosim all}} {
    add_files -tb [file normalize $src_dir/src/${kernel}_tb.cpp] -cflags "-std=c++14 -I$src_dir/src"
}
open_solution -reset -flow_target $flow solution1
set_part $part
create_clock -period $period -name ap_clk
config_compile -unsafe_math_optimizations
if {$task eq "csim"} {
    csim_design
} elseif {$task eq "syn"} {
    csynth_design
} elseif {$task eq "csimsyn"} {
    csim_design; csynth_design
} elseif {$task eq "cosim"} {
    csynth_design; cosim_design
} elseif {$task eq "toCosim"} {
    csim_design; csynth_design; cosim_design
} elseif {$task eq "all"} {
    csim_design; csynth_design; cosim_design; export_design -flow impl; get_clock_period -name ap_clk -ns
} elseif {$task eq "pnr"} {
    csynth_design; export_design -flow impl; get_clock_period -name ap_clk -ns
} else {
    puts "ERROR: invalid HLS_TASK '$task'"; exit 1
}
close_project
puts "== HLS done: $kernel ($task) =="
exit 0
