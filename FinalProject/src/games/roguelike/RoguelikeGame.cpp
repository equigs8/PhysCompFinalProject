#include "RoguelikeGame.h"
#include "assets/icon.h"
#include "assets/sprites.h"

#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace {

constexpr const char* ROGUE_PREFS_NS = "rogue_cfg";

constexpr uint16_t COL_VOID        = sdk::Colors::rgb(6, 7, 12);
constexpr uint16_t COL_HUD_BG      = sdk::Colors::rgb(18, 22, 34);
constexpr uint16_t COL_HUD_BORDER  = sdk::Colors::rgb(58, 68, 92);
constexpr uint16_t COL_GOLD        = sdk::Colors::rgb(248, 204, 68);
constexpr uint16_t COL_CYAN        = sdk::Colors::rgb(78, 224, 245);
constexpr uint16_t COL_CRIMSON     = sdk::Colors::rgb(232, 62, 62);
constexpr uint16_t COL_HP_GREEN    = sdk::Colors::rgb(52, 212, 102);

// Lit dungeon tile palette
constexpr uint16_t COL_WALL_TOP    = sdk::Colors::rgb(64, 68, 86);
constexpr uint16_t COL_WALL_FRONT  = sdk::Colors::rgb(98, 102, 124);
constexpr uint16_t COL_WALL_MORTAR = sdk::Colors::rgb(36, 38, 52);
constexpr uint16_t COL_FLOOR_A     = sdk::Colors::rgb(34, 36, 48);
constexpr uint16_t COL_FLOOR_B     = sdk::Colors::rgb(42, 44, 58);
constexpr uint16_t COL_FLOOR_WARM  = sdk::Colors::rgb(48, 44, 54);

// Fog-of-war explored memory palette
constexpr uint16_t COL_FOG_WALL    = sdk::Colors::rgb(26, 30, 42);
constexpr uint16_t COL_FOG_FLOOR   = sdk::Colors::rgb(14, 16, 24);
constexpr uint16_t COL_FOG_STAIRS  = sdk::Colors::rgb(96, 82, 42);

const char* enemyName(uint8_t type) {
  switch (type) {
    case 0: return "Slime";
    case 1: return "Bat";
    case 2: return "Skeleton";
    case 3: return "Goblin";
    case 4: return "Crypt Lord";
    default: return "Monster";
  }
}

sdk::Sprite enemySprite(uint8_t type) {
  switch (type) {
    case 0: return rogue_spr::makeSprite(rogue_spr::SLIME_BITS);
    case 1: return rogue_spr::makeSprite(rogue_spr::BAT_BITS);
    case 2: return rogue_spr::makeSprite(rogue_spr::SKELETON_BITS);
    case 3: return rogue_spr::makeSprite(rogue_spr::GOBLIN_BITS);
    case 4: return rogue_spr::makeSprite(rogue_spr::BOSS_BITS);
    default: return rogue_spr::makeSprite(rogue_spr::SLIME_BITS);
  }
}

sdk::Sprite itemSprite(uint8_t type) {
  switch (type) {
    case 0: return rogue_spr::makeSprite(rogue_spr::GOLD_BITS);
    case 1: return rogue_spr::makeSprite(rogue_spr::POTION_BITS);
    case 2: return rogue_spr::makeSprite(rogue_spr::SCROLL_BITS);
    case 3: return rogue_spr::makeSprite(rogue_spr::SWORD_BITS);
    case 4: return rogue_spr::makeSprite(rogue_spr::SHIELD_BITS);
    default: return rogue_spr::makeSprite(rogue_spr::GOLD_BITS);
  }
}

} // namespace

// ==============================================================================
// SDK LIFECYCLE & PERSISTENCE
// ==============================================================================

sdk::Sprite RoguelikeGame::icon() const {
  return ROGUELIKE_ICON;
}

void RoguelikeGame::loadRecords() {
  Preferences prefs;
  if (prefs.begin(ROGUE_PREFS_NS, true)) {
    bestFloor_ = prefs.getUShort("bestFloor", 1);
    bestScore_ = prefs.getULong("bestScore", 0);
    prefs.end();
  }
}

uint32_t RoguelikeGame::computeScore() const {
  return static_cast<uint32_t>(floor_ * 100 + gold_ + kills_ * 15);
}

void RoguelikeGame::saveRecordsIfBest() {
  uint32_t score = computeScore();
  bool changed = false;
  if (static_cast<uint16_t>(floor_) > bestFloor_) {
    bestFloor_ = static_cast<uint16_t>(floor_);
    changed = true;
  }
  if (score > bestScore_) {
    bestScore_ = score;
    newRecord_ = true;
    changed = true;
  }
  if (changed) {
    Preferences prefs;
    if (prefs.begin(ROGUE_PREFS_NS, false)) {
      prefs.putUShort("bestFloor", bestFloor_);
      prefs.putULong("bestScore", bestScore_);
      prefs.end();
    }
  }
}

void RoguelikeGame::onEnter(sdk::Console& console) {
  (void)console;
  randomSeed(micros());
  loadRecords();
  phase_ = PHASE_TITLE;
  showMinimap_ = false;
  dirty_ = true;
  lastTitleBlink_ = false;
  animTime_ = 0.0f;
  hitFlashTimer_ = 0.0f;
  novaRingTimer_ = 0.0f;
}

void RoguelikeGame::onExit(sdk::Console& console) {
  (void)console;
}

// ==============================================================================
// PROCEDURAL DUNGEON GENERATION & FOV
// ==============================================================================

void RoguelikeGame::startNewRun(sdk::Console& console) {
  hp_ = 22;
  maxHp_ = 22;
  atk_ = 5;
  def_ = 1;
  level_ = 1;
  xp_ = 0;
  xpToNext_ = 15;
  potions_ = 2;
  scrolls_ = 1;
  gold_ = 0;
  kills_ = 0;
  floor_ = 1;
  turns_ = 0;
  newRecord_ = false;
  showMinimap_ = false;
  hitFlashTimer_ = 0.0f;
  novaRingTimer_ = 0.0f;
  playerBumpX_ = 0.0f;
  playerBumpY_ = 0.0f;
  playerFacingLeft_ = false;

  generateFloor(1);
  phase_ = PHASE_PLAYING;
  setLog("Floor 1: Find the stairs!", COL_GOLD);
  console.audio.playSelect();
}

void RoguelikeGame::carveRoom(const Room& r) {
  for (int y = r.y; y < r.y + r.h; ++y) {
    for (int x = r.x; x < r.x + r.w; ++x) {
      if (x > 0 && x < MAP_W - 1 && y > 0 && y < MAP_H - 1) {
        tiles_[y][x] = TILE_FLOOR;
      }
    }
  }
}

void RoguelikeGame::carveCorridor(int x0, int y0, int x1, int y1) {
  int x = x0;
  int y = y0;
  bool horizFirst = (random(0, 2) == 0);
  if (horizFirst) {
    while (x != x1) {
      tiles_[y][x] = TILE_FLOOR;
      x += (x1 > x) ? 1 : -1;
    }
    while (y != y1) {
      tiles_[y][x] = TILE_FLOOR;
      y += (y1 > y) ? 1 : -1;
    }
  } else {
    while (y != y1) {
      tiles_[y][x] = TILE_FLOOR;
      y += (y1 > y) ? 1 : -1;
    }
    while (x != x1) {
      tiles_[y][x] = TILE_FLOOR;
      x += (x1 > x) ? 1 : -1;
    }
  }
  tiles_[y1][x1] = TILE_FLOOR;
}

void RoguelikeGame::spawnEnemy(EnemyType type, int x, int y, int floorNum) {
  for (int i = 0; i < MAX_ENEMIES; ++i) {
    if (!enemies_[i].alive) {
      Enemy& e = enemies_[i];
      e = {};
      e.alive = true;
      e.type = type;
      e.x = static_cast<int8_t>(x);
      e.y = static_cast<int8_t>(y);
      e.facingLeft = (random(0, 2) == 0);
      e.turnParity = static_cast<uint8_t>(random(0, 2));

      int scale = floorNum - 1;
      switch (type) {
        case ENEMY_SLIME:
          e.maxHp = 8 + scale * 3;
          e.atk = 3 + scale;
          e.def = 0 + scale / 3;
          e.xpValue = 5 + scale;
          break;
        case ENEMY_BAT:
          e.maxHp = 5 + scale * 2;
          e.atk = 3 + scale;
          e.def = 0;
          e.xpValue = 6 + scale;
          break;
        case ENEMY_SKELETON:
          e.maxHp = 11 + scale * 3;
          e.atk = 5 + scale;
          e.def = 1 + scale / 3;
          e.xpValue = 9 + scale * 2;
          break;
        case ENEMY_GOBLIN:
          e.maxHp = 9 + scale * 2;
          e.atk = 6 + scale + scale / 2;
          e.def = 1 + scale / 4;
          e.xpValue = 11 + scale * 2;
          break;
        case ENEMY_BOSS:
          e.maxHp = 26 + floorNum * 6;
          e.atk = 7 + floorNum + floorNum / 2;
          e.def = 2 + floorNum / 3;
          e.xpValue = 28 + floorNum * 4;
          break;
      }
      e.hp = e.maxHp;
      return;
    }
  }
}

void RoguelikeGame::spawnItem(ItemType type, int x, int y, int value) {
  for (int i = 0; i < MAX_ITEMS; ++i) {
    if (!items_[i].active) {
      items_[i] = {true, type, static_cast<int8_t>(x), static_cast<int8_t>(y), static_cast<int16_t>(value)};
      return;
    }
  }
}

void RoguelikeGame::generateFloor(int floorNum) {
  memset(tiles_, TILE_WALL, sizeof(tiles_));
  memset(vis_, VIS_UNSEEN, sizeof(vis_));
  memset(enemies_, 0, sizeof(enemies_));
  memset(items_, 0, sizeof(items_));
  memset(floaters_, 0, sizeof(floaters_));
  roomCount_ = 0;

  // Place 6..9 non-overlapping rectangular rooms
  int targetRooms = min(MAX_ROOMS, 6 + static_cast<int>(random(0, 4)));
  for (int attempt = 0; attempt < 90 && roomCount_ < targetRooms; ++attempt) {
    int rw = static_cast<int>(random(4, 9));
    int rh = static_cast<int>(random(4, 7));
    int rx = static_cast<int>(random(1, MAP_W - rw - 1));
    int ry = static_cast<int>(random(1, MAP_H - rh - 1));

    bool overlaps = false;
    for (int i = 0; i < roomCount_; ++i) {
      const Room& o = rooms_[i];
      if (rx <= o.x + o.w + 1 && rx + rw + 1 >= o.x &&
          ry <= o.y + o.h + 1 && ry + rh + 1 >= o.y) {
        overlaps = true;
        break;
      }
    }
    if (!overlaps) {
      rooms_[roomCount_] = {static_cast<int8_t>(rx), static_cast<int8_t>(ry),
                            static_cast<int8_t>(rw), static_cast<int8_t>(rh)};
      carveRoom(rooms_[roomCount_]);
      if (roomCount_ > 0) {
        carveCorridor(rooms_[roomCount_ - 1].cx(), rooms_[roomCount_ - 1].cy(),
                      rooms_[roomCount_].cx(), rooms_[roomCount_].cy());
      }
      roomCount_++;
    }
  }

  // Defensive fallback if RNG got unlucky
  if (roomCount_ < 2) {
    rooms_[0] = {2, 2, 6, 5};
    rooms_[1] = {20, 14, 7, 6};
    roomCount_ = 2;
    carveRoom(rooms_[0]);
    carveRoom(rooms_[1]);
    carveCorridor(rooms_[0].cx(), rooms_[0].cy(), rooms_[1].cx(), rooms_[1].cy());
  }

  // Add one extra loop corridor for tactical routes
  if (roomCount_ >= 4) {
    int a = static_cast<int>(random(0, roomCount_));
    int b = (a + 2) % roomCount_;
    carveCorridor(rooms_[a].cx(), rooms_[a].cy(), rooms_[b].cx(), rooms_[b].cy());
  }

  // Player spawns in Room 0
  playerX_ = rooms_[0].cx();
  playerY_ = rooms_[0].cy();

  // Stairs spawn in the room farthest from Room 0
  int stairsRoom = 1;
  int maxDist = -1;
  for (int i = 1; i < roomCount_; ++i) {
    int d = abs(rooms_[i].cx() - playerX_) + abs(rooms_[i].cy() - playerY_);
    if (d > maxDist) {
      maxDist = d;
      stairsRoom = i;
    }
  }
  int sx = rooms_[stairsRoom].cx();
  int sy = rooms_[stairsRoom].cy();
  tiles_[sy][sx] = TILE_STAIRS;

  // Populate rooms 1..roomCount-1 with enemies, chests, and items
  int chestsPlaced = 0;
  for (int i = 1; i < roomCount_; ++i) {
    const Room& r = rooms_[i];

    // Boss on every 5th floor guarding the stairs room
    if (i == stairsRoom && (floorNum % 5 == 0)) {
      int bx = r.x + 1;
      int by = r.y + 1;
      if (bx == sx && by == sy) bx = min(r.x + r.w - 1, sx + 1);
      spawnEnemy(ENEMY_BOSS, bx, by, floorNum);
    }

    // 1..2 regular monsters per room (slightly more on deeper floors)
    int numEnemies = 1 + (random(0, 100) < min(75, 25 + floorNum * 10) ? 1 : 0);
    for (int e = 0; e < numEnemies; ++e) {
      int ex = static_cast<int>(random(r.x, r.x + r.w));
      int ey = static_cast<int>(random(r.y, r.y + r.h));
      if ((ex == sx && ey == sy) || findEnemyAt(ex, ey) != -1) continue;

      EnemyType t = ENEMY_SLIME;
      int roll = static_cast<int>(random(0, 100));
      if (floorNum == 1) {
        t = (roll < 62) ? ENEMY_SLIME : ENEMY_BAT;
      } else if (floorNum == 2) {
        if (roll < 35) t = ENEMY_SLIME;
        else if (roll < 65) t = ENEMY_BAT;
        else t = ENEMY_SKELETON;
      } else {
        if (roll < 20) t = ENEMY_SLIME;
        else if (roll < 42) t = ENEMY_BAT;
        else if (roll < 74) t = ENEMY_SKELETON;
        else t = ENEMY_GOBLIN;
      }
      spawnEnemy(t, ex, ey, floorNum);
    }

    // Place 1-2 treasure chests per floor
    if (i != stairsRoom && chestsPlaced < 2 && random(0, 100) < 42) {
      int cx = static_cast<int>(random(r.x, r.x + r.w));
      int cy = static_cast<int>(random(r.y, r.y + r.h));
      if (tiles_[cy][cx] == TILE_FLOOR && findEnemyAt(cx, cy) == -1) {
        tiles_[cy][cx] = TILE_CHEST_CLOSED;
        chestsPlaced++;
      }
    }

    // Scattered floor loot
    if (random(0, 100) < 62) {
      int ix = static_cast<int>(random(r.x, r.x + r.w));
      int iy = static_cast<int>(random(r.y, r.y + r.h));
      if (tiles_[iy][ix] == TILE_FLOOR) {
        int lRoll = static_cast<int>(random(0, 100));
        if (lRoll < 52) {
          spawnItem(ITEM_GOLD, ix, iy, 10 + floorNum * 6 + static_cast<int>(random(0, 12)));
        } else if (lRoll < 78) {
          spawnItem(ITEM_POTION, ix, iy, 1);
        } else if (lRoll < 92) {
          spawnItem(ITEM_SCROLL, ix, iy, 1);
        } else {
          spawnItem((random(0, 2) == 0) ? ITEM_SWORD : ITEM_SHIELD, ix, iy, 1);
        }
      }
    }
  }

  // Guarantee at least one potion somewhere on the floor if player is low
  if (potions_ == 0 && roomCount_ > 1) {
    const Room& r = rooms_[1];
    spawnItem(ITEM_POTION, r.x, r.y, 1);
  }

  recomputeFov();
}

bool RoguelikeGame::hasLineOfSight(int x0, int y0, int x1, int y1) const {
  int dx = abs(x1 - x0);
  int dy = abs(y1 - y0);
  int sx = (x0 < x1) ? 1 : -1;
  int sy = (y0 < y1) ? 1 : -1;
  int err = dx - dy;

  int cx = x0;
  int cy = y0;
  while (cx != x1 || cy != y1) {
    int e2 = 2 * err;
    if (e2 > -dy) {
      err -= dy;
      cx += sx;
    }
    if (e2 < dx) {
      err += dx;
      cy += sy;
    }
    if (cx == x1 && cy == y1) return true;
    if (cx < 0 || cx >= MAP_W || cy < 0 || cy >= MAP_H) return false;
    if (tiles_[cy][cx] == TILE_WALL) return false;
  }
  return true;
}

void RoguelikeGame::recomputeFov() {
  for (int y = 0; y < MAP_H; ++y) {
    for (int x = 0; x < MAP_W; ++x) {
      if (vis_[y][x] == VIS_VISIBLE) {
        vis_[y][x] = VIS_EXPLORED;
      }
    }
  }

  constexpr int R = 6;
  constexpr float R2 = 5.6f * 5.6f;
  int yMin = max(0, playerY_ - R);
  int yMax = min(MAP_H - 1, playerY_ + R);
  int xMin = max(0, playerX_ - R);
  int xMax = min(MAP_W - 1, playerX_ + R);

  for (int y = yMin; y <= yMax; ++y) {
    for (int x = xMin; x <= xMax; ++x) {
      float dist2 = static_cast<float>((x - playerX_) * (x - playerX_) +
                                       (y - playerY_) * (y - playerY_));
      if (dist2 <= R2 && hasLineOfSight(playerX_, playerY_, x, y)) {
        vis_[y][x] = VIS_VISIBLE;
      }
    }
  }
}

// ==============================================================================
// COMBAT, LOOT & TURN RESOLUTION
// ==============================================================================

bool RoguelikeGame::isWalkable(int x, int y) const {
  if (x < 0 || x >= MAP_W || y < 0 || y >= MAP_H) return false;
  uint8_t t = tiles_[y][x];
  return (t != TILE_WALL && t != TILE_CHEST_CLOSED);
}

int RoguelikeGame::findEnemyAt(int x, int y) const {
  for (int i = 0; i < MAX_ENEMIES; ++i) {
    if (enemies_[i].alive && enemies_[i].x == x && enemies_[i].y == y) {
      return i;
    }
  }
  return -1;
}

void RoguelikeGame::setLog(const char* msg, uint16_t color) {
  strncpy(logText_, msg, sizeof(logText_) - 1);
  logText_[sizeof(logText_) - 1] = '\0';
  logColor_ = color;
}

void RoguelikeGame::addFloater(int tileX, int tileY, const char* txt, uint16_t color) {
  for (int i = 0; i < MAX_FLOATERS; ++i) {
    if (!floaters_[i].active) {
      floaters_[i].active = true;
      floaters_[i].worldX = static_cast<float>(tileX * TILE_SIZE + 2);
      floaters_[i].worldY = static_cast<float>(tileY * TILE_SIZE);
      floaters_[i].timer = 0.75f;
      floaters_[i].color = color;
      strncpy(floaters_[i].text, txt, sizeof(floaters_[i].text) - 1);
      floaters_[i].text[sizeof(floaters_[i].text) - 1] = '\0';
      return;
    }
  }
}

void RoguelikeGame::grantXp(sdk::Console& console, int amount) {
  xp_ += amount;
  while (xp_ >= xpToNext_) {
    xp_ -= xpToNext_;
    level_++;
    xpToNext_ = 12 + level_ * 8;
    maxHp_ += 4;
    hp_ = min(maxHp_, hp_ + 6);
    atk_ += 1;
    if (level_ % 2 == 0) {
      def_ += 1;
    }
    addFloater(playerX_, playerY_, "LVL UP!", COL_GOLD);
    char buf[40];
    snprintf(buf, sizeof(buf), "Level %d! +HP +ATK%s", level_, (level_ % 2 == 0) ? " +DEF" : "");
    setLog(buf, COL_GOLD);
    console.audio.playWin();
  }
}

void RoguelikeGame::openChest(sdk::Console& console, int x, int y) {
  tiles_[y][x] = TILE_CHEST_OPEN;
  console.audio.playPickup();

  int roll = static_cast<int>(random(0, 100));
  char buf[40];
  if (roll < 28) {
    int bonus = 1 + (floor_ >= 4 && random(0, 100) < 35 ? 1 : 0);
    atk_ += bonus;
    snprintf(buf, sizeof(buf), "Chest: Steel Blade (+%d ATK)!", bonus);
    addFloater(x, y, "+ATK", COL_GOLD);
    setLog(buf, COL_GOLD);
  } else if (roll < 52) {
    def_ += 1;
    setLog("Chest: Iron Shield (+1 DEF)!", COL_CYAN);
    addFloater(x, y, "+DEF", COL_CYAN);
  } else if (roll < 72) {
    potions_++;
    setLog("Chest: Found Health Potion!", COL_CRIMSON);
    addFloater(x, y, "+POT", COL_CRIMSON);
  } else if (roll < 86) {
    scrolls_++;
    setLog("Chest: Found Nova Scroll!", COL_CYAN);
    addFloater(x, y, "+NOVA", COL_CYAN);
  } else {
    int bonusGold = 35 + floor_ * 15;
    gold_ += bonusGold;
    snprintf(buf, sizeof(buf), "Chest: +%d Gold Jackpot!", bonusGold);
    addFloater(x, y, "+GOLD", COL_GOLD);
    setLog(buf, COL_GOLD);
  }
}

void RoguelikeGame::pickupItemsAt(sdk::Console& console, int x, int y) {
  for (int i = 0; i < MAX_ITEMS; ++i) {
    if (items_[i].active && items_[i].x == x && items_[i].y == y) {
      items_[i].active = false;
      console.audio.playPickup();
      char buf[40];
      switch (items_[i].type) {
        case ITEM_GOLD:
          gold_ += items_[i].value;
          snprintf(buf, sizeof(buf), "+%d Gold", items_[i].value);
          addFloater(x, y, buf, COL_GOLD);
          snprintf(buf, sizeof(buf), "Picked up %d Gold.", items_[i].value);
          setLog(buf, COL_GOLD);
          break;
        case ITEM_POTION:
          potions_++;
          addFloater(x, y, "+POT", COL_CRIMSON);
          setLog("Picked up Health Potion.", COL_CRIMSON);
          break;
        case ITEM_SCROLL:
          scrolls_++;
          addFloater(x, y, "+NOVA", COL_CYAN);
          setLog("Picked up Nova Scroll!", COL_CYAN);
          break;
        case ITEM_SWORD:
          atk_ += items_[i].value;
          addFloater(x, y, "+ATK", COL_GOLD);
          setLog("Found sharp Blade (+1 ATK)!", COL_GOLD);
          break;
        case ITEM_SHIELD:
          def_ += items_[i].value;
          addFloater(x, y, "+DEF", COL_CYAN);
          setLog("Found sturdy Shield (+1 DEF)!", COL_CYAN);
          break;
      }
    }
  }
}

void RoguelikeGame::attackEnemy(sdk::Console& console, int enemyIdx, int dx, int dy) {
  Enemy& e = enemies_[enemyIdx];
  playerBumpX_ = static_cast<float>(dx * 5);
  playerBumpY_ = static_cast<float>(dy * 5);

  int base = max(1, atk_ - e.def + static_cast<int>(random(-1, 2)));
  bool crit = (random(0, 100) < 14);
  int dmg = crit ? max(base + 1, (base * 3) / 2) : base;

  e.hp -= dmg;
  e.alerted = true;

  char fbuf[12];
  snprintf(fbuf, sizeof(fbuf), crit ? "-%d!" : "-%d", dmg);
  addFloater(e.x, e.y, fbuf, crit ? COL_GOLD : sdk::Colors::White);

  if (e.hp <= 0) {
    e.alive = false;
    kills_++;
    int dropGold = (e.type == ENEMY_BOSS) ? (60 + floor_ * 20) : (4 + floor_ * 2);
    gold_ += dropGold;

    char buf[40];
    if (e.type == ENEMY_BOSS) {
      atk_ += 1;
      def_ += 1;
      snprintf(buf, sizeof(buf), "Slain Crypt Lord! +1 ATK/DEF");
      setLog(buf, COL_GOLD);
      console.audio.playWin();
    } else {
      snprintf(buf, sizeof(buf), "Slain %s! +%d XP +%dG", enemyName(e.type), e.xpValue, dropGold);
      setLog(buf, COL_HP_GREEN);
      console.audio.playPickup();
    }
    grantXp(console, e.xpValue);
  } else {
    char buf[40];
    snprintf(buf, sizeof(buf), "%s %s for %d dmg", crit ? "CRIT" : "Hit", enemyName(e.type), dmg);
    setLog(buf, crit ? COL_GOLD : sdk::Colors::White);
    console.audio.playHit();
  }
}

void RoguelikeGame::castNovaScroll(sdk::Console& console) {
  scrolls_--;
  novaRingTimer_ = 0.36f;
  console.audio.playPickup();

  int hitCount = 0;
  int slainCount = 0;
  int dmg = max(7, atk_ * 2);

  for (int i = 0; i < MAX_ENEMIES; ++i) {
    Enemy& e = enemies_[i];
    if (!e.alive || vis_[e.y][e.x] != VIS_VISIBLE) continue;
    int dist2 = (e.x - playerX_) * (e.x - playerX_) + (e.y - playerY_) * (e.y - playerY_);
    if (dist2 <= 13) { // Radius ~3.6 tiles
      e.hp -= dmg;
      e.alerted = true;
      hitCount++;
      char fbuf[12];
      snprintf(fbuf, sizeof(fbuf), "-%d*", dmg);
      addFloater(e.x, e.y, fbuf, COL_CYAN);

      if (e.hp <= 0) {
        e.alive = false;
        kills_++;
        slainCount++;
        gold_ += (e.type == ENEMY_BOSS) ? (60 + floor_ * 20) : (4 + floor_ * 2);
        grantXp(console, e.xpValue);
      }
    }
  }

  char buf[40];
  if (hitCount > 0) {
    snprintf(buf, sizeof(buf), "Nova hit %d (%d slain)!", hitCount, slainCount);
  } else {
    snprintf(buf, sizeof(buf), "Nova blast! No foes in range.");
  }
  setLog(buf, COL_CYAN);
}

void RoguelikeGame::tryPlayerMove(sdk::Console& console, int dx, int dy) {
  if (dx < 0) playerFacingLeft_ = true;
  else if (dx > 0) playerFacingLeft_ = false;

  int nx = playerX_ + dx;
  int ny = playerY_ + dy;
  if (nx < 0 || nx >= MAP_W || ny < 0 || ny >= MAP_H) return;

  // 1. Bump-attack enemy
  int enemyIdx = findEnemyAt(nx, ny);
  if (enemyIdx != -1) {
    attackEnemy(console, enemyIdx, dx, dy);
    turns_++;
    runEnemyTurns(console);
    return;
  }

  // 2. Open closed chest
  if (tiles_[ny][nx] == TILE_CHEST_CLOSED) {
    openChest(console, nx, ny);
    turns_++;
    runEnemyTurns(console);
    return;
  }

  // 3. Normal step
  if (!isWalkable(nx, ny)) return;

  playerX_ = nx;
  playerY_ = ny;
  turns_++;
  console.audio.playMove();

  pickupItemsAt(console, playerX_, playerY_);

  if (tiles_[playerY_][playerX_] == TILE_STAIRS) {
    setLog("On stairs! Press A to descend.", COL_GOLD);
  }

  recomputeFov();
  runEnemyTurns(console);
}

void RoguelikeGame::runEnemyTurns(sdk::Console& console) {
  for (int i = 0; i < MAX_ENEMIES; ++i) {
    Enemy& e = enemies_[i];
    if (!e.alive) continue;

    // Alert enemies once seen in torchlight
    if (vis_[e.y][e.x] == VIS_VISIBLE) {
      e.alerted = true;
    }
    if (!e.alerted) continue;

    // Slimes act every 2nd turn for tactical pacing
    e.turnParity++;
    if (e.type == ENEMY_SLIME && (e.turnParity & 1)) continue;

    int dx = playerX_ - e.x;
    int dy = playerY_ - e.y;
    int manhattan = abs(dx) + abs(dy);

    // Adjacent -> Melee attack player
    if (manhattan == 1) {
      e.facingLeft = (dx < 0);
      e.bumpX = static_cast<float>(dx * 5);
      e.bumpY = static_cast<float>(dy * 5);

      int dmg = max(1, e.atk - def_ + static_cast<int>(random(0, 2)));
      hp_ -= dmg;
      hitFlashTimer_ = 0.20f;

      char fbuf[12];
      snprintf(fbuf, sizeof(fbuf), "-%d", dmg);
      addFloater(playerX_, playerY_, fbuf, COL_CRIMSON);

      char buf[40];
      snprintf(buf, sizeof(buf), "%s hits you for %d dmg!", enemyName(e.type), dmg);
      setLog(buf, COL_CRIMSON);
      console.audio.playHit();

      if (hp_ <= 0) {
        hp_ = 0;
        handlePlayerDeath(console);
        return;
      }
      continue;
    }

    // Ignore enemies far away outside sight
    if (manhattan > 9 && vis_[e.y][e.x] != VIS_VISIBLE) continue;

    // Bats occasionally flutter randomly
    int stepX = 0, stepY = 0;
    if (e.type == ENEMY_BAT && random(0, 100) < 30) {
      static constexpr int8_t DIRS[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
      int d = static_cast<int>(random(0, 4));
      stepX = DIRS[d][0];
      stepY = DIRS[d][1];
    } else {
      int prefX = (dx > 0) ? 1 : ((dx < 0) ? -1 : 0);
      int prefY = (dy > 0) ? 1 : ((dy < 0) ? -1 : 0);

      // Try primary axis first, then secondary axis to steer around corners
      bool horizPrimary = (abs(dx) >= abs(dy));
      int cands[2][2] = {
        { horizPrimary ? prefX : 0, horizPrimary ? 0 : prefY },
        { horizPrimary ? 0 : prefX, horizPrimary ? prefY : 0 }
      };

      for (int c = 0; c < 2; ++c) {
        if (cands[c][0] == 0 && cands[c][1] == 0) continue;
        int tx = e.x + cands[c][0];
        int ty = e.y + cands[c][1];
        if (isWalkable(tx, ty) && !(tx == playerX_ && ty == playerY_) && findEnemyAt(tx, ty) == -1) {
          stepX = cands[c][0];
          stepY = cands[c][1];
          break;
        }
      }
    }

    if (stepX != 0 || stepY != 0) {
      int tx = e.x + stepX;
      int ty = e.y + stepY;
      if (isWalkable(tx, ty) && !(tx == playerX_ && ty == playerY_) && findEnemyAt(tx, ty) == -1) {
        if (stepX < 0) e.facingLeft = true;
        else if (stepX > 0) e.facingLeft = false;
        e.x = static_cast<int8_t>(tx);
        e.y = static_cast<int8_t>(ty);
      }
    }
  }
}

void RoguelikeGame::handlePlayerDeath(sdk::Console& console) {
  phase_ = PHASE_GAME_OVER;
  showMinimap_ = false;
  saveRecordsIfBest();
  console.audio.playLose();
}

// ==============================================================================
// UPDATE LOOP
// ==============================================================================

void RoguelikeGame::onUpdate(sdk::Console& console, float dt) {
  animTime_ += dt;

  // Decay visual micro-animations and keep screen dirty only while animating
  if (hitFlashTimer_ > 0.0f) {
    hitFlashTimer_ = max(0.0f, hitFlashTimer_ - dt);
    dirty_ = true;
  }
  if (novaRingTimer_ > 0.0f) {
    novaRingTimer_ = max(0.0f, novaRingTimer_ - dt);
    dirty_ = true;
  }

  float decay = max(0.0f, 1.0f - dt * 14.0f);
  if (fabsf(playerBumpX_) > 0.25f || fabsf(playerBumpY_) > 0.25f) {
    playerBumpX_ *= decay;
    playerBumpY_ *= decay;
    dirty_ = true;
  } else if (playerBumpX_ != 0.0f || playerBumpY_ != 0.0f) {
    playerBumpX_ = 0.0f;
    playerBumpY_ = 0.0f;
    dirty_ = true;
  }

  for (int i = 0; i < MAX_ENEMIES; ++i) {
    if (!enemies_[i].alive) continue;
    if (fabsf(enemies_[i].bumpX) > 0.25f || fabsf(enemies_[i].bumpY) > 0.25f) {
      enemies_[i].bumpX *= decay;
      enemies_[i].bumpY *= decay;
      dirty_ = true;
    } else if (enemies_[i].bumpX != 0.0f || enemies_[i].bumpY != 0.0f) {
      enemies_[i].bumpX = 0.0f;
      enemies_[i].bumpY = 0.0f;
      dirty_ = true;
    }
  }
  for (int i = 0; i < MAX_FLOATERS; ++i) {
    if (floaters_[i].active) {
      floaters_[i].worldY -= dt * 16.0f;
      floaters_[i].timer -= dt;
      if (floaters_[i].timer <= 0.0f) {
        floaters_[i].active = false;
      }
      dirty_ = true;
    }
  }

  // Phase input
  if (phase_ == PHASE_TITLE) {
    bool blink = (static_cast<int>(animTime_ * 2.2f) & 1) == 0;
    if (blink != lastTitleBlink_) {
      lastTitleBlink_ = blink;
      dirty_ = true;
    }
    if (console.input.pressed(sdk::BTN_A) || console.input.pressed(sdk::BTN_SELECT)) {
      startNewRun(console);
      dirty_ = true;
    }
    return;
  }

  if (phase_ == PHASE_GAME_OVER) {
    if (console.input.pressed(sdk::BTN_A) || console.input.pressed(sdk::BTN_SELECT)) {
      startNewRun(console);
      dirty_ = true;
    }
    return;
  }

  // Toggle Minimap overlay with SELECT
  if (console.input.pressed(sdk::BTN_SELECT)) {
    showMinimap_ = !showMinimap_;
    dirty_ = true;
    console.audio.playSelect();
    return;
  }

  if (showMinimap_) {
    if (console.input.pressed(sdk::BTN_B) || console.input.pressed(sdk::BTN_A)) {
      showMinimap_ = false;
      dirty_ = true;
      console.audio.playMove();
    }
    return;
  }

  // D-Pad movement / bump combat
  if (console.input.repeated(sdk::BTN_UP, 200, 115)) {
    tryPlayerMove(console, 0, -1);
    dirty_ = true;
  } else if (console.input.repeated(sdk::BTN_DOWN, 200, 115)) {
    tryPlayerMove(console, 0, 1);
    dirty_ = true;
  } else if (console.input.repeated(sdk::BTN_LEFT, 200, 115)) {
    tryPlayerMove(console, -1, 0);
    dirty_ = true;
  } else if (console.input.repeated(sdk::BTN_RIGHT, 200, 115)) {
    tryPlayerMove(console, 1, 0);
    dirty_ = true;
  } else if (console.input.pressed(sdk::BTN_A)) {
    dirty_ = true;
    // Context-sensitive A: Descend stairs OR drink potion
    if (tiles_[playerY_][playerX_] == TILE_STAIRS) {
      floor_++;
      hp_ = min(maxHp_, hp_ + 4);
      generateFloor(floor_);
      char buf[40];
      if (floor_ % 5 == 0) {
        snprintf(buf, sizeof(buf), "Floor %d: Crypt Lord awaits!", floor_);
        setLog(buf, COL_CRIMSON);
      } else {
        snprintf(buf, sizeof(buf), "Descended to Floor %d (+4 HP)", floor_);
        setLog(buf, COL_GOLD);
      }
      console.audio.playWin();
    } else if (potions_ > 0) {
      if (hp_ < maxHp_) {
        potions_--;
        int heal = min(maxHp_ - hp_, 10 + level_ * 2);
        hp_ += heal;
        char fbuf[12];
        snprintf(fbuf, sizeof(fbuf), "+%d HP", heal);
        addFloater(playerX_, playerY_, fbuf, COL_HP_GREEN);
        char buf[40];
        snprintf(buf, sizeof(buf), "Drank Potion (+%d HP).", heal);
        setLog(buf, COL_HP_GREEN);
        console.audio.playPickup();
        turns_++;
        runEnemyTurns(console);
      } else {
        setLog("HP is already full!", COL_GOLD);
      }
    } else {
      setLog("No Health Potions left!", COL_CRIMSON);
    }
  } else if (console.input.pressed(sdk::BTN_B)) {
    dirty_ = true;
    // B: Cast Nova Scroll if owned, otherwise Wait 1 Turn
    if (scrolls_ > 0) {
      castNovaScroll(console);
      turns_++;
      runEnemyTurns(console);
    } else {
      setLog("Waited 1 turn...", sdk::Colors::LightGray);
      console.audio.playMove();
      turns_++;
      runEnemyTurns(console);
    }
  }
}

// ==============================================================================
// RENDERING (320x240 FLICKER-FREE FRAMEBUFFER)
// ==============================================================================

void RoguelikeGame::onRender(sdk::Console& console) {
  dirty_ = false;
  if (phase_ == PHASE_TITLE) {
    renderTitle(console);
    return;
  }

  console.display.clear(COL_VOID);
  renderDungeon(console);
  renderHud(console);
  renderBottomBar(console);

  if (showMinimap_) {
    renderMinimap(console);
  }
  if (phase_ == PHASE_GAME_OVER) {
    renderGameOver(console);
  }
}

void RoguelikeGame::renderTitle(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  disp.clear(sdk::Colors::rgb(12, 14, 24));

  // Decorative stone border frame
  g.drawRect(8, 8, 304, 224, COL_HUD_BORDER);
  g.drawRect(10, 10, 300, 220, sdk::Colors::rgb(34, 40, 58));

  // Title header with hero & boss sprites
  disp.drawSprite(rogue_spr::makeSprite(rogue_spr::HERO_BITS), 34, 26, 2, false);
  disp.drawSprite(rogue_spr::makeSprite(rogue_spr::BOSS_BITS), 254, 26, 2, true);

  disp.drawCenteredText("CRYPT CRAWL", 28, COL_GOLD, 2);
  disp.drawCenteredText("ENDLESS DUNGEON DELVE", 52, sdk::Colors::LightGray, 1);

  // Controls card
  disp.drawPanel(30, 74, 260, 80, COL_HUD_BG, COL_HUD_BORDER);
  disp.drawText("D-PAD : Move & Bump-Attack", 44, 84, sdk::Colors::White, 1);
  disp.drawText("  A   : Drink Potion / Stairs", 44, 99, COL_HP_GREEN, 1);
  disp.drawText("  B   : Cast Nova Scroll / Wait", 44, 114, COL_CYAN, 1);
  disp.drawText(" SEL  : Toggle Floor Minimap", 44, 129, COL_GOLD, 1);

  // Persistent NVS Records
  char recBuf[44];
  snprintf(recBuf, sizeof(recBuf), "BEST FLOOR: F%u   BEST SCORE: %lu",
           static_cast<unsigned>(bestFloor_), static_cast<unsigned long>(bestScore_));
  disp.drawCenteredText(recBuf, 166, COL_GOLD, 1);

  // Blinking start prompt
  bool blink = (static_cast<int>(animTime_ * 2.5f) & 1) == 0;
  disp.drawCenteredText("PRESS A TO DELVE", 194, blink ? sdk::Colors::White : COL_GOLD, 2);
}

void RoguelikeGame::renderHud(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  g.fillRect(0, 0, 320, 22, COL_HUD_BG);
  g.drawFastHLine(0, 21, 320, COL_HUD_BORDER);

  // HP Bar
  constexpr int bx = 4, by = 4, bw = 64, bh = 11;
  g.fillRect(bx, by, bw, bh, sdk::Colors::rgb(42, 16, 20));
  int fillW = (maxHp_ > 0) ? ((bw - 2) * hp_) / maxHp_ : 0;
  uint16_t hpCol = (hp_ * 3 <= maxHp_) ? COL_CRIMSON : COL_HP_GREEN;
  if (fillW > 0) {
    g.fillRect(bx + 1, by + 1, fillW, bh - 2, hpCol);
  }
  g.drawRect(bx, by, bw, bh, COL_HUD_BORDER);

  char buf[32];
  snprintf(buf, sizeof(buf), "%d/%d", hp_, maxHp_);
  disp.drawText(buf, 72, 6, sdk::Colors::White, 1);

  // Level & ATK/DEF
  snprintf(buf, sizeof(buf), "LV%d A%d D%d", level_, atk_, def_);
  disp.drawText(buf, 122, 6, COL_CYAN, 1);

  // Floor & Gold (right-aligned)
  snprintf(buf, sizeof(buf), "F%d $%d", floor_, gold_);
  int fw = static_cast<int>(strlen(buf)) * 6;
  disp.drawText(buf, 316 - fw, 6, COL_GOLD, 1);

  // Thin XP progress bar along bottom edge of top HUD
  int xpW = (xpToNext_ > 0) ? (312 * xp_) / xpToNext_ : 0;
  g.fillRect(4, 18, 312, 2, sdk::Colors::rgb(30, 34, 48));
  if (xpW > 0) {
    g.fillRect(4, 18, min(312, xpW), 2, COL_GOLD);
  }
}

void RoguelikeGame::renderDungeon(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  int camX = constrain(playerX_ - VIEW_W / 2, 0, MAP_W - VIEW_W);
  int camY = constrain(playerY_ - VIEW_H / 2, 0, MAP_H - VIEW_H);

  // Subtle torchlight flicker radius
  float flicker = 0.25f * sinf(animTime_ * 9.0f);

  // 1. Draw tiles
  for (int vy = 0; vy < VIEW_H; ++vy) {
    int my = camY + vy;
    int sy = VIEW_Y + vy * TILE_SIZE;
    for (int vx = 0; vx < VIEW_W; ++vx) {
      int mx = camX + vx;
      uint8_t v = vis_[my][mx];
      if (v == VIS_UNSEEN) continue;

      int sx = vx * TILE_SIZE;
      uint8_t t = tiles_[my][mx];

      if (v == VIS_EXPLORED) {
        if (t == TILE_WALL) {
          g.fillRect(sx, sy, TILE_SIZE, TILE_SIZE, COL_FOG_WALL);
          g.drawFastHLine(sx, sy + TILE_SIZE - 1, TILE_SIZE, COL_VOID);
        } else {
          g.fillRect(sx, sy, TILE_SIZE, TILE_SIZE, COL_FOG_FLOOR);
          if (t == TILE_STAIRS) {
            for (int s = 0; s < 4; ++s) {
              g.fillRect(sx + 2 + s * 2, sy + 2 + s * 3, 12 - s * 2, 2, COL_FOG_STAIRS);
            }
          } else if (t == TILE_CHEST_CLOSED) {
            g.drawRect(sx + 3, sy + 4, 10, 8, COL_FOG_STAIRS);
          }
        }
        continue;
      }

      // VIS_VISIBLE
      if (t == TILE_WALL) {
        bool wallFront = (my + 1 < MAP_H && tiles_[my + 1][mx] != TILE_WALL);
        g.fillRect(sx, sy, TILE_SIZE, TILE_SIZE, COL_WALL_TOP);
        if (wallFront) {
          g.fillRect(sx, sy + 10, TILE_SIZE, 6, COL_WALL_FRONT);
          g.drawFastHLine(sx, sy + 10, TILE_SIZE, COL_WALL_MORTAR);
          g.drawFastVLine(sx + 7, sy + 10, 6, COL_WALL_MORTAR);
        }
        g.drawFastHLine(sx, sy + 5, TILE_SIZE, COL_WALL_MORTAR);
        g.drawFastVLine(sx + ((mx + my) & 1 ? 4 : 11), sy, 5, COL_WALL_MORTAR);
        g.drawFastVLine(sx + ((mx + my) & 1 ? 12 : 5), sy + 5, 5, COL_WALL_MORTAR);
      } else {
        float dist = sqrtf(static_cast<float>((mx - playerX_) * (mx - playerX_) +
                                              (my - playerY_) * (my - playerY_)));
        uint16_t floorCol = (dist < 2.6f + flicker) ? COL_FLOOR_WARM
                          : (((mx + my) & 1) ? COL_FLOOR_A : COL_FLOOR_B);
        g.fillRect(sx, sy, TILE_SIZE, TILE_SIZE, floorCol);
        // Subtle stone speck
        if (((mx * 37 + my * 17) & 7) == 0) {
          g.drawPixel(sx + 5, sy + 10, COL_WALL_MORTAR);
          g.drawPixel(sx + 11, sy + 4, COL_WALL_MORTAR);
        }

        if (t == TILE_STAIRS) {
          // Glowing descending stone staircase
          g.fillRect(sx + 1, sy + 1, 14, 14, sdk::Colors::rgb(20, 18, 28));
          g.drawRect(sx + 1, sy + 1, 14, 14, COL_GOLD);
          for (int s = 0; s < 4; ++s) {
            g.fillRect(sx + 2 + s * 2, sy + 3 + s * 3, 12 - s * 2, 2,
                       (s == 0) ? COL_GOLD : sdk::Colors::rgb(168, 152, 118));
          }
        } else if (t == TILE_CHEST_CLOSED) {
          disp.drawSprite(rogue_spr::makeSprite(rogue_spr::CHEST_BITS), sx, sy, 1);
        } else if (t == TILE_CHEST_OPEN) {
          g.drawRect(sx + 3, sy + 6, 10, 7, sdk::Colors::rgb(112, 74, 34));
          g.fillRect(sx + 4, sy + 7, 8, 5, sdk::Colors::rgb(28, 20, 18));
        }
      }
    }
  }

  // 2. Draw visible floor items
  for (int i = 0; i < MAX_ITEMS; ++i) {
    const FloorItem& it = items_[i];
    if (!it.active || vis_[it.y][it.x] != VIS_VISIBLE) continue;
    int vx = it.x - camX;
    int vy = it.y - camY;
    if (vx < 0 || vx >= VIEW_W || vy < 0 || vy >= VIEW_H) continue;
    int bob = (static_cast<int>(animTime_ * 3.0f + i) & 1);
    disp.drawSprite(itemSprite(it.type), vx * TILE_SIZE, VIEW_Y + vy * TILE_SIZE - bob, 1);
  }

  // 3. Draw visible enemies + mini HP bars
  for (int i = 0; i < MAX_ENEMIES; ++i) {
    const Enemy& e = enemies_[i];
    if (!e.alive || vis_[e.y][e.x] != VIS_VISIBLE) continue;
    int vx = e.x - camX;
    int vy = e.y - camY;
    if (vx < 0 || vx >= VIEW_W || vy < 0 || vy >= VIEW_H) continue;

    int sx = vx * TILE_SIZE + static_cast<int>(e.bumpX);
    int sy = VIEW_Y + vy * TILE_SIZE + static_cast<int>(e.bumpY);
    disp.drawSprite(enemySprite(e.type), sx, sy, 1, e.facingLeft);

    if (e.hp < e.maxHp || e.type == ENEMY_BOSS) {
      int barW = 12;
      int fill = max(1, (barW * e.hp) / max(1, static_cast<int>(e.maxHp)));
      g.fillRect(sx + 2, sy - 2, barW, 2, sdk::Colors::Black);
      g.fillRect(sx + 2, sy - 2, fill, 2, (e.type == ENEMY_BOSS) ? COL_GOLD : COL_CRIMSON);
    }
  }

  // 4. Draw Player Hero
  int px = (playerX_ - camX) * TILE_SIZE + static_cast<int>(playerBumpX_);
  int py = VIEW_Y + (playerY_ - camY) * TILE_SIZE + static_cast<int>(playerBumpY_);
  disp.drawSprite(rogue_spr::makeSprite(rogue_spr::HERO_BITS), px, py, 1, playerFacingLeft_);

  // 5. Expanding Nova Scroll shockwave ring
  if (novaRingTimer_ > 0.0f) {
    float prog = 1.0f - (novaRingTimer_ / 0.36f);
    int r = 6 + static_cast<int>(prog * 54.0f);
    g.drawCircle(px + 8, py + 8, r, COL_CYAN);
    if (r > 2) g.drawCircle(px + 8, py + 8, r - 2, sdk::Colors::White);
  }

  // 6. Floating combat / loot numbers
  for (int i = 0; i < MAX_FLOATERS; ++i) {
    const FloatingText& fl = floaters_[i];
    if (!fl.active) continue;
    int sx = static_cast<int>(fl.worldX) - camX * TILE_SIZE;
    int sy = VIEW_Y + static_cast<int>(fl.worldY) - camY * TILE_SIZE;
    if (sx >= -16 && sx < 320 && sy >= VIEW_Y && sy < VIEW_Y + VIEW_H * TILE_SIZE) {
      disp.drawText(fl.text, sx + 1, sy + 1, sdk::Colors::Black, 1);
      disp.drawText(fl.text, sx, sy, fl.color, 1);
    }
  }

  // 7. Damage hit-flash vignette around viewport edges
  if (hitFlashTimer_ > 0.0f) {
    g.drawRect(0, VIEW_Y, 320, VIEW_H * TILE_SIZE, COL_CRIMSON);
    g.drawRect(1, VIEW_Y + 1, 318, VIEW_H * TILE_SIZE - 2, COL_CRIMSON);
  }
}

void RoguelikeGame::renderBottomBar(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  constexpr int y = 214;
  g.fillRect(0, y, 320, 26, COL_HUD_BG);
  g.drawFastHLine(0, y, 320, COL_HUD_BORDER);

  // Combat log text (clipped to left ~33 chars)
  disp.drawText(logText_, 6, y + 9, logColor_, 1);

  // Quick-action pill A (Stairs or Potion)
  bool onStairs = (tiles_[playerY_][playerX_] == TILE_STAIRS);
  char pillA[12];
  uint16_t colA;
  if (onStairs) {
    snprintf(pillA, sizeof(pillA), "A:Down");
    colA = COL_GOLD;
  } else {
    snprintf(pillA, sizeof(pillA), "A:P%d", potions_);
    colA = (potions_ > 0) ? COL_CRIMSON : sdk::Colors::MidGray;
  }
  g.fillRoundRect(216, y + 4, 48, 18, 3, sdk::Colors::rgb(28, 32, 48));
  g.drawRoundRect(216, y + 4, 48, 18, 3, colA);
  int wA = static_cast<int>(strlen(pillA)) * 6;
  disp.drawText(pillA, 216 + (48 - wA) / 2, y + 9, colA, 1);

  // Quick-action pill B (Nova Scroll or Wait)
  char pillB[12];
  uint16_t colB;
  if (scrolls_ > 0) {
    snprintf(pillB, sizeof(pillB), "B:N%d", scrolls_);
    colB = COL_CYAN;
  } else {
    snprintf(pillB, sizeof(pillB), "B:Wait");
    colB = sdk::Colors::LightGray;
  }
  g.fillRoundRect(268, y + 4, 48, 18, 3, sdk::Colors::rgb(28, 32, 48));
  g.drawRoundRect(268, y + 4, 48, 18, 3, colB);
  int wB = static_cast<int>(strlen(pillB)) * 6;
  disp.drawText(pillB, 268 + (48 - wB) / 2, y + 9, colB, 1);
}

void RoguelikeGame::renderMinimap(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  constexpr int mx = 42, my = 34, mw = 236, mh = 168;
  disp.drawPanel(mx, my, mw, mh, sdk::Colors::rgb(14, 18, 28), COL_GOLD);
  disp.drawText("FLOOR MAP", mx + 10, my + 8, COL_GOLD, 1);

  char fBuf[20];
  snprintf(fBuf, sizeof(fBuf), "F%d  Kills:%d", floor_, kills_);
  disp.drawText(fBuf, mx + mw - 82, my + 8, sdk::Colors::LightGray, 1);

  // 32x24 tiles at 4x4 px = 128x96 map on left side of modal
  constexpr int mapX = mx + 10;
  constexpr int mapY = my + 24;
  g.fillRect(mapX - 1, mapY - 1, MAP_W * 4 + 2, MAP_H * 4 + 2, COL_VOID);
  g.drawRect(mapX - 1, mapY - 1, MAP_W * 4 + 2, MAP_H * 4 + 2, COL_HUD_BORDER);

  for (int y = 0; y < MAP_H; ++y) {
    for (int x = 0; x < MAP_W; ++x) {
      uint8_t v = vis_[y][x];
      if (v == VIS_UNSEEN) continue;
      uint8_t t = tiles_[y][x];
      uint16_t col = (t == TILE_WALL) ? COL_WALL_TOP
                   : (t == TILE_STAIRS) ? COL_GOLD
                   : (t == TILE_CHEST_CLOSED) ? COL_CYAN
                   : sdk::Colors::rgb(30, 36, 52);
      g.fillRect(mapX + x * 4, mapY + y * 4, 4, 4, col);
    }
  }

  // Visible enemies on minimap
  for (int i = 0; i < MAX_ENEMIES; ++i) {
    if (enemies_[i].alive && vis_[enemies_[i].y][enemies_[i].x] == VIS_VISIBLE) {
      g.fillRect(mapX + enemies_[i].x * 4, mapY + enemies_[i].y * 4, 4, 4, COL_CRIMSON);
    }
  }

  // Player marker
  g.fillRect(mapX + playerX_ * 4, mapY + playerY_ * 4, 4, 4, COL_HP_GREEN);

  // Right-side stats summary
  int sx = mapX + MAP_W * 4 + 10;
  char sbuf[20];
  snprintf(sbuf, sizeof(sbuf), "HP: %d/%d", hp_, maxHp_);
  disp.drawText(sbuf, sx, mapY + 2, COL_HP_GREEN, 1);
  snprintf(sbuf, sizeof(sbuf), "ATK: %d", atk_);
  disp.drawText(sbuf, sx, mapY + 16, COL_GOLD, 1);
  snprintf(sbuf, sizeof(sbuf), "DEF: %d", def_);
  disp.drawText(sbuf, sx, mapY + 30, COL_CYAN, 1);
  snprintf(sbuf, sizeof(sbuf), "XP: %d/%d", xp_, xpToNext_);
  disp.drawText(sbuf, sx, mapY + 44, sdk::Colors::White, 1);
  snprintf(sbuf, sizeof(sbuf), "Pots: %d", potions_);
  disp.drawText(sbuf, sx, mapY + 62, COL_CRIMSON, 1);
  snprintf(sbuf, sizeof(sbuf), "Nova: %d", scrolls_);
  disp.drawText(sbuf, sx, mapY + 76, COL_CYAN, 1);

  // Legend & close hint
  disp.drawText("GRN:You  GLD:Exit  RED:Foe", mx + 12, my + 132, sdk::Colors::LightGray, 1);
  disp.drawCenteredText("SELECT / B : Close Map", my + 150, COL_GOLD, 1);
}

void RoguelikeGame::renderGameOver(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  constexpr int mx = 44, my = 44, mw = 232, mh = 148;
  disp.drawPanel(mx, my, mw, mh, COL_HUD_BG, COL_CRIMSON);
  g.drawRect(mx + 1, my + 1, mw - 2, mh - 2, COL_CRIMSON);

  disp.drawCenteredText("YOU PERISHED", my + 14, COL_CRIMSON, 2);

  char buf[36];
  snprintf(buf, sizeof(buf), "Floor: F%d   Level: %d   Kills: %d", floor_, level_, kills_);
  disp.drawCenteredText(buf, my + 44, sdk::Colors::White, 1);

  snprintf(buf, sizeof(buf), "Score: %lu   Gold: $%d",
           static_cast<unsigned long>(computeScore()), gold_);
  disp.drawCenteredText(buf, my + 60, COL_GOLD, 1);

  snprintf(buf, sizeof(buf), "Best: F%u  |  High Score: %lu",
           static_cast<unsigned>(bestFloor_), static_cast<unsigned long>(bestScore_));
  disp.drawCenteredText(buf, my + 80, newRecord_ ? COL_HP_GREEN : sdk::Colors::LightGray, 1);

  if (newRecord_) {
    disp.drawCenteredText("* NEW HIGH SCORE! *", my + 96, COL_GOLD, 1);
  }

  g.drawFastHLine(mx + 16, my + 112, mw - 32, COL_HUD_BORDER);
  disp.drawCenteredText("A / SELECT: Delve Again", my + 122, COL_GOLD, 1);
  disp.drawCenteredText("HOME: Main Menu", my + 134, sdk::Colors::LightGray, 1);
}
