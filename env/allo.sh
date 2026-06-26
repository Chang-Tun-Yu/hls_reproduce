#!/usr/bin/env bash
# Activation for the allo reproduction env.  usage: source env/allo.sh
HLS_REPRO_ROOT="$( cd "$( dirname "${BASH_SOURCE[0]:-$0}" )/.." && pwd )"
export ALLO_ROOT="${HLS_REPRO_ROOT}/allo"
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh
conda activate allo
export LLVM_BUILD_DIR="${HOME}/install/allo-llvm-project/build"
export PATH="${LLVM_BUILD_DIR}/bin:${PATH}"
export XILINX_HLS=/opt/Xilinx/2025.2/Vitis
export GRB_LICENSE_FILE="${GRB_LICENSE_FILE:-$HOME/secret/gurobi.lic}"   # WLS license from Phase 0d
echo "[allo] python=$(command -v python)"
python -c "import allo; print('[allo] allo:', allo.__file__)"
echo "[allo] LLVM_BUILD_DIR=${LLVM_BUILD_DIR}"
echo "[allo] XILINX_HLS=${XILINX_HLS}  GRB_LICENSE_FILE=${GRB_LICENSE_FILE}"
