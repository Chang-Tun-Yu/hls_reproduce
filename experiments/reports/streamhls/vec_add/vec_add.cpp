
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
  float v1[32][48]
) {
  #pragma HLS array_partition variable=v1 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v1 cyclic dim=2 factor=4

  loop0: for (int v2 = 0; v2 < 16; v2++) {
    loop1: for (int v3 = 0; v3 < 12; v3++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop2: for (int v4 = 0; v4 < 2; v4++) {
        loop3: for (int v5 = 0; v5 < 4; v5++) {
          float v6 = v0[v4][v5].read();
          v1[(v4 + (v2 * 2))][(v5 + (v3 * 4))] = v6;
        }
      }
    }
  }
  return ;
}

void node1(
  float v7[32][48],
  float v8[32][48],
  hls::stream<float> v9[2][4]
) {
  #pragma HLS array_partition variable=v7 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v7 cyclic dim=2 factor=4

  #pragma HLS array_partition variable=v8 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v8 cyclic dim=2 factor=4

  loop4: for (int v10 = 0; v10 < 16; v10++) {
    loop5: for (int v11 = 0; v11 < 12; v11++) {
      #pragma HLS pipeline II=1
      #pragma HLS loop_flatten
      loop6: for (int v12 = 0; v12 < 2; v12++) {
        loop7: for (int v13 = 0; v13 < 4; v13++) {
          float v14 = v7[(v12 + (v10 * 2))][(v13 + (v11 * 4))];
          float v15 = v8[(v12 + (v10 * 2))][(v13 + (v11 * 4))];
          float v16 = v14 + v15;
          v9[v12][v13].write(v16);
        }
      }
    }
  }
  return ;
}

void forward(
  float v17[32][48],
  float v18[32][48],
  float v19[32][48]
) {
	#pragma HLS DATAFLOW
  #pragma HLS array_partition variable=v17 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v17 cyclic dim=2 factor=4

  #pragma HLS array_partition variable=v18 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v18 cyclic dim=2 factor=4

  #pragma HLS array_partition variable=v19 cyclic dim=1 factor=2
  #pragma HLS array_partition variable=v19 cyclic dim=2 factor=4

  hls::stream<float> v20[2][4];
	#pragma HLS STREAM variable=v20 depth=192
  node1(v17, v18, v20);
  node0(v20, v19);
  return ;
}

