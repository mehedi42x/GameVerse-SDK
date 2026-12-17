# API reference — C++20 SDK (ABI v1)

Header: `#include "gv/sdk.hpp"`, namespace `gv::sdk`. Developer logic is
compiled to a restricted sandboxed module and may reach the engine **only**
through these host imports. There is no filesystem, network, process, or
native-library access. Protected platform systems (default character
model/skeleton/movement/animation, engine internals, all control buttons)
are not in this SDK and cannot be replaced by developer code.

## Lifecycle (developer implements, host calls)

```cpp
extern "C" void gv_on_start();            // once, when the game starts
extern "C" void gv_on_update(float dt);   // per tick, dt in seconds
extern "C" void gv_on_collect(int id);    // a collectible was collected
extern "C" void gv_on_touch(int id);      // a touchable/trigger was touched
```

## Types and constants

| Name | Meaning |
|---|---|
| `kAbiVersion = 1`, `kSdkVersion = 1` | Host-import ABI / SDK generation |
| `Vec3 { float x, y, z }` | Position in metres |
| `Result { Ok, Denied, Invalid, Quota, Unsupported }` | Host-call result; check it, calls fail closed |
| `ObjectId`, `NpcId` (`uint32_t`), `kInvalidObject = 0` | Opaque host handles |
| `Capability` (bit flags) | Declared in `manifest.json`; undeclared = denied |

Capabilities (manifest name → bit): `message`, `score`, `health`,
`teleport`, `query-player`, `sound`, `objects`, `npc`, `quest`,
`inventory`, `shop`, `farming`, `ui`, `multiplayer`, `save`, `economy`.

## Host imports by capability

### message
| Function | Notes |
|---|---|
| `void message(const char* text)` | Show a message to the player |

### score
| Function | Notes |
|---|---|
| `int score()` / `void add_score(int n)` | Current score / add (saturating, bounded delta) |
| `int collected_count()` | Collectibles collected this session |

### health
| Function | Notes |
|---|---|
| `int lives()` | Remaining lives |
| `void heal(int n)` / `void damage(int n)` | Bounded amount per call |
| `void win()` / `void lose()` | End the game in win/lose state |

### teleport
| Function | Notes |
|---|---|
| `void teleport(Vec3 pos)` | Move the player; coordinates bounded |

### query-player
| Function | Notes |
|---|---|
| `Vec3 player_position()` | Local player position (`player_x/y/z()` aliases) |
| `float time_seconds()` | Session time (`time()` alias) |
| `int random_int(int max_exclusive)` | `[0, max_exclusive)`, bounded |

### sound
| Function | Notes |
|---|---|
| `void play_sound(const char* name)` | Play a packaged/declared sound by id |

### objects
| Function | Notes |
|---|---|
| `Result spawn_object(const char* archetype, Vec3 pos, ObjectId* out)` | Spawn a declared archetype |
| `Result destroy_object(ObjectId id)` | Remove a spawned object |
| `Result set_object_position(ObjectId id, Vec3 pos)` | Move a spawned object |

### npc
| Function | Notes |
|---|---|
| `Result npc_set_state(NpcId id, const char* state)` | Set NPC state id |
| `Result npc_say(NpcId id, const char* text)` | NPC dialogue line |

### quest
| Function | Notes |
|---|---|
| `Result quest_start(const char* quest_id)` | Start a declared quest |
| `Result quest_complete(const char* quest_id)` | Complete a started quest |

### inventory
| Function | Notes |
|---|---|
| `int inventory_count(const char* item_id)` | Count of an item |
| `Result inventory_add(const char* item_id, int count)` | Bounded count |
| `Result inventory_remove(const char* item_id, int count)` | `Denied` if insufficient |

### shop
| Function | Notes |
|---|---|
| `Result shop_open(const char* shop_id)` | Open a declared shop |

### farming
| Function | Notes |
|---|---|
| `Result farm_plant(int plot_id, const char* crop_id)` | Plant on a declared plot |
| `Result farm_harvest(int plot_id)` | Harvest a declared plot |

### ui
| Function | Notes |
|---|---|
| `Result ui_show_message(const char* text)` | UI message surface |
| `Result ui_set_hud_text(const char* slot, const char* text)` | HUD text slot |

### multiplayer
| Function | Notes |
|---|---|
| `int room_player_count()` | Players in this lobby/room |
| `Result room_broadcast_event(const char* event_name, int value)` | Event to room players |

### save
| Function | Notes |
|---|---|
| `Result save_set_int(const char* key, int value)` | Persist an integer |
| `int save_get_int(const char* key, int fallback)` | Read, or `fallback` |

### economy
| Function | Notes |
|---|---|
| `Result economy_spend_gcoin(int amount, const char* reason)` | Spend this game's G Coin; server-authorized, strictly positive amount |
| `int economy_gcoin_balance()` | Current G Coin balance |

Economy rule: developers can only spend/balance-check their own game's
G Coin. Platform currency (GV Coin) can never be minted, spent, or
converted by developer code.

## Validation (`gv/sdk_validation.hpp`)

Hosts must gate every call before acting; the header provides the exact
rules so SDK, Studio, and host agree:

- `authorizeCall(declaredMask, name)` — known function (exact name only,
  prefix matching is a sandbox escape) + capability declared + mask has no
  forged/future bits. Deny by default.
- `kHostFunctions` — canonical table of all 35 host imports and the
  capability each requires.
- Argument bounds: text ≤ 512 bytes valid UTF-8 without control chars
  (`validText`), ids ≤ 64 chars from `[A-Za-z0-9_.-]` with no path
  separators (`validId`), score delta ≤ 100000, heal/damage ≤ 1000,
  inventory delta 1–10000, economy amount 1–1000000 (negative spend would
  be a mint), random bound 1–1000000, coordinates finite within ±10000.
- `saturatingAddScore` — score arithmetic saturates instead of overflowing.

## Version constants (`gv/sdk_version.hpp`)

`GV_SDK_VERSION` (umbrella SemVer), `kSupportedAbiVersion`,
`kPackageFormatVersion`, `kMinEngineVersion`. See `COMPATIBILITY.md`.
