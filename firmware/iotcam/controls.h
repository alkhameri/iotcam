#pragma once
#include <stdint.h>
#include "photo.h"

enum class Mode { Ready, Capturing, Rendering, Review, AwaitReceipt, Saved };
enum class Action { None, Capture, Confirm, Resend };
struct Review {
  Mode mode = Mode::Ready;
  int selected = 0;
  Action shutter() {
    if (mode == Mode::Ready || mode == Mode::Saved) { mode=Mode::Capturing; selected=0; return Action::Capture; }
    if (mode == Mode::Review) { mode=Mode::AwaitReceipt; return Action::Confirm; }
    if (mode == Mode::AwaitReceipt) return Action::Resend;
    return Action::None;
  }
  bool next() {
    if (mode != Mode::Review) return false;
    selected=(selected+1)%photo::FilterCount; mode=Mode::Rendering; return true;
  }
  void captured() { mode=Mode::Rendering; }
  void rendered() { mode=Mode::Review; }
  void received() { if (mode==Mode::AwaitReceipt) mode=Mode::Saved; }
};

// Stable falling edges only; holding the shutter cannot confirm its own capture.
struct Debounce {
  bool raw = false, stable = false;
  uint32_t changed = 0;
  void sync(bool down, uint32_t now) { raw=stable=down; changed=now; }
  bool update(bool down, uint32_t now) {
    if (down != raw) { raw=down; changed=now; }
    if (raw != stable && uint32_t(now-changed)>=35) { stable=raw; return stable; }
    return false;
  }
};
