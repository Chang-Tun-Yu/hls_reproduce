what i want you to do is to run the pytorch to hls of my kernel that define in ~/research/evolve_agents/benchmarks/fpga_sim/pytorch_step_correctness  the initial_program.py is the pytorch input and I need to get the hls result (resource util, cycle, timing). the evaluation logic is in evaluation.py.

Specifically, i need these step
1. Create folders
toplevel
  stream_hls_experiment    
    src/ : same as the kernel define in above
    reports/: copied useful reports from build_artifact/
    builded_artifact/: the copied of build from Stream-HLS/
    scripts/: bash script that allow me to run experiment (build artifact)

under there three folder, we will have folder named with the submodule name

2. you need to create things inside the above folder to make the kernel from pytorch to hls. it will be something like
 (1) run hls csim and syn use the framework in Stream-HLS/. If error is coming from incorrect pytorch format. You can change pytorch code but keep it functionally identical.
 (2) copy the builded_artifact/
 (3) copy the useful info to reports/
these (1)->(3) should be ochistrate by the scripts/
The mindset here is I want to evaluate how good does the Stream-HLS handle our kernel so I want to run in Stream-HLS/ as many as possible. So we only paste the src to Stream-HLS/ in the beginning and copy artifact from Stream-HLS/ in the end. The  pytorch to hls should all be done in Stream-HLS/
