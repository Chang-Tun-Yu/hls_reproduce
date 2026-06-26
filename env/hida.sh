#!/usr/bin/env bash
# Activation for the ScaleHLS-HIDA reproduction env.  usage: source env/hida.sh
HLS_REPRO_ROOT="$( cd "$( dirname "${BASH_SOURCE[0]:-$0}" )/.." && pwd )"
export HIDA_ROOT="${HLS_REPRO_ROOT}/ScaleHLS-HIDA"
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh
conda activate hida
export PATH="${HIDA_ROOT}/build/bin:${HIDA_ROOT}/polygeist/build/bin:${PATH}"
export XILINX_HLS=/opt/Xilinx/2025.2/Vitis
echo "[hida] python=$(command -v python) scalehls-opt=$(command -v scalehls-opt) cgeist=$(command -v cgeist)"
echo "[hida] XILINX_HLS=${XILINX_HLS}"
