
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
  hls::stream<float> v0[1][1],
  float v1[4][8]
) {
  loop0: for (int v2 = 0; v2 < 4; v2++) {
    loop1: for (int v3 = 0; v3 < 8; v3++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop2: for (int v4 = 0; v4 < 1; v4++) {
        loop3: for (int v5 = 0; v5 < 1; v5++) {
          float v6 = v0[v4][v5].read();
          v1[(v2 + v4)][(v3 + v5)] = v6;
        }
      }
    }
  }
  return ;
}

void node1(
  hls::stream<float> v7[1][1],
  hls::stream<float> &v8,
  hls::stream<float> v9[1][1]
) {
  float v10[4];
  loop4: for (int v11 = 0; v11 < 4; v11++) {
    loop5: for (int v12 = 0; v12 < 8; v12++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop6: for (int v13 = 0; v13 < 1; v13++) {
        loop7: for (int v14 = 0; v14 < 1; v14++) {
          float v15 = v7[v13][v14].read();
          if ((v12 + v14) == 0) {
            float v16 = v8.read();
            v10[(v11 + v13)] = v16;
          }
          float v17 = v10[(v11 + v13)];
          float v18 = v15 / v17;
          v9[v13][v14].write(v18);
        }
      }
    }
  }
  return ;
}

void node2(
  hls::stream<float> v19[1][1],
  hls::stream<float> &v20,
  float v21
) {
  float v22[4];
  loop8: for (int v23 = 0; v23 < 4; v23++) {
    loop9: for (int v24 = 0; v24 < 4; v24++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop10: for (int v25 = 0; v25 < 1; v25++) {
        loop11: for (int v26 = 0; v26 < 1; v26++) {
          float v27 = v19[v25][v26].read();
          if ((v24 + v26) == 0) {
            v22[(v23 + v25)] = v21;
          }
          float v28 = v22[(v23 + v25)];
          float v29 = v27 + v28;
          v22[(v23 + v25)] = v29;
          if (((v24 + v26) - 3) == 0) {
            float v30 = v22[(v23 + v25)];
            v20.write(v30);
          }
        }
      }
    }
  }
  return ;
}

void node3(
  float v31[4][8],
  hls::stream<float> v32[1][1],
  hls::stream<float> v33[1][1],
  float v34
) {
  float v35[4][8];
  float v36[4][4];
  loop12: for (int v37 = 0; v37 < 4; v37++) {
    loop13: for (int v38 = 0; v38 < 4; v38++) {
      loop14: for (int v39 = 0; v39 < 8; v39++) {
        #pragma HLS pipeline II=1
        #pragma HLS loop_flatten
        loop15: for (int v40 = 0; v40 < 1; v40++) {
          loop16: for (int v41 = 0; v41 < 1; v41++) {
            loop17: for (int v42 = 0; v42 < 1; v42++) {
              if ((v39 + v42) == 0) {
                float v43 = v32[v40][v41].read();
                v36[(v37 + v40)][(v38 + v41)] = v43;
              }
              float v44 = v36[(v37 + v40)][(v38 + v41)];
              float v45 = v31[(v38 + v41)][(v39 + v42)];
              if ((v38 + v41) == 0) {
                v35[(v37 + v40)][(v39 + v42)] = v34;
              }
              float v46 = v35[(v37 + v40)][(v39 + v42)];
              float v47 = v44 * v45;
              float v48 = v46 + v47;
              v35[(v37 + v40)][(v39 + v42)] = v48;
              if (((v38 + v41) - 3) == 0) {
                float v49 = v35[(v37 + v40)][(v39 + v42)];
                v33[v40][v42].write(v49);
              }
            }
          }
        }
      }
    }
  }
  return ;
}

void node4(
  hls::stream<float> v50[1][1],
  hls::stream<float> v51[1][1],
  hls::stream<float> v52[1][1]
) {
  loop18: for (int v53 = 0; v53 < 4; v53++) {
    loop19: for (int v54 = 0; v54 < 4; v54++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop20: for (int v55 = 0; v55 < 1; v55++) {
        loop21: for (int v56 = 0; v56 < 1; v56++) {
          float v57 = v50[v55][v56].read();
          float v58 = exp(v57);
          v51[v55][v56].write(v58);
          v52[v55][v56].write(v58);
        }
      }
    }
  }
  return ;
}

void node5(
  float v59[4][8],
  hls::stream<float> v60[1][1],
  hls::stream<float> v61[1][1],
  float v62
) {
  float v63[4][4];
  float v64[8][4];
  loop22: for (int v65 = 0; v65 < 4; v65++) {
    loop23: for (int v66 = 0; v66 < 8; v66++) {
      loop24: for (int v67 = 0; v67 < 4; v67++) {
        #pragma HLS pipeline II=1
        #pragma HLS loop_flatten
        loop25: for (int v68 = 0; v68 < 1; v68++) {
          loop26: for (int v69 = 0; v69 < 1; v69++) {
            loop27: for (int v70 = 0; v70 < 1; v70++) {
              float v71 = v59[(v65 + v68)][(v66 + v69)];
              if ((v65 + v68) == 0) {
                float v72 = v60[v69][v70].read();
                v64[(v66 + v69)][(v67 + v70)] = v72;
              }
              float v73 = v64[(v66 + v69)][(v67 + v70)];
              if ((v66 + v69) == 0) {
                v63[(v65 + v68)][(v67 + v70)] = v62;
              }
              float v74 = v63[(v65 + v68)][(v67 + v70)];
              float v75 = v71 * v73;
              float v76 = v74 + v75;
              v63[(v65 + v68)][(v67 + v70)] = v76;
              if (((v66 + v69) - 7) == 0) {
                float v77 = v63[(v65 + v68)][(v67 + v70)];
                v61[v68][v70].write(v77);
              }
            }
          }
        }
      }
    }
  }
  return ;
}

void node6(
  float v78[4][8],
  hls::stream<float> v79[1][1]
) {
  loop28: for (int v80 = 0; v80 < 8; v80++) {
    loop29: for (int v81 = 0; v81 < 4; v81++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop30: for (int v82 = 0; v82 < 1; v82++) {
        loop31: for (int v83 = 0; v83 < 1; v83++) {
          float v84 = v78[(v81 + v83)][(v80 + v82)];
          v79[v82][v83].write(v84);
        }
      }
    }
  }
  return ;
}

void forward(
  float v85[4][8],
  float v86[4][8],
  float v87[4][8],
  float v88[4][8]
) {
	#pragma HLS DATAFLOW
  hls::stream<float> v89[1][1];
	#pragma HLS STREAM variable=v89 depth=32
  hls::stream<float> v90;
	#pragma HLS STREAM variable=v90 depth=4
  hls::stream<float> v91[1][1];
	#pragma HLS STREAM variable=v91 depth=32
  hls::stream<float> v92[1][1];
	#pragma HLS STREAM variable=v92 depth=16
  hls::stream<float> v93[1][1];
	#pragma HLS STREAM variable=v93 depth=16
  hls::stream<float> v94[1][1];
	#pragma HLS STREAM variable=v94 depth=16
  hls::stream<float> v95[1][1];
	#pragma HLS STREAM variable=v95 depth=32
  node6(v86, v95);
  node5(v85, v95, v94, 0.000000);
  node4(v94, v93, v92);
  node3(v87, v93, v91, 0.000000);
  node2(v92, v90, 0.000000);
  node1(v91, v90, v89);
  node0(v89, v88);
  return ;
}

