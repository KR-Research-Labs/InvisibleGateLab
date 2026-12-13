"""Exploratory paired trials. All state transitions go through gate()."""

import argparse, csv, time, platform
from core import *


def frozen(**changes):
    p = {key: 0.0 for key in BASE}
    p.update(theta_0=0.4, chi_kub=1.0, eps=1e-12)
    p.update(changes)
    return p


def cases(h, n, seed):
    x, a, _ = init(n, seed)
    a[0] = 0.8
    a[1] = 0.4

    def case(name, y, p, pulse=0, end=-1):
        return (name, y.copy(), a.copy(), p, pulse, end)

    if h == 1:
        x[:4] = np.array([0.5, 0.5, 1, 0.8])[:, None]
        for alt in (0, 1):
            for val in (0.2, 0.7):
                x[4] = val
                yield case(
                    f"learn{alt}_{val}",
                    x,
                    frozen(alt=alt, chi_kub=0, alpha_P=1, kappa_fail=0.625, rho_P=1),
                )
    if h == 2:
        x[:4] = 1
        x[4] = 0.95
        for v in (0.3, 0.7, 1):
            x[5] = v
            yield case(f"V{v}", x, frozen(lambda_V=1, beta_S=0.12, eta=0.2))
    if h == 3:
        x[4] = 0.9
        for amp in (0, 0.4):
            yield case(f"pulse{amp}", x, frozen(beta_S=0.02), amp, 1)
    if h == 4:
        x[4, : n // 2] = 0
        x[4, n // 2 :] = 1
        for hom in (0, 0.15):
            yield case(
                f"hom{hom}", x, frozen(alpha_hom=hom, delta_W=0.04 if hom else 0)
            )
    if h == 5:
        for size in (n, 2 * n, 4 * n):
            y, a, _ = init(size, seed)
            y[:5] = 0.8
            for mode, psi in [("constant", 0.1), ("scaled", 0.1 / size), ("free", 0)]:
                yield case(
                    mode + str(size), y, frozen(alpha_V=0.25, delta_V=0.04, psi_V=psi)
                )
    if h == 6:
        x[4] = 0
        x[6] = 1
        for gamma in (0, 0.10, 0.18, 0.35):
            yield case(f"gamma{gamma}", x, frozen(gamma_P=gamma, beta_S=0.10))
    if h == 7:
        x[4] = 0.92
        x[3] = 0.6
        for rate in (0, 0.12):
            yield case(
                f"feedback{rate}",
                x,
                frozen(
                    alpha_Phi_neg=rate,
                    omega_M=0.5,
                    omega_E=0.25,
                    delta_Phi_neg=0.01,
                    delta_M=0.4,
                    delta_E=0.05,
                ),
                0.08,
                4,
            )
    if h == 8:
        x[:5] = 1
        for value in (0.25, 1.0):
            x[4] = value
            x[0] = 0.25 / value
            yield case(f"P{value}", x, frozen())
    if h == 9:
        x[4] = 0.65
        for beta in (0, 0.2):
            for social in (0, 0.8):
                yield case(
                    f"b{beta}_rho{social}",
                    x,
                    frozen(chi_kub=0, alpha_P=0.1, rho_P=social, beta_S=beta),
                )
    if h == 10:
        x[4] = 0.1
        for pulse in (0.35, 0.9):
            yield case(f"history{pulse}", x, frozen(), pulse, 0)
    if h == 11:
        x[6] = 1
        for start in (0, 0.001):
            x[4] = start
            for chi in (0, 0.5, 1):
                for gamma in (0.09, 0.14, 0.140001, 0.4):
                    yield case(
                        f"P{start}_chi{chi}_gamma{gamma}",
                        x,
                        frozen(
                            beta_S=0.14,
                            gamma_P=gamma,
                            chi_kub=chi,
                            alpha_P=0.35,
                            rho_P=0.65,
                        ),
                    )


def measure(t, x, a):
    c, k, r, e, p, v, f, d = x[:8]
    w = x[8:]
    q = c * k * r * e
    i = q * p
    n = p.size
    z = n // 2
    cross = w[:z, z:].sum() + w[z:, :z].sum()
    return [
        t,
        n,
        i.mean(),
        i.sum(),
        p.mean(),
        v.mean(),
        f.mean(),
        d.mean(),
        a[2].mean(),
        (q - i).mean(),
        cross / w.sum() if w.sum() else np.nan,
        np.mean(p == 0),
        hashlib.sha256(x.tobytes()).hexdigest(),
    ]


fields = "t N I total P V F D M gap cross zeros state_sha256".split()


def run(args):
    dest = Path(args.out)
    dest.mkdir(exist_ok=True, parents=True)
    cfg = vars(args).copy()
    cfg.pop("out")
    if args.backend >= 0:
        cfg["device_info"] = device(args.device)
    cfg["base"] = BASE
    cfg["platform"] = platform.platform()
    cfg["source"] = {
        str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest()
        for sub in ["src", "kernels", "analysis", "include"]
        for p in (ROOT / sub).rglob("*")
        if p.suffix in (".cl", ".py", ".c", ".cpp", ".h", ".inc")
    }
    mf = dest / "manifest.json"
    body = json.dumps(cfg, sort_keys=True, indent=2)
    if mf.exists() and mf.read_text() != body:
        raise ValueError("Different campaign, choose another output directory.")
    mf.write_text(body)
    for seed in range(args.seed, args.seed + args.reps):
        file = dest / f"seed{seed}.csv"
        if (
            file.exists()
            and file.with_suffix(".sha256").exists()
            and hashlib.sha256(file.read_bytes()).hexdigest()
            == file.with_suffix(".sha256").read_text()
        ):
            continue
        start = time.perf_counter()
        with file.with_suffix(".tmp").open("w", newline="") as stream:
            writer = csv.writer(stream)
            writer.writerow(["H", "seed", "arm", *fields])
            for h in [args.h] if args.h else range(1, 12):
                for name, x, a, p, pulse, end in cases(h, args.n, seed):
                    for t in range(args.steps + 1):
                        a[2] = pulse if t <= end else 0
                        if (
                            t in (0, 1, 2, 5, 10, 26, 36, 64, 120, args.steps)
                            or t % args.interval == 0
                        ):
                            writer.writerow(
                                [f"H{h:02d}", seed, name, *measure(t, x, a)]
                            )
                        if t < args.steps:
                            x = step(x, a, p, args.backend)
        file.with_suffix(".tmp").replace(file)
        file.with_suffix(".sha256").write_text(
            hashlib.sha256(file.read_bytes()).hexdigest()
        )
        print(seed, round(time.perf_counter() - start, 3), flush=True)


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--out", required=True)
    for key, value in dict(
        n=24, seed=101, reps=3, h=0, steps=160, interval=20, backend=-1, device=0
    ).items():
        p.add_argument("--" + key, type=int, default=value)
    args = p.parse_args()
    if not (
        2 <= args.n <= 4096
        and 0 <= args.h <= 11
        and min(args.steps, args.interval, args.reps) > 0
    ):
        p.error("range")
    run(args)
