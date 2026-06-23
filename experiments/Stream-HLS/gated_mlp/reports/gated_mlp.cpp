
//===------------------------------------------------------------*- C++ -*-===//
//
// Automatically generated file for High-level Synthesis (HLS).
//
//===----------------------------------------------------------------------===//
#include <hls_stream.h>
#include <hls_half.h>
#include <cassert>
#include <hls_math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

using namespace std;

void node0(
  hls::stream<float> v0[1][2],
  float v1[4][32]
) {
  #pragma HLS array_partition variable=v1 cyclic dim=2 factor=2

  loop0: for (int v2 = 0; v2 < 4; v2++) {
    loop1: for (int v3 = 0; v3 < 16; v3++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop2: for (int v4 = 0; v4 < 1; v4++) {
        loop3: for (int v5 = 0; v5 < 2; v5++) {
          float v6 = v0[v4][v5].read();
          v1[(v2 + v4)][(v5 + (v3 * 2))] = v6;
        }
      }
    }
  }
  return ;
}

void node1(
  hls::stream<float> v7[4][2],
  hls::stream<float> v8[1][4],
  hls::stream<float> v9[1][2],
  float v10
) {
  float v11[4][32];
  #pragma HLS array_partition variable=v11 cyclic dim=2 factor=2

  float v12[48][32];
  #pragma HLS array_partition variable=v12 cyclic dim=1 factor=4
  #pragma HLS array_partition variable=v12 cyclic dim=2 factor=2

  float v13[4][48];
  #pragma HLS array_partition variable=v13 cyclic dim=2 factor=4

  loop4: for (int v14 = 0; v14 < 12; v14++) {
    loop5: for (int v15 = 0; v15 < 4; v15++) {
      loop6: for (int v16 = 0; v16 < 16; v16++) {
        #pragma HLS pipeline II=1
        #pragma HLS loop_flatten
        loop7: for (int v17 = 0; v17 < 4; v17++) {
          loop8: for (int v18 = 0; v18 < 1; v18++) {
            loop9: for (int v19 = 0; v19 < 2; v19++) {
              if ((v19 + (v16 * 2)) == 0) {
                float v20 = v8[v18][v17].read();
                v13[(v15 + v18)][(v17 + (v14 * 4))] = v20;
              }
              float v21 = v13[(v15 + v18)][(v17 + (v14 * 4))];
              if ((v15 + v18) == 0) {
                float v22 = v7[v17][v19].read();
                v12[(v17 + (v14 * 4))][(v19 + (v16 * 2))] = v22;
              }
              float v23 = v12[(v17 + (v14 * 4))][(v19 + (v16 * 2))];
              if ((v17 + (v14 * 4)) == 0) {
                v11[(v15 + v18)][(v19 + (v16 * 2))] = v10;
              }
              float v24 = v11[(v15 + v18)][(v19 + (v16 * 2))];
              float v25 = v21 * v23;
              float v26 = v24 + v25;
              v11[(v15 + v18)][(v19 + (v16 * 2))] = v26;
              if (((v17 + (v14 * 4)) - 47) == 0) {
                float v27 = v11[(v15 + v18)][(v19 + (v16 * 2))];
                v9[v18][v19].write(v27);
              }
            }
          }
        }
      }
    }
  }
  return ;
}

void node2(
  float v28[32][48],
  hls::stream<float> v29[4][2]
) {
  #pragma HLS array_partition variable=v28 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v28 cyclic dim=2 factor=4

  loop10: for (int v30 = 0; v30 < 12; v30++) {
    loop11: for (int v31 = 0; v31 < 16; v31++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop12: for (int v32 = 0; v32 < 4; v32++) {
        loop13: for (int v33 = 0; v33 < 2; v33++) {
          float v34 = v28[(v33 + (v31 * 2))][(v32 + (v30 * 4))];
          v29[v32][v33].write(v34);
        }
      }
    }
  }
  return ;
}

void node3(
  hls::stream<float> v35[1][4],
  hls::stream<float> v36[1][4],
  hls::stream<float> v37[1][4],
  float v38
) {
  loop14: for (int v39 = 0; v39 < 12; v39++) {
    loop15: for (int v40 = 0; v40 < 4; v40++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop16: for (int v41 = 0; v41 < 4; v41++) {
        loop17: for (int v42 = 0; v42 < 1; v42++) {
          float v43 = v35[v42][v41].read();
          float v44 = v36[v42][v41].read();
          float v45 = -(v43);
          float v46 = exp(v45);
          float v47 = v46 + v38;
          float v48 = v38 / v47;
          float v49 = v48 * v43;
          float v50 = v49 * v44;
          v37[v42][v41].write(v50);
        }
      }
    }
  }
  return ;
}

void node4(
  float v51[4][32],
  hls::stream<float> v52[2][4],
  hls::stream<float> v53[1][4],
  float v54
) {
  #pragma HLS array_partition variable=v51 cyclic dim=2 factor=2

  float v55[4][48];
  #pragma HLS array_partition variable=v55 cyclic dim=2 factor=4

  float v56[32][48];
  #pragma HLS array_partition variable=v56 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v56 cyclic dim=2 factor=4

  loop18: for (int v57 = 0; v57 < 12; v57++) {
    loop19: for (int v58 = 0; v58 < 16; v58++) {
      loop20: for (int v59 = 0; v59 < 4; v59++) {
        #pragma HLS pipeline II=1
        #pragma HLS loop_flatten
        loop21: for (int v60 = 0; v60 < 4; v60++) {
          loop22: for (int v61 = 0; v61 < 2; v61++) {
            loop23: for (int v62 = 0; v62 < 1; v62++) {
              float v63 = v51[(v59 + v62)][(v61 + (v58 * 2))];
              if ((v59 + v62) == 0) {
                float v64 = v52[v61][v60].read();
                v56[(v61 + (v58 * 2))][(v60 + (v57 * 4))] = v64;
              }
              float v65 = v56[(v61 + (v58 * 2))][(v60 + (v57 * 4))];
              if ((v61 + (v58 * 2)) == 0) {
                v55[(v59 + v62)][(v60 + (v57 * 4))] = v54;
              }
              float v66 = v55[(v59 + v62)][(v60 + (v57 * 4))];
              float v67 = v63 * v65;
              float v68 = v66 + v67;
              v55[(v59 + v62)][(v60 + (v57 * 4))] = v68;
              if (((v61 + (v58 * 2)) - 31) == 0) {
                float v69 = v55[(v59 + v62)][(v60 + (v57 * 4))];
                v53[v62][v60].write(v69);
              }
            }
          }
        }
      }
    }
  }
  return ;
}

void node5(
  float v70[48][32],
  hls::stream<float> v71[2][4]
) {
  #pragma HLS array_partition variable=v70 cyclic dim=1 factor=4
  #pragma HLS array_partition variable=v70 cyclic dim=2 factor=2

  loop24: for (int v72 = 0; v72 < 12; v72++) {
    loop25: for (int v73 = 0; v73 < 16; v73++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop26: for (int v74 = 0; v74 < 4; v74++) {
        loop27: for (int v75 = 0; v75 < 2; v75++) {
          float v76 = v70[(v74 + (v72 * 4))][(v75 + (v73 * 2))];
          v71[v75][v74].write(v76);
        }
      }
    }
  }
  return ;
}

void node6(
  float v77[4][32],
  hls::stream<float> v78[2][4],
  hls::stream<float> v79[1][4],
  float v80
) {
  #pragma HLS array_partition variable=v77 cyclic dim=2 factor=2

  float v81[4][48];
  #pragma HLS array_partition variable=v81 cyclic dim=2 factor=4

  float v82[32][48];
  #pragma HLS array_partition variable=v82 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v82 cyclic dim=2 factor=4

  loop28: for (int v83 = 0; v83 < 12; v83++) {
    loop29: for (int v84 = 0; v84 < 16; v84++) {
      loop30: for (int v85 = 0; v85 < 4; v85++) {
        #pragma HLS pipeline II=1
        #pragma HLS loop_flatten
        loop31: for (int v86 = 0; v86 < 4; v86++) {
          loop32: for (int v87 = 0; v87 < 2; v87++) {
            loop33: for (int v88 = 0; v88 < 1; v88++) {
              float v89 = v77[(v85 + v88)][(v87 + (v84 * 2))];
              if ((v85 + v88) == 0) {
                float v90 = v78[v87][v86].read();
                v82[(v87 + (v84 * 2))][(v86 + (v83 * 4))] = v90;
              }
              float v91 = v82[(v87 + (v84 * 2))][(v86 + (v83 * 4))];
              if ((v87 + (v84 * 2)) == 0) {
                v81[(v85 + v88)][(v86 + (v83 * 4))] = v80;
              }
              float v92 = v81[(v85 + v88)][(v86 + (v83 * 4))];
              float v93 = v89 * v91;
              float v94 = v92 + v93;
              v81[(v85 + v88)][(v86 + (v83 * 4))] = v94;
              if (((v87 + (v84 * 2)) - 31) == 0) {
                float v95 = v81[(v85 + v88)][(v86 + (v83 * 4))];
                v79[v88][v86].write(v95);
              }
            }
          }
        }
      }
    }
  }
  return ;
}

void node7(
  float v96[48][32],
  hls::stream<float> v97[2][4]
) {
  #pragma HLS array_partition variable=v96 cyclic dim=1 factor=4
  #pragma HLS array_partition variable=v96 cyclic dim=2 factor=2

  loop34: for (int v98 = 0; v98 < 12; v98++) {
    loop35: for (int v99 = 0; v99 < 16; v99++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop36: for (int v100 = 0; v100 < 4; v100++) {
        loop37: for (int v101 = 0; v101 < 2; v101++) {
          float v102 = v96[(v100 + (v98 * 4))][(v101 + (v99 * 2))];
          v97[v101][v100].write(v102);
        }
      }
    }
  }
  return ;
}

void forward(
  float v103[4][32],
  float v104[48][32],
  float v105[48][32],
  float v106[32][48],
  float v107[4][32]
) {
	#pragma HLS DATAFLOW
  #pragma HLS array_partition variable=v103 cyclic dim=2 factor=2

  #pragma HLS array_partition variable=v104 cyclic dim=1 factor=4
  #pragma HLS array_partition variable=v104 cyclic dim=2 factor=2

  #pragma HLS array_partition variable=v105 cyclic dim=1 factor=4
  #pragma HLS array_partition variable=v105 cyclic dim=2 factor=2

  #pragma HLS array_partition variable=v106 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v106 cyclic dim=2 factor=4

  #pragma HLS array_partition variable=v107 cyclic dim=2 factor=2

  hls::stream<float> v108[1][2];
	#pragma HLS STREAM variable=v108 depth=64
  hls::stream<float> v109[4][2];
	#pragma HLS STREAM variable=v109 depth=192
  hls::stream<float> v110[1][4];
	#pragma HLS STREAM variable=v110 depth=48
  hls::stream<float> v111[1][4];
	#pragma HLS STREAM variable=v111 depth=48
  hls::stream<float> v112[2][4];
	#pragma HLS STREAM variable=v112 depth=192
  hls::stream<float> v113[1][4];
	#pragma HLS STREAM variable=v113 depth=48
  hls::stream<float> v114[2][4];
	#pragma HLS STREAM variable=v114 depth=192
  node7(v104, v114);
  node6(v103, v114, v113, 0.000000);
  node5(v105, v112);
  node4(v103, v112, v111, 0.000000);
  node3(v113, v111, v110, 1.000000);
  node2(v106, v109);
  node1(v109, v110, v108, 0.000000);
  node0(v108, v107);
  return ;
}

