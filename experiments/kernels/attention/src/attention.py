"""attention bridged for Stream-HLS: SDPA core with exp-normalize softmax.

  scores = Q @ K^T ; e = exp(scores) ; out = (e @ V) / e.sum(-1, keepdim=True)
  Q:(M,D), K:(N,D), V:(N,D) -> out:(M,D)
"""
import torch
import torch.nn as nn


def _rt(*shape):
    return torch.rand(*shape, dtype=torch.float32) * 2 - 1


DIMS = {"M": 4, "N": 4, "D": 8}


class attention(nn.Module):
    def forward(self, Q, K, V):
        scores = Q @ K.transpose(-2, -1)
        e = torch.exp(scores)
        return (e @ V) / e.sum(dim=-1, keepdim=True)


CONFIG = {"class": "attention", "config": {}, "input": (_rt(4, 8), _rt(4, 8), _rt(4, 8))}


def bridge_check_io(dims):
    M, N, D = dims["M"], dims["N"], dims["D"]
    torch.manual_seed(42)
    Q = torch.randn(M, D)
    K = torch.randn(N, D)
    V = torch.randn(N, D)
    return attention()(Q, K, V)
