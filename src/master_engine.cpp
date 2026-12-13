#include "ig/master_engine.hpp"

#include "gate.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>
#include <stdexcept>

namespace ig {

void AgentStateSoA::resize(int n, bool dense, int k) {
  N = n;
  use_dense_graph = dense;
  sparse_k = std::min(k, std::max(1, n - 1));

  const size_t sz = static_cast<size_t>(N);
  C.assign(sz, 0.0);
  K.assign(sz, 0.0);
  A.assign(sz, 0.0);
  E.assign(sz, 0.0);
  P.assign(sz, 0.0);
  V.assign(sz, 0.0);
  Phi_pos.assign(sz, 0.0);
  Phi_neg.assign(sz, 0.0);

  r.assign(sz, 0.8);
  tau.assign(sz, 0.55);
  M_base.assign(sz, 0.0);

  Q.assign(sz, 0.0);
  I.assign(sz, 0.0);
  V_tilde.assign(sz, 0.0);
  O_bar.assign(sz, 0.0);
  S.assign(sz, 0.0);
  mu.assign(sz, 0.0);
  B.assign(sz, 0.0);
  theta_dyn.assign(sz, 0.4);

  if (use_dense_graph) {
    const size_t mat_sz = sz * sz;
    W.assign(mat_sz, 0.0);
    neighbors.clear();
  } else {
    const size_t sp_sz = sz * static_cast<size_t>(sparse_k);
    W.assign(sp_sz, 0.0);
    neighbors.assign(sp_sz, 0);
  }
}

ModelParams make_preset(PresetId id) {
  ModelParams p;
  switch (id) {
  case PresetId::ExpA_Baseline:
    p.M_ext = 0.0;
    p.beta_S = 0.04;
    p.eta = 0.18;
    p.theta_0 = 0.35;
    p.init_P = 0.80;
    p.init_V = 0.85;
    break;

  case PresetId::ExpB_PureManipulation:
    p.M_ext = 0.45;
    p.T_ext = 120;
    p.beta_S = 0.0;
    p.eta = 0.0;
    p.init_P = 0.78;
    break;

  case PresetId::ExpC_PureSocialFeedback:
    p.M_ext = 0.0;
    p.beta_S = 0.36;
    p.eta = 0.30;
    p.init_P = 0.42; // knapp unter Schwelle -> soziale Selbstbegrenzung
    break;

  case PresetId::ExpD_CoupledTrap:
    p.M_ext = 0.28;
    p.T_ext = 120;
    p.beta_S = 0.25;
    p.eta = 0.30;
    p.init_P = 0.75;
    break;

  case PresetId::ExpE_SelfSustainingTrap:
    // Verursacher drückt P unter x_c und verschwindet bei t = 35 komplett (M =
    // 0)
    p.M_ext = 0.34;
    p.T_ext = 35;
    p.beta_S = 0.16;
    p.eta = 0.28;
    p.theta_0 = 0.40;
    p.init_P = 0.78;
    break;

  case PresetId::ExpF_AIBreakout:
    // Start in Selbstbegrenzung, explorative KI Phi^+ hebt Gesellschaft über
    // x_c
    p.M_ext = 0.0;
    p.beta_S = 0.10;
    p.eta = 0.20;
    p.init_P = 0.32;
    p.init_Phi_pos = 0.82;
    p.gamma_P = 0.18;
    p.gamma_E = 0.06;
    p.gamma_V = 0.08;
    break;

  case PresetId::V2_EmergentBistability:
    // chi_kub = 0: Kein kubischer Term, Selbststabilisierung rein aus Lernen +
    // Beobachtung
    p.chi_kub = 0.0;
    p.alpha_P = 0.45;
    p.kappa_fail = 0.35;
    p.rho_P = 1.05;
    p.tau_mean = 0.48;
    p.beta_S = 0.06;
    p.M_ext = 0.32;
    p.T_ext = 40;
    p.init_P = 0.78;
    break;

  case PresetId::SaddleNode_LowVisibility:
    // Satz 3: Unsichtbare Innovatoren (V_init = 0.04, lambda_V = 0.92) ->
    // Sattel-Knoten-Kollaps
    p.M_ext = 0.0;
    p.beta_S = 0.24; // Unter r*(1-theta_0)=0.48, aber über beta_S^krit(a)!
    p.eta = 0.25;
    p.lambda_V = 0.92;
    p.init_V = 0.04;
    p.alpha_V = 0.02;
    p.init_P = 0.85;
    break;

  case PresetId::Twin_Identifiability:
    // Satz 5: Sigma^(1) mit historischem Schock M(t<=25)=0.40 vs Sigma^(2) mit
    // M=0, gleichem beta_S
    p.M_ext = 0.40;
    p.T_ext = 25;
    p.beta_S = 0.18;
    p.eta = 0.25;
    p.init_P = 0.75;
    break;
  }
  return p;
}

const char *preset_name(PresetId id) {
  static const char *names[] = {
      "A  Referenz",   "B  Puls",          "C  Sozial",
      "D  Gekoppelt",  "E  Nachlauf",      "F  KI-Foerderung",
      "V2  Lernregel", "V1  Sichtbarkeit", "Twin  Pulsvergleich"};
  return names[static_cast<int>(id)];
}
const char *preset_description(PresetId id) {
  static const char *labels[] = {
      "Referenz ohne externen Puls",
      "Puls mit beta_S=eta=0, endogene KI aktiv",
      "M=0 mit sozialer Kopplung",
      "Externer Puls und soziale Kopplung",
      "M aktiv bis einschliesslich t=35, danach interne Dynamik",
      "KI-Foerderung mit positivem Start-P",
      "Lernregel mit Puls, keine Vorgabe von theta",
      "V1 bei geringer Sichtbarkeit",
      "Gleicher Seed und beta, Kontrolle ohne externen Puls"};
  return labels[static_cast<int>(id)];
}
MasterEngine::MasterEngine() { load_preset(PresetId::ExpE_SelfSustainingTrap); }

void MasterEngine::load_preset(PresetId id) {
  active_preset_ = id;
  reset(make_preset(id));
}

void MasterEngine::reset(const ModelParams &params) {
  params_ = params;
  params_.N = std::clamp(params_.N, 16, 20000);
  current_step_ = 0;

  const bool dense = (params_.N <= params_.dense_limit);
  state_.resize(params_.N, dense, params_.sparse_degree);
  init_universe(state_, params_);

  history_.clear();
  history_.reserve(2048);
  history_.push_back(compute_derived_and_metrics(state_, params_, 0));

  // Zwillingsuniversum für Satz 5 vorbereiten
  twin_enabled_ = (active_preset_ == PresetId::Twin_Identifiability);
  twin_history_.clear();
  if (twin_enabled_) {
    twin_params_ = params_;
    twin_params_.M_ext = 0.0;
    twin_params_.T_ext = 0;
    twin_params_.beta_S = params_.beta_S;
    twin_params_.seed = params_.seed;

    twin_state_.resize(twin_params_.N, dense, twin_params_.sparse_degree);
    init_universe(twin_state_, twin_params_);
    twin_history_.reserve(2048);
    twin_history_.push_back(
        compute_derived_and_metrics(twin_state_, twin_params_, 0));
  }

  evaluate_analytical_theorems();
}

void MasterEngine::update_params_live(const ModelParams &new_params) {
  const int old_N = params_.N;
  const uint32_t old_seed = params_.seed;
  params_ = new_params;
  params_.N = std::clamp(params_.N, 16, 20000);

  if (params_.N != old_N || params_.seed != old_seed) {
    reset(params_);
    return;
  }

  // M_base für neue Parameter aktualisieren
  for (int i = 0; i < state_.N; ++i) {
    state_.M_base[i] = params_.M_ext;
  }

  history_.back() = compute_derived_and_metrics(state_, params_, current_step_);
  if (twin_enabled_) {
    twin_params_ = params_;
    twin_params_.M_ext = 0;
    twin_params_.T_ext = 0;
    twin_history_.back() =
        compute_derived_and_metrics(twin_state_, twin_params_, current_step_);
  }
  evaluate_analytical_theorems();
}

void MasterEngine::init_universe(AgentStateSoA &s, const ModelParams &p) {
  std::mt19937 rng(p.seed);
  std::normal_distribution<double> jitter(0.0, 0.04);
  std::uniform_real_distribution<double> uni(0.0, 1.0);

  for (int i = 0; i < s.N; ++i) {
    s.C[i] = clip01(p.init_C + jitter(rng));
    s.K[i] = clip01(p.init_K + jitter(rng));
    s.A[i] = clip01(p.init_A + jitter(rng));
    s.E[i] = clip01(p.init_E + jitter(rng));
    s.P[i] = clip01(p.init_P + jitter(rng));
    if (p.zero_test)
      s.P[i] = 0;
    s.V[i] = clip01(p.init_V + jitter(rng));
    s.Phi_pos[i] = clip01(p.init_Phi_pos + 0.5 * jitter(rng));
    s.Phi_neg[i] = clip01(p.init_Phi_neg + 0.5 * jitter(rng));

    s.r[i] = std::max(
        0.05, std::min(1.0, p.r_mean + (uni(rng) - 0.5) * 2.0 * p.r_spread));
    s.tau[i] = clip01(p.tau_mean + 0.5 * jitter(rng));
    if (p.zero_test) {
      s.Phi_pos[i] = 1;
      s.Phi_neg[i] = 0;
    }
    s.M_base[i] = clip01(p.M_ext);
  }

  if (s.use_dense_graph) {
    for (int i = 0; i < s.N; ++i) {
      for (int j = 0; j < s.N; ++j) {
        if (i == j) {
          s.W[i * s.N + j] = 0.0;
        } else {
          s.W[i * s.N + j] = clip01(p.init_W + jitter(rng));
        }
      }
    }
  } else {
    std::uniform_int_distribution<int> node_dist(0, s.N - 1);
    for (int i = 0; i < s.N; ++i) {
      for (int slot = 0; slot < s.sparse_k; ++slot) {
        int j = node_dist(rng);
        if (j == i)
          j = (i + 1) % s.N;
        const size_t idx = static_cast<size_t>(i) * s.sparse_k + slot;
        s.neighbors[idx] = j;
        s.W[idx] = clip01(p.init_W + jitter(rng));
      }
    }
  }
}

StepMetrics MasterEngine::compute_derived_and_metrics(AgentStateSoA &s,
                                                      const ModelParams &p,
                                                      int step_idx) {
  const int N = s.N;
  const double ext_active = (step_idx <= p.T_ext) ? 1.0 : 0.0;

  // 1. Individuelle Größen Q_i, I_i, V_tilde_i, mu_i
  for (int i = 0; i < N; ++i) {
    s.Q[i] = s.C[i] * s.K[i] * s.A[i] * s.E[i];
    s.I[i] = s.Q[i] * s.P[i];
    s.V_tilde[i] = clip01(s.V[i] + p.gamma_V * s.Phi_pos[i]);
    const double m_ext_i = s.M_base[i] * ext_active;
    s.mu[i] = clip01(m_ext_i + p.delta_M * s.Phi_neg[i]);
  }

  // 2. Gewichtete soziale Beobachtung O_bar_i, Begrenzung S_i, B_i, dynamic
  // theta_i
  std::vector<double> row_w_sum(static_cast<size_t>(N), 0.0);
  const long long w_count = s.use_dense_graph
                                ? static_cast<long long>(N) * (N - 1)
                                : static_cast<long long>(N) * s.sparse_k;

  for (int i = 0; i < N; ++i) {
    double w_sum = 0.0;
    double o_num = 0.0;

    if (s.use_dense_graph) {
      const size_t row = static_cast<size_t>(i) * N;
      for (int j = 0; j < N; ++j) {
        if (i == j)
          continue;
        const double w_ij = s.W[row + j];
        w_sum += w_ij;
        const double obs_j =
            s.P[j] * (1.0 - p.lambda_V + p.lambda_V * s.V_tilde[j] * s.Q[j]);
        o_num += w_ij * obs_j;
      }
    } else {
      const size_t row = static_cast<size_t>(i) * s.sparse_k;
      for (int slot = 0; slot < s.sparse_k; ++slot) {
        const int j = s.neighbors[row + slot];
        const double w_ij = s.W[row + slot];
        w_sum += w_ij;
        const double obs_j =
            s.P[j] * (1.0 - p.lambda_V + p.lambda_V * s.V_tilde[j] * s.Q[j]);
        o_num += w_ij * obs_j;
      }
    }

    row_w_sum[i] = w_sum;
    const double o_bar = o_num / (w_sum + p.eps);
    const double s_i = 1.0 - o_bar;
    const double b_i = p.beta_S * s_i + s.mu[i] * (1 - p.beta_S * s_i);

    s.O_bar[i] = o_bar;
    s.S[i] = s_i;
    s.B[i] = b_i;
    s.theta_dyn[i] = p.theta_0 + p.eta * s_i;
  }

  double sum_W = 0.0;
  for (int i = 0; i < N; ++i) {
    sum_W += row_w_sum[i];
  }

  // 3. Makroskopische Aggregation
  StepMetrics m;
  m.step = step_idx;
  m.min_state = 1.0;
  m.max_state = 0.0;

  for (int i = 0; i < N; ++i) {
    m.macro_I += s.I[i];
    m.mean_P += s.P[i];
    m.mean_Q += s.Q[i];
    m.mean_C += s.C[i];
    m.mean_K += s.K[i];
    m.mean_A += s.A[i];
    m.mean_E += s.E[i];
    m.mean_V += s.V[i];
    m.mean_V_tilde += s.V_tilde[i];
    m.mean_O_bar += s.O_bar[i];
    m.mean_S += s.S[i];
    m.mean_mu += s.mu[i];
    m.mean_B += s.B[i];
    m.mean_theta += s.theta_dyn[i];
    m.mean_Phi_pos += s.Phi_pos[i];
    m.mean_Phi_neg += s.Phi_neg[i];

    const double lo = std::min({s.C[i], s.K[i], s.A[i], s.E[i], s.P[i], s.V[i],
                                s.I[i], s.Phi_pos[i], s.Phi_neg[i]});
    const double hi = std::max({s.C[i], s.K[i], s.A[i], s.E[i], s.P[i], s.V[i],
                                s.I[i], s.Phi_pos[i], s.Phi_neg[i]});
    m.min_state = std::min(m.min_state, lo);
    m.max_state = std::max(m.max_state, hi);
  }

  for (double w : s.W) {
    m.min_state = std::min(m.min_state, w);
    m.max_state = std::max(m.max_state, w);
  }
  const double inv_N = 1.0 / static_cast<double>(N);
  m.macro_I *= inv_N;
  m.mean_P *= inv_N;
  m.mean_Q *= inv_N;
  m.mean_C *= inv_N;
  m.mean_K *= inv_N;
  m.mean_A *= inv_N;
  m.mean_E *= inv_N;
  m.mean_V *= inv_N;
  m.mean_V_tilde *= inv_N;
  m.mean_O_bar *= inv_N;
  m.mean_S *= inv_N;
  m.mean_mu *= inv_N;
  m.mean_B *= inv_N;
  m.mean_theta *= inv_N;
  m.mean_Phi_pos *= inv_N;
  m.mean_Phi_neg *= inv_N;
  m.mean_W = (w_count > 0) ? (sum_W / static_cast<double>(w_count)) : 0.0;

  return m;
}

void MasterEngine::advance_universe(AgentStateSoA &s, const ModelParams &p,
                                    int step_idx) {
  const int N = s.N;
  const double ext_active = (step_idx <= p.T_ext) ? 1.0 : 0.0;

  // Pack the eight SoA fields and directed graph into the C ABI.
  double par[G_COUNT]{};
#include "pack.inc"
  const int k = s.use_dense_graph ? N : s.sparse_k;
  std::vector<double> x(size_t(N) * (8 + k)), out(x.size()), aux(3 * N);
  std::vector<double> *fields[] = {&s.C, &s.K,       &s.A,       &s.E, &s.P,
                                   &s.V, &s.Phi_pos, &s.Phi_neg, &s.W};
  for (int h = 0; h < 9; h++)
    std::copy(fields[h]->begin(), fields[h]->end(), x.begin() + h * N);
  for (int i = 0; i < N; i++) {
    aux[i] = s.r[i];
    aux[N + i] = s.tau[i];
    aux[2 * N + i] = ext_active * s.M_base[i];
  }
  int err = gate(N, k, s.use_dense_graph ? nullptr : s.neighbors.data(), par,
                 aux.data(), x.data(), out.data(), backend);
  if (err)
    throw std::runtime_error(std::to_string(err) + " " + gate_info());
  for (int h = 0; h < 9; h++)
    std::copy_n(out.begin() + h * N, fields[h]->size(), fields[h]->begin());
}

void MasterEngine::step() {
  advance_universe(state_, params_, current_step_);
  ++current_step_;
  history_.push_back(
      compute_derived_and_metrics(state_, params_, current_step_));

  if (twin_enabled_) {
    advance_universe(twin_state_, twin_params_, current_step_ - 1);
    twin_history_.push_back(
        compute_derived_and_metrics(twin_state_, twin_params_, current_step_));
  }

  evaluate_analytical_theorems();
}

void MasterEngine::step_n(int count) {
  for (int s = 0; s < count; ++s) {
    step();
  }
}

void MasterEngine::evaluate_analytical_theorems() {
  const StepMetrics &m = history_.back();
  AnalyticalReport rep;

  // Satz 1: Beschränktheit I(t) in [0,1] und aller Zustandsvariablen in [0,1]
  rep.min_observed = m.min_state;
  rep.max_observed = m.max_state;
  rep.boundedness_valid = (m.macro_I >= -1e-12 && m.macro_I <= 1.0 + 1e-12) &&
                          (m.min_state >= -1e-12 && m.max_state <= 1.0 + 1e-12);

  // Satz 2: Kritischer gesellschaftlicher Konformitätsdruck (ideale
  // Sichtbarkeit a = 1)
  const double r = params_.r_mean;
  const double th0 = params_.theta_0;
  const double eta = params_.eta;
  const double bS = params_.beta_S;

  rep.beta_S_crit_ideal = r * (1.0 - th0);
  const double b_term = th0 + eta;
  const double disc =
      b_term * b_term + (4.0 * (1.0 + eta) * bS) / std::max(1e-9, r);
  rep.x_c_ideal =
      (b_term + std::sqrt(std::max(0.0, disc))) / (2.0 * (1.0 + eta));
  rep.supercritical_ideal =
      (bS >= rep.beta_S_crit_ideal) || (rep.x_c_ideal >= 1.0);

  // Satz 3: Sattel-Knoten-Bifurkation bei unvollständiger Sichtbarkeit (a < 1)

  // Frozen scalar approximation. Preserve the observed V,Q covariance.
  double vq = 0, dq = 0;
  for (int i = 0; i < state_.N; i++) {
    vq += state_.V_tilde[i] * state_.Q[i];
    dq += state_.Q[i] - params_.kappa_fail * state_.E[i] * (1 - state_.Q[i]);
  }
  const double a =
      clip01(1 - params_.lambda_V + params_.lambda_V * vq / state_.N);
  rep.effective_a = a;
  double chi = params_.chi_kub;
  double u =
      -chi * r * (th0 + eta) + (1 - chi) * params_.alpha_P * dq / state_.N;
  double v = chi * r * (1 + eta * a) +
             (1 - chi) * params_.rho_P * (a - params_.tau_mean);
  auto drift = [&](double x) {
    return x * (1 - x) * (u + v * x) - bS * (1 - a * x);
  };
  for (int i = 0; i <= 100; i++)
    rep.gx_curve[i] = drift(i / 100.);
  // V1: maximize the positive branch, independent of plot resolution.
  auto ratio = [&](double x) {
    return r * x * (1 - x) * ((1 + eta * a) * x - th0 - eta) / (1 - a * x);
  };
  double l = (th0 + eta) / (1 + eta * a), h = 1;
  if (a == 1)
    rep.beta_S_crit_vis = rep.beta_S_crit_ideal;
  else if (l < 1) {
    for (int k = 0; k < 75; k++) {
      double lo = (2 * l + h) / 3, hi = (l + 2 * h) / 3;
      if (ratio(lo) < ratio(hi))
        l = lo;
      else
        h = hi;
    }
    rep.beta_S_crit_vis = ratio((l + h) / 2);
  }
  // Split the cubic at its stationary points. Include tangent zeros.
  std::vector<double> cuts{0, 1}, roots;
  double A = -3 * v, B = 2 * (v - u), C = u + bS * a;
  auto add = [&](double t) {
    if (t > 0 && t < 1)
      cuts.push_back(t);
  };
  if (A != 0 && B * B >= 4 * A * C) {
    double z = std::sqrt(B * B - 4 * A * C);
    add((-B + z) / (2 * A));
    add((-B - z) / (2 * A));
  } else if (A == 0 && B != 0)
    add(-C / B);
  std::sort(cuts.begin(), cuts.end());
  for (size_t j = 0; j < cuts.size(); j++) {
    double left = cuts[j];
    if (std::abs(drift(left)) < 1e-12)
      roots.push_back(left);
    if (!j)
      continue;
    double right = left;
    left = cuts[j - 1];
    if (drift(left) * drift(right) >= 0)
      continue;
    for (int iter = 0; iter < 60; iter++) {
      double mid = (left + right) / 2;
      if (drift(left) * drift(mid) <= 0)
        right = mid;
      else
        left = mid;
    }
    roots.push_back((left + right) / 2);
  }
  std::sort(roots.begin(), roots.end());
  auto slope = [&](double z) { return 1 + (A * z + B) * z + C; };
  bool low = bS > 0 || slope(0) < 1;
  for (double z : roots)
    if (z > 0 && z < 1 && slope(z) > 1 + 1e-9)
      rep.x_c_vis = z;
  for (double z : roots)
    if (low && rep.x_c_vis > 0 && z > rep.x_c_vis &&
        (z == 1 ? slope(z) < 1 - 1e-9 : std::abs(slope(z)) < 1 - 1e-9)) {
      rep.has_upper_attractor = true;
      rep.x_high_star = z;
    }
  // Satz 5: Identifizierbarkeit im Twin-Modus
  rep.twin_active = twin_enabled_;
  if (twin_enabled_ && !twin_history_.empty()) {
    const StepMetrics &tm = twin_history_.back();
    rep.macro_I_diff = std::abs(m.macro_I - tm.macro_I);
    rep.micro_sig_diff = std::abs(m.mean_V - tm.mean_V) +
                         std::abs(m.mean_W - tm.mean_W) +
                         std::abs(m.mean_A - tm.mean_A);
  }

  report_ = rep;
}

std::array<int, 20> MasterEngine::histogram_P() const {
  std::array<int, 20> bins{};
  for (double val : state_.P) {
    int idx = std::min(19, std::max(0, static_cast<int>(val * 20.0)));
    ++bins[idx];
  }
  return bins;
}

std::array<int, 20> MasterEngine::histogram_I() const {
  std::array<int, 20> bins{};
  for (double val : state_.I) {
    int idx = std::min(19, std::max(0, static_cast<int>(val * 20.0)));
    ++bins[idx];
  }
  return bins;
}

} // namespace ig
