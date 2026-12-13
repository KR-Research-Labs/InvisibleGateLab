"""H11: separate immediate exit and later recovery."""

from pathlib import Path
import numpy as np
import pandas as pd
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

root = Path(__file__).resolve().parents[1] / "results"
data = pd.concat(
    [
        pd.read_csv(x)
        for folder in ("series", "replication")
        for x in (root / folder).glob("seed*.csv")
    ]
)
sample = data[(data.H == "H11") & data.arm.str.match(r"^P0_chi.*gamma0\.140001$")]
summary = sample.groupby(["arm", "t"]).P.agg(["min", "max", "mean", "count"])
summary.to_csv(root / "H11.csv")
fig, ax = plt.subplots(figsize=(9, 5), layout="constrained")
for (arm, group), col in zip(sample.groupby("arm"), ["#077e74", "#bc5d16", "#343a9a"]):
    z = group[group.t > 0].groupby("t").P.agg(["min", "mean", "max"])
    print(arm, z.iloc[-1])
    ax.plot(z.index, z["mean"], ".-", color=col, label="χ = " + arm[6:].split("_")[0])
    ax.fill_between(z.index, z["min"], z["max"], color=col, alpha=0.16)
ax.set_yscale("log")
ax.set(
    title="H11   |   Gleicher Austritt, unterschiedliche Entwicklung",
    xlabel="Schritte ab P = 0  •  erster Messwert bei t = 1",
    ylabel="Mittleres P  (logarithmisch)",
)
ax.legend()
ax.grid(alpha=0.18)
fig.suptitle(
    "β = 0,14     γ = 0,140001     F = 1     μ = 0     •     60 Seeds, Mittel und Spannweite",
    fontsize=10,
)
fig.savefig(root / "H11.svg")
