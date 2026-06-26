#!/usr/bin/env bash
# Activation for the scalehls reproduction env.  usage: source env/scalehls.sh
HLS_REPRO_ROOT="$( cd "$( dirname "${BASH_SOURCE[0]:-$0}" )/.." && pwd )"
export SCALEHLS_ROOT="${HLS_REPRO_ROOT}/scalehls"
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh
conda activate scalehls
export PATH="${SCALEHLS_ROOT}/build/bin:${SCALEHLS_ROOT}/polygeist/build/bin:${PATH}"
export XILINX_HLS=/opt/Xilinx/2025.2/Vitis
echo "[scalehls] python=$(command -v python) scalehls-opt=$(command -v scalehls-opt) cgeist=$(command -v cgeist)"
echo "[scalehls] XILINX_HLS=${XILINX_HLS}"
