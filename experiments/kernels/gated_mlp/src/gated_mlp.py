"""gated_mlp bridged for Stream-HLS: SwiGLU  down(silu(gate(x)) * up(x)).

x:(B,D); gate/up: Linear(D,F,bias=False); down: Linear(F,D,bias=False).
__init__ creates gate, up, down in that order so the RNG sequence
(seed -> gate -> up -> down -> x) matches the original reference exactly.
"""
import torch
import torch.nn as nn
import torch.nn.functional as Fn


def _rt(*shape):
    return torch.rand(*shape, dtype=torch.float32) * 2 - 1


DIMS = {"B": 4, "D": 32, "F": 48}


class gated_mlp(nn.Module):
    def __init__(self, D, F):
        super().__init__()
        self.gate = nn.Linear(D, F, bias=False)
        self.up = nn.Linear(D, F, bias=False)
        self.down = nn.Linear(F, D, bias=False)

    def forward(self, x):
        return self.down(Fn.silu(self.gate(x)) * self.up(x))


CONFIG = {"class": "gated_mlp", "config": {"D": 32, "F": 48}, "input": (_rt(4, 32),)}


def bridge_check_io(dims):
    B, D, F = dims["B"], dims["D"], dims["F"]
    torch.manual_seed(42)
    m = gated_mlp(D, F)
    x = torch.randn(B, D)
    return m(x)
