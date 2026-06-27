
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
  float v1[4][32],
  int v2,
  int v3
) {	// L12
  #pragma HLS inline
  #pragma HLS resource variable=v0 core=ram_t2p_bram

  for (int v4 = 0; v4 < 2; v4 += 1) {	// L13
    for (int v5 = 0; v5 < 2; v5 += 1) {	// L14
      #pragma HLS pipeline II=1
      float v6 = v0[v4][v5];	// L15
      v1[(v4 + (v2 * 2))][(v5 + (v3 * 2))] = v6;	// L16
    }
  }
}

void forward_node2(
  float v7[4][48],
  float v8[2][2],
  float v9[2][2],
  float v10[2][2],
  int v11,
  int v12
) {	// L21
  #pragma HLS inline
  #pragma HLS resource variable=v7 core=ram_t2p_bram

  #pragma HLS resource variable=v8 core=ram_t2p_bram

  #pragma HLS resource variable=v9 core=ram_t2p_bram

  #pragma HLS resource variable=v10 core=ram_t2p_bram

  for (int v13 = 0; v13 < 2; v13 += 1) {	// L23
    for (int v14 = 0; v14 < 2; v14 += 1) {	// L24
      for (int v15 = 0; v15 < 2; v15 += 1) {	// L25
        #pragma HLS pipeline II=1
        float v16 = v9[v14][v15];	// L26
        float v17 = v10[v14][v15];	// L27
        float v18 = (v13 == 0) ? v16 : v17;	// L28
        float v19 = ((v13 + (v11 * 2)) == 0) ? (float)0.000000 : v18;	// L29
        float v20 = v7[(v14 + (v12 * 2))][(v13 + (v11 * 2))];	// L30
        float v21 = v8[v13][v15];	// L31
        float v22 = v20 * v21;	// L32
        float v23 = v19 + v22;	// L33
        v10[v14][v15] = v23;	// L34
      }
    }
  }
}

void forward_node3(
  float v24[48][32],
  float v25[2][2],
  int v26,
  int v27
) {	// L40
  #pragma HLS inline
  #pragma HLS resource variable=v25 core=ram_t2p_bram

  for (int v28 = 0; v28 < 2; v28 += 1) {	// L41
    for (int v29 = 0; v29 < 2; v29 += 1) {	// L42
      #pragma HLS pipeline II=1
      float v30 = v24[(v28 + (v26 * 2))][(v29 + (v27 * 2))];	// L43
      v25[v28][v29] = v30;	// L44
    }
  }
}

void forward_node4(
  float v31[4][32],
  float v32[2][2],
  int v33,
  int v34
) {	// L49
  #pragma HLS inline
  #pragma HLS resource variable=v32 core=ram_t2p_bram

  for (int v35 = 0; v35 < 2; v35 += 1) {	// L50
    for (int v36 = 0; v36 < 2; v36 += 1) {	// L51
      #pragma HLS pipeline II=1
      float v37 = v31[(v35 + (v33 * 2))][(v36 + (v34 * 2))];	// L52
      v32[v35][v36] = v37;	// L53
    }
  }
}

void forward_node0(
  float v38[48][32],
  float v39[4][48],
  float v40[4][32],
  float v41[4][32]
) {	// L58
  #pragma HLS resource variable=v39 core=ram_t2p_bram

  for (int v42 = 0; v42 < 768; v42 += 1) {	// L59
    #pragma HLS dataflow
    int v43 = (v42 % 16);	// L60
    int v44 = ((v42 / 16) % 2);	// L61
    int v45 = ((v42 / 16) / 2);	// L62
    float v46[2][2];	// L63
    #pragma HLS resource variable=v46 core=ram_t2p_bram

    float v47[2][2];	// L64
    #pragma HLS resource variable=v47 core=ram_t2p_bram

    forward_node4(v40, v47, v44, v43);	// L65
    forward_node3(v38, v46, v45, v43);	// L66
    float v48[2][2];	// L67
    #pragma HLS resource variable=v48 core=ram_t2p_bram

    forward_node2(v39, v46, v47, v48, v45, v44);	// L68
    forward_node1(v48, v41, v44, v43);	// L69
  }
}

void forward_node6(
  float v49[2][2],
  float v50[4][48],
  float v51[2][2],
  float v52[4][48],
  float v53[4][48],
  int v54,
  int v55,
  int v56
) {	// L73
  #pragma HLS inline
  #pragma HLS resource variable=v49 core=ram_t2p_bram

  #pragma HLS resource variable=v50 core=ram_t2p_bram

  #pragma HLS resource variable=v51 core=ram_t2p_bram

  #pragma HLS resource variable=v52 core=ram_t2p_bram

  #pragma HLS resource variable=v53 core=ram_t2p_bram

  for (int v57 = 0; v57 < 2; v57 += 1) {	// L75
    for (int v58 = 0; v58 < 2; v58 += 1) {	// L76
      for (int v59 = 0; v59 < 2; v59 += 1) {	// L77
        #pragma HLS pipeline II=1
        float v60 = v49[v58][v57];	// L78
        float v61 = v51[v57][v59];	// L79
        float v62 = v52[(v58 + (v55 * 2))][(v59 + (v56 * 2))];	// L80
        float v63 = v60 * v61;	// L81
        float v64 = v62 + v63;	// L82
        v52[(v58 + (v55 * 2))][(v59 + (v56 * 2))] = v64;	// L83
        float v65 = v50[(v58 + (v55 * 2))][(v59 + (v56 * 2))];	// L84
        float v66 = -(v65);	// L85
        float v67 = exp(v66);	// L86
        float v68 = v67 + (float)1.000000;	// L87
        float v69 = (float)1.000000 / v68;	// L88
        float v70 = v69 * v65;	// L89
        float v71 = v70 * v64;	// L90
        if ((((-v57) + (v54 * -2)) + 31) == 0) {	// L91
          v53[(v58 + (v55 * 2))][(v59 + (v56 * 2))] = v71;	// L92
        }
      }
    }
  }
}

void forward_node7(
  float v72[32][48],
  float v73[2][2],
  int v74,
  int v75
) {	// L99
  #pragma HLS inline
  #pragma HLS resource variable=v73 core=ram_t2p_bram

  for (int v76 = 0; v76 < 2; v76 += 1) {	// L100
    for (int v77 = 0; v77 < 2; v77 += 1) {	// L101
      #pragma HLS pipeline II=1
      float v78 = v72[(v76 + (v74 * 2))][(v77 + (v75 * 2))];	// L102
      v73[v76][v77] = v78;	// L103
    }
  }
}

void forward_node8(
  float v79[4][32],
  float v80[2][2],
  int v81,
  int v82
) {	// L108
  #pragma HLS inline
  #pragma HLS resource variable=v80 core=ram_t2p_bram

  for (int v83 = 0; v83 < 2; v83 += 1) {	// L109
    for (int v84 = 0; v84 < 2; v84 += 1) {	// L110
      #pragma HLS pipeline II=1
      float v85 = v79[(v83 + (v81 * 2))][(v84 + (v82 * 2))];	// L111
      v80[v83][v84] = v85;	// L112
    }
  }
}

void forward_node5(
  float v86[4][48],
  float v87[4][32],
  float v88[32][48],
  float v89[4][48],
  float v90[4][48]
) {	// L117
  #pragma HLS resource variable=v86 core=ram_t2p_bram

  #pragma HLS resource variable=v89 core=ram_t2p_bram

  #pragma HLS resource variable=v90 core=ram_t2p_bram

  for (int v91 = 0; v91 < 768; v91 += 1) {	// L118
    #pragma HLS dataflow
    int v92 = (v91 % 24);	// L119
    int v93 = ((v91 / 24) % 2);	// L120
    int v94 = ((v91 / 24) / 2);	// L121
    float v95[2][2];	// L122
    #pragma HLS resource variable=v95 core=ram_t2p_bram

    float v96[2][2];	// L123
    #pragma HLS resource variable=v96 core=ram_t2p_bram

    forward_node8(v87, v96, v93, v94);	// L124
    forward_node7(v88, v95, v94, v92);	// L125
    forward_node6(v96, v86, v95, v90, v89, v94, v93, v92);	// L126
  }
}

void forward_node10(
  float v97[2][2],
  float v98[4][48],
  float v99[2][2],
  float v100[4][48],
  int v101,
  int v102,
  int v103
) {	// L130
  #pragma HLS inline
  #pragma HLS resource variable=v97 core=ram_t2p_bram

  #pragma HLS resource variable=v98 core=ram_t2p_bram

  #pragma HLS resource variable=v99 core=ram_t2p_bram

  #pragma HLS resource variable=v100 core=ram_t2p_bram

  for (int v104 = 0; v104 < 2; v104 += 1) {	// L131
    for (int v105 = 0; v105 < 2; v105 += 1) {	// L132
      for (int v106 = 0; v106 < 2; v106 += 1) {	// L133
        #pragma HLS pipeline II=1
        float v107 = v98[(v105 + (v102 * 2))][(v106 + (v103 * 2))];	// L134
        float v108 = v100[(v105 + (v102 * 2))][(v106 + (v103 * 2))];	// L135
        float v109 = ((v104 + (v101 * 2)) == 0) ? v107 : v108;	// L136
        float v110 = v97[v105][v104];	// L137
        float v111 = v99[v104][v106];	// L138
        float v112 = v110 * v111;	// L139
        float v113 = v109 + v112;	// L140
        v100[(v105 + (v102 * 2))][(v106 + (v103 * 2))] = v113;	// L141
      }
    }
  }
}

void forward_node11(
  float v114[32][48],
  float v115[2][2],
  int v116,
  int v117
) {	// L147
  #pragma HLS inline
  #pragma HLS resource variable=v115 core=ram_t2p_bram

  for (int v118 = 0; v118 < 2; v118 += 1) {	// L148
    for (int v119 = 0; v119 < 2; v119 += 1) {	// L149
      #pragma HLS pipeline II=1
      float v120 = v114[(v118 + (v116 * 2))][(v119 + (v117 * 2))];	// L150
      v115[v118][v119] = v120;	// L151
    }
  }
}

void forward_node12(
  float v121[4][32],
  float v122[2][2],
  int v123,
  int v124
) {	// L156
  #pragma HLS inline
  #pragma HLS resource variable=v122 core=ram_t2p_bram

  for (int v125 = 0; v125 < 2; v125 += 1) {	// L157
    for (int v126 = 0; v126 < 2; v126 += 1) {	// L158
      #pragma HLS pipeline II=1
      float v127 = v121[(v125 + (v123 * 2))][(v126 + (v124 * 2))];	// L159
      v122[v125][v126] = v127;	// L160
    }
  }
}

void forward_node9(
  float v128[32][48],
  float v129[4][32],
  float v130[4][48],
  float v131[4][48]
) {	// L165
  #pragma HLS resource variable=v130 core=ram_t2p_bram

  #pragma HLS resource variable=v131 core=ram_t2p_bram

  for (int v132 = 0; v132 < 768; v132 += 1) {	// L166
    #pragma HLS dataflow
    int v133 = (v132 % 24);	// L167
    int v134 = ((v132 / 24) % 2);	// L168
    int v135 = ((v132 / 24) / 2);	// L169
    float v136[2][2];	// L170
    #pragma HLS resource variable=v136 core=ram_t2p_bram

    float v137[2][2];	// L171
    #pragma HLS resource variable=v137 core=ram_t2p_bram

    forward_node12(v129, v137, v134, v135);	// L172
    forward_node11(v128, v136, v135, v133);	// L173
    forward_node10(v137, v130, v136, v131, v135, v134, v133);	// L174
  }
}

/// This is top function.
void forward(
  float v138[4][32],
  float v139[4][32],
  float v140[4][32],
  float v141[4][32],
  float v142[32][48],
  float v143[32][48],
  float v144[48][32]
) {	// L178
  #pragma HLS interface s_axilite port=return bundle=ctrl
  #pragma HLS interface ap_memory port=v144
  #pragma HLS stable variable=v144

  #pragma HLS interface ap_memory port=v143
  #pragma HLS stable variable=v143

  #pragma HLS interface ap_memory port=v142
  #pragma HLS stable variable=v142

  #pragma HLS interface ap_memory port=v141
  #pragma HLS stable variable=v141

  #pragma HLS interface ap_memory port=v140
  #pragma HLS stable variable=v140

  #pragma HLS interface ap_memory port=v139
  #pragma HLS stable variable=v139

  #pragma HLS interface ap_memory port=v138
  #pragma HLS stable variable=v138

  float v152[4][48];	// L193
  #pragma HLS resource variable=v152 core=ram_t2p_bram

  float v153[4][48];	// L194
  #pragma HLS resource variable=v153 core=ram_t2p_bram

  forward_node9(v142, v139, v152, v153);	// L195
  float v154[4][48];	// L196
  #pragma HLS resource variable=v154 core=ram_t2p_bram

  forward_node5(v153, v138, v143, v154, v152);	// L197
  forward_node0(v144, v154, v140, v141);	// L198
}

