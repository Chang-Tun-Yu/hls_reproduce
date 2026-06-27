"""PyTorch source for the pytorch->step vec_add correctness benchmark.

This is the SOURCE representation the search maps FROM: a plain PyTorch
implementation of element-wise addition. The artifact under evolution must
become a STeP dataflow program — a `build_graph(dims) -> (graph, output_op)` —
that reproduces this computation. The evaluator prepends the StepTL import
scaffold, executes the file, and calls `build_graph(dims)`, so the PyTorch seed
below (which defines no `build_graph`) scores 0 by design: the search must
replace it with a correct STeP graph.

Reference semantics (A, B : (M, K)):

    output[i, j] = A[i, j] + B[i, j]
"""

SEED = 42


# EVOLVE-BLOCK-START
def pytorch_reference(dims):
    """Element-wise add in PyTorch. Replace this with a STeP `build_graph(dims)`
    that returns (graph, output_op) computing the same tensor."""
    M, K = dims["M"], dims["K"]
    torch.manual_seed(SEED)
    A = torch.randn(M, K)
    B = torch.randn(M, K)
    return A + B
# EVOLVE-BLOCK-END
