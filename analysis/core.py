"""Checked NumPy views over the synchronous C17/OpenCL step."""

from pathlib import Path
import ctypes as ct
import json, os, hashlib
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
BASE = json.loads((ROOT / "configs/parameters.json").read_text())
B = Path(os.environ.get("GATE_BUILD", ROOT / "build")).resolve()
lib = ct.CDLL(
    str(
        next(
            p
            for p in (
                B / "gate.dll",
                B / "Release/gate.dll",
                B / "libgate.so",
                B / "libgate.dll",
            )
            if p.exists()
        )
    )
)
lib.gate_info.restype = ct.c_char_p
lib.gate.argtypes = [ct.c_int, ct.c_int] + [ct.c_void_p] * 5 + [ct.c_int]


def info():
    return lib.gate_info().decode(errors="replace")


def device(index):
    if lib.gate_device(index):
        raise RuntimeError(info())
    return info()


def step(x, aux, params, backend=-1, ids=None):
    n = aux.shape[1]
    k = x.shape[0] - 8
    if x.shape != (8 + k, n) or aux.shape != (3, n) or set(params) != set(BASE):
        raise ValueError("layout / keys")
    arrays = [
        np.array([params[key] for key in BASE], dtype=np.float64),
        aux,
        x,
        np.empty_like(x),
    ]
    if any(y.dtype != np.float64 or not y.flags.c_contiguous for y in arrays):
        raise ValueError("contiguous float64 required")
    if ids is not None and (
        ids.shape != (n, k) or ids.dtype != np.int32 or not ids.flags.c_contiguous
    ):
        raise ValueError("ids")
    rc = lib.gate(
        n,
        k,
        None if ids is None else ids.ctypes.data,
        *(y.ctypes.data for y in arrays),
        backend,
    )
    if rc:
        raise RuntimeError(f"gate {rc}: {info()}")
    return arrays[-1]


def init(n, seed, network="dense", k=0):
    rng = np.random.Generator(np.random.Philox(seed))
    if n < 1 or k < 0 or (k and k >= n) or n * (8 + (k or n)) * 8 > 700_000_000:
        raise ValueError("N/k or memory budget")
    x = np.zeros((8 + (k or n), n))
    x[:6] = np.clip(
        rng.normal(
            np.array([0.88, 0.88, 0.85, 0.82, 0.78, 0.75])[:, None], 0.04, (6, n)
        ),
        0,
        1,
    )
    aux = np.zeros((3, n))
    aux[0] = rng.uniform(0.75, 0.85, n)
    aux[1] = rng.uniform(0.53, 0.57, n)
    if k:
        ids = np.empty((n, k), np.int32)
        for i in range(n):
            z = rng.choice(n - 1, k, replace=False)
            ids[i] = z + (z >= i)
        x[8:] = 0.25
        return x, aux, ids
    w = x[8:]
    w[:] = 0.25
    if network == "random":
        w *= rng.random(w.shape) < 0.25
    elif network == "blocks":
        g = np.arange(n) < n // 2
        w[g[:, None] != g[None, :]] = 0.02
    elif network == "ring":
        w.fill(0)
        i = np.arange(n)
        w[i, (i + 1) % n] = w[i, (i - 1) % n] = 1
    elif network == "empty":
        w.fill(0)
    elif network != "dense":
        raise ValueError(network)
    np.fill_diagonal(w, 0)
    return x, aux, None


def checkpoint(path, x, aux, ids, metadata):
    path = Path(path)
    tmp = path.with_suffix(".tmp")
    with tmp.open("wb") as f:
        np.savez(
            f,
            x=x,
            aux=aux,
            ids=ids if ids is not None else np.array([]),
            meta=json.dumps(dict(metadata, format_version=1)),
        )
    tmp.replace(path)
    path.with_suffix(".sha256").write_text(
        hashlib.sha256(path.read_bytes()).hexdigest()
    )


def resume(path):
    path = Path(path)
    if (
        hashlib.sha256(path.read_bytes()).hexdigest()
        != path.with_suffix(".sha256").read_text()
    ):
        raise ValueError("checksum")
    with np.load(path, allow_pickle=False) as a:
        meta = json.loads(str(a["meta"]))
        if meta["format_version"] != 1:
            raise ValueError("version")
        return a["x"], a["aux"], a["ids"] if a["ids"].size else None, meta
