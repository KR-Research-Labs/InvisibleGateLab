#include "ig/win32_ui.hpp"

#ifdef _WIN32
#include "gate.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <stdexcept>

namespace ig {

namespace {
constexpr COLORREF COL_BG = RGB(15, 18, 24);
constexpr COLORREF COL_PANEL = RGB(23, 28, 37);
constexpr COLORREF COL_BORDER = RGB(46, 56, 74);
constexpr COLORREF COL_TEXT = RGB(230, 235, 245);
constexpr COLORREF COL_MUTED = RGB(145, 158, 178);
constexpr COLORREF COL_CYAN = RGB(56, 189, 248);
constexpr COLORREF COL_GREEN = RGB(52, 211, 153);
constexpr COLORREF COL_AMBER = RGB(251, 191, 36);
constexpr COLORREF COL_RED = RGB(248, 113, 113);
constexpr COLORREF COL_PURPLE = RGB(192, 132, 252);
constexpr COLORREF COL_ORANGE = RGB(251, 146, 60);

std::string fmt_f(double v, int prec = 3) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.*f", prec, v);
  return std::string(buf);
}

// RAII-Wrapper verhindert GDI-Handle-Lecks beim Zeichnen mit 28 FPS
struct ScopedGdiSelect {
  HDC hdc;
  HGDIOBJ obj;
  HGDIOBJ old;

  ScopedGdiSelect(HDC dc, HGDIOBJ gdi_obj)
      : hdc(dc), obj(gdi_obj), old(SelectObject(dc, gdi_obj)) {}

  ~ScopedGdiSelect() {
    if (hdc && old) {
      SelectObject(hdc, old);
    }
    if (obj) {
      DeleteObject(obj);
    }
  }

  ScopedGdiSelect(const ScopedGdiSelect &) = delete;
  ScopedGdiSelect &operator=(const ScopedGdiSelect &) = delete;
};
} // namespace

Win32LabUI::Win32LabUI() {
  editable_params_ = engine_.params();
  if (const char *b = std::getenv("GATE_BACKEND")) {
    if (std::string(b) == "cl32" || std::string(b) == "cl64") {
      const char *id = std::getenv("GATE_DEVICE");
      if (gate_device(id ? std::atoi(id) : 0))
        throw std::runtime_error(gate_info());
      engine_.backend = std::string(b) == "cl32" ? 0 : 1;
    }
  }
}

Win32LabUI::~Win32LabUI() {
  if (font_title_)
    DeleteObject(font_title_);
  if (font_bold_)
    DeleteObject(font_bold_);
  if (font_regular_)
    DeleteObject(font_regular_);
  if (font_mono_)
    DeleteObject(font_mono_);
}

bool Win32LabUI::create(HINSTANCE hInstance, int nCmdShow) {
  WNDCLASSEXA wc{};
  wc.cbSize = sizeof(WNDCLASSEXA);
  wc.style = CS_HREDRAW | CS_VREDRAW;
  wc.lpfnWndProc = Win32LabUI::wnd_proc;
  wc.hInstance = hInstance;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  wc.hbrBackground = CreateSolidBrush(COL_BG);
  wc.lpszClassName = "InvisibleGateLabClass";

  if (!RegisterClassExA(&wc))
    return false;

  font_title_ =
      CreateFontA(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0,
                  0, CLEARTYPE_QUALITY, 0, "Segoe UI");
  font_bold_ =
      CreateFontA(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                  DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
  font_regular_ =
      CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                  0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
  font_mono_ =
      CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                  0, 0, CLEARTYPE_QUALITY, FIXED_PITCH, "Consolas");

  hwnd_ = CreateWindowExA(0, wc.lpszClassName,
                          "The Invisible Gate - C++20 Master-Gleichungs- & "
                          "Bifurkations-Labor (V1 / V2 / Twin)",
                          WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                          1520, 940, nullptr, nullptr, hInstance, this);

  if (!hwnd_)
    return false;

  init_controls();
  std::string title = "THE INVISIBLE GATE   |   KR Research Labs   |   ";
  title += (engine_.backend < 0 ? "C17 FP64"
            : engine_.backend   ? "OpenCL FP64"
                                : "OpenCL FP32");
  SetWindowTextA(hwnd_, title.c_str());
  ShowWindow(hwnd_, nCmdShow);
  UpdateWindow(hwnd_);
  SetTimer(hwnd_, 1, 35, nullptr); // ~28 FPS Echtzeit-Simulation
  return true;
}

int Win32LabUI::run_message_loop() {
  MSG msg{};
  while (GetMessageA(&msg, nullptr, 0, 0)) {
    TranslateMessage(&msg);
    DispatchMessageA(&msg);
  }
  return static_cast<int>(msg.wParam);
}

void Win32LabUI::init_controls() {
  preset_buttons_.clear();
  for (int i = 0; i <= static_cast<int>(PresetId::Twin_Identifiability); ++i) {
    PresetId pid = static_cast<PresetId>(i);
    preset_buttons_.push_back(
        {preset_name(pid), 100 + i, pid == engine_.active_preset(), {}});
  }

  preset_buttons_.push_back({"H11  Nulltest", 109, false, {}});
  action_buttons_ = {{"Pause / Play", 200, true, {}},
                     {"Step +1", 201, false, {}},
                     {"Step +50", 202, false, {}},
                     {"Reset", 203, false, {}}};

  sliders_ = {
      {"Basisschwelle", "theta_0", 0.05, 0.90, &editable_params_.theta_0, {}},
      {"Soz. Schwellenkoppl.", "eta", 0.00, 0.80, &editable_params_.eta, {}},
      {"Konformitaetsdruck",
       "beta_S",
       0.00,
       0.80,
       &editable_params_.beta_S,
       {}},
      {"Vorbild-Gewicht",
       "lambda_V",
       0.00,
       1.00,
       &editable_params_.lambda_V,
       {}},
      {"Homotopie V1<->V2",
       "chi_kub",
       0.00,
       1.00,
       &editable_params_.chi_kub,
       {}},
      {"Ext. Manipulation", "M_ext", 0.00, 0.80, &editable_params_.M_ext, {}},
      {"KI Explorativ",
       "Phi_pos",
       0.00,
       1.00,
       &editable_params_.init_Phi_pos,
       {}},
      {"KI Passivierend",
       "Phi_neg",
       0.00,
       1.00,
       &editable_params_.init_Phi_neg,
       {}},
      {"V2 Lernrate", "alpha_P", 0.00, 1.00, &editable_params_.alpha_P, {}},
      {"V2 Beobachtung", "rho_P", 0.00, 1.50, &editable_params_.rho_P, {}},
      {"Sichtbarkeitsgewinn",
       "alpha_V",
       0.00,
       0.60,
       &editable_params_.alpha_V,
       {}},
      {"Aufmerksamk.-Engpass",
       "psi_V",
       0.00,
       0.10,
       &editable_params_.psi_V,
       {}},
      {"KI -> Potenzial", "gamma_P", 0.0, 0.6, &editable_params_.gamma_P, {}},
      {"Graph-Homophilie",
       "alpha_hom",
       0.00,
       0.30,
       &editable_params_.alpha_hom,
       {}},
      {"Vorbild-Attraktion",
       "alpha_att",
       0.00,
       0.40,
       &editable_params_.alpha_att,
       {}}};
}

void Win32LabUI::layout_controls(int width, int height) {
  const int pitch = std::clamp((height - 224) / 15, 26, 38);
  const int left_x = 18;
  const int left_w = 310;
  int y = 44;

  // Preset-Buttons (2 Spalten)
  const int col_w = (left_w - 6) / 2;
  for (size_t i = 0; i < preset_buttons_.size(); ++i) {
    int col = static_cast<int>(i % 2);
    int row = static_cast<int>(i / 2);
    preset_buttons_[i].rect = {left_x + col * (col_w + 6), y + row * 26,
                               left_x + col * (col_w + 6) + col_w,
                               y + row * 26 + 22};
  }
  y += ((static_cast<int>(preset_buttons_.size()) + 1) / 2) * 26 + 8;

  // Action-Buttons (4 nebeneinander)
  const int act_w = (left_w - 12) / 4;
  for (size_t i = 0; i < action_buttons_.size(); ++i) {
    action_buttons_[i].rect = {
        left_x + static_cast<int>(i) * (act_w + 4), y,
        left_x + static_cast<int>(i) * (act_w + 4) + act_w, y + 26};
  }
  y += 38;

  // Slider
  for (size_t i = 0; i < sliders_.size(); ++i) {
    sliders_[i].rect = {left_x, y + static_cast<int>(i) * pitch,
                        left_x + left_w,
                        y + static_cast<int>(i) * pitch + pitch - 1};
  }
  (void)width;
}

LRESULT CALLBACK Win32LabUI::wnd_proc(HWND hwnd, UINT msg, WPARAM wParam,
                                      LPARAM lParam) {
  Win32LabUI *self = nullptr;
  if (msg == WM_NCCREATE) {
    auto *cs = reinterpret_cast<CREATESTRUCTA *>(lParam);
    self = reinterpret_cast<Win32LabUI *>(cs->lpCreateParams);
    SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    self->hwnd_ = hwnd;
  } else {
    self =
        reinterpret_cast<Win32LabUI *>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
  }

  if (self)
    try {
      return self->handle_message(msg, wParam, lParam);
    } catch (const std::exception &e) {
      KillTimer(hwnd, 1);
      MessageBoxA(hwnd, e.what(), "Simulation stopped", MB_ICONERROR);
      PostQuitMessage(1);
      return 0;
    }
  return DefWindowProcA(hwnd, msg, wParam, lParam);
}

LRESULT Win32LabUI::handle_message(UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
  case WM_TIMER:
    if (running_ && engine_.latest_metrics().step < 10000) {
      engine_.step_n(steps_per_tick_);
      InvalidateRect(hwnd_, nullptr, FALSE);
    }
    return 0;

  case WM_LBUTTONDOWN:
    on_mouse_down(static_cast<short>(LOWORD(lParam)),
                  static_cast<short>(HIWORD(lParam)));
    return 0;

  case WM_MOUSEMOVE:
    on_mouse_move(static_cast<short>(LOWORD(lParam)),
                  static_cast<short>(HIWORD(lParam)));
    return 0;

  case WM_LBUTTONUP:
    on_mouse_up();
    return 0;

  case WM_KEYDOWN:
    if (action_buttons_.empty())
      return 0;
    if (wParam == VK_SPACE) {
      running_ = !running_;
      action_buttons_[0].active = running_;
      InvalidateRect(hwnd_, nullptr, FALSE);
    } else if (wParam == VK_RIGHT) {
      engine_.step();
      InvalidateRect(hwnd_, nullptr, FALSE);
    }
    return 0;

  case WM_PAINT:
    on_paint();
    return 0;

  case WM_DESTROY:
    KillTimer(hwnd_, 1);
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcA(hwnd_, msg, wParam, lParam);
}

void Win32LabUI::on_mouse_down(int x, int y) {
  POINT pt{x, y};
  for (size_t i = 0; i < preset_buttons_.size(); ++i) {
    if (PtInRect(&preset_buttons_[i].rect, pt)) {
      PresetId pid = static_cast<PresetId>(i);
      if (i == 9) {
        engine_.load_preset(PresetId::ExpF_AIBreakout);
        auto cfg = engine_.params();
        cfg.zero_test = true;
        cfg.gamma_P = .14;
        cfg.beta_S = .14;
        cfg.alpha_Phi_neg = 0;
        cfg.delta_Phi_pos = 0;
        engine_.reset(cfg);
      } else
        engine_.load_preset(pid);
      editable_params_ = engine_.params();
      for (size_t k = 0; k < preset_buttons_.size(); ++k) {
        preset_buttons_[k].active = (k == i);
      }
      running_ = true;
      action_buttons_[0].active = true;
      InvalidateRect(hwnd_, nullptr, FALSE);
      return;
    }
  }

  for (auto &btn : action_buttons_) {
    if (PtInRect(&btn.rect, pt)) {
      if (btn.id == 200) {
        running_ = !running_;
        btn.active = running_;
      } else if (btn.id == 201) {
        running_ = false;
        action_buttons_[0].active = false;
        engine_.step();
      } else if (btn.id == 202) {
        engine_.step_n(50);
      } else if (btn.id == 203) {
        engine_.reset(editable_params_);
      }
      InvalidateRect(hwnd_, nullptr, FALSE);
      return;
    }
  }

  for (size_t i = 0; i < sliders_.size(); ++i) {
    if (PtInRect(&sliders_[i].rect, pt)) {
      dragging_slider_ = static_cast<int>(i);
      SetCapture(hwnd_);
      update_slider_at(dragging_slider_, x);
      return;
    }
  }
}

void Win32LabUI::on_mouse_move(int x, int y) {
  (void)y;
  if (dragging_slider_ >= 0) {
    update_slider_at(dragging_slider_, x);
  }
}

void Win32LabUI::on_mouse_up() {
  if (dragging_slider_ >= 0) {
    dragging_slider_ = -1;
    ReleaseCapture();
  }
}

void Win32LabUI::update_slider_at(int idx, int mouse_x) {
  SliderControl &s = sliders_[idx];
  const double t = clip01(static_cast<double>(mouse_x - s.rect.left) /
                          std::max(1L, s.rect.right - s.rect.left));
  *s.target = s.min_val + t * (s.max_val - s.min_val);

  // Wenn KI-Startwert live verschoben wird, Agents ebenfalls direkt ansteuern
  if (s.symbol == "Phi_pos" || s.symbol == "Phi_neg") {
    editable_params_.zero_test = false;
    engine_.reset(editable_params_);
  } else {
    engine_.update_params_live(editable_params_);
  }
  InvalidateRect(hwnd_, nullptr, FALSE);
}

void Win32LabUI::draw_text(HDC hdc, int x, int y, const std::string &txt,
                           HFONT f, COLORREF col) {
  HGDIOBJ old_font = SelectObject(hdc, f);
  SetTextColor(hdc, col);
  SetBkMode(hdc, TRANSPARENT);
  TextOutA(hdc, x, y, txt.c_str(), static_cast<int>(txt.size()));
  SelectObject(hdc, old_font);
}

void Win32LabUI::draw_panel_box(HDC hdc, RECT r, const char *title,
                                COLORREF accent) {
  {
    ScopedGdiSelect bg(hdc, CreateSolidBrush(COL_PANEL));
    ScopedGdiSelect border(hdc, CreatePen(PS_SOLID, 1, COL_BORDER));
    RoundRect(hdc, r.left, r.top, r.right, r.bottom, 8, 8);
  }

  HBRUSH bar = CreateSolidBrush(accent);
  RECT top_bar{r.left + 1, r.top + 1, r.right - 1, r.top + 4};
  FillRect(hdc, &top_bar, bar);
  DeleteObject(bar);

  draw_text(hdc, r.left + 12, r.top + 8, title, font_bold_, COL_TEXT);
}

void Win32LabUI::on_paint() {
  PAINTSTRUCT ps{};
  HDC hdc = BeginPaint(hwnd_, &ps);

  RECT client{};
  GetClientRect(hwnd_, &client);
  const int W = client.right - client.left;
  const int H = client.bottom - client.top;
  if (W <= 0 || H <= 0) {
    EndPaint(hwnd_, &ps);
    return;
  }
  layout_controls(W, H);

  // Doppelpuffer erzeugen
  HDC mem = CreateCompatibleDC(hdc);
  HBITMAP bmp = CreateCompatibleBitmap(hdc, W, H);
  HBITMAP old_bmp = static_cast<HBITMAP>(SelectObject(mem, bmp));

  HBRUSH bg = CreateSolidBrush(COL_BG);
  FillRect(mem, &client, bg);
  DeleteObject(bg);

  // Linkes Steuerpanel
  RECT left_panel{10, 10, 336, H - 10};
  draw_panel_box(mem, left_panel, "Experimente & Steuerparameter", COL_CYAN);

  for (const auto &btn : preset_buttons_) {
    {
      ScopedGdiSelect b(mem, CreateSolidBrush(btn.active ? RGB(30, 64, 110)
                                                         : RGB(32, 39, 52)));
      ScopedGdiSelect p(
          mem, CreatePen(PS_SOLID, 1, btn.active ? COL_CYAN : COL_BORDER));
      RoundRect(mem, btn.rect.left, btn.rect.top, btn.rect.right,
                btn.rect.bottom, 5, 5);
    }
    draw_text(mem, btn.rect.left + 6, btn.rect.top + 4, btn.label,
              font_regular_, btn.active ? COL_TEXT : COL_MUTED);
  }

  for (const auto &btn : action_buttons_) {
    {
      ScopedGdiSelect b(mem, CreateSolidBrush(btn.active ? RGB(22, 101, 52)
                                                         : RGB(36, 44, 58)));
      ScopedGdiSelect p(
          mem, CreatePen(PS_SOLID, 1, btn.active ? COL_GREEN : COL_BORDER));
      RoundRect(mem, btn.rect.left, btn.rect.top, btn.rect.right,
                btn.rect.bottom, 5, 5);
    }
    draw_text(mem, btn.rect.left + 7, btn.rect.top + 6, btn.label,
              font_regular_, COL_TEXT);
  }

  for (const auto &s : sliders_) {
    const double val = *s.target;
    const double norm =
        clip01((val - s.min_val) / std::max(1e-9, s.max_val - s.min_val));
    draw_text(mem, s.rect.left, s.rect.top, s.label + " (" + s.symbol + ")",
              font_regular_, COL_MUTED);
    draw_text(mem, s.rect.right - 46, s.rect.top, fmt_f(val, 3), font_mono_,
              COL_TEXT);

    RECT track{s.rect.left, s.rect.top + 18, s.rect.right, s.rect.top + 25};
    HBRUSH tb = CreateSolidBrush(RGB(14, 17, 23));
    FillRect(mem, &track, tb);
    DeleteObject(tb);

    RECT fill{s.rect.left, s.rect.top + 18,
              s.rect.left +
                  static_cast<int>(norm * (s.rect.right - s.rect.left)),
              s.rect.top + 25};
    HBRUSH fb = CreateSolidBrush(COL_CYAN);
    FillRect(mem, &fill, fb);
    DeleteObject(fb);
  }

  // Mittlere & Rechte Panels
  const int right_w = 405;
  const int mid_x = 346;
  const int mid_w = std::max(420, W - mid_x - right_w - 20);
  const int top_h = (H - 30) * 52 / 100;

  RECT ts_rect{mid_x, 10, mid_x + mid_w, 10 + top_h};
  RECT phase_rect{mid_x, 20 + top_h, mid_x + mid_w * 56 / 100, H - 10};
  RECT hist_rect{mid_x + mid_w * 56 / 100 + 10, 20 + top_h, mid_x + mid_w,
                 H - 10};
  RECT insp_rect{mid_x + mid_w + 10, 10, W - 10, H - 10};

  draw_time_series(mem, ts_rect);
  draw_phase_portrait(mem, phase_rect);
  draw_histogram(mem, hist_rect);
  draw_theorem_inspector(mem, insp_rect);

  BitBlt(hdc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
  SelectObject(mem, old_bmp);
  DeleteObject(bmp);
  DeleteDC(mem);
  EndPaint(hwnd_, &ps);
}

void Win32LabUI::draw_time_series(HDC hdc, RECT r) {
  draw_panel_box(hdc, r, "Zeitverlauf | I, P, S, V und B", COL_GREEN);
  draw_text(hdc, r.left + 12, r.top + 27,
            engine_.params().zero_test
                ? "H11 | Start P=0, F=1, D=0. gamma_P ueber beta_S ziehen."
                : preset_description(engine_.active_preset()),
            font_regular_, COL_MUTED);

  const RECT plot{r.left + 48, r.top + 52, r.right - 20, r.bottom - 34};
  HBRUSH pbg = CreateSolidBrush(RGB(13, 16, 22));
  FillRect(hdc, &plot, pbg);
  DeleteObject(pbg);

  const int pw = std::max(10, static_cast<int>(plot.right - plot.left));
  const int ph = std::max(10, static_cast<int>(plot.bottom - plot.top));

  // Horizontales Gitter (0.0 .. 1.0)
  {
    ScopedGdiSelect grid_pen(hdc, CreatePen(PS_DOT, 1, RGB(38, 46, 62)));
    for (int g = 0; g <= 4; ++g) {
      const double v = g * 0.25;
      const int y = plot.bottom - static_cast<int>(v * ph);
      MoveToEx(hdc, plot.left, y, nullptr);
      LineTo(hdc, plot.right, y);
      draw_text(hdc, r.left + 12, y - 7, fmt_f(v, 2), font_mono_, COL_MUTED);
    }
  }

  const auto &hist = engine_.history();
  const int max_t = std::max(100, static_cast<int>(hist.size()));

  // Vertikale Linie für T_ext (Verschwinden des Verursachers)
  if (engine_.params().T_ext > 0 && engine_.params().T_ext < max_t) {
    const int tx =
        plot.left +
        static_cast<int>((static_cast<double>(engine_.params().T_ext) / max_t) *
                         pw);
    {
      ScopedGdiSelect tpen(hdc, CreatePen(PS_DASH, 1, COL_RED));
      MoveToEx(hdc, tx, plot.top, nullptr);
      LineTo(hdc, tx, plot.bottom);
    }
    draw_text(hdc, tx + 4, plot.top + 4, "T_ext (M=0)", font_mono_, COL_RED);
  }

  // Horizontale Linie für kritische Aktivierungsschwelle x_c
  const double xc = engine_.report().has_upper_attractor
                        ? engine_.report().x_c_vis
                        : engine_.report().x_c_ideal;
  if (engine_.report().has_upper_attractor && xc >= 0.0 && xc <= 1.0) {
    const int y_xc = plot.bottom - static_cast<int>(xc * ph);
    {
      ScopedGdiSelect xpen(hdc, CreatePen(PS_DASH, 1, COL_AMBER));
      MoveToEx(hdc, plot.left, y_xc, nullptr);
      LineTo(hdc, plot.right, y_xc);
    }
    draw_text(hdc, plot.right - 95, y_xc - 15, "x_c=" + fmt_f(xc, 2),
              font_mono_, COL_AMBER);
  }

  auto plot_curve = [&](const std::vector<StepMetrics> &data, auto getter,
                        COLORREF col, int width, int style = PS_SOLID) {
    if (data.size() < 2)
      return;
    ScopedGdiSelect pen(hdc, CreatePen(style, width, col));
    for (size_t i = 0; i < data.size(); ++i) {
      const int x =
          plot.left + static_cast<int>((static_cast<double>(i) / max_t) * pw);
      const int y =
          plot.bottom - static_cast<int>(clip01(getter(data[i])) * ph);
      if (i == 0)
        MoveToEx(hdc, x, y, nullptr);
      else
        LineTo(hdc, x, y);
    }
  };

  plot_curve(
      hist, [](const StepMetrics &m) { return m.macro_I; }, COL_GREEN, 3);
  plot_curve(hist, [](const StepMetrics &m) { return m.mean_P; }, COL_CYAN, 2);
  plot_curve(hist, [](const StepMetrics &m) { return m.mean_S; }, COL_RED, 2);
  plot_curve(
      hist, [](const StepMetrics &m) { return m.mean_V; }, COL_PURPLE, 2);
  plot_curve(
      hist, [](const StepMetrics &m) { return m.mean_B; }, COL_ORANGE, 1);

  if (engine_.is_twin_mode()) {
    plot_curve(
        engine_.twin_history(), [](const StepMetrics &m) { return m.macro_I; },
        COL_AMBER, 2, PS_DASH);
  }

  // Legende unten
  const int ly = r.bottom - 24;
  draw_text(hdc, plot.left, ly, "I(t) Innovation", font_bold_, COL_GREEN);
  draw_text(hdc, plot.left + 125, ly, "P(t) Potenzial", font_bold_, COL_CYAN);
  draw_text(hdc, plot.left + 245, ly, "S(t) Konform.", font_bold_, COL_RED);
  draw_text(hdc, plot.left + 360, ly, "V(t) Sichtbark.", font_bold_,
            COL_PURPLE);
  draw_text(hdc, plot.left + 485, ly, "B(t) Begrenz.", font_bold_, COL_ORANGE);
  if (engine_.is_twin_mode()) {
    draw_text(hdc, plot.left + 600, ly, "I^(2)(t) Twin", font_bold_, COL_AMBER);
  }
}

void Win32LabUI::draw_phase_portrait(HDC hdc, RECT r) {
  draw_panel_box(hdc, r, "Skalare Referenz | Drift vor Clip, ohne Puls und KI",
                 COL_AMBER);

  const RECT plot{r.left + 46, r.top + 38, r.right - 18, r.bottom - 28};
  HBRUSH pbg = CreateSolidBrush(RGB(13, 16, 22));
  FillRect(hdc, &plot, pbg);
  DeleteObject(pbg);

  const int pw = std::max(10, static_cast<int>(plot.right - plot.left));
  const int ph = std::max(10, static_cast<int>(plot.bottom - plot.top));
  const int y_zero = plot.top + ph / 2;

  // Nulllinie dx = 0
  {
    ScopedGdiSelect zpen(hdc, CreatePen(PS_SOLID, 1, RGB(70, 82, 105)));
    MoveToEx(hdc, plot.left, y_zero, nullptr);
    LineTo(hdc, plot.right, y_zero);
  }
  draw_text(hdc, r.left + 10, y_zero - 7, "0.00", font_mono_, COL_MUTED);

  const auto &rep = engine_.report();
  const bool is_v2 = (engine_.params().chi_kub < 0.5);
  const auto &curve = rep.gx_curve;

  {
    ScopedGdiSelect cpen(hdc,
                         CreatePen(PS_SOLID, 2, is_v2 ? COL_PURPLE : COL_CYAN));
    for (int k = 0; k <= 100; ++k) {
      const double x = static_cast<double>(k) / 100.0;
      const double g = std::clamp(curve[k], -0.25, 0.25);
      const int px = plot.left + static_cast<int>(x * pw);
      const int py = y_zero - static_cast<int>((g / 0.25) * (ph * 0.45));
      if (k == 0)
        MoveToEx(hdc, px, py, nullptr);
      else
        LineTo(hdc, px, py);
    }
  }

  // Fixpunkte einzeichnen
  auto draw_fp = [&](double x_fp, COLORREF col, bool filled) {
    const int px = plot.left + static_cast<int>(clip01(x_fp) * pw);
    ScopedGdiSelect b(hdc, CreateSolidBrush(filled ? col : RGB(13, 16, 22)));
    ScopedGdiSelect p(hdc, CreatePen(PS_SOLID, 2, col));
    Ellipse(hdc, px - 5, y_zero - 5, px + 5, y_zero + 5);
  };

  if (rep.has_upper_attractor) {
    draw_fp(0, COL_RED, true);
    draw_fp(rep.x_c_vis, COL_AMBER, false);
    draw_fp(rep.x_high_star, COL_GREEN, true);
  }
  // Aktueller Gesellschaftszustand P_bar(t) auf der Kurve
  const double cur_p = engine_.latest_metrics().mean_P;
  const int idx = std::min(100, std::max(0, static_cast<int>(cur_p * 100.0)));
  const double cur_g = std::clamp(curve[idx], -0.25, 0.25);
  const int cur_x = plot.left + static_cast<int>(cur_p * pw);
  const int cur_y = y_zero - static_cast<int>((cur_g / 0.25) * (ph * 0.45));

  {
    ScopedGdiSelect marker_b(hdc, CreateSolidBrush(COL_TEXT));
    Ellipse(hdc, cur_x - 6, cur_y - 6, cur_x + 6, cur_y + 6);
  }

  std::string status = rep.has_upper_attractor
                           ? ("Oberer Attraktor: " + fmt_f(rep.x_high_star, 2) +
                              " | Schwelle x_c: " + fmt_f(rep.x_c_vis, 2))
                           : "Kein gesichertes stabiles Paar in der Referenz.";
  draw_text(hdc, plot.left, r.bottom - 22, status, font_bold_,
            rep.has_upper_attractor ? COL_GREEN : COL_RED);
}

void Win32LabUI::draw_histogram(HDC hdc, RECT r) {
  draw_panel_box(hdc, r, "Agenten-Verteilung (P_i & I_i)", COL_PURPLE);

  const RECT plot{r.left + 16, r.top + 38, r.right - 16, r.bottom - 28};
  HBRUSH pbg = CreateSolidBrush(RGB(13, 16, 22));
  FillRect(hdc, &plot, pbg);
  DeleteObject(pbg);

  const auto histP = engine_.histogram_P();
  const auto histI = engine_.histogram_I();
  const int N = std::max(1, engine_.params().N);
  const int pw = std::max(20, static_cast<int>(plot.right - plot.left));
  const int ph = std::max(20, static_cast<int>(plot.bottom - plot.top));
  const int bin_w = std::max(2, pw / 20);

  HBRUSH bP = CreateSolidBrush(COL_CYAN);
  HBRUSH bI = CreateSolidBrush(COL_GREEN);
  for (int b = 0; b < 20; ++b) {
    const double fracP =
        std::min(1.0, static_cast<double>(histP[b]) / (0.65 * N));
    const double fracI =
        std::min(1.0, static_cast<double>(histI[b]) / (0.65 * N));

    const int x0 = plot.left + b * bin_w + 1;
    const int x1 = x0 + bin_w / 2 - 1;
    const int x2 = x1 + bin_w / 2;

    RECT rP{x0, plot.bottom - static_cast<int>(fracP * ph), x1, plot.bottom};
    RECT rI{x1, plot.bottom - static_cast<int>(fracI * ph), x2, plot.bottom};

    FillRect(hdc, &rP, bP);
    FillRect(hdc, &rI, bI);
  }
  DeleteObject(bP);
  DeleteObject(bI);

  draw_text(hdc, plot.left, r.bottom - 22,
            "N=" + std::to_string(N) +
                " | W_bar=" + fmt_f(engine_.latest_metrics().mean_W, 2),
            font_mono_, COL_MUTED);
}

void Win32LabUI::draw_theorem_inspector(HDC hdc, RECT r) {
  draw_panel_box(hdc, r, "Modellwerte und H11", COL_CYAN);

  const StepMetrics &m = engine_.latest_metrics();
  const AnalyticalReport &rep = engine_.report();
  const int x = r.left + 14;
  int y = r.top + 34;

  auto line = [&](const std::string &k, const std::string &v,
                  COLORREF col = COL_TEXT) {
    draw_text(hdc, x, y, k, font_regular_, COL_MUTED);
    draw_text(hdc, r.right - 145, y, v, font_mono_, col);
    y += 20;
  };

  auto badge = [&](const std::string &title, bool ok,
                   const std::string &detail) {
    RECT br{x, y, r.right - 14, y + 44};
    {
      ScopedGdiSelect bg(
          hdc, CreateSolidBrush(ok ? RGB(17, 46, 36) : RGB(58, 22, 26)));
      ScopedGdiSelect pen(hdc,
                          CreatePen(PS_SOLID, 1, ok ? COL_GREEN : COL_RED));
      RoundRect(hdc, br.left, br.top, br.right, br.bottom, 6, 6);
    }

    draw_text(hdc, br.left + 8, br.top + 4, title, font_bold_,
              ok ? COL_GREEN : COL_RED);
    draw_text(hdc, br.left + 8, br.top + 23, detail, font_mono_, COL_TEXT);
    y += 52;
  };

  draw_text(hdc, x, y,
            "1. Operator-Zustaende (Zeitschritt t = " + std::to_string(m.step) +
                ")",
            font_bold_, COL_CYAN);
  y += 22;
  line("Makro-Innovation I(t):", fmt_f(m.macro_I, 4), COL_GREEN);
  line("Faehigkeitsprodukt Q_bar:", fmt_f(m.mean_Q, 4));
  line("Wahrgen. Potenzial P_bar:", fmt_f(m.mean_P, 4), COL_CYAN);
  line("Eff. Sichtbarkeit V_tilde:", fmt_f(m.mean_V_tilde, 4), COL_PURPLE);
  line("Soz. Begrenzung S_bar:", fmt_f(m.mean_S, 4), COL_RED);
  line("Effektiver Druck mu_bar:", fmt_f(m.mean_mu, 4));
  line("De-Morgan-Begrenz. B_bar:", fmt_f(m.mean_B, 4), COL_ORANGE);
  line("Dyn. Schwelle theta_bar:", fmt_f(m.mean_theta, 4), COL_AMBER);
  line("KI-Steuerung Phi+ / Phi-:",
       fmt_f(m.mean_Phi_pos, 2) + " / " + fmt_f(m.mean_Phi_neg, 2));

  y += 8;
  draw_text(hdc, x, y, "2. Diagnostik und skalare Referenzen", font_bold_,
            COL_CYAN);
  y += 24;

  // Satz 1
  badge(rep.boundedness_valid ? "[OK] Satz 1: Beschraenktheit I(t) in [0,1]"
                              : "[FAIL] Satz 1: Bereichsverletzung",
        rep.boundedness_valid,
        "min=" + fmt_f(rep.min_observed, 4) +
            "  max=" + fmt_f(rep.max_observed, 4));

  const auto &p = engine_.params();
  badge("V1 | ideal und eingefroren", !rep.supercritical_ideal,
        "beta=" + fmt_f(p.beta_S, 3) +
            "  Grenze=" + fmt_f(rep.beta_S_crit_ideal, 3));
  badge("V1 | mit mittlerem VQ (Naeherung)", p.beta_S < rep.beta_S_crit_vis,
        "a=" + fmt_f(rep.effective_a, 4) +
            "  Grenze=" + fmt_f(rep.beta_S_crit_vis, 4));
  badge(p.gamma_P <= p.beta_S ? "H11 | P=0 kollektiv invariant"
                              : "H11 | Garantie greift nicht",
        p.gamma_P <= p.beta_S,
        "gamma_P=" + fmt_f(p.gamma_P, 3) + "  beta=" + fmt_f(p.beta_S, 3));
  badge("Externer Puls / interne Wirkung", true,
        "M=" + fmt_f(m.step <= p.T_ext ? p.M_ext : 0, 4) +
            "  delta_M D=" + fmt_f(p.delta_M * m.mean_Phi_neg, 4));
  if (rep.twin_active)
    badge("Twin | gleicher Seed, ohne Puls", true,
          "|dI|=" + fmt_f(rep.macro_I_diff, 6) +
              "  dMittel=" + fmt_f(rep.micro_sig_diff, 6));
}

} // namespace ig
#endif
