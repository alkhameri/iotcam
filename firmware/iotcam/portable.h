#pragma once
#include <Arduino.h>

namespace portable {
using Display=void(*)(const char*,const char*);
void begin(Display display,void(*posted)());
bool enabled();
bool pending();
// Returns true when a blocking network operation ran; callers then reset button debounce.
bool tick(bool canCheck);
bool command(const String& line,bool mayProvision);
bool confirm(const char* id,const char* filter,const uint8_t* original,size_t originalSize,
             const uint8_t* posting,size_t postingSize,const char* originalHash,const char* postingHash);
void vibrate();
}
