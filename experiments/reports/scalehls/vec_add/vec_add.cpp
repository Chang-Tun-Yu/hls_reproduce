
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
  float v1[32][48],
  int v2,
  int v3
) {	// L5
  #pragma HLS inline
  #pragma HLS resource variable=v0 core=ram_t2p_bram

  for (int v4 = 0; v4 < 2; v4 += 1) {	// L6
    for (int v5 = 0; v5 < 2; v5 += 1) {	// L7
      #pragma HLS pipeline II=1
      float v6 = v0[v4][v5];	// L8
      v1[(v4 + (v2 * 2))][(v5 + (v3 * 2))] = v6;	// L9
    }
  }
}

void forward_node2(
  float v7[2][2],
  float v8[2][2],
  float v9[2][2]
) {	// L14
  #pragma HLS inline
  #pragma HLS resource variable=v7 core=ram_t2p_bram

  #pragma HLS resource variable=v8 core=ram_t2p_bram

  #pragma HLS resource variable=v9 core=ram_t2p_bram

  for (int v10 = 0; v10 < 2; v10 += 1) {	// L15
    for (int v11 = 0; v11 < 2; v11 += 1) {	// L16
      #pragma HLS pipeline II=1
      float v12 = v7[v10][v11];	// L17
      float v13 = v8[v10][v11];	// L18
      float v14 = v12 + v13;	// L19
      v9[v10][v11] = v14;	// L20
    }
  }
}

void forward_node3(
  float v15[32][48],
  float v16[2][2],
  int v17,
  int v18
) {	// L25
  #pragma HLS inline
  #pragma HLS resource variable=v16 core=ram_t2p_bram

  for (int v19 = 0; v19 < 2; v19 += 1) {	// L26
    for (int v20 = 0; v20 < 2; v20 += 1) {	// L27
      #pragma HLS pipeline II=1
      float v21 = v15[(v19 + (v17 * 2))][(v20 + (v18 * 2))];	// L28
      v16[v19][v20] = v21;	// L29
    }
  }
}

void forward_node4(
  float v22[32][48],
  float v23[2][2],
  int v24,
  int v25
) {	// L34
  #pragma HLS inline
  #pragma HLS resource variable=v23 core=ram_t2p_bram

  for (int v26 = 0; v26 < 2; v26 += 1) {	// L35
    for (int v27 = 0; v27 < 2; v27 += 1) {	// L36
      #pragma HLS pipeline II=1
      float v28 = v22[(v26 + (v24 * 2))][(v27 + (v25 * 2))];	// L37
      v23[v26][v27] = v28;	// L38
    }
  }
}

void forward_node0(
  float v29[32][48],
  float v30[32][48],
  float v31[32][48]
) {	// L43
  for (int v32 = 0; v32 < 384; v32 += 1) {	// L44
    #pragma HLS dataflow
    int v33 = (v32 % 24);	// L45
    int v34 = (v32 / 24);	// L46
    float v35[2][2];	// L47
    #pragma HLS resource variable=v35 core=ram_t2p_bram

    float v36[2][2];	// L48
    #pragma HLS resource variable=v36 core=ram_t2p_bram

    float v37[2][2];	// L49
    #pragma HLS resource variable=v37 core=ram_t2p_bram

    forward_node4(v30, v37, v34, v33);	// L50
    forward_node3(v29, v36, v34, v33);	// L51
    forward_node2(v37, v36, v35);	// L52
    forward_node1(v35, v31, v34, v33);	// L53
  }
}

/// This is top function.
void forward(
  float v38[32][48],
  float v39[32][48],
  float v40[32][48]
) {	// L57
  #pragma HLS interface s_axilite port=return bundle=ctrl
  #pragma HLS dataflow

  #pragma HLS interface ap_memory port=v40
  #pragma HLS stable variable=v40

  #pragma HLS interface ap_memory port=v39
  #pragma HLS stable variable=v39

  #pragma HLS interface ap_memory port=v38
  #pragma HLS stable variable=v38

  forward_node0(v39, v38, v40);	// L64
}

