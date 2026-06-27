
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
  float v1[4][8],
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
  float v8[4],
  float v9[4][4],
  float v10[4][8],
  float v11[2][2],
  int v12,
  int v13,
  int v14
) {	// L17
  #pragma HLS inline
  #pragma HLS resource variable=v7 core=ram_t2p_bram

  #pragma HLS resource variable=v8 core=ram_t2p_bram

  #pragma HLS resource variable=v9 core=ram_t2p_bram

  #pragma HLS resource variable=v10 core=ram_t2p_bram

  #pragma HLS resource variable=v11 core=ram_t2p_bram

  for (int v15 = 0; v15 < 2; v15 += 1) {	// L18
    for (int v16 = 0; v16 < 2; v16 += 1) {	// L19
      for (int v17 = 0; v17 < 2; v17 += 1) {	// L20
        #pragma HLS pipeline II=1
        float v18 = v9[(v16 + (v13 * 2))][(v15 + (v14 * 2))];	// L21
        float v19 = v7[v15][v17];	// L22
        float v20 = v10[(v16 + (v13 * 2))][(v17 + (v12 * 2))];	// L23
        float v21 = v18 * v19;	// L24
        float v22 = v20 + v21;	// L25
        v10[(v16 + (v13 * 2))][(v17 + (v12 * 2))] = v22;	// L26
        float v23 = v8[(v16 + (v13 * 2))];	// L27
        float v24 = v22 / v23;	// L28
        if ((((-v15) + (v14 * -2)) + 3) == 0) {	// L29
          v11[v16][v17] = v24;	// L30
        }
      }
    }
  }
}

void forward_node3(
  float v25[4][8],
  float v26[2][2],
  int v27,
  int v28
) {	// L37
  #pragma HLS inline
  #pragma HLS resource variable=v26 core=ram_t2p_bram

  for (int v29 = 0; v29 < 2; v29 += 1) {	// L38
    for (int v30 = 0; v30 < 2; v30 += 1) {	// L39
      #pragma HLS pipeline II=1
      float v31 = v25[(v29 + (v27 * 2))][(v30 + (v28 * 2))];	// L40
      v26[v29][v30] = v31;	// L41
    }
  }
}

void forward_node0(
  float v32[4],
  float v33[4][4],
  float v34[4][8],
  float v35[4][8]
) {	// L46
  #pragma HLS resource variable=v32 core=ram_t2p_bram

  #pragma HLS resource variable=v33 core=ram_t2p_bram

  float v36[4][8];	// L47
  #pragma HLS resource variable=v36 core=ram_t2p_bram

  for (int v37 = 0; v37 < 16; v37 += 1) {	// L48
    #pragma HLS dataflow
    int v38 = (v37 % 4);	// L49
    int v39 = ((v37 / 4) % 2);	// L50
    int v40 = ((v37 / 4) / 2);	// L51
    float v41[2][2];	// L52
    #pragma HLS resource variable=v41 core=ram_t2p_bram

    float v42[2][2];	// L53
    #pragma HLS resource variable=v42 core=ram_t2p_bram

    forward_node3(v34, v42, v40, v38);	// L54
    forward_node2(v42, v32, v33, v36, v41, v38, v39, v40);	// L55
    forward_node1(v41, v35, v39, v38);	// L56
  }
}

void forward_node4(
  float v43[4][4],
  float v44[4]
) {	// L60
  #pragma HLS inline
  #pragma HLS resource variable=v43 core=ram_t2p_bram

  #pragma HLS resource variable=v44 core=ram_t2p_bram

  for (int v45 = 0; v45 < 2; v45 += 1) {	// L61
    for (int v46 = 0; v46 < 2; v46 += 1) {	// L62
      for (int v47 = 0; v47 < 2; v47 += 1) {	// L63
        for (int v48 = 0; v48 < 2; v48 += 1) {	// L64
          #pragma HLS pipeline II=1
          float v49 = v43[(v48 + (v46 * 2))][(v47 + (v45 * 2))];	// L65
          float v50 = v44[(v48 + (v46 * 2))];	// L66
          float v51 = v49 + v50;	// L67
          v44[(v48 + (v46 * 2))] = v51;	// L68
        }
      }
    }
  }
}

void forward_node5(
  float v52[4][4],
  float v53[4][4]
) {	// L75
  #pragma HLS inline
  #pragma HLS resource variable=v52 core=ram_t2p_bram

  #pragma HLS resource variable=v53 core=ram_t2p_bram

  for (int v54 = 0; v54 < 4; v54 += 1) {	// L76
    for (int v55 = 0; v55 < 4; v55 += 1) {	// L77
      #pragma HLS pipeline II=1
      float v56 = v52[v54][v55];	// L78
      v53[v54][v55] = v56;	// L79
    }
  }
}

void forward_node6(
  float v57[4][4],
  float v58[4][4],
  float v59[4][4]
) {	// L84
  #pragma HLS resource variable=v57 core=ram_t2p_bram

  #pragma HLS resource variable=v58 core=ram_t2p_bram

  #pragma HLS resource variable=v59 core=ram_t2p_bram

  for (int v60 = 0; v60 < 4; v60 += 1) {	// L85
    for (int v61 = 0; v61 < 4; v61 += 1) {	// L86
      #pragma HLS pipeline II=1
      float v62 = v57[v60][v61];	// L87
      v58[v60][v61] = v62;	// L88
    }
  }
  for (int v63 = 0; v63 < 4; v63 += 1) {	// L91
    for (int v64 = 0; v64 < 4; v64 += 1) {	// L92
      #pragma HLS pipeline II=1
      float v65 = v57[v63][v64];	// L93
      v59[v63][v64] = v65;	// L94
    }
  }
}

void forward_node9(
  float v66[2],
  float v67[8],
  float v68[4][4],
  int v69,
  int v70,
  int v71
) {	// L99
  #pragma HLS inline
  #pragma HLS resource variable=v66 core=ram_t2p_bram

  #pragma HLS resource variable=v67 core=ram_t2p_bram

  #pragma HLS resource variable=v68 core=ram_t2p_bram

  for (int v72 = 0; v72 < 2; v72 += 1) {	// L100
    #pragma HLS pipeline II=1
    float v73 = v66[v72];	// L101
    float v74 = v67[(v72 + (v69 * 2))];	// L102
    float v75 = v68[v70][v71];	// L103
    float v76 = v73 * v74;	// L104
    float v77 = v75 + v76;	// L105
    v68[v70][v71] = v77;	// L106
  }
}

void forward_node10(
  float v78[4][8],
  float v79[2],
  int v80,
  int v81
) {	// L110
  #pragma HLS inline
  #pragma HLS resource variable=v79 core=ram_t2p_bram

  for (int v82 = 0; v82 < 2; v82 += 1) {	// L111
    #pragma HLS pipeline II=1
    float v83 = v78[v80][(v82 + (v81 * 2))];	// L112
    v79[v82] = v83;	// L113
  }
}

void forward_node8(
  float v84[4][8],
  float v85[8],
  float v86[4][4],
  int v87,
  int v88
) {	// L117
  #pragma HLS resource variable=v85 core=ram_t2p_bram

  #pragma HLS resource variable=v86 core=ram_t2p_bram

  for (int v89 = 0; v89 < 4; v89 += 1) {	// L118
    #pragma HLS dataflow
    float v90[2];	// L119
    #pragma HLS resource variable=v90 core=ram_t2p_bram

    forward_node10(v84, v90, v87, v89);	// L120
    forward_node9(v90, v85, v86, v89, v87, v88);	// L121
  }
  float v91 = v86[v87][v88];	// L123
  float v92 = exp(v91);	// L124
  v86[v87][v88] = v92;	// L125
}

void forward_node12(
  float v93[2],
  float v94[8],
  int v95
) {	// L128
  #pragma HLS inline
  #pragma HLS resource variable=v93 core=ram_t2p_bram

  #pragma HLS resource variable=v94 core=ram_t2p_bram

  for (int v96 = 0; v96 < 2; v96 += 1) {	// L129
    #pragma HLS pipeline II=1
    float v97 = v93[v96];	// L130
    v94[(v96 + (v95 * 2))] = v97;	// L131
  }
}

void forward_node13(
  float v98[4][8],
  float v99[2],
  int v100,
  int v101
) {	// L135
  #pragma HLS inline
  #pragma HLS resource variable=v99 core=ram_t2p_bram

  for (int v102 = 0; v102 < 2; v102 += 1) {	// L136
    #pragma HLS pipeline II=1
    float v103 = v98[v100][(v102 + (v101 * 2))];	// L137
    v99[v102] = v103;	// L138
  }
}

void forward_node11(
  float v104[4][8],
  float v105[8],
  int v106
) {	// L142
  #pragma HLS resource variable=v105 core=ram_t2p_bram

  for (int v107 = 0; v107 < 4; v107 += 1) {	// L143
    #pragma HLS dataflow
    float v108[2];	// L144
    #pragma HLS resource variable=v108 core=ram_t2p_bram

    forward_node13(v104, v108, v106, v107);	// L145
    forward_node12(v108, v105, v107);	// L146
  }
}

void forward_node7(
  float v109[4][8],
  float v110[4][8],
  float v111[4][4]
) {	// L150
  #pragma HLS resource variable=v111 core=ram_t2p_bram

  float v112[8];	// L151
  #pragma HLS resource variable=v112 core=ram_t2p_bram

  for (int v113 = 0; v113 < 16; v113 += 1) {	// L152
    #pragma HLS dataflow
    int v114 = (v113 % 4);	// L153
    int v115 = (v113 / 4);	// L154
    forward_node11(v110, v112, v114);	// L155
    forward_node8(v109, v112, v111, v115, v114);	// L156
  }
}

/// This is top function.
void forward(
  float v116[4][8],
  float v117[4][8],
  float v118[4][8],
  float v119[4][8]
) {	// L160
  #pragma HLS interface s_axilite port=return bundle=ctrl
  #pragma HLS dataflow

  #pragma HLS interface ap_memory port=v119
  #pragma HLS stable variable=v119

  #pragma HLS interface ap_memory port=v118
  #pragma HLS stable variable=v118

  #pragma HLS interface ap_memory port=v117
  #pragma HLS stable variable=v117

  #pragma HLS interface ap_memory port=v116
  #pragma HLS stable variable=v116

  float v124[4][4];	// L169
  #pragma HLS resource variable=v124 core=ram_t2p_bram

  forward_node7(v116, v117, v124);	// L170
  float v125[4][4];	// L171
  #pragma HLS resource variable=v125 core=ram_t2p_bram

  float v126[4][4];	// L172
  #pragma HLS resource variable=v126 core=ram_t2p_bram

  float v127[4][4];	// L173
  #pragma HLS resource variable=v127 core=ram_t2p_bram

  forward_node6(v124, v125, v126);	// L174
  forward_node5(v125, v127);	// L175
  float v128[4];	// L176
  #pragma HLS resource variable=v128 core=ram_t2p_bram

  forward_node4(v126, v128);	// L177
  forward_node0(v128, v127, v118, v119);	// L178
}

