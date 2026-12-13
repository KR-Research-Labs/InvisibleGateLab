#pragma once

#include "ig/model_types.hpp"
#include <array>
#include <vector>

namespace ig {

class MasterEngine {
public:
  MasterEngine();
  int backend = -1;

  void load_preset(PresetId id);
  void reset(const ModelParams &params);
  void update_params_live(const ModelParams &new_params);

  void step();
  void step_n(int count);

  const ModelParams &params() const noexcept { return params_; }
  const AgentStateSoA &state() const noexcept { return state_; }
  const StepMetrics &latest_metrics() const noexcept { return history_.back(); }
  const std::vector<StepMetrics> &history() const noexcept { return history_; }
  const AnalyticalReport &report() const noexcept { return report_; }
  PresetId active_preset() const noexcept { return active_preset_; }

  // Zwillingsuniversum Sigma^(2) für Theorem 5 (Identifizierbarkeit)
  bool is_twin_mode() const noexcept { return twin_enabled_; }
  const std::vector<StepMetrics> &twin_history() const noexcept {
    return twin_history_;
  }
  const StepMetrics &twin_latest_metrics() const noexcept {
    return twin_history_.back();
  }

  // 20-Bin-Histogramme für P_i und I_i
  std::array<int, 20> histogram_P() const;
  std::array<int, 20> histogram_I() const;

private:
  PresetId active_preset_ = PresetId::ExpE_SelfSustainingTrap;
  ModelParams params_{};
  AgentStateSoA state_{};
  std::vector<StepMetrics> history_{};
  AnalyticalReport report_{};
  int current_step_ = 0;

  // Zwillingsuniversum Sigma^(2): M = 0, überkritisches internes beta_S
  bool twin_enabled_ = false;
  ModelParams twin_params_{};
  AgentStateSoA twin_state_{};
  std::vector<StepMetrics> twin_history_{};

  static void init_universe(AgentStateSoA &s, const ModelParams &p);
  static StepMetrics compute_derived_and_metrics(AgentStateSoA &s,
                                                 const ModelParams &p,
                                                 int step_idx);
  void advance_universe(AgentStateSoA &s, const ModelParams &p, int step_idx);
  void evaluate_analytical_theorems();
};

} // namespace ig
