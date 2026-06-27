"""PyTorch source for the pytorch->step moe_routed correctness benchmark.

Source representation the search maps FROM: a routed top-k SwiGLU Mixture-of-
Experts in PyTorch. The artifact under evolution must become a STeP `build_graph`
reproducing it. No `build_graph` here -> scores 0 by design.

Reference semantics (see fixed/reference.py):
    router_logits = x @ Wr ; (vals, idx) = topk(logits, n_active)
    weights = softmax(vals)
    y[t] = sum_k weights[t,k] * down_e( silu(gate_e(x_t)) * up_e(x_t) )   e=idx[t,k]

NOTE: the routing (top-k / softmax) is computed in Python at graph-build time and
baked into the STeP graph (SelectGen / FlatPartition). The graph's compute uses
matmul/silu/mul. Stage-1 validation uses the Python STeP executor; full routing-op
support in the executor is the residual piece for this kernel.
"""

SEED = 42


# EVOLVE-BLOCK-START
def pytorch_reference(dims):
    """Routed MoE in PyTorch (see fixed/reference.py::compute_gold for the exact
    RNG order). Replace with a STeP `build_graph(dims)`."""
    import torch.nn.functional as Fn
    B, D, Fd = dims["B"], dims["D"], dims["F"]
    n_experts, n_active = dims["n_experts"], dims["n_active"]
    torch.manual_seed(SEED)
    gate_w = [torch.randn(D, Fd) for _ in range(n_experts)]
    up_w = [torch.randn(D, Fd) for _ in range(n_experts)]
    down_w = [torch.randn(Fd, D) for _ in range(n_experts)]
    x = torch.randn(B, D)
    router_w = torch.randn(D, n_experts)
    logits = x @ router_w
    vals, idx = torch.topk(logits, n_active, dim=-1)
    w = torch.softmax(vals, dim=-1)
    y = torch.zeros(B, D)
    for i in range(n_experts):
        rows, pos = torch.where(idx == i)
        if len(rows) == 0:
            continue
        proj = Fn.silu(x[rows] @ gate_w[i]) * (x[rows] @ up_w[i])
        y[rows] += (proj @ down_w[i]) * w[rows, pos, None]
    return y
# EVOLVE-BLOCK-END
