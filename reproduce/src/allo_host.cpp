#include <cstdio>
#include <cmath>
#define N 32
// Matches allo's emitted top: void gemm(float A[32][32], float B[32][32], float C[32][32])
//   v0=A (in), v1=B (in), v2=C (out) ; C = A * B
void gemm(float A[N][N], float B[N][N], float C[N][N]);
int main() {
  static float A[N][N], B[N][N], C[N][N], R[N][N];
  for (int i=0;i<N;i++) for (int j=0;j<N;j++){ A[i][j]=0.01f*(i+j); B[i][j]=0.02f*(i-j); }
  for (int i=0;i<N;i++) for (int j=0;j<N;j++){ float s=0; for(int k=0;k<N;k++) s+=A[i][k]*B[k][j]; R[i][j]=s; }
  gemm(A, B, C);
  double err=0; for(int i=0;i<N;i++) for(int j=0;j<N;j++) err+=std::fabs(C[i][j]-R[i][j]);
  printf("total_abs_err=%g\n", err);
  if (err > 1e-2) { printf("FAIL\n"); return 1; }
  printf("PASS\n"); return 0;
}
