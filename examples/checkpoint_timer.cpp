// Example: timer + checkpoint rules. Movement/animation stay engine-side;
// developer code only declares rules through host imports.
// Declare capabilities: ui, health, save, message, score, query-player.
#include "gv/sdk.hpp"
using namespace gv::sdk;
extern "C" void gv_on_start() { ui_set_hud_text("timer", "60"); }
extern "C" void gv_on_update(float) {
  if (time_seconds() > 60.0f) lose();
}
extern "C" void gv_on_touch(int checkpoint) {
  save_set_int("checkpoint", checkpoint);
  message("Checkpoint!");
}
extern "C" void gv_on_collect(int) { add_score(10); }
#ifdef GV_EXAMPLE_MAIN
int main() {
  gv_on_start(); gv_on_touch(2); gv_on_collect(1);
  return save_get_int("checkpoint", 0) == 2 && score() == 10 ? 0 : 1;
}
#endif
