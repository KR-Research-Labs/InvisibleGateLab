"""Descriptive plots and paired contrasts. No implicit hypothesis acceptance."""

from pathlib import Path
import sys, hashlib, json
import numpy as np
import pandas as pd
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
from scipy.optimize import minimize_scalar


def critical(a, r=0.8, theta=0.4, eta=0.2):
    if a == 1:
        return r * (1 - theta)
    left = (theta + eta) / (1 + eta * a)
    if left >= 1:
        return 0
    return -minimize_scalar(
        lambda x: -r * x * (1 - x) * ((1 + eta * a) * x - theta - eta) / (1 - a * x),
        bounds=(left, 1),
        method="bounded",
        options={"xatol": 1e-14},
    ).fun


def report(root):
    cfg = json.loads((root / "manifest.json").read_text())
    inputs = []
    for seed in range(cfg["seed"], cfg["seed"] + cfg["reps"]):
        path = root / f"seed{seed}.csv"
        if (
            hashlib.sha256(path.read_bytes()).hexdigest()
            != path.with_suffix(".sha256").read_text()
        ):
            raise ValueError(path)
        inputs.append(pd.read_csv(path))
    df = pd.concat(inputs)
    n = cfg["n"]
    last = df[df.t == cfg["steps"]]
    last.groupby(["H", "arm"])[["I", "P", "V", "total", "cross", "D", "gap"]].agg(
        ["mean", "min", "max"]
    ).to_csv(root / "summary.csv")
    rng = np.random.default_rng(42)
    rows = []
    metrics = {"H04": "cross", "H05": "V", "H08": "I", "H10": "I", "H11": "P"}
    with PdfPages(root / "exploration.pdf") as pdf:
        for h, block in df.groupby("H"):
            metric = metrics.get(h, "P")
            if h == "H11":
                block = block[block.arm.str.startswith("P0_chi0_")]
            fig, ax = plt.subplots(figsize=(10, 5.6), layout="constrained")
            for arm, run in block.groupby("arm"):
                traces = run.pivot(index="t", columns="seed", values=metric)
                ax.plot(traces.index, traces.mean(axis=1), label=arm, lw=2)
                ax.fill_between(
                    traces.index, traces.min(axis=1), traces.max(axis=1), alpha=0.12
                )
            wide = block[block.t == cfg["steps"]].pivot(
                index="seed", columns="arm", values=metric
            )
            for arm in wide.columns[1:]:
                delta = (wide[arm] - wide.iloc[:, 0]).to_numpy()
                lo, hi = np.quantile(
                    rng.choice(delta, (3000, len(delta))).mean(1), [0.025, 0.975]
                )
                rows.append(
                    [h, metric, arm, wide.columns[0], len(delta), delta.mean(), lo, hi]
                )
            ax.set(
                title=f"{h}   |   {metric}   •   {len(inputs)} Seeds   •   Mittel und Spannweite",
                xlabel="Schritt",
                ylabel=metric,
            )
            ax.grid(alpha=0.2)
            ax.legend(loc="center left", bbox_to_anchor=(1, 0.5))
            if h == "H11":
                ax.set_title("H11   |   P(0) = 0, χ = 0   •   ausgewählte Randtests")
            fig.savefig(root / (h + ".svg"))
            pdf.savefig(fig)
            plt.close(fig)
        a = np.linspace(0, 1, 201)
        b = np.array([critical(t) for t in a])
        fig, ax = plt.subplots(figsize=(9, 5), layout="constrained")
        ax.plot(a, b)
        ax.set(
            title="V1   |   r = 0,8    θ₀ = 0,4    η = 0,2    •    skalare Referenz",
            xlabel="Effektive Sichtbarkeit a",
            ylabel="Kritisches β",
        )
        ax.grid(alpha=0.2)
        pdf.savefig(fig)
        fig.savefig(root / "boundary.svg")
        plt.close(fig)
    pd.DataFrame(
        rows,
        columns=[
            "H",
            "metric",
            "arm",
            "reference",
            "seeds",
            "mean_difference",
            "bootstrap025",
            "bootstrap975",
        ],
    ).to_csv(root / "contrasts.csv", index=False)
    if "H10" in df.H.values:
        assert (
            df[(df.H == "H10") & (df.t >= 1)]
            .groupby(["seed", "t"])
            .state_sha256.nunique()
            .max()
            == 1
        )
    if "H11" in df.H.values:
        zero = df[(df.H == "H11") & (df.arm.str.startswith("P0_"))]
        assert (zero[zero.arm.str.endswith(("gamma0.09", "gamma0.14"))].P == 0).all()
        assert (
            zero[(zero.t == 1) & zero.arm.str.endswith("gamma0.140001")].P > 0
        ).all()


if __name__ == "__main__":
    report(Path(sys.argv[1]))
