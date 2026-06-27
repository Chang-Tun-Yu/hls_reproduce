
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
  float v1[32][48],
  int v2,
  int v3
) {	// L5
  #pragma HLS inline
  for (int v4 = 0; v4 < 8; v4 += 2) {	// L6
    for (int v5 = 0; v5 < 8; v5 += 4) {	// L7
      #pragma HLS pipeline II=1
      float v6 = v0[v4][v5];	// L8
      v1[(v4 + (v2 * 8))][(v5 + (v3 * 8))] = v6;	// L9
      float v7 = v0[v4][(v5 + 1)];	// L10
      v1[(v4 + (v2 * 8))][((v5 + (v3 * 8)) + 1)] = v7;	// L11
      float v8 = v0[v4][(v5 + 2)];	// L12
      v1[(v4 + (v2 * 8))][((v5 + (v3 * 8)) + 2)] = v8;	// L13
      float v9 = v0[v4][(v5 + 3)];	// L14
      v1[(v4 + (v2 * 8))][((v5 + (v3 * 8)) + 3)] = v9;	// L15
      float v10 = v0[(v4 + 1)][v5];	// L16
      v1[((v4 + (v2 * 8)) + 1)][(v5 + (v3 * 8))] = v10;	// L17
      float v11 = v0[(v4 + 1)][(v5 + 1)];	// L18
      v1[((v4 + (v2 * 8)) + 1)][((v5 + (v3 * 8)) + 1)] = v11;	// L19
      float v12 = v0[(v4 + 1)][(v5 + 2)];	// L20
      v1[((v4 + (v2 * 8)) + 1)][((v5 + (v3 * 8)) + 2)] = v12;	// L21
      float v13 = v0[(v4 + 1)][(v5 + 3)];	// L22
      v1[((v4 + (v2 * 8)) + 1)][((v5 + (v3 * 8)) + 3)] = v13;	// L23
    }
  }
}

void forward_node2(
  float v14[8][8],
  float v15[8][8],
  float v16[8][8]
) {	// L28
  #pragma HLS inline
  for (int v17 = 0; v17 < 8; v17 += 2) {	// L29
    for (int v18 = 0; v18 < 8; v18 += 4) {	// L30
      #pragma HLS pipeline II=1
      float v19 = v14[v17][v18];	// L31
      float v20 = v15[v17][v18];	// L32
      float v21 = v19 + v20;	// L33
      v16[v17][v18] = v21;	// L34
      float v22 = v14[v17][(v18 + 1)];	// L35
      float v23 = v15[v17][(v18 + 1)];	// L36
      float v24 = v22 + v23;	// L37
      v16[v17][(v18 + 1)] = v24;	// L38
      float v25 = v14[v17][(v18 + 2)];	// L39
      float v26 = v15[v17][(v18 + 2)];	// L40
      float v27 = v25 + v26;	// L41
      v16[v17][(v18 + 2)] = v27;	// L42
      float v28 = v14[v17][(v18 + 3)];	// L43
      float v29 = v15[v17][(v18 + 3)];	// L44
      float v30 = v28 + v29;	// L45
      v16[v17][(v18 + 3)] = v30;	// L46
      float v31 = v14[(v17 + 1)][v18];	// L47
      float v32 = v15[(v17 + 1)][v18];	// L48
      float v33 = v31 + v32;	// L49
      v16[(v17 + 1)][v18] = v33;	// L50
      float v34 = v14[(v17 + 1)][(v18 + 1)];	// L51
      float v35 = v15[(v17 + 1)][(v18 + 1)];	// L52
      float v36 = v34 + v35;	// L53
      v16[(v17 + 1)][(v18 + 1)] = v36;	// L54
      float v37 = v14[(v17 + 1)][(v18 + 2)];	// L55
      float v38 = v15[(v17 + 1)][(v18 + 2)];	// L56
      float v39 = v37 + v38;	// L57
      v16[(v17 + 1)][(v18 + 2)] = v39;	// L58
      float v40 = v14[(v17 + 1)][(v18 + 3)];	// L59
      float v41 = v15[(v17 + 1)][(v18 + 3)];	// L60
      float v42 = v40 + v41;	// L61
      v16[(v17 + 1)][(v18 + 3)] = v42;	// L62
    }
  }
}

void forward_node3(
  float v43[32][48],
  float v44[8][8],
  int v45,
  int v46
) {	// L67
  #pragma HLS inline
  for (int v47 = 0; v47 < 8; v47 += 2) {	// L68
    for (int v48 = 0; v48 < 8; v48 += 4) {	// L69
      #pragma HLS pipeline II=1
      float v49 = v43[(v47 + (v45 * 8))][(v48 + (v46 * 8))];	// L70
      v44[v47][v48] = v49;	// L71
      float v50 = v43[(v47 + (v45 * 8))][((v48 + (v46 * 8)) + 1)];	// L72
      v44[v47][(v48 + 1)] = v50;	// L73
      float v51 = v43[(v47 + (v45 * 8))][((v48 + (v46 * 8)) + 2)];	// L74
      v44[v47][(v48 + 2)] = v51;	// L75
      float v52 = v43[(v47 + (v45 * 8))][((v48 + (v46 * 8)) + 3)];	// L76
      v44[v47][(v48 + 3)] = v52;	// L77
      float v53 = v43[((v47 + (v45 * 8)) + 1)][(v48 + (v46 * 8))];	// L78
      v44[(v47 + 1)][v48] = v53;	// L79
      float v54 = v43[((v47 + (v45 * 8)) + 1)][((v48 + (v46 * 8)) + 1)];	// L80
      v44[(v47 + 1)][(v48 + 1)] = v54;	// L81
      float v55 = v43[((v47 + (v45 * 8)) + 1)][((v48 + (v46 * 8)) + 2)];	// L82
      v44[(v47 + 1)][(v48 + 2)] = v55;	// L83
      float v56 = v43[((v47 + (v45 * 8)) + 1)][((v48 + (v46 * 8)) + 3)];	// L84
      v44[(v47 + 1)][(v48 + 3)] = v56;	// L85
    }
  }
}

void forward_node4(
  float v57[32][48],
  float v58[8][8],
  int v59,
  int v60
) {	// L90
  #pragma HLS inline
  for (int v61 = 0; v61 < 8; v61 += 2) {	// L91
    for (int v62 = 0; v62 < 8; v62 += 4) {	// L92
      #pragma HLS pipeline II=1
      float v63 = v57[(v61 + (v59 * 8))][(v62 + (v60 * 8))];	// L93
      v58[v61][v62] = v63;	// L94
      float v64 = v57[(v61 + (v59 * 8))][((v62 + (v60 * 8)) + 1)];	// L95
      v58[v61][(v62 + 1)] = v64;	// L96
      float v65 = v57[(v61 + (v59 * 8))][((v62 + (v60 * 8)) + 2)];	// L97
      v58[v61][(v62 + 2)] = v65;	// L98
      float v66 = v57[(v61 + (v59 * 8))][((v62 + (v60 * 8)) + 3)];	// L99
      v58[v61][(v62 + 3)] = v66;	// L100
      float v67 = v57[((v61 + (v59 * 8)) + 1)][(v62 + (v60 * 8))];	// L101
      v58[(v61 + 1)][v62] = v67;	// L102
      float v68 = v57[((v61 + (v59 * 8)) + 1)][((v62 + (v60 * 8)) + 1)];	// L103
      v58[(v61 + 1)][(v62 + 1)] = v68;	// L104
      float v69 = v57[((v61 + (v59 * 8)) + 1)][((v62 + (v60 * 8)) + 2)];	// L105
      v58[(v61 + 1)][(v62 + 2)] = v69;	// L106
      float v70 = v57[((v61 + (v59 * 8)) + 1)][((v62 + (v60 * 8)) + 3)];	// L107
      v58[(v61 + 1)][(v62 + 3)] = v70;	// L108
    }
  }
}

void forward_node0(
  float v71[32][48],
  float v72[32][48],
  float v73[32][48]
) {	// L113
  for (int v74 = 0; v74 < 24; v74 += 1) {	// L114
    #pragma HLS dataflow
    int v75 = (v74 % 6);	// L115
    int v76 = (v74 / 6);	// L116
    float v77[8][8];	// L117
    #pragma HLS array_partition variable=v77 cyclic factor=2 dim=1
    #pragma HLS array_partition variable=v77 cyclic factor=4 dim=2
    #pragma HLS bind_storage variable=v77 type=ram_2p impl=lutram

    float v78[8][8];	// L118
    #pragma HLS array_partition variable=v78 cyclic factor=2 dim=1
    #pragma HLS array_partition variable=v78 cyclic factor=4 dim=2
    #pragma HLS bind_storage variable=v78 type=ram_2p impl=lutram

    float v79[8][8];	// L119
    #pragma HLS array_partition variable=v79 cyclic factor=2 dim=1
    #pragma HLS array_partition variable=v79 cyclic factor=4 dim=2
    #pragma HLS bind_storage variable=v79 type=ram_2p impl=lutram

    forward_node4(v72, v79, v76, v75);	// L120
    forward_node3(v71, v78, v76, v75);	// L121
    forward_node2(v79, v78, v77);	// L122
    forward_node1(v77, v73, v76, v75);	// L123
  }
}

/// This is top function.
void forward(
  float v80[32][48],
  float v81[32][48],
  float v82[32][48]
) {	// L127
  #pragma HLS interface s_axilite port=return bundle=ctrl
  #pragma HLS dataflow

  #pragma HLS interface m_axi offset=slave port=v82 bundle=axi_2

  #pragma HLS interface m_axi offset=slave port=v81 bundle=axi_1

  #pragma HLS interface m_axi offset=slave port=v80 bundle=axi_0

  forward_node0(v81, v80, v82);	// L134
}

