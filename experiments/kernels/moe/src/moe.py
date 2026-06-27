"""moe bridged for Stream-HLS: routed top-k SwiGLU mixture-of-experts.

Expert weights live in __init__ (created gate_w[*], up_w[*], down_w[*] in order);
x and router_w follow at call time. This matches the original RNG order
(seed -> gate_w -> up_w -> down_w -> x -> router_w). The router (topk/where) is
data-dependent and is expected to defeat torch-mlir lowering (status lower-fail).
"""
import torch
import torch.nn as nn
import torch.nn.functional as Fn


def _rt(*shape):
    return torch.rand(*shape, dtype=torch.float32) * 2 - 1


DIMS = {"B": 4, "D": 16, "F": 32, "n_experts": 2, "n_active": 1}


class moe(nn.Module):
    def __init__(self, D, F, n_experts, n_active):
        super().__init__()
        self.n_experts = n_experts
        self.n_active = n_active
        self.gate_w = nn.ParameterList([nn.Parameter(torch.randn(D, F)) for _ in range(n_experts)])
        self.up_w = nn.ParameterList([nn.Parameter(torch.randn(D, F)) for _ in range(n_experts)])
        self.down_w = nn.ParameterList([nn.Parameter(torch.randn(F, D)) for _ in range(n_experts)])

    def forward(self, x, router_w):
        logits = x @ router_w
        vals, idx = torch.topk(logits, self.n_active, dim=-1)
        w = torch.softmax(vals, dim=-1)
        B, D = x.shape
        y = torch.zeros(B, D)
        for i in range(self.n_experts):
            rows, pos = torch.where(idx == i)
            if len(rows) == 0:
                continue
            proj = Fn.silu(x[rows] @ self.gate_w[i]) * (x[rows] @ self.up_w[i])
            y[rows] += (proj @ self.down_w[i]) * w[rows, pos, None]
        return y


CONFIG = {"class": "moe", "config": {"D": 16, "F": 32, "n_experts": 2, "n_active": 1},
          "input": (_rt(4, 16), _rt(16, 2))}


def bridge_check_io(dims):
    torch.manual_seed(42)
    m = moe(dims["D"], dims["F"], dims["n_experts"], dims["n_active"])
    x = torch.randn(dims["B"], dims["D"])
    router_w = torch.randn(dims["D"], dims["n_experts"])
    return m(x, router_w)
