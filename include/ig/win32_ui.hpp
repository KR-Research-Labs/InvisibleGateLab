#pragma once

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <windowsx.h>
#endif

#include "ig/master_engine.hpp"
#include <functional>
#include <string>
#include <vector>

namespace ig {

#ifdef _WIN32
struct SliderControl {
  std::string label;
  std::string symbol;
  double min_val = 0.0;
  double max_val = 1.0;
  double *target = nullptr;
  RECT rect{};
};

struct ButtonControl {
  std::string label;
  int id = 0;
  bool active = false;
  RECT rect{};
};

class Win32LabUI {
public:
  Win32LabUI();
  ~Win32LabUI();

  bool create(HINSTANCE hInstance, int nCmdShow);
  int run_message_loop();

private:
  HWND hwnd_ = nullptr;
  HFONT font_title_ = nullptr;
  HFONT font_bold_ = nullptr;
  HFONT font_regular_ = nullptr;
  HFONT font_mono_ = nullptr;

  MasterEngine engine_{};
  ModelParams editable_params_{};
  bool running_ = true;
  int steps_per_tick_ = 1;

  std::vector<ButtonControl> preset_buttons_{};
  std::vector<ButtonControl> action_buttons_{};
  std::vector<SliderControl> sliders_{};
  int dragging_slider_ = -1;

  void init_controls();
  void layout_controls(int width, int height);

  static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wParam,
                                   LPARAM lParam);
  LRESULT handle_message(UINT msg, WPARAM wParam, LPARAM lParam);

  void on_paint();
  void on_mouse_down(int x, int y);
  void on_mouse_move(int x, int y);
  void on_mouse_up();
  void update_slider_at(int idx, int mouse_x);

  // Zeichenhelfer (Doppelpuffer GDI)
  void draw_panel_box(HDC hdc, RECT r, const char *title, COLORREF accent);
  void draw_time_series(HDC hdc, RECT r);
  void draw_phase_portrait(HDC hdc, RECT r);
  void draw_histogram(HDC hdc, RECT r);
  void draw_theorem_inspector(HDC hdc, RECT r);
  void draw_text(HDC hdc, int x, int y, const std::string &txt, HFONT f,
                 COLORREF col);
};
#endif

} // namespace ig
