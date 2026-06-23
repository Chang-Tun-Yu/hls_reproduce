"""PyTorch source for the pytorch->step attention (SDPA core) benchmark.

Source representation the search maps FROM: scaled-dot-product attention with an
exp-normalize softmax (no max-subtraction). The artifact under evolution must
become a STeP `build_graph(dims) -> (graph, output_op)` reproducing it. No
`build_graph` here -> scores 0 by design.

Reference semantics (Q:(M,D), K:(N,D), V:(N,D)):

    scores = Q @ K^T ;  e = exp(scores)
    out    = (e @ V) / e.sum(dim=-1, keepdim=True)        # softmax(Q@K^T) @ V

NOTE: softmax needs exp/divide/row-sum, which require the Python STeP functional
executor (utils.step_executor) — the default step_perf sim cannot represent them.
"""

SEED = 42


# EVOLVE-BLOCK-START
def pytorch_reference(dims):
    """SDPA core in PyTorch. Replace with a STeP `build_graph(dims)`."""
    M, N, D = dims["M"], dims["N"], dims["D"]
    torch.manual_seed(SEED)
    Q = torch.randn(M, D)
    K = torch.randn(N, D)
    V = torch.randn(N, D)
    scores = Q @ K.T
    e = torch.exp(scores)
    return (e @ V) / e.sum(dim=-1, keepdim=True)
# EVOLVE-BLOCK-END
