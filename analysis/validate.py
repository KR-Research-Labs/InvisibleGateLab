from core import *
from types import SimpleNamespace
import tempfile, sys


def oracle(x, aux, p):
    b = SimpleNamespace(**p)
    c, h, a, e, z, v, f, d = x[:8]
    w = x[8:]
    r, t, m = aux

    def pi(y):
        return np.clip(y, 0, 1)

    q = c * h * a * e
    i = q * z
    vis = pi(v + b.gamma_V * f)
    mu = pi(m + b.delta_M * d)
    norm = w.sum(1) + b.eps
    norm = np.where(norm > 0, norm, np.inf)
    l = (w @ (vis * h)) / norm
    o = (w @ (z * (1 - b.lambda_V + b.lambda_V * vis * q))) / norm
    s = 1 - o
    loss = 1 - (1 - mu) * (1 - b.beta_S * s)
    cubic = r * (z - b.theta_0 - b.eta * s)
    local = b.alpha_P * (q - b.kappa_fail * e * (1 - q)) + b.rho_P * (o - t * z)
    dp = z * (1 - z) * (b.chi_kub * cubic + (1 - b.chi_kub) * local)
    if b.alt:
        dp = b.alpha_P * (q - z) + b.rho_P * (o - z)
    y = pi(
        np.array(
            [
                c
                + b.alpha_C * e * a * (1 - c)
                - b.delta_C * c * (1 - e)
                + b.gamma_C * f,
                h
                + (1 - h) * (b.kappa_K * e * a + b.alpha_K * l)
                - b.delta_K * h
                + b.gamma_K * f,
                a + b.alpha_A * i * (1 - a) - b.delta_A * mu * a + b.gamma_A * f,
                e
                + b.alpha_E * z * (1 - e)
                - b.beta_E * e * loss
                + b.gamma_E * f
                - b.delta_E * d,
                z + dp + b.gamma_P * f - loss,
                (1 - b.delta_V) * v
                + b.alpha_V * (1 - mu) * (1 - v) * i / (1 + b.psi_V * i.sum())
                + b.gamma_V * f,
                (1 - b.delta_Phi_pos) * f
                + b.alpha_Phi_pos * a * e * (1 - mu) * (1 - f),
                (1 - b.delta_Phi_neg) * d
                + b.alpha_Phi_neg * (b.omega_M * m + b.omega_E * (1 - e)) * (1 - d),
            ]
        )
    )
    mat = pi(
        (1 - b.delta_W) * w
        + (1 - b.sigma_W * mu[:, None])
        * (1 - w)
        * (b.alpha_hom * (1 - np.abs(z[:, None] - z)) + b.alpha_att * vis * i)
    )
    np.fill_diagonal(mat, 0)
    return np.vstack((y, mat))


def validate(backend):
    err = np.zeros(9)
    cases = 0
    for n in [1, 2, 7, 17, 64]:
        for chi in [0, 0.45, 1]:
            x, a, _ = init(n, 100 + n, "random")
            p = dict(BASE, chi_kub=chi)
            x[6:8] = 0.4
            for t in range(10):
                a[2] = 0.12 if t <= 2 else 0
                expected = oracle(x, a, p)
                new = step(x, a, p, backend)
                diff = np.max(abs(new - expected), axis=1)
                err = np.maximum(err, np.r_[diff[:8], diff[8:].max()])
                x = new
                cases += 1
    for b in [0, 0.08, 0.14, 0.999, 1.0]:
        for chi in [0, 0.5, 1]:
            p = dict(BASE, gamma_P=b, beta_S=b, chi_kub=chi)
            x, a, _ = init(13, 1)
            x[4] = 0
            x[6] = 1
            assert not step(x, a, p, backend)[4].any()
    x, a, ids = init(37, 34, k=6)
    assert np.allclose(
        step(x, a, BASE, backend, ids), step(x, a, BASE, -1, ids), atol=2e-6, rtol=0
    )
    with tempfile.TemporaryDirectory() as td:
        file = Path(td) / "test.npz"
        checkpoint(file, x, a, ids, dict(t=0, params=BASE))
        y, b, j, m = resume(file)
        assert np.array_equal(
            step(x, a, BASE, backend, ids), step(y, b, m["params"], backend, j)
        )
    print(backend, cases, "C K A E P V F D W", err)
    assert err.max() < (2e-6 if backend == 0 else 1e-12)


if __name__ == "__main__":
    validate(-1)
    if len(sys.argv) > 1:
        print(device(int(sys.argv[1])))
        validate(0)
        if "FP64 1" in info():
            validate(1)
    lib.gate_close()
