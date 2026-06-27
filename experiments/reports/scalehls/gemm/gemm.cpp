
//===------------------------------------------------------------*- C++ -*-===//
//
// Automatically generated file for High-level Synthesis (HLS).
//
//===----------------------------------------------------------------------===//

#include <algorithm>
#include <ap_axi_sdata.h>
#include <ap_fixed.h>
#include <ap_int.h>
#include <hls_math.h>
#include <hls_stream.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

using namespace std;

void forward_node1(
  float v0[2][2],
  float v1[32][64],
  int v2,
  int v3
) {	// L8
  #pragma HLS inline
  #pragma HLS resource variable=v0 core=ram_t2p_bram

  for (int v4 = 0; v4 < 2; v4 += 1) {	// L9
    for (int v5 = 0; v5 < 2; v5 += 1) {	// L10
      #pragma HLS pipeline II=1
      float v6 = v0[v4][v5];	// L11
      v1[(v4 + (v2 * 2))][(v5 + (v3 * 2))] = v6;	// L12
    }
  }
}

void forward_node2(
  float v7[2][2],
  float v8[2][2],
  float v9[2][2],
  float v10[2][2],
  int v11
) {	// L17
  #pragma HLS inline
  #pragma HLS resource variable=v7 core=ram_t2p_bram

  #pragma HLS resource variable=v8 core=ram_t2p_bram

  #pragma HLS resource variable=v9 core=ram_t2p_bram

  #pragma HLS resource variable=v10 core=ram_t2p_bram

  for (int v12 = 0; v12 < 2; v12 += 1) {	// L19
    for (int v13 = 0; v13 < 2; v13 += 1) {	// L20
      for (int v14 = 0; v14 < 2; v14 += 1) {	// L21
        #pragma HLS pipeline II=1
        float v15 = v9[v13][v14];	// L22
        float v16 = v10[v13][v14];	// L23
        float v17 = (v12 == 0) ? v15 : v16;	// L24
        float v18 = ((v12 + (v11 * 2)) == 0) ? (float)0.000000 : v17;	// L25
        float v19 = v7[v13][v12];	// L26
        float v20 = v8[v12][v14];	// L27
        float v21 = v19 * v20;	// L28
        float v22 = v18 + v21;	// L29
        v10[v13][v14] = v22;	// L30
      }
    }
  }
}

void forward_node3(
  float v23[48][64],
  float v24[2][2],
  int v25,
  int v26
) {	// L36
  #pragma HLS inline
  #pragma HLS resource variable=v24 core=ram_t2p_bram

  for (int v27 = 0; v27 < 2; v27 += 1) {	// L37
    for (int v28 = 0; v28 < 2; v28 += 1) {	// L38
      #pragma HLS pipeline II=1
      float v29 = v23[(v27 + (v25 * 2))][(v28 + (v26 * 2))];	// L39
      v24[v27][v28] = v29;	// L40
    }
  }
}

void forward_node4(
  float v30[32][48],
  float v31[2][2],
  int v32,
  int v33
) {	// L45
  #pragma HLS inline
  #pragma HLS resource variable=v31 core=ram_t2p_bram

  for (int v34 = 0; v34 < 2; v34 += 1) {	// L46
    for (int v35 = 0; v35 < 2; v35 += 1) {	// L47
      #pragma HLS pipeline II=1
      float v36 = v30[(v34 + (v32 * 2))][(v35 + (v33 * 2))];	// L48
      v31[v34][v35] = v36;	// L49
    }
  }
}

void forward_node5(
  float v37[32][64],
  float v38[2][2],
  int v39,
  int v40
) {	// L54
  #pragma HLS inline
  #pragma HLS resource variable=v38 core=ram_t2p_bram

  for (int v41 = 0; v41 < 2; v41 += 1) {	// L55
    for (int v42 = 0; v42 < 2; v42 += 1) {	// L56
      #pragma HLS pipeline II=1
      float v43 = v37[(v41 + (v39 * 2))][(v42 + (v40 * 2))];	// L57
      v38[v41][v42] = v43;	// L58
    }
  }
}

void forward_node0(
  float v44[32][48],
  float v45[48][64],
  float v46[32][64],
  float v47[32][64]
) {	// L63
  for (int v48 = 0; v48 < 12288; v48 += 1) {	// L64
    #pragma HLS dataflow
    int v49 = (v48 % 32);	// L65
    int v50 = ((v48 / 32) % 16);	// L66
    int v51 = ((v48 / 32) / 16);	// L67
    float v52[2][2];	// L68
    #pragma HLS resource variable=v52 core=ram_t2p_bram

    float v53[2][2];	// L69
    #pragma HLS resource variable=v53 core=ram_t2p_bram

    float v54[2][2];	// L70
    #pragma HLS resource variable=v54 core=ram_t2p_bram

    forward_node5(v46, v54, v50, v49);	// L71
    forward_node4(v44, v53, v50, v51);	// L72
    forward_node3(v45, v52, v51, v49);	// L73
    float v55[2][2];	// L74
    #pragma HLS resource variable=v55 core=ram_t2p_bram

    forward_node2(v53, v52, v54, v55, v51);	// L75
    forward_node1(v55, v47, v50, v49);	// L76
  }
}

/// This is top function.
void forward(
  float v56[32][48],
  float v57[48][64],
  float v58[32][64],
  float v59[32][64]
) {	// L80
  #pragma HLS interface s_axilite port=return bundle=ctrl
  #pragma HLS dataflow

  #pragma HLS interface ap_memory port=v59
  #pragma HLS stable variable=v59

  #pragma HLS interface ap_memory port=v58
  #pragma HLS stable variable=v58

  #pragma HLS interface ap_memory port=v57
  #pragma HLS stable variable=v57

  #pragma HLS interface ap_memory port=v56
  #pragma HLS stable variable=v56

  forward_node0(v56, v57, v58, v59);	// L89
}

