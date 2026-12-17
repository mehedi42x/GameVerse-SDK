# Examples

Generic SDK examples — no genre is baked into the SDK; each example is just
developer logic using declared capabilities:

| File | Shows | Capabilities to declare |
|---|---|---|
| `quest_inventory.cpp` | NPC dialogue, quest, inventory, shop | npc, quest, inventory, score, shop |
| `checkpoint_timer.cpp` | HUD timer, checkpoints, save data | ui, health, save, message, score, query-player |
| `interaction.cpp` | Spawn/move objects, sound, room event, G Coin spend | objects, sound, multiplayer, economy, message, query-player |

`host_stub.cpp` is a reference/test host only: it implements every
`gv::sdk` host import in memory so examples run locally
(`cmake -S . -B build && cmake --build build && ctest --test-dir build`).
Production hosts provide the real capability bridge; developer modules ship
as restricted sandboxed code, never as native DLL/SO, and the stub is never
packaged.
