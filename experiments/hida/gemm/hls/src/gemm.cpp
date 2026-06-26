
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

void test_gemm_node0(
  float v0[32][32],
  float v1[32][32],
  float v2[32][32],
  float v3,
  float v4
) {	// L3
  #pragma HLS inline
  for (int v5 = 0; v5 < 32; v5 += 1) {	// L4
    for (int v6 = 0; v6 < 32; v6 += 2) {	// L5
      for (int v7 = 0; v7 < 32; v7 += 4) {	// L6
        #pragma HLS pipeline II=1
        float v8 = v2[v6][v7];	// L7
        float v9 = v8 * v3;	// L8
        float v10 = (v5 == 0) ? v9 : v8;	// L9
        float v11 = v0[v6][v5];	// L10
        float v12 = v4 * v11;	// L11
        float v13 = v1[v5][v7];	// L12
        float v14 = v12 * v13;	// L13
        float v15 = v10 + v14;	// L14
        v2[v6][v7] = v15;	// L15
        float v16 = v2[v6][(v7 + 1)];	// L16
        float v17 = v16 * v3;	// L17
        float v18 = (v5 == 0) ? v17 : v16;	// L18
        float v19 = v4 * v11;	// L19
        float v20 = v1[v5][(v7 + 1)];	// L20
        float v21 = v19 * v20;	// L21
        float v22 = v18 + v21;	// L22
        v2[v6][(v7 + 1)] = v22;	// L23
        float v23 = v2[v6][(v7 + 2)];	// L24
        float v24 = v23 * v3;	// L25
        float v25 = (v5 == 0) ? v24 : v23;	// L26
        float v26 = v4 * v11;	// L27
        float v27 = v1[v5][(v7 + 2)];	// L28
        float v28 = v26 * v27;	// L29
        float v29 = v25 + v28;	// L30
        v2[v6][(v7 + 2)] = v29;	// L31
        float v30 = v2[v6][(v7 + 3)];	// L32
        float v31 = v30 * v3;	// L33
        float v32 = (v5 == 0) ? v31 : v30;	// L34
        float v33 = v4 * v11;	// L35
        float v34 = v1[v5][(v7 + 3)];	// L36
        float v35 = v33 * v34;	// L37
        float v36 = v32 + v35;	// L38
        v2[v6][(v7 + 3)] = v36;	// L39
        float v37 = v2[(v6 + 1)][v7];	// L40
        float v38 = v37 * v3;	// L41
        float v39 = (v5 == 0) ? v38 : v37;	// L42
        float v40 = v0[(v6 + 1)][v5];	// L43
        float v41 = v4 * v40;	// L44
        float v42 = v41 * v13;	// L45
        float v43 = v39 + v42;	// L46
        v2[(v6 + 1)][v7] = v43;	// L47
        float v44 = v2[(v6 + 1)][(v7 + 1)];	// L48
        float v45 = v44 * v3;	// L49
        float v46 = (v5 == 0) ? v45 : v44;	// L50
        float v47 = v4 * v40;	// L51
        float v48 = v47 * v20;	// L52
        float v49 = v46 + v48;	// L53
        v2[(v6 + 1)][(v7 + 1)] = v49;	// L54
        float v50 = v2[(v6 + 1)][(v7 + 2)];	// L55
        float v51 = v50 * v3;	// L56
        float v52 = (v5 == 0) ? v51 : v50;	// L57
        float v53 = v4 * v40;	// L58
        float v54 = v53 * v27;	// L59
        float v55 = v52 + v54;	// L60
        v2[(v6 + 1)][(v7 + 2)] = v55;	// L61
        float v56 = v2[(v6 + 1)][(v7 + 3)];	// L62
        float v57 = v56 * v3;	// L63
        float v58 = (v5 == 0) ? v57 : v56;	// L64
        float v59 = v4 * v40;	// L65
        float v60 = v59 * v34;	// L66
        float v61 = v58 + v60;	// L67
        v2[(v6 + 1)][(v7 + 3)] = v61;	// L68
      }
    }
  }
}

/// This is top function.
void test_gemm(
  float v62,
  float v63,
  float v64[32][32],
  float v65[32][32],
  float v66[32][32]
) {	// L74
  #pragma HLS interface s_axilite port=return bundle=ctrl
  #pragma HLS interface s_axilite port=v62 bundle=ctrl
  #pragma HLS interface s_axilite port=v63 bundle=ctrl
  #pragma HLS interface m_axi offset=slave port=v66 bundle=axi_2

  #pragma HLS interface m_axi offset=slave port=v65 bundle=axi_1

  #pragma HLS interface m_axi offset=slave port=v64 bundle=axi_0

  test_gemm_node0(v65, v66, v64, v63, v62);	// L81
}

