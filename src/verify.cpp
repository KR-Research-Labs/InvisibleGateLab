#include "gate.h"
#include "ig/master_engine.hpp"
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
int main(int argc, char **argv) try {
  using namespace ig;
  std::string mode = argc > 1 ? argv[1] : "verify";
  if (mode == "devices") {
    int j = 0;
    while (!gate_device(j)) {
      std::cout << gate_info() << "\n";
      j++;
    }
    return j ? 0 : 1;
  }
  if (mode != "verify" && mode != "compare") {
    std::cerr
        << "tig devices | verify | compare [seeds [backend -1/0/1 [device]]]\n";
    return 2;
  }
  int reps = argc > 2 ? std::stoi(argv[2]) : 1;
  int backend = argc > 3 ? std::stoi(argv[3]) : -1;
  if (backend >= 0 && gate_device(argc > 4 ? std::stoi(argv[4]) : 0))
    throw std::runtime_error(gate_info());
  if (reps < 1 || reps > 100000)
    throw std::invalid_argument("seeds");
  std::cout << "preset,version,seed,t,I,P,V,F,D,mu,B,Q,backend\n"
            << std::setprecision(15);
  for (int i = 0; i < 9; i++)
    for (int variant = 0; variant < 4; variant++) {
      if (variant > 0 && (mode != "compare" || (i != 0 && i != 5 && i != 6)))
        continue;
      for (int seed = 1; seed <= reps; seed++) {
        MasterEngine e;
        e.backend = backend;
        e.load_preset(static_cast<PresetId>(i));
        auto p = e.params();
        p.seed = reps == 1 ? 42 : seed;
        if (variant == 1 || variant == 2) {
          if (i == 0) {
            p.beta_S = .08;
            p.eta = .20;
            p.theta_0 = .40;
            p.init_P = .72;
            p.init_V = .82;
          }
          if (i == 5) {
            p.beta_S = .14;
            p.eta = .22;
            p.init_Phi_pos = .75;
            p.gamma_P = .09;
            p.gamma_E = .05;
            p.gamma_V = .06;
          }
          if (i == 6) {
            p.alpha_P = .42;
            p.rho_P = .85;
            p.tau_mean = .52;
            p.beta_S = .14;
            p.M_ext = .28;
            p.init_P = .76;
          }
        }
        if (variant >= 2)
          p.beta_S = 0;
        e.reset(p);
        for (int t : {0, 26, 36, 64, 120, 396}) {
          e.step_n(t - e.latest_metrics().step);
          auto m = e.latest_metrics();
          if (!e.report().boundedness_valid)
            throw std::runtime_error("bounds");
          const char *names[] = {"zip", "text", "text_beta0", "zip_beta0"};
          std::cout << i << ',' << names[variant] << ',' << p.seed << ',' << t
                    << ',' << m.macro_I << ',' << m.mean_P << ','
                    << m.mean_V_tilde << ',' << m.mean_Phi_pos << ','
                    << m.mean_Phi_neg << ',' << m.mean_mu << ',' << m.mean_B
                    << ',' << m.mean_Q << ',' << backend << '\n';
          if (reps > 1 && t == 120)
            break;
        }
      }
    }
  gate_close();
  return 0;
} catch (const std::exception &e) {
  std::cerr << e.what() << '\n';
  return 1;
}
