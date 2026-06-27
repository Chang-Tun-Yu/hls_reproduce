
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
using namespace std;
/// This is top function.
void forward(
  float v0[32][48],
  float v1[32][48],
  float v2[32][48]
) {	// L2
  for (int v3 = 0; v3 < 32; v3++) {	// L4
    for (int v4 = 0; v4 < 48; v4++) {	// L4
      float v5 = v0[v3][v4];	// L4
      float v6 = v1[v3][v4];	// L4
      float v7 = v5 + v6;	//
      v2[v3][v4] = v7;	// L4
    }
  }
}

