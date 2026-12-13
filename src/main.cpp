#include "ig/win32_ui.hpp"
#include <cstdio>

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow) {
  (void)hPrevInstance;
  (void)lpCmdLine;

  try {
    ig::Win32LabUI app;
    if (!app.create(hInstance, nCmdShow)) {
      MessageBoxA(nullptr, "Fehler beim Initialisieren des Win32-UI-Fensters.",
                  "InvisibleGateLab", MB_ICONERROR);
      return 1;
    }
    return app.run_message_loop();
  } catch (const std::exception &e) {
    MessageBoxA(nullptr, e.what(), "Gate", MB_ICONERROR);
    return 1;
  }
}
#else
int main() {
  // Headless-Fallback für nicht-Windows-Plattformen: verifiziert alle Sätze
  // direkt auf der Konsole
  ig::MasterEngine engine;
  engine.load_preset(ig::PresetId::ExpE_SelfSustainingTrap);
  engine.step_n(120);
  const auto &m = engine.latest_metrics();
  const auto &rep = engine.report();
  std::printf(
      "Step %d | I(t)=%.4f | P_bar=%.4f | beta_S^krit=%.4f | Bounded=%d\n",
      m.step, m.macro_I, m.mean_P, rep.beta_S_crit_ideal,
      rep.boundedness_valid ? 1 : 0);
  return 0;
}
#endif
