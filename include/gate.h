#pragma once
#ifdef __cplusplus
extern "C" {
#endif
enum {
  G_theta_0,
  G_eta,
  G_beta_S,
  G_lambda_V,
  G_eps,
  G_chi_kub,
  G_alpha_P,
  G_kappa_fail,
  G_rho_P,
  G_alpha_C,
  G_delta_C,
  G_kappa_K,
  G_alpha_K,
  G_delta_K,
  G_alpha_A,
  G_delta_A,
  G_alpha_E,
  G_beta_E,
  G_gamma_C,
  G_gamma_K,
  G_gamma_A,
  G_gamma_E,
  G_gamma_P,
  G_gamma_V,
  G_delta_E,
  G_delta_M,
  G_alpha_Phi_pos,
  G_delta_Phi_pos,
  G_alpha_Phi_neg,
  G_delta_Phi_neg,
  G_omega_M,
  G_omega_E,
  G_alpha_V,
  G_delta_V,
  G_psi_V,
  G_alpha_hom,
  G_alpha_att,
  G_delta_W,
  G_sigma_W,
  G_alt,
  G_COUNT
};
// SoA x = C,K,A,E,P,V,F,D,W. aux = r,tau,Mext (already gated).
// n agents, k slots per row, null ids for dense rows with k=n.
// backend -1 CPU, 0 OpenCL FP32, 1 OpenCL FP64. Serialized calls.
int gate(int n, int k, const int *ids, const double *p, const double *aux,
         const double *x, double *next, int backend);
const char *gate_info(void);
int gate_device(int index);
void gate_close(void);
#ifdef __cplusplus
}
#endif
