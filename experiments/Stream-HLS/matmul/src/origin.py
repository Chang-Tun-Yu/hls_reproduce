"""PyTorch source for the pytorch->step matmul correctness benchmark.

This is the SOURCE representation the search maps FROM: a plain PyTorch
implementation of dense matrix multiplication. The artifact under evolution must
become a STeP dataflow program — a `build_graph(dims) -> (graph, output_op)` —
that reproduces this computation. The evaluator prepends the StepTL import
scaffold, executes the file, and calls `build_graph(dims)`, so the PyTorch seed
below (which defines no `build_graph`) scores 0 by design: the search must
replace it with a correct STeP graph.

Reference semantics (A : (M, K), B : (K, N)):

    output[i, j] = sum_{k=0}^{K-1} A[i, k] * B[k, j]
"""

SEED = 42


# EVOLVE-BLOCK-START
def pytorch_reference(dims):
    """GEMM in PyTorch. Replace this with a STeP `build_graph(dims)` that returns
    (graph, output_op) computing the same tensor (contract over K)."""
    M, K, N = dims["M"], dims["K"], dims["N"]
    torch.manual_seed(SEED)
    A = torch.randn(M, K)
    B = torch.randn(K, N)
    return torch.matmul(A, B)
# EVOLVE-BLOCK-END
