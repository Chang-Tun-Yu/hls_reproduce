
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
#include <hls_vector.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

using namespace std;

void forward_node1(
  float v0[8][8],
  float v1[32][64],
  int v2,
  int v3
) {	// L8
  #pragma HLS inline
  for (int v4 = 0; v4 < 8; v4 += 1) {	// L9
    for (int v5 = 0; v5 < 8; v5 += 1) {	// L10
      #pragma HLS pipeline II=1
      float v6 = v0[v4][v5];	// L11
      v1[(v4 + (v2 * 8))][(v5 + (v3 * 8))] = v6;	// L12
    }
  }
}

void forward_node2(
  float v7[8][8],
  float v8[8][8],
  float v9[8][8],
  float v10[8][8],
  int v11
) {	// L17
  #pragma HLS inline
  for (int v12 = 0; v12 < 8; v12 += 1) {	// L19
    for (int v13 = 0; v13 < 8; v13 += 2) {	// L20
      for (int v14 = 0; v14 < 8; v14 += 4) {	// L21
        #pragma HLS pipeline II=1
        float v15 = v9[v13][v14];	// L22
        float v16 = v10[v13][v14];	// L23
        float v17 = (v12 == 0) ? v15 : v16;	// L24
        float v18 = ((v12 + (v11 * 8)) == 0) ? (float)0.000000 : v17;	// L25
        float v19 = v7[v13][v12];	// L26
        float v20 = v8[v12][v14];	// L27
        float v21 = v19 * v20;	// L28
        float v22 = v18 + v21;	// L29
        v10[v13][v14] = v22;	// L30
        float v23 = v9[v13][(v14 + 1)];	// L31
        float v24 = v10[v13][(v14 + 1)];	// L32
        float v25 = (v12 == 0) ? v23 : v24;	// L33
        float v26 = ((v12 + (v11 * 8)) == 0) ? (float)0.000000 : v25;	// L34
        float v27 = v8[v12][(v14 + 1)];	// L35
        float v28 = v19 * v27;	// L36
        float v29 = v26 + v28;	// L37
        v10[v13][(v14 + 1)] = v29;	// L38
        float v30 = v9[v13][(v14 + 2)];	// L39
        float v31 = v10[v13][(v14 + 2)];	// L40
        float v32 = (v12 == 0) ? v30 : v31;	// L41
        float v33 = ((v12 + (v11 * 8)) == 0) ? (float)0.000000 : v32;	// L42
        float v34 = v8[v12][(v14 + 2)];	// L43
        float v35 = v19 * v34;	// L44
        float v36 = v33 + v35;	// L45
        v10[v13][(v14 + 2)] = v36;	// L46
        float v37 = v9[v13][(v14 + 3)];	// L47
        float v38 = v10[v13][(v14 + 3)];	// L48
        float v39 = (v12 == 0) ? v37 : v38;	// L49
        float v40 = ((v12 + (v11 * 8)) == 0) ? (float)0.000000 : v39;	// L50
        float v41 = v8[v12][(v14 + 3)];	// L51
        float v42 = v19 * v41;	// L52
        float v43 = v40 + v42;	// L53
        v10[v13][(v14 + 3)] = v43;	// L54
        float v44 = v9[(v13 + 1)][v14];	// L55
        float v45 = v10[(v13 + 1)][v14];	// L56
        float v46 = (v12 == 0) ? v44 : v45;	// L57
        float v47 = ((v12 + (v11 * 8)) == 0) ? (float)0.000000 : v46;	// L58
        float v48 = v7[(v13 + 1)][v12];	// L59
        float v49 = v48 * v20;	// L60
        float v50 = v47 + v49;	// L61
        v10[(v13 + 1)][v14] = v50;	// L62
        float v51 = v9[(v13 + 1)][(v14 + 1)];	// L63
        float v52 = v10[(v13 + 1)][(v14 + 1)];	// L64
        float v53 = (v12 == 0) ? v51 : v52;	// L65
        float v54 = ((v12 + (v11 * 8)) == 0) ? (float)0.000000 : v53;	// L66
        float v55 = v48 * v27;	// L67
        float v56 = v54 + v55;	// L68
        v10[(v13 + 1)][(v14 + 1)] = v56;	// L69
        float v57 = v9[(v13 + 1)][(v14 + 2)];	// L70
        float v58 = v10[(v13 + 1)][(v14 + 2)];	// L71
        float v59 = (v12 == 0) ? v57 : v58;	// L72
        float v60 = ((v12 + (v11 * 8)) == 0) ? (float)0.000000 : v59;	// L73
        float v61 = v48 * v34;	// L74
        float v62 = v60 + v61;	// L75
        v10[(v13 + 1)][(v14 + 2)] = v62;	// L76
        float v63 = v9[(v13 + 1)][(v14 + 3)];	// L77
        float v64 = v10[(v13 + 1)][(v14 + 3)];	// L78
        float v65 = (v12 == 0) ? v63 : v64;	// L79
        float v66 = ((v12 + (v11 * 8)) == 0) ? (float)0.000000 : v65;	// L80
        float v67 = v48 * v41;	// L81
        float v68 = v66 + v67;	// L82
        v10[(v13 + 1)][(v14 + 3)] = v68;	// L83
      }
    }
  }
}

void forward_node3(
  float v69[48][64],
  float v70[8][8],
  int v71,
  int v72
) {	// L89
  #pragma HLS inline
  for (int v73 = 0; v73 < 8; v73 += 1) {	// L90
    for (int v74 = 0; v74 < 8; v74 += 1) {	// L91
      #pragma HLS pipeline II=1
      float v75 = v69[(v73 + (v71 * 8))][(v74 + (v72 * 8))];	// L92
      v70[v73][v74] = v75;	// L93
    }
  }
}

void forward_node4(
  float v76[32][48],
  float v77[8][8],
  int v78,
  int v79
) {	// L98
  #pragma HLS inline
  for (int v80 = 0; v80 < 8; v80 += 1) {	// L99
    for (int v81 = 0; v81 < 8; v81 += 1) {	// L100
      #pragma HLS pipeline II=1
      float v82 = v76[(v80 + (v78 * 8))][(v81 + (v79 * 8))];	// L101
      v77[v80][v81] = v82;	// L102
    }
  }
}

void forward_node5(
  float v83[32][64],
  float v84[8][8],
  int v85,
  int v86
) {	// L107
  #pragma HLS inline
  for (int v87 = 0; v87 < 8; v87 += 1) {	// L108
    for (int v88 = 0; v88 < 8; v88 += 1) {	// L109
      #pragma HLS pipeline II=1
      float v89 = v83[(v87 + (v85 * 8))][(v88 + (v86 * 8))];	// L110
      v84[v87][v88] = v89;	// L111
    }
  }
}

void forward_node0(
  float v90[32][48],
  float v91[48][64],
  float v92[32][64],
  float v93[32][64]
) {	// L116
  for (int v94 = 0; v94 < 192; v94 += 1) {	// L117
    #pragma HLS dataflow
    int v95 = (v94 % 8);	// L118
    int v96 = ((v94 / 8) % 4);	// L119
    int v97 = ((v94 / 8) / 4);	// L120
    float v98[8][8];	// L121
    #pragma HLS array_partition variable=v98 cyclic factor=4 dim=2
    #pragma HLS bind_storage variable=v98 type=ram_2p impl=lutram

    float v99[8][8];	// L122
    #pragma HLS array_partition variable=v99 cyclic factor=2 dim=1
    #pragma HLS bind_storage variable=v99 type=ram_2p impl=lutram

    float v100[8][8];	// L123
    #pragma HLS array_partition variable=v100 cyclic factor=2 dim=1
    #pragma HLS array_partition variable=v100 cyclic factor=4 dim=2
    #pragma HLS bind_storage variable=v100 type=ram_2p impl=lutram

    forward_node5(v92, v100, v96, v95);	// L124
    forward_node4(v90, v99, v96, v97);	// L125
    forward_node3(v91, v98, v97, v95);	// L126
    float v101[8][8];	// L127
    #pragma HLS array_partition variable=v101 cyclic factor=2 dim=1
    #pragma HLS array_partition variable=v101 cyclic factor=4 dim=2
    #pragma HLS bind_storage variable=v101 type=ram_2p impl=lutram

    forward_node2(v99, v98, v100, v101, v97);	// L128
    forward_node1(v101, v93, v96, v95);	// L129
  }
}

/// This is top function.
void forward(
  float v102[32][48],
  float v103[48][64],
  float v104[32][64],
  float v105[32][64]
) {	// L133
  #pragma HLS interface s_axilite port=return bundle=ctrl
  #pragma HLS dataflow

  #pragma HLS interface m_axi offset=slave port=v105 bundle=axi_3

  #pragma HLS interface m_axi offset=slave port=v104 bundle=axi_2

  #pragma HLS interface m_axi offset=slave port=v103 bundle=axi_1

  #pragma HLS interface m_axi offset=slave port=v102 bundle=axi_0

  forward_node0(v102, v103, v104, v105);	// L142
}

