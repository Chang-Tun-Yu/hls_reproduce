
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

void forward_node1(
  float v0[4][48],
  float v1[8][8],
  float v2[4][32],
  int v3,
  int v4,
  int v5
) {	// L11
  #pragma HLS inline
  for (int v6 = 0; v6 < 8; v6 += 1) {	// L13
    for (int v7 = 0; v7 < 8; v7 += 4) {	// L14
      #pragma HLS pipeline II=1
      float v8 = v2[(v3 * 2)][(v7 + (v4 * 8))];	// L15
      float v9 = ((v6 + (v5 * 8)) == 0) ? (float)0.000000 : v8;	// L16
      float v10 = v0[(v3 * 2)][(v6 + (v5 * 8))];	// L17
      float v11 = v1[v6][v7];	// L18
      float v12 = v10 * v11;	// L19
      float v13 = v9 + v12;	// L20
      v2[(v3 * 2)][(v7 + (v4 * 8))] = v13;	// L21
      float v14 = v2[(v3 * 2)][((v7 + (v4 * 8)) + 1)];	// L22
      float v15 = ((v6 + (v5 * 8)) == 0) ? (float)0.000000 : v14;	// L23
      float v16 = v1[v6][(v7 + 1)];	// L24
      float v17 = v10 * v16;	// L25
      float v18 = v15 + v17;	// L26
      v2[(v3 * 2)][((v7 + (v4 * 8)) + 1)] = v18;	// L27
      float v19 = v2[(v3 * 2)][((v7 + (v4 * 8)) + 2)];	// L28
      float v20 = ((v6 + (v5 * 8)) == 0) ? (float)0.000000 : v19;	// L29
      float v21 = v1[v6][(v7 + 2)];	// L30
      float v22 = v10 * v21;	// L31
      float v23 = v20 + v22;	// L32
      v2[(v3 * 2)][((v7 + (v4 * 8)) + 2)] = v23;	// L33
      float v24 = v2[(v3 * 2)][((v7 + (v4 * 8)) + 3)];	// L34
      float v25 = ((v6 + (v5 * 8)) == 0) ? (float)0.000000 : v24;	// L35
      float v26 = v1[v6][(v7 + 3)];	// L36
      float v27 = v10 * v26;	// L37
      float v28 = v25 + v27;	// L38
      v2[(v3 * 2)][((v7 + (v4 * 8)) + 3)] = v28;	// L39
      float v29 = v2[((v3 * 2) + 1)][(v7 + (v4 * 8))];	// L40
      float v30 = ((v6 + (v5 * 8)) == 0) ? (float)0.000000 : v29;	// L41
      float v31 = v0[((v3 * 2) + 1)][(v6 + (v5 * 8))];	// L42
      float v32 = v31 * v11;	// L43
      float v33 = v30 + v32;	// L44
      v2[((v3 * 2) + 1)][(v7 + (v4 * 8))] = v33;	// L45
      float v34 = v2[((v3 * 2) + 1)][((v7 + (v4 * 8)) + 1)];	// L46
      float v35 = ((v6 + (v5 * 8)) == 0) ? (float)0.000000 : v34;	// L47
      float v36 = v31 * v16;	// L48
      float v37 = v35 + v36;	// L49
      v2[((v3 * 2) + 1)][((v7 + (v4 * 8)) + 1)] = v37;	// L50
      float v38 = v2[((v3 * 2) + 1)][((v7 + (v4 * 8)) + 2)];	// L51
      float v39 = ((v6 + (v5 * 8)) == 0) ? (float)0.000000 : v38;	// L52
      float v40 = v31 * v21;	// L53
      float v41 = v39 + v40;	// L54
      v2[((v3 * 2) + 1)][((v7 + (v4 * 8)) + 2)] = v41;	// L55
      float v42 = v2[((v3 * 2) + 1)][((v7 + (v4 * 8)) + 3)];	// L56
      float v43 = ((v6 + (v5 * 8)) == 0) ? (float)0.000000 : v42;	// L57
      float v44 = v31 * v26;	// L58
      float v45 = v43 + v44;	// L59
      v2[((v3 * 2) + 1)][((v7 + (v4 * 8)) + 3)] = v45;	// L60
    }
  }
}

void forward_node2(
  float v46[48][32],
  float v47[8][8],
  int v48,
  int v49
) {	// L65
  #pragma HLS inline
  for (int v50 = 0; v50 < 8; v50 += 2) {	// L66
    for (int v51 = 0; v51 < 8; v51 += 2) {	// L67
      #pragma HLS pipeline II=1
      float v52 = v46[(v50 + (v48 * 8))][(v51 + (v49 * 8))];	// L68
      v47[v50][v51] = v52;	// L69
      float v53 = v46[(v50 + (v48 * 8))][((v51 + (v49 * 8)) + 1)];	// L70
      v47[v50][(v51 + 1)] = v53;	// L71
      float v54 = v46[((v50 + (v48 * 8)) + 1)][(v51 + (v49 * 8))];	// L72
      v47[(v50 + 1)][v51] = v54;	// L73
      float v55 = v46[((v50 + (v48 * 8)) + 1)][((v51 + (v49 * 8)) + 1)];	// L74
      v47[(v50 + 1)][(v51 + 1)] = v55;	// L75
    }
  }
}

void forward_node0(
  float v56[48][32],
  float v57[4][48],
  float v58[4][32]
) {	// L80
  for (int v59 = 0; v59 < 48; v59 += 1) {	// L81
    #pragma HLS dataflow
    int v60 = (v59 % 4);	// L82
    int v61 = ((v59 / 4) % 2);	// L83
    int v62 = ((v59 / 4) / 2);	// L84
    float v63[8][8];	// L85
    #pragma HLS array_partition variable=v63 cyclic factor=2 dim=1
    #pragma HLS array_partition variable=v63 cyclic factor=4 dim=2
    #pragma HLS bind_storage variable=v63 type=ram_2p impl=lutram

    forward_node2(v56, v63, v62, v60);	// L86
    forward_node1(v57, v63, v58, v61, v60, v62);	// L87
  }
}

void forward_node4(
  float v64[4][32],
  float v65[4][48],
  float v66[8][8],
  float v67[4][48],
  float v68[4][48],
  int v69,
  int v70,
  int v71
) {	// L91
  #pragma HLS inline
  for (int v72 = 0; v72 < 8; v72 += 1) {	// L93
    for (int v73 = 0; v73 < 8; v73 += 4) {	// L94
      #pragma HLS pipeline II=1
      float v74 = v64[(v69 * 2)][(v72 + (v70 * 8))];	// L95
      float v75 = v66[v72][v73];	// L96
      float v76 = v67[(v69 * 2)][(v73 + (v71 * 8))];	// L97
      float v77 = v74 * v75;	// L98
      float v78 = v76 + v77;	// L99
      v67[(v69 * 2)][(v73 + (v71 * 8))] = v78;	// L100
      float v79 = v65[(v69 * 2)][(v73 + (v71 * 8))];	// L101
      float v80 = -(v79);	// L102
      float v81 = exp(v80);	// L103
      float v82 = v81 + (float)1.000000;	// L104
      float v83 = (float)1.000000 / v82;	// L105
      float v84 = v83 * v79;	// L106
      float v85 = v84 * v78;	// L107
      if ((((-v72) + (v70 * -8)) + 31) == 0) {	// L108
        v68[(v69 * 2)][(v73 + (v71 * 8))] = v85;	// L109
      }
      float v86 = v66[v72][(v73 + 1)];	// L111
      float v87 = v67[(v69 * 2)][((v73 + (v71 * 8)) + 1)];	// L112
      float v88 = v74 * v86;	// L113
      float v89 = v87 + v88;	// L114
      v67[(v69 * 2)][((v73 + (v71 * 8)) + 1)] = v89;	// L115
      float v90 = v65[(v69 * 2)][((v73 + (v71 * 8)) + 1)];	// L116
      float v91 = -(v90);	// L117
      float v92 = exp(v91);	// L118
      float v93 = v92 + (float)1.000000;	// L119
      float v94 = (float)1.000000 / v93;	// L120
      float v95 = v94 * v90;	// L121
      float v96 = v95 * v89;	// L122
      if ((((-v72) + (v70 * -8)) + 31) == 0) {	// L123
        v68[(v69 * 2)][((v73 + (v71 * 8)) + 1)] = v96;	// L124
      }
      float v97 = v66[v72][(v73 + 2)];	// L126
      float v98 = v67[(v69 * 2)][((v73 + (v71 * 8)) + 2)];	// L127
      float v99 = v74 * v97;	// L128
      float v100 = v98 + v99;	// L129
      v67[(v69 * 2)][((v73 + (v71 * 8)) + 2)] = v100;	// L130
      float v101 = v65[(v69 * 2)][((v73 + (v71 * 8)) + 2)];	// L131
      float v102 = -(v101);	// L132
      float v103 = exp(v102);	// L133
      float v104 = v103 + (float)1.000000;	// L134
      float v105 = (float)1.000000 / v104;	// L135
      float v106 = v105 * v101;	// L136
      float v107 = v106 * v100;	// L137
      if ((((-v72) + (v70 * -8)) + 31) == 0) {	// L138
        v68[(v69 * 2)][((v73 + (v71 * 8)) + 2)] = v107;	// L139
      }
      float v108 = v66[v72][(v73 + 3)];	// L141
      float v109 = v67[(v69 * 2)][((v73 + (v71 * 8)) + 3)];	// L142
      float v110 = v74 * v108;	// L143
      float v111 = v109 + v110;	// L144
      v67[(v69 * 2)][((v73 + (v71 * 8)) + 3)] = v111;	// L145
      float v112 = v65[(v69 * 2)][((v73 + (v71 * 8)) + 3)];	// L146
      float v113 = -(v112);	// L147
      float v114 = exp(v113);	// L148
      float v115 = v114 + (float)1.000000;	// L149
      float v116 = (float)1.000000 / v115;	// L150
      float v117 = v116 * v112;	// L151
      float v118 = v117 * v111;	// L152
      if ((((-v72) + (v70 * -8)) + 31) == 0) {	// L153
        v68[(v69 * 2)][((v73 + (v71 * 8)) + 3)] = v118;	// L154
      }
      float v119 = v64[((v69 * 2) + 1)][(v72 + (v70 * 8))];	// L156
      float v120 = v67[((v69 * 2) + 1)][(v73 + (v71 * 8))];	// L157
      float v121 = v119 * v75;	// L158
      float v122 = v120 + v121;	// L159
      v67[((v69 * 2) + 1)][(v73 + (v71 * 8))] = v122;	// L160
      float v123 = v65[((v69 * 2) + 1)][(v73 + (v71 * 8))];	// L161
      float v124 = -(v123);	// L162
      float v125 = exp(v124);	// L163
      float v126 = v125 + (float)1.000000;	// L164
      float v127 = (float)1.000000 / v126;	// L165
      float v128 = v127 * v123;	// L166
      float v129 = v128 * v122;	// L167
      if ((((-v72) + (v70 * -8)) + 31) == 0) {	// L168
        v68[((v69 * 2) + 1)][(v73 + (v71 * 8))] = v129;	// L169
      }
      float v130 = v67[((v69 * 2) + 1)][((v73 + (v71 * 8)) + 1)];	// L171
      float v131 = v119 * v86;	// L172
      float v132 = v130 + v131;	// L173
      v67[((v69 * 2) + 1)][((v73 + (v71 * 8)) + 1)] = v132;	// L174
      float v133 = v65[((v69 * 2) + 1)][((v73 + (v71 * 8)) + 1)];	// L175
      float v134 = -(v133);	// L176
      float v135 = exp(v134);	// L177
      float v136 = v135 + (float)1.000000;	// L178
      float v137 = (float)1.000000 / v136;	// L179
      float v138 = v137 * v133;	// L180
      float v139 = v138 * v132;	// L181
      if ((((-v72) + (v70 * -8)) + 31) == 0) {	// L182
        v68[((v69 * 2) + 1)][((v73 + (v71 * 8)) + 1)] = v139;	// L183
      }
      float v140 = v67[((v69 * 2) + 1)][((v73 + (v71 * 8)) + 2)];	// L185
      float v141 = v119 * v97;	// L186
      float v142 = v140 + v141;	// L187
      v67[((v69 * 2) + 1)][((v73 + (v71 * 8)) + 2)] = v142;	// L188
      float v143 = v65[((v69 * 2) + 1)][((v73 + (v71 * 8)) + 2)];	// L189
      float v144 = -(v143);	// L190
      float v145 = exp(v144);	// L191
      float v146 = v145 + (float)1.000000;	// L192
      float v147 = (float)1.000000 / v146;	// L193
      float v148 = v147 * v143;	// L194
      float v149 = v148 * v142;	// L195
      if ((((-v72) + (v70 * -8)) + 31) == 0) {	// L196
        v68[((v69 * 2) + 1)][((v73 + (v71 * 8)) + 2)] = v149;	// L197
      }
      float v150 = v67[((v69 * 2) + 1)][((v73 + (v71 * 8)) + 3)];	// L199
      float v151 = v119 * v108;	// L200
      float v152 = v150 + v151;	// L201
      v67[((v69 * 2) + 1)][((v73 + (v71 * 8)) + 3)] = v152;	// L202
      float v153 = v65[((v69 * 2) + 1)][((v73 + (v71 * 8)) + 3)];	// L203
      float v154 = -(v153);	// L204
      float v155 = exp(v154);	// L205
      float v156 = v155 + (float)1.000000;	// L206
      float v157 = (float)1.000000 / v156;	// L207
      float v158 = v157 * v153;	// L208
      float v159 = v158 * v152;	// L209
      if ((((-v72) + (v70 * -8)) + 31) == 0) {	// L210
        v68[((v69 * 2) + 1)][((v73 + (v71 * 8)) + 3)] = v159;	// L211
      }
    }
  }
}

void forward_node5(
  float v160[32][48],
  float v161[8][8],
  int v162,
  int v163
) {	// L217
  #pragma HLS inline
  for (int v164 = 0; v164 < 8; v164 += 2) {	// L218
    for (int v165 = 0; v165 < 8; v165 += 2) {	// L219
      #pragma HLS pipeline II=1
      float v166 = v160[(v164 + (v162 * 8))][(v165 + (v163 * 8))];	// L220
      v161[v164][v165] = v166;	// L221
      float v167 = v160[(v164 + (v162 * 8))][((v165 + (v163 * 8)) + 1)];	// L222
      v161[v164][(v165 + 1)] = v167;	// L223
      float v168 = v160[((v164 + (v162 * 8)) + 1)][(v165 + (v163 * 8))];	// L224
      v161[(v164 + 1)][v165] = v168;	// L225
      float v169 = v160[((v164 + (v162 * 8)) + 1)][((v165 + (v163 * 8)) + 1)];	// L226
      v161[(v164 + 1)][(v165 + 1)] = v169;	// L227
    }
  }
}

void forward_node3(
  float v170[4][48],
  float v171[4][32],
  float v172[32][48],
  float v173[4][48],
  float v174[4][48]
) {	// L232
  for (int v175 = 0; v175 < 48; v175 += 1) {	// L233
    #pragma HLS dataflow
    int v176 = (v175 % 6);	// L234
    int v177 = ((v175 / 6) % 2);	// L235
    int v178 = ((v175 / 6) / 2);	// L236
    float v179[8][8];	// L237
    #pragma HLS array_partition variable=v179 cyclic factor=2 dim=1
    #pragma HLS array_partition variable=v179 cyclic factor=4 dim=2
    #pragma HLS bind_storage variable=v179 type=ram_2p impl=lutram

    forward_node5(v172, v179, v178, v176);	// L238
    forward_node4(v171, v170, v179, v173, v174, v177, v178, v176);	// L239
  }
}

void forward_node7(
  float v180[4][32],
  float v181[4][48],
  float v182[8][8],
  float v183[4][48],
  int v184,
  int v185,
  int v186
) {	// L243
  #pragma HLS inline
  for (int v187 = 0; v187 < 8; v187 += 1) {	// L244
    for (int v188 = 0; v188 < 8; v188 += 4) {	// L245
      #pragma HLS pipeline II=1
      float v189 = v181[(v186 * 2)][(v188 + (v184 * 8))];	// L246
      float v190 = v183[(v186 * 2)][(v188 + (v184 * 8))];	// L247
      float v191 = ((v187 + (v185 * 8)) == 0) ? v189 : v190;	// L248
      float v192 = v180[(v186 * 2)][(v187 + (v185 * 8))];	// L249
      float v193 = v182[v187][v188];	// L250
      float v194 = v192 * v193;	// L251
      float v195 = v191 + v194;	// L252
      v183[(v186 * 2)][(v188 + (v184 * 8))] = v195;	// L253
      float v196 = v181[(v186 * 2)][((v188 + (v184 * 8)) + 1)];	// L254
      float v197 = v183[(v186 * 2)][((v188 + (v184 * 8)) + 1)];	// L255
      float v198 = ((v187 + (v185 * 8)) == 0) ? v196 : v197;	// L256
      float v199 = v182[v187][(v188 + 1)];	// L257
      float v200 = v192 * v199;	// L258
      float v201 = v198 + v200;	// L259
      v183[(v186 * 2)][((v188 + (v184 * 8)) + 1)] = v201;	// L260
      float v202 = v181[(v186 * 2)][((v188 + (v184 * 8)) + 2)];	// L261
      float v203 = v183[(v186 * 2)][((v188 + (v184 * 8)) + 2)];	// L262
      float v204 = ((v187 + (v185 * 8)) == 0) ? v202 : v203;	// L263
      float v205 = v182[v187][(v188 + 2)];	// L264
      float v206 = v192 * v205;	// L265
      float v207 = v204 + v206;	// L266
      v183[(v186 * 2)][((v188 + (v184 * 8)) + 2)] = v207;	// L267
      float v208 = v181[(v186 * 2)][((v188 + (v184 * 8)) + 3)];	// L268
      float v209 = v183[(v186 * 2)][((v188 + (v184 * 8)) + 3)];	// L269
      float v210 = ((v187 + (v185 * 8)) == 0) ? v208 : v209;	// L270
      float v211 = v182[v187][(v188 + 3)];	// L271
      float v212 = v192 * v211;	// L272
      float v213 = v210 + v212;	// L273
      v183[(v186 * 2)][((v188 + (v184 * 8)) + 3)] = v213;	// L274
      float v214 = v181[((v186 * 2) + 1)][(v188 + (v184 * 8))];	// L275
      float v215 = v183[((v186 * 2) + 1)][(v188 + (v184 * 8))];	// L276
      float v216 = ((v187 + (v185 * 8)) == 0) ? v214 : v215;	// L277
      float v217 = v180[((v186 * 2) + 1)][(v187 + (v185 * 8))];	// L278
      float v218 = v217 * v193;	// L279
      float v219 = v216 + v218;	// L280
      v183[((v186 * 2) + 1)][(v188 + (v184 * 8))] = v219;	// L281
      float v220 = v181[((v186 * 2) + 1)][((v188 + (v184 * 8)) + 1)];	// L282
      float v221 = v183[((v186 * 2) + 1)][((v188 + (v184 * 8)) + 1)];	// L283
      float v222 = ((v187 + (v185 * 8)) == 0) ? v220 : v221;	// L284
      float v223 = v217 * v199;	// L285
      float v224 = v222 + v223;	// L286
      v183[((v186 * 2) + 1)][((v188 + (v184 * 8)) + 1)] = v224;	// L287
      float v225 = v181[((v186 * 2) + 1)][((v188 + (v184 * 8)) + 2)];	// L288
      float v226 = v183[((v186 * 2) + 1)][((v188 + (v184 * 8)) + 2)];	// L289
      float v227 = ((v187 + (v185 * 8)) == 0) ? v225 : v226;	// L290
      float v228 = v217 * v205;	// L291
      float v229 = v227 + v228;	// L292
      v183[((v186 * 2) + 1)][((v188 + (v184 * 8)) + 2)] = v229;	// L293
      float v230 = v181[((v186 * 2) + 1)][((v188 + (v184 * 8)) + 3)];	// L294
      float v231 = v183[((v186 * 2) + 1)][((v188 + (v184 * 8)) + 3)];	// L295
      float v232 = ((v187 + (v185 * 8)) == 0) ? v230 : v231;	// L296
      float v233 = v217 * v211;	// L297
      float v234 = v232 + v233;	// L298
      v183[((v186 * 2) + 1)][((v188 + (v184 * 8)) + 3)] = v234;	// L299
    }
  }
}

void forward_node8(
  float v235[32][48],
  float v236[8][8],
  int v237,
  int v238
) {	// L304
  #pragma HLS inline
  for (int v239 = 0; v239 < 8; v239 += 2) {	// L305
    for (int v240 = 0; v240 < 8; v240 += 2) {	// L306
      #pragma HLS pipeline II=1
      float v241 = v235[(v239 + (v237 * 8))][(v240 + (v238 * 8))];	// L307
      v236[v239][v240] = v241;	// L308
      float v242 = v235[(v239 + (v237 * 8))][((v240 + (v238 * 8)) + 1)];	// L309
      v236[v239][(v240 + 1)] = v242;	// L310
      float v243 = v235[((v239 + (v237 * 8)) + 1)][(v240 + (v238 * 8))];	// L311
      v236[(v239 + 1)][v240] = v243;	// L312
      float v244 = v235[((v239 + (v237 * 8)) + 1)][((v240 + (v238 * 8)) + 1)];	// L313
      v236[(v239 + 1)][(v240 + 1)] = v244;	// L314
    }
  }
}

void forward_node6(
  float v245[4][48],
  float v246[32][48],
  float v247[4][32],
  float v248[4][48]
) {	// L319
  for (int v249 = 0; v249 < 48; v249 += 1) {	// L320
    #pragma HLS dataflow
    int v250 = (v249 % 6);	// L321
    int v251 = ((v249 / 6) % 2);	// L322
    int v252 = ((v249 / 6) / 2);	// L323
    float v253[8][8];	// L324
    #pragma HLS array_partition variable=v253 cyclic factor=2 dim=1
    #pragma HLS array_partition variable=v253 cyclic factor=4 dim=2
    #pragma HLS bind_storage variable=v253 type=ram_2p impl=lutram

    forward_node8(v246, v253, v252, v250);	// L325
    forward_node7(v247, v245, v253, v248, v250, v252, v251);	// L326
  }
}

/// This is top function.
void forward(
  float v254[4][32],
  float v255[4][32],
  float v256[4][32],
  float v257[32][48],
  float v258[32][48],
  float v259[48][32]
) {	// L330
  #pragma HLS interface s_axilite port=return bundle=ctrl
  #pragma HLS interface m_axi offset=slave port=v259 bundle=axi_5

  #pragma HLS interface m_axi offset=slave port=v258 bundle=axi_4

  #pragma HLS interface m_axi offset=slave port=v257 bundle=axi_3

  #pragma HLS interface bram storage_type=ram_2p storage_impl=lutram port=v256 bundle=axi_2
  #pragma HLS array_partition variable=v256 cyclic factor=2 dim=1
  #pragma HLS array_partition variable=v256 cyclic factor=4 dim=2


  #pragma HLS interface bram storage_type=ram_2p storage_impl=lutram port=v255 bundle=axi_1
  #pragma HLS array_partition variable=v255 cyclic factor=2 dim=1


  #pragma HLS interface bram storage_type=ram_2p storage_impl=lutram port=v254 bundle=axi_0
  #pragma HLS array_partition variable=v254 cyclic factor=2 dim=1


  float v266[4][48];	// L343
  #pragma HLS array_partition variable=v266 cyclic factor=2 dim=1
  #pragma HLS array_partition variable=v266 cyclic factor=4 dim=2
  #pragma HLS bind_storage variable=v266 type=ram_2p impl=lutram

  float v267[4][48];	// L344
  #pragma HLS array_partition variable=v267 cyclic factor=2 dim=1
  #pragma HLS array_partition variable=v267 cyclic factor=4 dim=2
  #pragma HLS bind_storage variable=v267 type=ram_2p impl=lutram

  forward_node6(v266, v257, v255, v267);	// L345
  float v268[4][48];	// L346
  #pragma HLS array_partition variable=v268 cyclic factor=2 dim=1
  #pragma HLS array_partition variable=v268 cyclic factor=4 dim=2
  #pragma HLS bind_storage variable=v268 type=ram_2p impl=lutram

  forward_node3(v267, v254, v258, v266, v268);	// L347
  forward_node0(v259, v268, v256);	// L348
}

