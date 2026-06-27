"""PyTorch source for the pytorch->step gated_mlp correctness benchmark.

Source representation the search maps FROM: a SwiGLU gated MLP in PyTorch. The
artifact under evolution must become a STeP `build_graph(dims) -> (graph,
output_op)` reproducing it. No `build_graph` here -> scores 0 by design.

Reference semantics (x : (B, D); gate/up : (D, F); down : (F, D)):

    y = down( silu(gate(x)) * up(x) )      # silu(v) = v / (1 + e^-v)
"""

SEED = 42


# EVOLVE-BLOCK-START
def pytorch_reference(dims):
    """SwiGLU gated MLP in PyTorch. Replace with a STeP `build_graph(dims)`.

    RNG order must match the reference: seed -> gate -> up -> down -> x."""
    B, D, F = dims["B"], dims["D"], dims["F"]
    torch.manual_seed(SEED)
    gate = torch.nn.Linear(D, F, bias=False)
    up = torch.nn.Linear(D, F, bias=False)
    down = torch.nn.Linear(F, D, bias=False)
    x = torch.randn(B, D)
    import torch.nn.functional as Fn
    return down(Fn.silu(gate(x)) * up(x))
# EVOLVE-BLOCK-END
