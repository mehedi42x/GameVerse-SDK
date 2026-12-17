// Example: objects + sound + multiplayer event + economy spend.
// Economy is G Coin only and server-authorized; developers never mint
// platform currency. Declare capabilities: objects, sound, multiplayer,
// economy, message, query-player.
#include "gv/sdk.hpp"
using namespace gv::sdk;
static ObjectId g_marker = kInvalidObject;
extern "C" void gv_on_start() {
  spawn_object("marker", player_position(), &g_marker);
  message("Marker placed");
}
extern "C" void gv_on_touch(int) {
  if (g_marker != kInvalidObject) {
    set_object_position(g_marker, player_position());
    play_sound("chime");
    room_broadcast_event("marker_moved", room_player_count());
  }
}
extern "C" void gv_on_collect(int) {
  // Spend fails closed (Denied) when the balance is insufficient.
  if (economy_spend_gcoin(5, "entry") == Result::Ok) add_score(5);
}
extern "C" void gv_on_update(float) {}
#ifdef GV_EXAMPLE_MAIN
int main() {
  gv_on_start(); gv_on_touch(1); gv_on_collect(1);
  // Host stub starts with 0 G Coin, so the spend is denied and score stays 0.
  return g_marker != kInvalidObject && score() == 0 ? 0 : 1;
}
#endif
