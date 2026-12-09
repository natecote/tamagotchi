#pragma once
#include <stdint.h>
namespace forest {
// Static UI is invalidated by context changes, never by an animation tick.
struct UiCache {
  int context=-1;
  uint32_t status=0xffffffffu;
  bool layout(int next,bool force=false) {if(force || next!=context) {context=next;status=0xffffffffu;return true;}return false;}
  bool changed(uint32_t value) {if(value==status)return false;status=value;return true;}
};
}
