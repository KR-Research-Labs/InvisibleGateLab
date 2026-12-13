#include "gate.h"
#include <math.h>
#include <stddef.h>

#include "../kernels/params.cl"

#include "../kernels/model.cl"
int dispatch(int, int, const int *, const double *, const double *,
             const double *, double *, double, int);
int gate(int n, int k, const int *ids, const double *cfg, const double *aux,
         const double *x, double *next, int backend) {
  if (n < 1 || n > 10000000 || k < 1 || k > n || (!ids && k != n) || !cfg ||
      !aux || !x || !next || next == x || backend < -1 || backend > 1)
    return -1;
  for (int b = 0; b < G_COUNT; b++)
    if (!isfinite(cfg[b]) || cfg[b] < 0 || cfg[b] > 1e10)
      return -2;
  if (cfg[G_beta_S] > 1 || cfg[G_chi_kub] > 1 || cfg[G_theta_0] > 1 ||
      cfg[G_lambda_V] > 1 || cfg[G_sigma_W] > 1 || cfg[G_alt] > 1)
    return -2;
  size_t count = (size_t)n * (8 + k);
  for (size_t h = 0; h < count; h++)
    if (!(x[h] >= 0 && x[h] <= 1))
      return -3;
  if (ids)
    for (size_t h = 0; h < (size_t)n * k; h++)
      if (ids[h] < 0 || ids[h] >= n)
        return -4;
  double total = 0;
  for (int i = 0; i < n; i++) {
    if (!(aux[i] >= 0 && aux[i] <= 1e10 && aux[n + i] >= 0 &&
          aux[n + i] <= 1e10 && aux[2 * n + i] >= 0 && aux[2 * n + i] <= 1))
      return -5;
    if (!ids && x[8 * n + (size_t)i * n + i] != 0)
      return -6;
    total += x[i] * x[n + i] * x[2 * n + i] * x[3 * n + i] * x[4 * n + i];
  }
  if (backend >= 0) {
    int code = dispatch(n, k, ids, cfg, aux, x, next, total, backend);
    if (code)
      return code;
  } else {
#ifdef _OPENMP
#pragma omp parallel for if (n >= 1024)
#endif
    for (int i = 0; i < n; i++)
      row(n, k, ids, cfg, aux, x, next, total, i);
  }
  for (size_t h = 0; h < count; h++)
    if (!(next[h] >= 0 && next[h] <= 1))
      return -7;
  return 0;
}
