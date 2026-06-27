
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
  hls::stream<float> v0[2][4],
  float v1[32][64]
) {
  #pragma HLS array_partition variable=v1 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v1 cyclic dim=2 factor=4

  loop0: for (int v2 = 0; v2 < 16; v2++) {
    loop1: for (int v3 = 0; v3 < 16; v3++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop2: for (int v4 = 0; v4 < 4; v4++) {
        loop3: for (int v5 = 0; v5 < 2; v5++) {
          float v6 = v0[v5][v4].read();
          v1[(v5 + (v3 * 2))][(v4 + (v2 * 4))] = v6;
        }
      }
    }
  }
  return ;
}

void node1(
  float v7[32][48],
  float v8[48][64],
  hls::stream<float> v9[2][4],
  float v10
) {
  #pragma HLS array_partition variable=v7 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v7 cyclic dim=2 factor=4

  #pragma HLS array_partition variable=v8 cyclic dim=1 factor=4
  #pragma HLS array_partition variable=v8 cyclic dim=2 factor=4

  float v11[32][64];
  #pragma HLS array_partition variable=v11 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v11 cyclic dim=2 factor=4

  loop4: for (int v12 = 0; v12 < 12; v12++) {
    loop5: for (int v13 = 0; v13 < 16; v13++) {
      loop6: for (int v14 = 0; v14 < 16; v14++) {
        #pragma HLS pipeline II=1
        #pragma HLS loop_flatten
        loop7: for (int v15 = 0; v15 < 4; v15++) {
          loop8: for (int v16 = 0; v16 < 4; v16++) {
            loop9: for (int v17 = 0; v17 < 2; v17++) {
              float v18 = v7[(v17 + (v14 * 2))][(v15 + (v12 * 4))];
              float v19 = v8[(v15 + (v12 * 4))][(v16 + (v13 * 4))];
              if ((v15 + (v12 * 4)) == 0) {
                v11[(v17 + (v14 * 2))][(v16 + (v13 * 4))] = v10;
              }
              float v20 = v11[(v17 + (v14 * 2))][(v16 + (v13 * 4))];
              float v21 = v18 * v19;
              float v22 = v20 + v21;
              v11[(v17 + (v14 * 2))][(v16 + (v13 * 4))] = v22;
              if (((v15 + (v12 * 4)) - 47) == 0) {
                float v23 = v11[(v17 + (v14 * 2))][(v16 + (v13 * 4))];
                v9[v17][v16].write(v23);
              }
            }
          }
        }
      }
    }
  }
  return ;
}

void forward(
  float v24[32][48],
  float v25[48][64],
  float v26[32][64]
) {
	#pragma HLS DATAFLOW
  #pragma HLS array_partition variable=v24 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v24 cyclic dim=2 factor=4

  #pragma HLS array_partition variable=v25 cyclic dim=1 factor=4
  #pragma HLS array_partition variable=v25 cyclic dim=2 factor=4

  #pragma HLS array_partition variable=v26 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v26 cyclic dim=2 factor=4

  hls::stream<float> v27[2][4];
	#pragma HLS STREAM variable=v27 depth=256
  node1(v24, v25, v27, 0.000000);
  node0(v27, v26);
  return ;
}

