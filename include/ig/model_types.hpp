#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace ig {

inline double clip01(double x) noexcept {
  return std::min(1.0, std::max(0.0, x));
}

enum class PresetId : int {
  ExpA_Baseline = 0,       // Keine Manipulation, hohe Ausgangsentfaltung
  ExpB_PureManipulation,   // Nur externe Manipulation M(t), beta_S = 0
  ExpC_PureSocialFeedback, // Nur soziale Rückkopplung (M = 0)
  ExpD_CoupledTrap,        // Kombination M(t) + S_i(t)
  ExpE_SelfSustainingTrap, // Abschaltung M(t > T_ext) = 0 nach Unterschreiten
                           // von x_c
  ExpF_AIBreakout, // Explorationsfördernde KI Phi^+ hebt Gesellschaft über x_c
  V2_EmergentBistability, // chi_kub = 0: Selbststabilisierung rein aus Lernen &
                          // Beobachtung
  SaddleNode_LowVisibility, // a < 1: Unsichtbare Innovatoren zerstören oberen
                            // Attraktor
  Twin_Identifiability // Sigma^(1) vs Sigma^(2): Makro-Ununterscheidbarkeit
                       // trotz Mikro-Differenz
};

struct ModelParams {
  bool zero_test = false;
  // Population & Topologie
  int N = 240; // Agentenanzahl (bis 512 dicht O(N^2), darüber automatisch
               // dünnbesetzt O(N*k))
  int sparse_degree = 24; // Nachbarschaftsgrad für N > dense_limit
  int dense_limit = 512;  // Schwellwert für exakte NxN-Adjazenzevaluation
  uint32_t seed = 42;

  // Grundparameter der Potenzial- & Schwellendynamik
  double r_mean = 0.80;   // Anpassungsgeschwindigkeit r_i
  double r_spread = 0.05; // Heterogenität von r_i
  double theta_0 = 0.40;  // Basisschwelle theta_0
  double eta =
      0.25; // Kopplung sozialer Druck -> dynamische Schwelle theta_i(t)
  double beta_S = 0.15;   // Direkter gesellschaftlicher Konformitätsdruck
  double lambda_V = 0.70; // Gewichtung sichtbarer Vorbild-Innovationen vs.
                          // bloßer Wahrnehmung P_j
  double eps = 1e-9;      // Regularisierung im Nenner sum(W_ij) + eps

  // Homotopie V1 (kubisch) <-> V2 (rein emergent)
  double chi_kub =
      1.0; // 1.0 = V1 kubischer Term aktiv, 0.0 = V2 rein emergentes Lernen
  double alpha_P = 0.35; // V2: Positives Erfahrungslernen aus Q_i
  double kappa_fail =
      0.30; // V2: Dämpfung durch erfolglose Exploration E_i*(1 - Q_i)
  double rho_P = 0.65;    // V2: Soziale Beobachtungsverstärkung O_bar_i
  double tau_mean = 0.55; // V2: Anspruchsschwelle tau_i

  // Endogene Entwicklung von C_i, K_i, A_i, E_i
  double alpha_C = 0.04; // Kompetenzaufbau durch Exploration & Zugang
  double delta_C = 0.01; // Kompetenzverfall ohne Exploration
  double kappa_K = 0.03; // Eigenständiger Wissenserwerb
  double alpha_K = 0.06; // Sozialer Wissenstransfer über sichtbare Nachbarn
  double delta_K = 0.01; // Wissensalterung
  double alpha_A = 0.05; // Ressourcenzuwachs durch realisierte Innovation I_i
  double delta_A = 0.08; // Ressourcenentzug durch externe Manipulation mu_i
  double alpha_E = 0.06; // Explorationszuwachs durch Potenzialwahrnehmung P_i
  double beta_E = 0.12;  // Explorationsdämpfung durch Gesamtbegrenzung B_i

  // Externe zeitlich begrenzte Manipulation M_i(t) * 1_{t <= T_ext}
  double M_ext = 0.0; // Stärke der gezielten Einflussnahme
  int T_ext = 35;     // Zeitpunkt, ab dem Verursacher verschwindet (M_i = 0)

  // Ambivalente KI-Steuerung & Ko-Evolution (Phi^+, Phi^-)
  double init_Phi_pos = 0.0; // Startwert explorationsfördernde KI
  double init_Phi_neg = 0.0; // Startwert kontrollierende/passivierende KI
  double gamma_C = 0.02;
  double gamma_K = 0.03;
  double gamma_A = 0.03;
  double gamma_E = 0.03;
  double gamma_P = 0.04;
  double gamma_V = 0.04;
  double delta_E = 0.05;       // Passivierung der Exploration durch Phi^-
  double delta_M = 0.40;       // Verstärkung externer Begrenzung durch Phi^-
  double alpha_Phi_pos = 0.02; // Endogene Diffusion explorativer KI
  double delta_Phi_pos = 0.01;
  double alpha_Phi_neg = 0.02; // Endogene Diffusion kontrollierender KI
  double delta_Phi_neg = 0.01;
  double omega_M = 0.50;
  double omega_E = 0.25;

  // Sichtbarkeitsdynamik & Aufmerksamkeitsengpass
  double alpha_V = 0.25; // Sichtbarkeitsgewinn durch Innovation
  double delta_V = 0.04; // Sichtbarkeitsverfall
  double psi_V = 0.015;  // Aufmerksamkeitsengpass psi_V * sum(I_k)

  // Adaptive Graphendynamik W_ij(t)
  double alpha_hom = 0.05; // Homophilie-Bindungsrate (1 - |P_i - P_j|)
  double alpha_att = 0.12; // Vorbild-Attraktion (V_tilde_j * I_j)
  double delta_W = 0.03;   // Kantenverfall
  double sigma_W = 0.50;   // Netzwerkisolierung durch Manipulation mu_i

  // Initialverteilungen (Mittelwerte)
  double init_C = 0.88;
  double init_K = 0.88;
  double init_A = 0.85;
  double init_E = 0.82;
  double init_P = 0.78;
  double init_V = 0.75;
  double init_W = 0.25;
};

struct AgentStateSoA {
  int N = 0;
  bool use_dense_graph = true;
  int sparse_k = 24;

  // Aktueller Zustand t
  std::vector<double> C, K, A, E, P, V;
  std::vector<double> Phi_pos, Phi_neg;

  // Agentenspezifische Parameter
  std::vector<double> r, tau, M_base;

  // Abgeleitete Größen zum Zeitpunkt t
  std::vector<double> Q, I, V_tilde, O_bar, S, mu, B, theta_dyn;

  // Doppelpuffer für synchrones Update t -> t+1

  // Graph-Darstellung:
  // Dicht: N * N Matrix W[i * N + j]
  // Dünnbesetzt: N * sparse_k Nachbarindizes & Gewichte
  std::vector<double> W;
  std::vector<int> neighbors;

  void resize(int n, bool dense, int k);
};

struct StepMetrics {
  int step = 0;
  double macro_I = 0.0; // I(t) = 1/N sum Q_i(t) P_i(t)
  double mean_P = 0.0;  // Wahrgenommenes Potenzial
  double mean_Q = 0.0;  // C*K*A*E
  double mean_C = 0.0;
  double mean_K = 0.0;
  double mean_A = 0.0;
  double mean_E = 0.0;
  double mean_V = 0.0; // Sichtbarkeit
  double mean_V_tilde = 0.0;
  double mean_O_bar = 0.0;
  double mean_S = 0.0;     // Gesellschaftliche Begrenzung
  double mean_mu = 0.0;    // Effektive externe Manipulation
  double mean_B = 0.0;     // Kombinierte De-Morgan-Begrenzung
  double mean_theta = 0.0; // Dynamische Schwelle
  double mean_Phi_pos = 0.0;
  double mean_Phi_neg = 0.0;
  double mean_W = 0.0;    // Mittlere Netzwerkdichte
  double min_state = 0.0; // Kleinster Zustandswert (für Satz 1)
  double max_state = 0.0; // Größter Zustandswert (für Satz 1)
};

struct AnalyticalReport {
  // Satz 1: Beschränktheit
  bool boundedness_valid = true;
  double min_observed = 0.0;
  double max_observed = 1.0;

  // Satz 2: Kritischer Konformitätsdruck (a = 1)
  double beta_S_crit_ideal = 0.0; // r * (1 - theta_0)
  double x_c_ideal = 0.0;         // Analytische Schwelle x_c
  bool supercritical_ideal = false;

  // Satz 3: Sattel-Knoten-Bifurkation bei unvollständiger Sichtbarkeit (a < 1)
  double effective_a = 1.0; // a = 1 - lambda_V + lambda_V * V_tilde * Q
  double beta_S_crit_vis =
      0.0; // Numerisch exakte Sattel-Knoten-Schwelle beta_S^krit(a)
  bool has_upper_attractor = false;
  double x_low_star = 0.0;
  double x_c_vis = 0.0;
  double x_high_star = 1.0;

  // Satz 4: Emergente Bistabilität ohne kubischen Term (chi_kub = 0)
  bool v2_has_bistability = false;
  double v2_x_low = 0.0;
  double v2_x_thresh = 0.0;
  double v2_x_high = 0.0;

  // Satz 5: Identifizierbarkeit (nur im Twin-Modus aktiv)
  bool twin_active = false;
  double macro_I_diff = 0.0;   // |I^(1)(t) - I^(2)(t)|
  double micro_sig_diff = 0.0; // L1-Abstand in (V, W, A)
  bool macro_indistinguishable = false;

  // Diskretisierte Kurve g(x) auf 101 Stützstellen x in [0,1] für
  // Phasenporträt-Plot
  std::array<double, 101> gx_curve{};
  std::array<double, 101> gx_v2_curve{};
};

ModelParams make_preset(PresetId id);
const char *preset_name(PresetId id);
const char *preset_description(PresetId id);

} // namespace ig
