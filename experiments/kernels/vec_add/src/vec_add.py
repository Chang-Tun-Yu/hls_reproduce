"""vec_add bridged for Stream-HLS: element-wise A + B (M,K)."""
import torch
import torch.nn as nn


def _rt(*shape):
    # Matches Stream-HLS utils.randTensor float semantics (rand in [-1, 1)),
    # used only for HLS golden-I/O shapes (values need not match the original).
    return torch.rand(*shape, dtype=torch.float32) * 2 - 1


DIMS = {"M": 32, "K": 48}


class vec_add(nn.Module):
    def forward(self, A, B):
        return A + B


CONFIG = {"class": "vec_add", "config": {}, "input": (_rt(32, 48), _rt(32, 48))}


def bridge_check_io(dims):
    """Reproduce the original RNG order (seed -> A -> B) and run the bridged module."""
    M, K = dims["M"], dims["K"]
    torch.manual_seed(42)
    A = torch.randn(M, K)
    B = torch.randn(M, K)
    return vec_add()(A, B)
