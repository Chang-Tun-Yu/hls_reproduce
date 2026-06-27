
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

void forward_node0(
  float v0[4],
  float v1[4][8],
  float v2[4][4],
  float v3[4][8]
) {	// L6
  #pragma HLS inline
  float v4[4][8];	// L7
  #pragma HLS array_partition variable=v4 cyclic factor=2 dim=1
  #pragma HLS array_partition variable=v4 block factor=2 dim=2
  #pragma HLS bind_storage variable=v4 type=ram_2p impl=lutram

  for (int v5 = 0; v5 < 2; v5 += 1) {	// L8
    for (int v6 = 0; v6 < 2; v6 += 1) {	// L9
      for (int v7 = 0; v7 < 2; v7 += 1) {	// L10
        for (int v8 = 0; v8 < 4; v8 += 2) {	// L11
          #pragma HLS pipeline II=1
          float v9 = v2[(v6 * 2)][(v7 + (v5 * 2))];	// L12
          float v10 = v1[(v7 + (v5 * 2))][v8];	// L13
          float v11 = v4[(v6 * 2)][v8];	// L14
          float v12 = v9 * v10;	// L15
          float v13 = v11 + v12;	// L16
          v4[(v6 * 2)][v8] = v13;	// L17
          float v14 = v0[(v6 * 2)];	// L18
          float v15 = v13 / v14;	// L19
          if ((((-v7) + (v5 * -2)) + 3) == 0) {	// L20
            v3[(v6 * 2)][v8] = v15;	// L21
          }
          float v16 = v1[(v7 + (v5 * 2))][(v8 + 1)];	// L23
          float v17 = v4[(v6 * 2)][(v8 + 1)];	// L24
          float v18 = v9 * v16;	// L25
          float v19 = v17 + v18;	// L26
          v4[(v6 * 2)][(v8 + 1)] = v19;	// L27
          float v20 = v19 / v14;	// L28
          if ((((-v7) + (v5 * -2)) + 3) == 0) {	// L29
            v3[(v6 * 2)][(v8 + 1)] = v20;	// L30
          }
          float v21 = v2[((v6 * 2) + 1)][(v7 + (v5 * 2))];	// L32
          float v22 = v4[((v6 * 2) + 1)][v8];	// L33
          float v23 = v21 * v10;	// L34
          float v24 = v22 + v23;	// L35
          v4[((v6 * 2) + 1)][v8] = v24;	// L36
          float v25 = v0[((v6 * 2) + 1)];	// L37
          float v26 = v24 / v25;	// L38
          if ((((-v7) + (v5 * -2)) + 3) == 0) {	// L39
            v3[((v6 * 2) + 1)][v8] = v26;	// L40
          }
          float v27 = v4[((v6 * 2) + 1)][(v8 + 1)];	// L42
          float v28 = v21 * v16;	// L43
          float v29 = v27 + v28;	// L44
          v4[((v6 * 2) + 1)][(v8 + 1)] = v29;	// L45
          float v30 = v29 / v25;	// L46
          if ((((-v7) + (v5 * -2)) + 3) == 0) {	// L47
            v3[((v6 * 2) + 1)][(v8 + 1)] = v30;	// L48
          }
          float v31 = v1[(v7 + (v5 * 2))][(v8 + 4)];	// L50
          float v32 = v4[(v6 * 2)][(v8 + 4)];	// L51
          float v33 = v9 * v31;	// L52
          float v34 = v32 + v33;	// L53
          v4[(v6 * 2)][(v8 + 4)] = v34;	// L54
          float v35 = v34 / v14;	// L55
          if ((((-v7) + (v5 * -2)) + 3) == 0) {	// L56
            v3[(v6 * 2)][(v8 + 4)] = v35;	// L57
          }
          float v36 = v1[(v7 + (v5 * 2))][(v8 + 5)];	// L59
          float v37 = v4[(v6 * 2)][(v8 + 5)];	// L60
          float v38 = v9 * v36;	// L61
          float v39 = v37 + v38;	// L62
          v4[(v6 * 2)][(v8 + 5)] = v39;	// L63
          float v40 = v39 / v14;	// L64
          if ((((-v7) + (v5 * -2)) + 3) == 0) {	// L65
            v3[(v6 * 2)][(v8 + 5)] = v40;	// L66
          }
          float v41 = v4[((v6 * 2) + 1)][(v8 + 4)];	// L68
          float v42 = v21 * v31;	// L69
          float v43 = v41 + v42;	// L70
          v4[((v6 * 2) + 1)][(v8 + 4)] = v43;	// L71
          float v44 = v43 / v25;	// L72
          if ((((-v7) + (v5 * -2)) + 3) == 0) {	// L73
            v3[((v6 * 2) + 1)][(v8 + 4)] = v44;	// L74
          }
          float v45 = v4[((v6 * 2) + 1)][(v8 + 5)];	// L76
          float v46 = v21 * v36;	// L77
          float v47 = v45 + v46;	// L78
          v4[((v6 * 2) + 1)][(v8 + 5)] = v47;	// L79
          float v48 = v47 / v25;	// L80
          if ((((-v7) + (v5 * -2)) + 3) == 0) {	// L81
            v3[((v6 * 2) + 1)][(v8 + 5)] = v48;	// L82
          }
        }
      }
    }
  }
}

void forward_node1(
  float v49[4][4],
  float v50[4]
) {	// L90
  #pragma HLS inline
  for (int v51 = 0; v51 < 2; v51 += 1) {	// L91
    for (int v52 = 0; v52 < 2; v52 += 1) {	// L92
      for (int v53 = 0; v53 < 2; v53 += 1) {	// L93
        for (int v54 = 0; v54 < 2; v54 += 1) {	// L94
          #pragma HLS pipeline II=1
          float v55 = v49[(v54 + (v52 * 2))][(v53 + (v51 * 2))];	// L95
          float v56 = v50[(v54 + (v52 * 2))];	// L96
          float v57 = v55 + v56;	// L97
          v50[(v54 + (v52 * 2))] = v57;	// L98
        }
      }
    }
  }
}

void forward_node2(
  float v58[4][4],
  float v59[4][4]
) {	// L105
  #pragma HLS inline
  for (int v60 = 0; v60 < 4; v60 += 1) {	// L106
    for (int v61 = 0; v61 < 4; v61 += 1) {	// L107
      #pragma HLS pipeline II=1
      float v62 = v58[v60][v61];	// L108
      v59[v60][v61] = v62;	// L109
    }
  }
}

void forward_node3(
  float v63[4][4],
  float v64[4][4],
  float v65[4][4]
) {	// L114
  for (int v66 = 0; v66 < 4; v66 += 1) {	// L115
    for (int v67 = 0; v67 < 4; v67 += 2) {	// L116
      #pragma HLS pipeline II=1
      float v68 = v63[v66][v67];	// L117
      v64[v66][v67] = v68;	// L118
      float v69 = v63[v66][(v67 + 1)];	// L119
      v64[v66][(v67 + 1)] = v69;	// L120
    }
  }
  for (int v70 = 0; v70 < 4; v70 += 1) {	// L123
    for (int v71 = 0; v71 < 4; v71 += 2) {	// L124
      #pragma HLS pipeline II=1
      float v72 = v63[v70][v71];	// L125
      v65[v70][v71] = v72;	// L126
      float v73 = v63[v70][(v71 + 1)];	// L127
      v65[v70][(v71 + 1)] = v73;	// L128
    }
  }
}

void forward_node5(
  float v74[4][8],
  float v75[8],
  float v76[4][4],
  int v77,
  int v78
) {	// L133
  #pragma HLS inline
  for (int v79 = 0; v79 < 2; v79 += 1) {	// L134
    #pragma HLS pipeline II=1
    float v80 = v74[v77][(v79 * 4)];	// L135
    float v81 = v75[(v79 * 4)];	// L136
    float v82 = v80 * v81;	// L137
    float v83 = v74[v77][((v79 * 4) + 1)];	// L138
    float v84 = v75[((v79 * 4) + 1)];	// L139
    float v85 = v83 * v84;	// L140
    float v86 = v82 + v85;	// L141
    float v87 = v74[v77][((v79 * 4) + 2)];	// L142
    float v88 = v75[((v79 * 4) + 2)];	// L143
    float v89 = v87 * v88;	// L144
    float v90 = v86 + v89;	// L145
    float v91 = v74[v77][((v79 * 4) + 3)];	// L146
    float v92 = v75[((v79 * 4) + 3)];	// L147
    float v93 = v91 * v92;	// L148
    float v94 = v90 + v93;	// L149
    float v95 = v76[v77][v78];	// L150
    float v96 = v95 + v94;	// L151
    v76[v77][v78] = v96;	// L152
  }
  float v97 = v76[v77][v78];	// L154
  float v98 = exp(v97);	// L155
  v76[v77][v78] = v98;	// L156
}

void forward_node6(
  float v99[4][8],
  float v100[8],
  int v101
) {	// L159
  #pragma HLS inline
  for (int v102 = 0; v102 < 2; v102 += 1) {	// L160
    #pragma HLS pipeline II=1
    float v103 = v99[v101][(v102 * 4)];	// L161
    v100[(v102 * 4)] = v103;	// L162
    float v104 = v99[v101][((v102 * 4) + 1)];	// L163
    v100[((v102 * 4) + 1)] = v104;	// L164
    float v105 = v99[v101][((v102 * 4) + 2)];	// L165
    v100[((v102 * 4) + 2)] = v105;	// L166
    float v106 = v99[v101][((v102 * 4) + 3)];	// L167
    v100[((v102 * 4) + 3)] = v106;	// L168
  }
}

void forward_node4(
  float v107[4][8],
  float v108[4][8],
  float v109[4][4]
) {	// L172
  float v110[8];	// L173
  #pragma HLS array_partition variable=v110 cyclic factor=4 dim=1
  #pragma HLS bind_storage variable=v110 type=ram_2p impl=lutram

  for (int v111 = 0; v111 < 16; v111 += 1) {	// L174
    #pragma HLS dataflow
    int v112 = (v111 % 4);	// L175
    int v113 = (v111 / 4);	// L176
    forward_node6(v108, v110, v112);	// L177
    forward_node5(v107, v110, v109, v113, v112);	// L178
  }
}

/// This is top function.
void forward(
  float v114[4][8],
  float v115[4][8],
  float v116[4][8],
  float v117[4][8]
) {	// L182
  #pragma HLS interface s_axilite port=return bundle=ctrl
  #pragma HLS dataflow

  #pragma HLS interface bram storage_type=ram_2p storage_impl=lutram port=v117 bundle=axi_3
  #pragma HLS array_partition variable=v117 cyclic factor=2 dim=1
  #pragma HLS array_partition variable=v117 block factor=2 dim=2


  #pragma HLS interface bram storage_type=ram_2p storage_impl=lutram port=v116 bundle=axi_2
  #pragma HLS array_partition variable=v116 block factor=2 dim=2


  #pragma HLS interface bram storage_type=ram_2p storage_impl=lutram port=v115 bundle=axi_1
  #pragma HLS array_partition variable=v115 cyclic factor=4 dim=2


  #pragma HLS interface bram storage_type=ram_2p storage_impl=lutram port=v114 bundle=axi_0
  #pragma HLS array_partition variable=v114 cyclic factor=4 dim=2


  float v122[4][4];	// L191
  #pragma HLS array_partition variable=v122 cyclic factor=2 dim=2
  #pragma HLS bind_storage variable=v122 type=ram_2p impl=lutram

  forward_node4(v114, v115, v122);	// L192
  float v123[4][4];	// L193
  #pragma HLS array_partition variable=v123 cyclic factor=2 dim=2
  #pragma HLS bind_storage variable=v123 type=ram_2p impl=lutram

  float v124[4][4];	// L194
  #pragma HLS array_partition variable=v124 cyclic factor=2 dim=2
  #pragma HLS bind_storage variable=v124 type=ram_2p impl=lutram

  float v125[4][4];	// L195
  #pragma HLS array_partition variable=v125 cyclic factor=2 dim=1
  #pragma HLS bind_storage variable=v125 type=ram_2p impl=lutram

  forward_node3(v122, v123, v124);	// L196
  forward_node2(v123, v125);	// L197
  float v126[4];	// L198
  #pragma HLS array_partition variable=v126 cyclic factor=2 dim=1
  #pragma HLS bind_storage variable=v126 type=ram_2p impl=lutram

  forward_node1(v124, v126);	// L199
  forward_node0(v126, v116, v125, v117);	// L200
}

