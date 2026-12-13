"""Replay a deterministic run from JSON or a checksum-protected checkpoint."""

from core import *
import argparse, csv

cli = argparse.ArgumentParser()
group = cli.add_mutually_exclusive_group(required=True)
group.add_argument("--config", type=Path)
group.add_argument("--resume", type=Path)
cli.add_argument("--until", type=int, required=True)
cli.add_argument("--out", type=Path, required=True)
cli.add_argument("--interval", type=int, default=100)
args = cli.parse_args()
if args.config:
    cfg = json.loads(args.config.read_text())
    x, a, ids = init(cfg["n"], cfg["seed"], cfg["network"], cfg["k"])
    for key, value in cfg["initial"].items():
        x["CKAEPVFD".index(key)] = value
    cfg["t"] = 0
else:
    x, a, ids, cfg = resume(args.resume)
if cfg["backend"] >= 0:
    print(device(cfg["device"]))
if args.until < cfg["t"] or args.interval < 1:
    cli.error("interval/time")
params = BASE | cfg["params"]
if cfg.get("parameters", params) != params:
    raise ValueError("parameter drift")
cfg["parameters"] = params
args.out.mkdir(parents=True, exist_ok=False)
with (args.out / "metrics.csv").open("w", newline="") as stream:
    writer = csv.writer(stream)
    writer.writerow(["t", "I", *"CKAEPVFD", "M", "mu", "W"])
    for t in range(cfg["t"], args.until + 1):
        a[2] = cfg["pulse"] if cfg["start"] <= t <= cfg["end"] else 0
        writer.writerow(
            [
                t,
                np.prod(x[:5], axis=0).mean(),
                *x[:8].mean(1),
                a[2].mean(),
                np.clip(a[2] + params["delta_M"] * x[7], 0, 1).mean(),
                x[8:].mean(),
            ]
        )
        if t == args.until or t % args.interval == 0:
            cfg["t"] = t
            checkpoint(args.out / f"step{t}.npz", x, a, ids, cfg)
        if t < args.until:
            x = step(x, a, params, cfg["backend"], ids)
