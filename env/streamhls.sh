#!/usr/bin/env bash
# Activation script for the Stream-HLS reproduction environment.
#   usage:  source env/streamhls.sh
# Kept OUTSIDE the Stream-HLS submodule so the repo stays pristine.
#
# Sets up, in this order of PATH precedence (highest first):
#   1. Stream-HLS tools   (streamhls-opt, streamhls-translate)
#   2. AMPL + Gurobi      (ampl binary that Stream-HLS shells out to)
#   3. conda 'streamhls'  (Python 3.11 + torch + torch-mlir)
# plus XILINX_HLS for csim header compiles against Vitis 2025.2.

# --- repo locations -------------------------------------------------------
HLS_REPRO_ROOT="$( cd "$( dirname "${BASH_SOURCE[0]:-$0}" )/.." && pwd )"
export STREAMHLS_ROOT="${HLS_REPRO_ROOT}/Stream-HLS"
export LLVM_PRJ_PATH="${HOME}/install/llvm-project"   # external manual LLVM-18.1.2 build

# --- conda env: streamhls (Python 3.11) -----------------------------------
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh
conda activate streamhls

# --- AMPL + Gurobi (installed in the dedicated 'ampl' conda env) -----------
_AMPL_PREFIX=/home/ubuntu/miniconda3/envs/ampl
_AMPL_BASE="${_AMPL_PREFIX}/lib/python3.11/site-packages/ampl_module_base/bin"
_AMPL_GRB="${_AMPL_PREFIX}/lib/python3.11/site-packages/ampl_module_gurobi/bin"
export PATH="${_AMPL_BASE}:${_AMPL_GRB}:${PATH}"

# --- Stream-HLS tools (built by build-streamhls.sh) -----------------------
export PATH="${STREAMHLS_ROOT}/build/bin:${PATH}"

# --- Vitis HLS 2025.2 headers (for csim g++ -I${XILINX_HLS}/include) -------
export XILINX_HLS=/opt/Xilinx/2025.2/Vitis

# For full Vitis HLS *synthesis* later, also source Vitis settings to get the
# vitis_hls binary on PATH (uncomment when running synthesis):
#   source /opt/Xilinx/2025.2/Vitis/settings64.sh

echo "[streamhls] env ready:"
echo "  python : $(command -v python)"
echo "  ampl   : $(command -v ampl)"
echo "  XILINX_HLS = ${XILINX_HLS}"
echo "  LLVM_PRJ_PATH = ${LLVM_PRJ_PATH}"
if [ -x "${STREAMHLS_ROOT}/build/bin/streamhls-opt" ]; then
  echo "  streamhls-opt : $(command -v streamhls-opt)"
else
  echo "  streamhls-opt : (not built yet)"
fi
