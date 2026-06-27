"""matmul bridged for Stream-HLS: dense A @ B  (A:(M,K), B:(K,N))."""
import torch
import torch.nn as nn


def _rt(*shape):
    return torch.rand(*shape, dtype=torch.float32) * 2 - 1


DIMS = {"M": 32, "K": 48, "N": 64}


class matmul(nn.Module):
    def forward(self, A, B):
        return torch.matmul(A, B)


CONFIG = {"class": "matmul", "config": {}, "input": (_rt(32, 48), _rt(48, 64))}


def bridge_check_io(dims):
    M, K, N = dims["M"], dims["K"], dims["N"]
    torch.manual_seed(42)
    A = torch.randn(M, K)
    B = torch.randn(K, N)
    return matmul()(A, B)
