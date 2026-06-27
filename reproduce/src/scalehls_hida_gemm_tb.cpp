#include <cstdio>
#include <cmath>
#define N 32
// Declaration must match the emitted top in gemm.cpp:
//   void test_gemm(float alpha, float beta, float C[32][32], float A[32][32], float B[32][32])
void test_gemm(float alpha, float beta, float C[N][N], float A[N][N], float B[N][N]);
int main() {
  static float A[N][N], B[N][N], C[N][N], Cref[N][N];
  float alpha = 1.5f, beta = 0.75f;
  for (int i=0;i<N;i++) for (int j=0;j<N;j++){ A[i][j]=0.01f*(i+j); B[i][j]=0.02f*(i-j); C[i][j]=Cref[i][j]=0.03f*i; }
  for (int i=0;i<N;i++) for (int j=0;j<N;j++){ Cref[i][j]*=beta; for(int k=0;k<N;k++) Cref[i][j]+=alpha*A[i][k]*B[k][j]; }
  test_gemm(alpha, beta, C, A, B);
  double err=0; for(int i=0;i<N;i++) for(int j=0;j<N;j++) err+=std::fabs(C[i][j]-Cref[i][j]);
  printf("total_abs_err=%g\n", err);
  if (err > 1e-2) { printf("FAIL\n"); return 1; }
  printf("PASS\n"); return 0;
}
