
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
  float v1[48][64],
  float v2[32][64]
) {	// L2
  for (int v3 = 0; v3 < 32; v3++) {	// L5
    for (int v4 = 0; v4 < 64; v4++) {	// L5
      v2[v3][v4] = (float)0.000000;	// L5
    }
  }
  for (int v5 = 0; v5 < 32; v5++) {	// L6
    for (int v6 = 0; v6 < 64; v6++) {	// L6
      for (int v7 = 0; v7 < 48; v7++) {	// L6
        float v8 = v0[v5][v7];	// L6
        float v9 = v1[v7][v6];	// L6
        float v10 = v2[v5][v6];	// L6
        float v11 = v8 * v9;	//
        float v12 = v10 + v11;	//
        v2[v5][v6] = v12;	// L6
      }
    }
  }
}

