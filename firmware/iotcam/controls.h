#pragma once
#include <stdint.h>
#include "photo.h"

enum class Mode { Ready, Capturing, Rendering, Review, AwaitReceipt, Saved };
enum class Action { None, Capture, Render, Confirm, Resend };
enum class ButtonEvent { None, Pressed, ShortPress, LongPress };
struct Review {
  Mode mode = Mode::Ready;
  Mode pressMode = Mode::Ready;
  int selected = 0;
  Action onButton(ButtonEvent event) {
    if (event == ButtonEvent::Pressed) {
      pressMode=mode;
      if (mode == Mode::Ready || mode == Mode::Saved) {
        mode=Mode::Capturing; selected=0; return Action::Capture;
      }
    }
    // A gesture belongs to the state in which it began. A capture hold or a
    // receipt arriving during a retry hold cannot turn into a different action.
    if (mode != pressMode) return Action::None;
    if (event == ButtonEvent::ShortPress) {
      if (mode == Mode::Review) {
        selected=(selected+1)%photo::FilterCount; mode=Mode::Rendering; return Action::Render;
      }
      if (mode == Mode::Rendering) return Action::Render; // Retry a failed render.
    }
    if (event == ButtonEvent::LongPress) {
      if (mode == Mode::Review) { mode=Mode::AwaitReceipt; return Action::Confirm; }
      if (mode == Mode::AwaitReceipt) return Action::Resend;
    }
    return Action::None;
  }
  void captured() { mode=Mode::Rendering; }
  void rendered() { mode=Mode::Review; }
  void received() { if (mode==Mode::AwaitReceipt) mode=Mode::Saved; }
};

// Capture uses the debounced press edge. Review waits to distinguish a short
// release from a 1.5-second hold, so confirming never advances the filter first.
struct Button {
  static constexpr uint32_t DebounceMs=35, HoldMs=1500;
  bool raw = false, stable = false;
  bool active = false, longFired = false, needRelease = true;
  uint32_t changed = 0, pressedAt = 0;
  void sync(bool down, uint32_t now) {
    raw=stable=down; changed=now; active=false; needRelease=true;
  }
  ButtonEvent update(bool down, uint32_t now) {
    if (down != raw) { raw=down; changed=now; }
    if (raw != stable && uint32_t(now-changed)>=DebounceMs) {
      stable=raw;
      if (stable && !needRelease) {
        active=true; longFired=false; pressedAt=now; return ButtonEvent::Pressed;
      }
      if (!stable && active) {
        active=false;
        if (!longFired) {
          // Measure at the start of the release, not after release debounce.
          return uint32_t(changed-pressedAt)>=HoldMs ? ButtonEvent::LongPress : ButtonEvent::ShortPress;
        }
      }
    }
    if (needRelease) {
      if (!raw && !stable && uint32_t(now-changed)>=DebounceMs) needRelease=false;
      return ButtonEvent::None;
    }
    if (raw && stable && active && !longFired && uint32_t(now-pressedAt)>=HoldMs) {
      longFired=true; return ButtonEvent::LongPress;
    }
    return ButtonEvent::None;
  }
};
