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

// Unified Kenney 1-Bit Pack palette (warm dark plum surfaces + official pack accents)
constexpr uint16_t COL_VOID        = sdk::Colors::rgb(18, 11, 16);    // #120B10 Unseen darkness
constexpr uint16_t COL_TITLE_BG    = sdk::Colors::rgb(28, 17, 25);    // #1C1119 Title backdrop
constexpr uint16_t COL_HUD_BG      = sdk::Colors::rgb(36, 22, 31);    // #24161F HUD & modal panels
constexpr uint16_t COL_PANEL_INNER = sdk::Colors::rgb(54, 33, 46);    // #36212E Pill buttons / XP track
constexpr uint16_t COL_HUD_BORDER  = sdk::Colors::rgb(122, 68, 74);   // #7A444A Kenney plum border
constexpr uint16_t COL_CREAM       = sdk::Colors::rgb(207, 198, 184); // #CFC6B8 Kenney cream text
constexpr uint16_t COL_TAN         = sdk::Colors::rgb(191, 121, 88);  // #BF7958 Kenney warm tan
constexpr uint16_t COL_MUTED       = sdk::Colors::rgb(156, 134, 128); // #9C8680 Warm muted parchment
constexpr uint16_t COL_GOLD        = sdk::Colors::rgb(244, 180, 27);  // #F4B41B Kenney gold
constexpr uint16_t COL_CYAN        = sdk::Colors::rgb(60, 172, 215);  // #3CACD7 Kenney cyan
constexpr uint16_t COL_CRIMSON     = sdk::Colors::rgb(230, 72, 46);   // #E6482E Kenney crimson
constexpr uint16_t COL_HP_GREEN    = sdk::Colors::rgb(56, 217, 115);  // #38D973 Kenney emerald

// Lit dungeon tile palette (anchored on Kenney #472D3C background plum)
constexpr uint16_t COL_WALL_TOP    = sdk::Colors::rgb(154, 136, 130); // #9A8882 Warm stone (minimap wall)
constexpr uint16_t COL_WALL_MORTAR = sdk::Colors::rgb(32, 20, 28);    // #20141C Deep plum mortar
constexpr uint16_t COL_FLOOR_A     = sdk::Colors::rgb(56, 36, 48);    // #382430 Dark plum floor
constexpr uint16_t COL_FLOOR_B     = sdk::Colors::rgb(64, 41, 55);    // #402937 Checker plum floor

// Fog-of-war explored memory palette
constexpr uint16_t COL_FOG_FLOOR   = sdk::Colors::rgb(26, 16, 23);    // #1A1017 Explored floor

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

struct MaskSpec {
  const uint16_t* mask;
  uint16_t color;
};

MaskSpec enemyMask(uint8_t type) {
  switch (type) {
    case 0: return {rogue_spr::SLIME_MASK,    rogue_spr::COL_GREEN};
    case 1: return {rogue_spr::BAT_MASK,      rogue_spr::COL_TAN};
    case 2: return {rogue_spr::SKELETON_MASK, rogue_spr::COL_CREAM};
    case 3: return {rogue_spr::GOBLIN_MASK,   rogue_spr::COL_GREEN};
    case 4: return {rogue_spr::BOSS_MASK,     rogue_spr::COL_RED};
    default: return {rogue_spr::SLIME_MASK,   rogue_spr::COL_GREEN};
  }
}

MaskSpec itemMask(uint8_t type) {
  switch (type) {
    case 0: return {rogue_spr::GOLD_MASK,   rogue_spr::COL_GOLD};
    case 1: return {rogue_spr::POTION_MASK, rogue_spr::COL_RED};
    case 2: return {rogue_spr::SCROLL_MASK, rogue_spr::COL_CYAN};
    case 3: return {rogue_spr::SWORD_MASK,  rogue_spr::COL_CREAM};
    case 4: return {rogue_spr::SHIELD_MASK, rogue_spr::COL_CREAM};
    default: return {rogue_spr::GOLD_MASK,  rogue_spr::COL_GOLD};
  }
}

// Draw a 9-slice Kenney 1-Bit UI panel using direct-buffer Display::drawMask16
void drawKenneyPanel(sdk::Display& disp, int x, int y, int cols, int rows,
                     uint16_t fillCol, uint16_t borderCol, bool ornate = false) {
  const uint16_t* tl = ornate ? rogue_spr::UI_DNG_TL : rogue_spr::UI_FRM_TL;
  const uint16_t* t  = ornate ? rogue_spr::UI_DNG_T  : rogue_spr::UI_FRM_T;
  const uint16_t* tr = ornate ? rogue_spr::UI_DNG_TR : rogue_spr::UI_FRM_TR;
  const uint16_t* l  = ornate ? rogue_spr::UI_DNG_L  : rogue_spr::UI_FRM_L;
  const uint16_t* r  = ornate ? rogue_spr::UI_DNG_R  : rogue_spr::UI_FRM_R;
  const uint16_t* bl = ornate ? rogue_spr::UI_DNG_BL : rogue_spr::UI_FRM_BL;
  const uint16_t* b  = ornate ? rogue_spr::UI_DNG_B  : rogue_spr::UI_FRM_B;
  const uint16_t* br = ornate ? rogue_spr::UI_DNG_BR : rogue_spr::UI_FRM_BR;

  int w = cols * 16;
  int h = rows * 16;
  disp.gfx().fillRect(x + 6, y + 6, w - 12, h - 12, fillCol);

  for (int c = 0; c < cols; ++c) {
    int px = x + c * 16;
    disp.drawMask16((c == 0) ? tl : (c == cols - 1) ? tr : t, px, y, borderCol);
    disp.drawMask16((c == 0) ? bl : (c == cols - 1) ? br : b, px, y + h - 16, borderCol);
  }
  for (int row = 1; row < rows - 1; ++row) {
    int py = y + row * 16;
    disp.drawMask16(l, x, py, borderCol);
    disp.drawMask16(r, x + w - 16, py, borderCol);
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
  lastTitleBlink_ = false;
  animTime_ = 0.0f;
  hitFlashTimer_ = 0.0f;
  novaRingTimer_ = 0.0f;
  prevCamX_ = -1;
  prevCamY_ = -1;
  prevHitFlash_ = false;
  prevNovaR_ = 0;
  markFullDirty();
}

void RoguelikeGame::onExit(sdk::Console& console) {
  (void)console;
}

// ==============================================================================
// DIRTY-REGION TRACKING
// ==============================================================================

int RoguelikeGame::cameraX() const {
  return constrain(playerX_ - VIEW_W / 2, 0, MAP_W - VIEW_W);
}

int RoguelikeGame::cameraY() const {
  return constrain(playerY_ - VIEW_H / 2, 0, MAP_H - VIEW_H);
}

void RoguelikeGame::clearDirtyFlags() {
  dirtyFull_ = false;
  dirtyTitleBlink_ = false;
  dirtyHud_ = false;
  dirtyBottom_ = false;
  dirtyDungeonFull_ = false;
  dirtyOverlay_ = false;
  dirtyHitBorder_ = false;
  hasDungeonDirty_ = false;
  dirtyX0_ = dirtyY0_ = dirtyX1_ = dirtyY1_ = 0;
}

void RoguelikeGame::markFullDirty() {
  clearDirtyFlags();
  dirtyFull_ = true;
}

void RoguelikeGame::markDungeonScreenRect(int x, int y, int w, int h) {
  if (dirtyFull_ || dirtyDungeonFull_ || w <= 0 || h <= 0) return;
  constexpr int VP_Y0 = VIEW_Y;
  constexpr int VP_Y1 = VIEW_Y + VIEW_H * TILE_SIZE;
  int x0 = max(0, x);
  int y0 = max(VP_Y0, y);
  int x1 = min(320, x + w);
  int y1 = min(VP_Y1, y + h);
  if (x0 >= x1 || y0 >= y1) return;

  if (!hasDungeonDirty_) {
    hasDungeonDirty_ = true;
    dirtyX0_ = x0;
    dirtyY0_ = y0;
    dirtyX1_ = x1;
    dirtyY1_ = y1;
  } else {
    dirtyX0_ = min(dirtyX0_, x0);
    dirtyY0_ = min(dirtyY0_, y0);
    dirtyX1_ = max(dirtyX1_, x1);
    dirtyY1_ = max(dirtyY1_, y1);
  }
}

void RoguelikeGame::markTileDirty(int mx, int my, int padPx) {
  int vx = mx - cameraX();
  int vy = my - cameraY();
  markDungeonScreenRect(vx * TILE_SIZE - padPx,
                        VIEW_Y + vy * TILE_SIZE - padPx,
                        TILE_SIZE + padPx * 2,
                        TILE_SIZE + padPx * 2);
}

void RoguelikeGame::markFloaterDirty(const FloatingText& fl) {
  int sx = static_cast<int>(fl.worldX) - cameraX() * TILE_SIZE;
  int sy = VIEW_Y + static_cast<int>(fl.worldY) - cameraY() * TILE_SIZE;
  int w = static_cast<int>(strlen(fl.text)) * 6 + 2;
  markDungeonScreenRect(sx - 1, sy - 1, w + 2, 11);
}

void RoguelikeGame::syncHudAndBarDirty() {
  if (hp_ != lastHudHp_ || maxHp_ != lastHudMaxHp_ || atk_ != lastHudAtk_ ||
      def_ != lastHudDef_ || level_ != lastHudLvl_ || xp_ != lastHudXp_ ||
      xpToNext_ != lastHudXpNext_ || floor_ != lastHudFloor_ || gold_ != lastHudGold_) {
    dirtyHud_ = true;
  }
  bool onStairs = (tiles_[playerY_][playerX_] == TILE_STAIRS);
  if (potions_ != lastBarPotions_ || scrolls_ != lastBarScrolls_ ||
      onStairs != lastBarOnStairs_ || logColor_ != lastBarLogCol_ ||
      strcmp(logText_, lastBarLog_) != 0) {
    dirtyBottom_ = true;
  }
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
  prevHitFlash_ = false;
  prevNovaR_ = 0;
  markFullDirty();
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

  prevCamX_ = -1;
  prevCamY_ = -1;
  memset(prevVis_, VIS_UNSEEN, sizeof(prevVis_));
  recomputeFov();
  dirtyDungeonFull_ = true;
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
    int prevX = cx;
    int prevY = cy;
    int e2 = 2 * err;
    if (e2 > -dy) {
      err -= dy;
      cx += sx;
    }
    if (e2 < dx) {
      err += dx;
      cy += sy;
    }
    if (cx < 0 || cx >= MAP_W || cy < 0 || cy >= MAP_H) return false;
    // Prevent diagonal rays from leaking through touching wall corners
    if (cx != prevX && cy != prevY &&
        tiles_[prevY][cx] == TILE_WALL && tiles_[cy][prevX] == TILE_WALL) {
      return false;
    }
    if (cx == x1 && cy == y1) return true;
    if (tiles_[cy][cx] == TILE_WALL) return false;
  }
  return true;
}

void RoguelikeGame::recomputeFov() {
  memcpy(prevVis_, vis_, sizeof(vis_));

  for (int y = 0; y < MAP_H; ++y) {
    for (int x = 0; x < MAP_W; ++x) {
      if (vis_[y][x] == VIS_VISIBLE) {
        vis_[y][x] = VIS_EXPLORED;
      }
    }
  }

  constexpr int R = 7;
  constexpr int R2 = 46; // 6.78^2 in integer math
  int yMin = max(0, playerY_ - R);
  int yMax = min(MAP_H - 1, playerY_ + R);
  int xMin = max(0, playerX_ - R);
  int xMax = min(MAP_W - 1, playerX_ + R);

  // Pass 1: Reveal all non-wall tiles with clear line of sight
  for (int y = yMin; y <= yMax; ++y) {
    int dy = y - playerY_;
    int dy2 = dy * dy;
    for (int x = xMin; x <= xMax; ++x) {
      if (tiles_[y][x] == TILE_WALL) continue;
      int dx = x - playerX_;
      if (dx * dx + dy2 <= R2 && hasLineOfSight(playerX_, playerY_, x, y)) {
        vis_[y][x] = VIS_VISIBLE;
      }
    }
  }

  // Pass 2: Wall-hugging visibility — any wall bordering a visible floor tile stays steadily lit
  // (eliminates Bresenham grazing artifacts where straight room walls flicker on/off per step)
  int wyMin = max(0, yMin - 1);
  int wyMax = min(MAP_H - 1, yMax + 1);
  int wxMin = max(0, xMin - 1);
  int wxMax = min(MAP_W - 1, xMax + 1);
  for (int y = wyMin; y <= wyMax; ++y) {
    for (int x = wxMin; x <= wxMax; ++x) {
      if (tiles_[y][x] != TILE_WALL) continue;
      bool touchesVisibleFloor = false;
      for (int oy = -1; oy <= 1 && !touchesVisibleFloor; ++oy) {
        for (int ox = -1; ox <= 1; ++ox) {
          if (ox == 0 && oy == 0) continue;
          int nx = x + ox;
          int ny = y + oy;
          if (nx >= 0 && nx < MAP_W && ny >= 0 && ny < MAP_H &&
              tiles_[ny][nx] != TILE_WALL && vis_[ny][nx] == VIS_VISIBLE) {
            touchesVisibleFloor = true;
            break;
          }
        }
      }
      if (touchesVisibleFloor) {
        vis_[y][x] = VIS_VISIBLE;
      }
    }
  }

  // Mark only tiles whose visibility state changed (or full dungeon if camera scrolled)
  int camX = cameraX();
  int camY = cameraY();
  if (camX != prevCamX_ || camY != prevCamY_) {
    dirtyDungeonFull_ = true;
  } else {
    for (int vy = 0; vy < VIEW_H; ++vy) {
      int my = camY + vy;
      for (int vx = 0; vx < VIEW_W; ++vx) {
        int mx = camX + vx;
        if (vis_[my][mx] != prevVis_[my][mx]) {
          markTileDirty(mx, my);
        }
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
      markFloaterDirty(floaters_[i]);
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
  markTileDirty(x, y);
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
      markTileDirty(x, y);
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
  markTileDirty(playerX_, playerY_, 6);
  markTileDirty(e.x, e.y, 6);

  int base = max(1, atk_ - e.def + static_cast<int>(random(-1, 2)));
  bool crit = (random(0, 100) < 14);
  int dmg = crit ? max(base + 1, (base * 3) / 2) : base;

  e.hp -= dmg;
  e.alerted = true;

  char fbuf[12];
  snprintf(fbuf, sizeof(fbuf), crit ? "-%d!" : "-%d", dmg);
  addFloater(e.x, e.y, fbuf, crit ? COL_GOLD : COL_CREAM);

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
    setLog(buf, crit ? COL_GOLD : COL_CREAM);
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
      markTileDirty(e.x, e.y, 6);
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
  bool oldFacing = playerFacingLeft_;
  if (dx < 0) playerFacingLeft_ = true;
  else if (dx > 0) playerFacingLeft_ = false;
  if (playerFacingLeft_ != oldFacing) {
    markTileDirty(playerX_, playerY_);
  }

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

  int oldX = playerX_;
  int oldY = playerY_;
  playerX_ = nx;
  playerY_ = ny;
  turns_++;
  console.audio.playMove();

  pickupItemsAt(console, playerX_, playerY_);

  if (tiles_[playerY_][playerX_] == TILE_STAIRS) {
    setLog("On stairs! Press A to descend.", COL_GOLD);
  }

  recomputeFov();
  markTileDirty(oldX, oldY, 6);
  markTileDirty(playerX_, playerY_, 6);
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
      markTileDirty(e.x, e.y, 6);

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
        bool wasVis = (vis_[e.y][e.x] == VIS_VISIBLE);
        if (wasVis) markTileDirty(e.x, e.y, 6);
        if (stepX < 0) e.facingLeft = true;
        else if (stepX > 0) e.facingLeft = false;
        e.x = static_cast<int8_t>(tx);
        e.y = static_cast<int8_t>(ty);
        if (vis_[e.y][e.x] == VIS_VISIBLE) markTileDirty(e.x, e.y, 6);
      }
    }
  }
}

void RoguelikeGame::handlePlayerDeath(sdk::Console& console) {
  phase_ = PHASE_GAME_OVER;
  showMinimap_ = false;
  saveRecordsIfBest();
  dirtyOverlay_ = true;
  dirtyHud_ = true;
  dirtyBottom_ = true;
  console.audio.playLose();
}

// ==============================================================================
// UPDATE LOOP
// ==============================================================================

void RoguelikeGame::onUpdate(sdk::Console& console, float dt) {
  animTime_ += dt;

  // Phase input
  if (phase_ == PHASE_TITLE) {
    bool blink = (static_cast<int>(animTime_ * 2.2f) & 1) == 0;
    if (blink != lastTitleBlink_) {
      lastTitleBlink_ = blink;
      if (!dirtyFull_) dirtyTitleBlink_ = true;
    }
    if (console.input.pressed(sdk::BTN_A) || console.input.pressed(sdk::BTN_SELECT)) {
      startNewRun(console);
    }
    return;
  }

  if (phase_ == PHASE_GAME_OVER) {
    if (console.input.pressed(sdk::BTN_A) || console.input.pressed(sdk::BTN_SELECT)) {
      startNewRun(console);
    }
    return;
  }

  // Toggle Minimap overlay with SELECT
  if (console.input.pressed(sdk::BTN_SELECT)) {
    showMinimap_ = !showMinimap_;
    if (showMinimap_) {
      dirtyOverlay_ = true;
    } else {
      markDungeonScreenRect(32, 32, 256, 176);
    }
    console.audio.playSelect();
    return;
  }

  if (showMinimap_) {
    if (console.input.pressed(sdk::BTN_B) || console.input.pressed(sdk::BTN_A)) {
      showMinimap_ = false;
      markDungeonScreenRect(32, 32, 256, 176);
      console.audio.playMove();
    }
    return;
  }

  // Decay visual micro-animations and dirty ONLY their exact screen bounds
  if (hitFlashTimer_ > 0.0f) {
    hitFlashTimer_ = max(0.0f, hitFlashTimer_ - dt);
  }
  bool wantHit = (hitFlashTimer_ > 0.0f);
  if (wantHit != prevHitFlash_) {
    dirtyHitBorder_ = true;
  }

  if (novaRingTimer_ > 0.0f || prevNovaR_ > 0) {
    if (prevNovaR_ > 0) {
      markDungeonScreenRect(prevNovaCx_ - prevNovaR_ - 3,
                            prevNovaCy_ - prevNovaR_ - 3,
                            prevNovaR_ * 2 + 7,
                            prevNovaR_ * 2 + 7);
    }
    if (novaRingTimer_ > 0.0f) {
      novaRingTimer_ = max(0.0f, novaRingTimer_ - dt);
    }
    if (novaRingTimer_ > 0.0f) {
      float prog = 1.0f - (novaRingTimer_ / 0.36f);
      int r = 6 + static_cast<int>(prog * 54.0f);
      int cx = (playerX_ - cameraX()) * TILE_SIZE + static_cast<int>(playerBumpX_) + 8;
      int cy = VIEW_Y + (playerY_ - cameraY()) * TILE_SIZE + static_cast<int>(playerBumpY_) + 8;
      markDungeonScreenRect(cx - r - 3, cy - r - 3, r * 2 + 7, r * 2 + 7);
    } else {
      prevNovaR_ = 0;
    }
  }

  float decay = max(0.0f, 1.0f - dt * 14.0f);
  if (fabsf(playerBumpX_) > 0.25f || fabsf(playerBumpY_) > 0.25f) {
    markTileDirty(playerX_, playerY_, 6);
    playerBumpX_ *= decay;
    playerBumpY_ *= decay;
  } else if (playerBumpX_ != 0.0f || playerBumpY_ != 0.0f) {
    markTileDirty(playerX_, playerY_, 6);
    playerBumpX_ = 0.0f;
    playerBumpY_ = 0.0f;
  }

  for (int i = 0; i < MAX_ENEMIES; ++i) {
    if (!enemies_[i].alive) continue;
    if (fabsf(enemies_[i].bumpX) > 0.25f || fabsf(enemies_[i].bumpY) > 0.25f) {
      markTileDirty(enemies_[i].x, enemies_[i].y, 6);
      enemies_[i].bumpX *= decay;
      enemies_[i].bumpY *= decay;
    } else if (enemies_[i].bumpX != 0.0f || enemies_[i].bumpY != 0.0f) {
      markTileDirty(enemies_[i].x, enemies_[i].y, 6);
      enemies_[i].bumpX = 0.0f;
      enemies_[i].bumpY = 0.0f;
    }
  }

  for (int i = 0; i < MAX_FLOATERS; ++i) {
    if (floaters_[i].active) {
      markFloaterDirty(floaters_[i]);
      floaters_[i].worldY -= dt * 16.0f;
      floaters_[i].timer -= dt;
      if (floaters_[i].timer <= 0.0f) {
        floaters_[i].active = false;
      } else {
        markFloaterDirty(floaters_[i]);
      }
    }
  }

  // Crisp D-Pad movement / bump combat
  if (console.input.repeated(sdk::BTN_UP, 175, 95)) {
    tryPlayerMove(console, 0, -1);
  } else if (console.input.repeated(sdk::BTN_DOWN, 175, 95)) {
    tryPlayerMove(console, 0, 1);
  } else if (console.input.repeated(sdk::BTN_LEFT, 175, 95)) {
    tryPlayerMove(console, -1, 0);
  } else if (console.input.repeated(sdk::BTN_RIGHT, 175, 95)) {
    tryPlayerMove(console, 1, 0);
  } else if (console.input.pressed(sdk::BTN_A)) {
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
    // B: Cast Nova Scroll if owned, otherwise Wait 1 Turn
    if (scrolls_ > 0) {
      castNovaScroll(console);
      turns_++;
      runEnemyTurns(console);
    } else {
      setLog("Waited 1 turn...", COL_MUTED);
      console.audio.playMove();
      turns_++;
      runEnemyTurns(console);
    }
  }

  // Flag hit border immediately if an enemy hit us during this turn
  if ((hitFlashTimer_ > 0.0f) != prevHitFlash_) {
    dirtyHitBorder_ = true;
  }
  syncHudAndBarDirty();
}

// ==============================================================================
// RENDERING (320x240 DIRTY-RECT FRAMEBUFFER)
// ==============================================================================

void RoguelikeGame::onRender(sdk::Console& console) {
  auto& disp = console.display;

  if (phase_ == PHASE_TITLE) {
    if (dirtyFull_) {
      renderTitle(console);
      disp.present();
    } else if (dirtyTitleBlink_) {
      renderTitleBlink(console);
      disp.presentRect(40, 190, 240, 20);
    }
    clearDirtyFlags();
    return;
  }

  syncHudAndBarDirty();

  if (dirtyFull_) {
    disp.clear(COL_VOID);
    renderDungeonRegion(console, 0, 0, VIEW_W - 1, VIEW_H - 1);
    renderHud(console);
    renderBottomBar(console);
    if (showMinimap_) {
      renderMinimap(console);
    }
    if (phase_ == PHASE_GAME_OVER) {
      renderGameOver(console);
    }
    disp.present();
  } else {
    if (dirtyDungeonFull_) {
      renderDungeonRegion(console, 0, 0, VIEW_W - 1, VIEW_H - 1);
      if (showMinimap_) {
        renderMinimap(console);
      }
      if (phase_ == PHASE_GAME_OVER) {
        renderGameOver(console);
      }
      disp.presentRect(0, VIEW_Y, 320, VIEW_H * TILE_SIZE);
    } else if (hasDungeonDirty_ && !showMinimap_ && phase_ == PHASE_PLAYING) {
      int vx0 = max(0, dirtyX0_ / TILE_SIZE);
      int vx1 = min(VIEW_W - 1, (dirtyX1_ - 1) / TILE_SIZE);
      int vy0 = max(0, (dirtyY0_ - VIEW_Y) / TILE_SIZE);
      int vy1 = min(VIEW_H - 1, (dirtyY1_ - VIEW_Y - 1) / TILE_SIZE);
      if (vx0 <= vx1 && vy0 <= vy1) {
        renderDungeonRegion(console, vx0, vy0, vx1, vy1);
        disp.presentRect(vx0 * TILE_SIZE,
                         VIEW_Y + vy0 * TILE_SIZE,
                         (vx1 - vx0 + 1) * TILE_SIZE,
                         (vy1 - vy0 + 1) * TILE_SIZE);
      }
    }

    if (dirtyHitBorder_ && !dirtyDungeonFull_ && !showMinimap_ && phase_ == PHASE_PLAYING) {
      renderHitBorder(console);
    }

    if (dirtyOverlay_) {
      if (showMinimap_) {
        renderMinimap(console);
        disp.presentRect(32, 32, 256, 176);
      } else if (phase_ == PHASE_GAME_OVER) {
        renderGameOver(console);
        disp.presentRect(32, 40, 256, 160);
      }
    }

    if (dirtyHud_) {
      renderHud(console);
      disp.presentRect(0, 0, 320, 22);
    }

    if (dirtyBottom_) {
      renderBottomBar(console);
      disp.presentRect(0, 214, 320, 26);
    }
  }

  prevCamX_ = cameraX();
  prevCamY_ = cameraY();
  prevHitFlash_ = (hitFlashTimer_ > 0.0f);
  clearDirtyFlags();
}

void RoguelikeGame::renderTitle(sdk::Console& console) {
  auto& disp = console.display;

  disp.clear(COL_TITLE_BG);

  // Full-screen ornate Kenney 1-Bit dungeon border (20x15 tiles = 320x240)
  drawKenneyPanel(disp, 0, 0, 20, 15, COL_TITLE_BG, COL_HUD_BORDER, true);

  // Title header with hero & boss sprites
  disp.drawMask16(rogue_spr::HERO_MASK, 26, 20, rogue_spr::COL_CYAN, 2, false);
  disp.drawMask16(rogue_spr::BOSS_MASK, 262, 20, rogue_spr::COL_RED, 2, true);

  disp.drawCenteredText("CRYPT CRAWL", 22, COL_GOLD, 2);
  disp.drawCenteredText("ENDLESS DUNGEON DELVE", 44, COL_TAN, 1);

  // Controls card using Kenney 9-slice rounded RPG frame (17x6 tiles = 272x96)
  drawKenneyPanel(disp, 24, 62, 17, 6, COL_HUD_BG, COL_HUD_BORDER, false);
  disp.drawMask16(rogue_spr::UI_DPAD,     38, 72,  COL_CREAM);
  disp.drawText("D-PAD : Move & Attack",   60, 76,  COL_CREAM, 1);
  disp.drawMask16(rogue_spr::POTION_MASK, 38, 90,  COL_CRIMSON);
  disp.drawText("  A   : Potion / Stairs", 60, 94,  COL_HP_GREEN, 1);
  disp.drawMask16(rogue_spr::SCROLL_MASK, 38, 108, COL_CYAN);
  disp.drawText("  B   : Nova / Wait",     60, 112, COL_CYAN, 1);
  disp.drawMask16(rogue_spr::UI_MAP,      38, 126, COL_TAN);
  disp.drawText(" SEL  : Floor Minimap",   60, 130, COL_GOLD, 1);

  // Persistent NVS Records with Kenney Trophy icon
  char recBuf[44];
  snprintf(recBuf, sizeof(recBuf), "BEST F%u   HIGH SCORE: %lu",
           static_cast<unsigned>(bestFloor_), static_cast<unsigned long>(bestScore_));
  int recW = static_cast<int>(strlen(recBuf)) * 6;
  int recX = max(22, (320 - (recW + 20)) / 2);
  disp.drawMask16(rogue_spr::UI_TROPHY, recX, 163, COL_GOLD);
  disp.drawText(recBuf, recX + 20, 167, COL_TAN, 1);

  renderTitleBlink(console);
}

void RoguelikeGame::renderTitleBlink(sdk::Console& console) {
  auto& disp = console.display;
  disp.gfx().fillRect(40, 190, 240, 20, COL_TITLE_BG);
  disp.drawCenteredText("PRESS A TO DELVE", 192, lastTitleBlink_ ? COL_CREAM : COL_GOLD, 2);
}

void RoguelikeGame::renderHud(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  g.fillRect(0, 0, 320, 22, COL_HUD_BG);
  g.drawFastHLine(0, 21, 320, COL_HUD_BORDER);

  // 4 Kenney 1-Bit Hearts (8 half-heart steps)
  int halfHearts = 0;
  if (hp_ > 0 && maxHp_ > 0) {
    halfHearts = max(1, min(8, (hp_ * 8 + maxHp_ / 2) / maxHp_));
    if (hp_ == maxHp_) halfHearts = 8;
  }
  for (int h = 0; h < 4; ++h) {
    int hx = 2 + h * 13;
    if (halfHearts >= (h + 1) * 2) {
      disp.drawMask16(rogue_spr::UI_HEART_FULL, hx, 1, COL_CRIMSON);
    } else if (halfHearts == h * 2 + 1) {
      disp.drawMask16(rogue_spr::UI_HEART_HALF, hx, 1, COL_CRIMSON);
    } else {
      disp.drawMask16(rogue_spr::UI_HEART_EMPTY, hx, 1, COL_HUD_BORDER);
    }
  }

  char buf[32];
  snprintf(buf, sizeof(buf), "%d/%d", hp_, maxHp_);
  disp.drawText(buf, 58, 5, (hp_ * 3 <= maxHp_) ? COL_CRIMSON : COL_CREAM, 1);

  // Level
  snprintf(buf, sizeof(buf), "L%d", level_);
  disp.drawText(buf, 96, 5, COL_TAN, 1);

  // ATK (Kenney Sword icon) & DEF (Kenney Shield icon)
  disp.drawMask16(rogue_spr::SWORD_MASK, 118, 1, COL_CREAM);
  snprintf(buf, sizeof(buf), "%d", atk_);
  disp.drawText(buf, 136, 5, COL_CREAM, 1);

  disp.drawMask16(rogue_spr::SHIELD_MASK, 156, 1, COL_CYAN);
  snprintf(buf, sizeof(buf), "%d", def_);
  disp.drawText(buf, 174, 5, COL_CYAN, 1);

  // Floor (Kenney Stairs icon) & Gold (Kenney Coin icon)
  disp.drawMask16(rogue_spr::STAIRS_MASK, 206, 1, COL_GOLD);
  snprintf(buf, sizeof(buf), "F%d", floor_);
  disp.drawText(buf, 224, 5, COL_GOLD, 1);

  disp.drawMask16(rogue_spr::UI_COIN, 256, 1, COL_GOLD);
  snprintf(buf, sizeof(buf), "%d", gold_);
  disp.drawText(buf, 272, 5, COL_GOLD, 1);

  // Thin XP progress bar along bottom edge of top HUD
  int xpW = (xpToNext_ > 0) ? (312 * xp_) / xpToNext_ : 0;
  g.fillRect(4, 18, 312, 2, COL_PANEL_INNER);
  if (xpW > 0) {
    g.fillRect(4, 18, min(312, xpW), 2, COL_GOLD);
  }

  lastHudHp_ = hp_;
  lastHudMaxHp_ = maxHp_;
  lastHudAtk_ = atk_;
  lastHudDef_ = def_;
  lastHudLvl_ = level_;
  lastHudXp_ = xp_;
  lastHudXpNext_ = xpToNext_;
  lastHudFloor_ = floor_;
  lastHudGold_ = gold_;
}

void RoguelikeGame::renderDungeonRegion(sdk::Console& console, int vx0, int vy0, int vx1, int vy1) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  int camX = cameraX();
  int camY = cameraY();
  int rx0 = vx0 * TILE_SIZE;
  int ry0 = VIEW_Y + vy0 * TILE_SIZE;
  int rx1 = (vx1 + 1) * TILE_SIZE;
  int ry1 = VIEW_Y + (vy1 + 1) * TILE_SIZE;

  // 1. Draw tiles inside the dirty tile box
  for (int vy = vy0; vy <= vy1; ++vy) {
    int my = camY + vy;
    int sy = VIEW_Y + vy * TILE_SIZE;
    for (int vx = vx0; vx <= vx1; ++vx) {
      int mx = camX + vx;
      int sx = vx * TILE_SIZE;
      uint8_t v = vis_[my][mx];

      if (v == VIS_UNSEEN) {
        g.fillRect(sx, sy, TILE_SIZE, TILE_SIZE, COL_VOID);
        continue;
      }

      uint8_t t = tiles_[my][mx];

      if (v == VIS_EXPLORED) {
        if (t == TILE_WALL) {
          g.fillRect(sx, sy, TILE_SIZE, TILE_SIZE, COL_VOID);
          disp.drawMask16(rogue_spr::WALL_MASK, sx, sy, rogue_spr::COL_WALL_FOG);
        } else {
          g.fillRect(sx, sy, TILE_SIZE, TILE_SIZE, COL_FOG_FLOOR);
          if (t == TILE_STAIRS) {
            disp.drawMask16(rogue_spr::STAIRS_MASK, sx, sy, rogue_spr::COL_OBJ_FOG);
          } else if (t == TILE_CHEST_CLOSED) {
            disp.drawMask16(rogue_spr::CHEST_MASK, sx, sy, rogue_spr::COL_OBJ_FOG);
          }
        }
        continue;
      }

      // VIS_VISIBLE
      if (t == TILE_WALL) {
        g.fillRect(sx, sy, TILE_SIZE, TILE_SIZE, COL_WALL_MORTAR);
        disp.drawMask16(rogue_spr::WALL_MASK, sx, sy, rogue_spr::COL_WALL);
      } else {
        uint16_t floorCol = ((mx + my) & 1) ? COL_FLOOR_A : COL_FLOOR_B;
        g.fillRect(sx, sy, TILE_SIZE, TILE_SIZE, floorCol);
        if (t == TILE_FLOOR && ((mx * 37 + my * 17) & 7) == 0) {
          disp.drawMask16(rogue_spr::FLOOR_SPECK_MASK, sx, sy, rogue_spr::COL_COBBLE);
        }

        if (t == TILE_STAIRS) {
          disp.drawMask16(rogue_spr::STAIRS_MASK, sx, sy, rogue_spr::COL_GOLD);
        } else if (t == TILE_CHEST_CLOSED) {
          disp.drawMask16(rogue_spr::CHEST_MASK, sx, sy, rogue_spr::COL_TAN);
        } else if (t == TILE_CHEST_OPEN) {
          disp.drawMask16(rogue_spr::CHEST_OPEN_MASK, sx, sy, rogue_spr::COL_PLUM);
        }
      }
    }
  }

  // 2. Draw visible floor items inside dirty tile box
  for (int i = 0; i < MAX_ITEMS; ++i) {
    const FloorItem& it = items_[i];
    if (!it.active || vis_[it.y][it.x] != VIS_VISIBLE) continue;
    int vx = it.x - camX;
    int vy = it.y - camY;
    if (vx < vx0 || vx > vx1 || vy < vy0 || vy > vy1) continue;
    MaskSpec spec = itemMask(it.type);
    disp.drawMask16(spec.mask, vx * TILE_SIZE, VIEW_Y + vy * TILE_SIZE, spec.color);
  }

  // 3. Draw visible enemies (+ mini HP bars) intersecting dirty rect
  for (int i = 0; i < MAX_ENEMIES; ++i) {
    const Enemy& e = enemies_[i];
    if (!e.alive || vis_[e.y][e.x] != VIS_VISIBLE) continue;
    int vx = e.x - camX;
    int vy = e.y - camY;
    if (vx < -1 || vx > VIEW_W || vy < -1 || vy > VIEW_H) continue;

    int sx = vx * TILE_SIZE + static_cast<int>(e.bumpX);
    int sy = VIEW_Y + vy * TILE_SIZE + static_cast<int>(e.bumpY);
    if (sx + TILE_SIZE <= rx0 || sx >= rx1 || sy + TILE_SIZE <= ry0 || sy - 2 >= ry1) continue;

    MaskSpec spec = enemyMask(e.type);
    disp.drawMask16(spec.mask, sx, sy, spec.color, 1, e.facingLeft);

    if (e.hp < e.maxHp || e.type == ENEMY_BOSS) {
      int barW = 12;
      int fill = max(1, (barW * e.hp) / max(1, static_cast<int>(e.maxHp)));
      if (sy - 2 >= VIEW_Y) {
        g.fillRect(sx + 2, sy - 2, barW, 2, COL_VOID);
        g.fillRect(sx + 2, sy - 2, fill, 2, (e.type == ENEMY_BOSS) ? COL_GOLD : COL_CRIMSON);
      }
    }
  }

  // 4. Draw Player Hero if intersecting dirty rect
  int px = (playerX_ - camX) * TILE_SIZE + static_cast<int>(playerBumpX_);
  int py = VIEW_Y + (playerY_ - camY) * TILE_SIZE + static_cast<int>(playerBumpY_);
  if (px + TILE_SIZE > rx0 && px < rx1 && py + TILE_SIZE > ry0 && py < ry1) {
    disp.drawMask16(rogue_spr::HERO_MASK, px, py, rogue_spr::COL_CYAN, 1, playerFacingLeft_);
  }

  // 5. Expanding Nova Scroll shockwave ring
  if (novaRingTimer_ > 0.0f) {
    float prog = 1.0f - (novaRingTimer_ / 0.36f);
    int r = 6 + static_cast<int>(prog * 54.0f);
    int cx = px + 8;
    int cy = py + 8;
    prevNovaR_ = r;
    prevNovaCx_ = cx;
    prevNovaCy_ = cy;
    g.drawCircle(cx, cy, r, COL_CYAN);
    if (r > 2) g.drawCircle(cx, cy, r - 2, COL_CREAM);
  }

  // 6. Floating combat / loot numbers intersecting dirty rect
  for (int i = 0; i < MAX_FLOATERS; ++i) {
    const FloatingText& fl = floaters_[i];
    if (!fl.active) continue;
    int sx = static_cast<int>(fl.worldX) - camX * TILE_SIZE;
    int sy = VIEW_Y + static_cast<int>(fl.worldY) - camY * TILE_SIZE;
    int fw = static_cast<int>(strlen(fl.text)) * 6 + 1;
    if (sx + fw <= rx0 || sx >= rx1 || sy + 9 <= ry0 || sy >= ry1) continue;
    if (sx >= 0 && sx < 320 && sy >= VIEW_Y && sy <= VIEW_Y + VIEW_H * TILE_SIZE - 9) {
      disp.drawText(fl.text, sx + 1, sy + 1, COL_VOID, 1);
      disp.drawText(fl.text, sx, sy, fl.color, 1);
    }
  }

  // 7. Damage hit-flash vignette around viewport edges
  if (hitFlashTimer_ > 0.0f) {
    g.drawRect(0, VIEW_Y, 320, VIEW_H * TILE_SIZE, COL_CRIMSON);
    g.drawRect(1, VIEW_Y + 1, 318, VIEW_H * TILE_SIZE - 2, COL_CRIMSON);
  }
}

void RoguelikeGame::renderHitBorder(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();
  constexpr int VP_H = VIEW_H * TILE_SIZE;

  if (hitFlashTimer_ > 0.0f) {
    g.drawRect(0, VIEW_Y, 320, VP_H, COL_CRIMSON);
    g.drawRect(1, VIEW_Y + 1, 318, VP_H - 2, COL_CRIMSON);
  } else {
    // Restore only the perimeter tile ring into the canvas before flushing the 2px strips
    renderDungeonRegion(console, 0, 0, VIEW_W - 1, 0);
    renderDungeonRegion(console, 0, VIEW_H - 1, VIEW_W - 1, VIEW_H - 1);
    renderDungeonRegion(console, 0, 1, 0, VIEW_H - 2);
    renderDungeonRegion(console, VIEW_W - 1, 1, VIEW_W - 1, VIEW_H - 2);
  }

  disp.presentRect(0, VIEW_Y, 320, 2);
  disp.presentRect(0, VIEW_Y + VP_H - 2, 320, 2);
  disp.presentRect(0, VIEW_Y + 2, 2, VP_H - 4);
  disp.presentRect(318, VIEW_Y + 2, 2, VP_H - 4);
}

void RoguelikeGame::renderBottomBar(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  constexpr int y = 214;
  g.fillRect(0, y, 320, 26, COL_HUD_BG);
  g.drawFastHLine(0, y, 320, COL_HUD_BORDER);

  // Combat log text (left ~33 chars)
  disp.drawText(logText_, 6, y + 9, logColor_, 1);

  // Quick-action Slot A (Kenney Stairs or Potion icon + key badge)
  bool onStairs = (tiles_[playerY_][playerX_] == TILE_STAIRS);
  char labelA[8];
  uint16_t colA;
  const uint16_t* iconA;
  if (onStairs) {
    snprintf(labelA, sizeof(labelA), "A");
    colA = COL_GOLD;
    iconA = rogue_spr::STAIRS_MASK;
  } else {
    snprintf(labelA, sizeof(labelA), "A:%d", potions_);
    colA = (potions_ > 0) ? COL_CRIMSON : COL_HUD_BORDER;
    iconA = rogue_spr::POTION_MASK;
  }
  g.fillRect(212, y + 3, 50, 20, COL_PANEL_INNER);
  g.drawRect(212, y + 3, 50, 20, colA);
  disp.drawMask16(iconA, 214, y + 5, colA);
  disp.drawText(labelA, 232, y + 9, colA, 1);

  // Quick-action Slot B (Kenney Nova Scroll or Wait Hourglass icon + key badge)
  char labelB[8];
  uint16_t colB;
  const uint16_t* iconB;
  if (scrolls_ > 0) {
    snprintf(labelB, sizeof(labelB), "B:%d", scrolls_);
    colB = COL_CYAN;
    iconB = rogue_spr::SCROLL_MASK;
  } else {
    snprintf(labelB, sizeof(labelB), "B");
    colB = COL_MUTED;
    iconB = rogue_spr::UI_HOURGLASS;
  }
  g.fillRect(266, y + 3, 50, 20, COL_PANEL_INNER);
  g.drawRect(266, y + 3, 50, 20, colB);
  disp.drawMask16(iconB, 268, y + 5, colB);
  disp.drawText(labelB, 286, y + 9, colB, 1);

  lastBarPotions_ = potions_;
  lastBarScrolls_ = scrolls_;
  lastBarOnStairs_ = onStairs;
  lastBarLogCol_ = logColor_;
  strncpy(lastBarLog_, logText_, sizeof(lastBarLog_) - 1);
  lastBarLog_[sizeof(lastBarLog_) - 1] = '\0';
}

void RoguelikeGame::renderMinimap(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  // Centered 16x11 Kenney rounded RPG modal (256x176)
  constexpr int mx = 32, my = 32, mw = 256;
  drawKenneyPanel(disp, mx, my, 16, 11, COL_HUD_BG, COL_GOLD, false);

  disp.drawMask16(rogue_spr::UI_MAP, mx + 12, my + 9, COL_TAN);
  disp.drawText("FLOOR MAP", mx + 30, my + 13, COL_GOLD, 1);

  char fBuf[20];
  snprintf(fBuf, sizeof(fBuf), "F%d  K:%d", floor_, kills_);
  int fw = static_cast<int>(strlen(fBuf)) * 6;
  disp.drawText(fBuf, mx + mw - 14 - fw, my + 13, COL_MUTED, 1);

  // 32x24 tiles at 4x4 px = 128x96 map on left side of modal
  constexpr int mapX = mx + 14;
  constexpr int mapY = my + 29;
  g.fillRect(mapX - 1, mapY - 1, MAP_W * 4 + 2, MAP_H * 4 + 2, COL_VOID);
  g.drawRect(mapX - 1, mapY - 1, MAP_W * 4 + 2, MAP_H * 4 + 2, COL_HUD_BORDER);

  for (int y = 0; y < MAP_H; ++y) {
    for (int x = 0; x < MAP_W; ++x) {
      uint8_t v = vis_[y][x];
      if (v == VIS_UNSEEN) continue;
      uint8_t t = tiles_[y][x];
      uint16_t col = (t == TILE_WALL) ? COL_WALL_TOP
                   : (t == TILE_STAIRS) ? COL_GOLD
                   : (t == TILE_CHEST_CLOSED) ? COL_TAN
                   : COL_FLOOR_A;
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

  // Right-side stats summary with Kenney 1-Bit icons
  int sx = mapX + MAP_W * 4 + 10;
  char sbuf[20];
  disp.drawMask16(rogue_spr::UI_HEART_SOLID, sx, mapY + 0, COL_CRIMSON);
  snprintf(sbuf, sizeof(sbuf), "%d/%d", hp_, maxHp_);
  disp.drawText(sbuf, sx + 18, mapY + 4, COL_HP_GREEN, 1);

  disp.drawMask16(rogue_spr::SWORD_MASK, sx, mapY + 19, COL_CREAM);
  snprintf(sbuf, sizeof(sbuf), "ATK %d", atk_);
  disp.drawText(sbuf, sx + 18, mapY + 23, COL_GOLD, 1);

  disp.drawMask16(rogue_spr::SHIELD_MASK, sx, mapY + 38, COL_CYAN);
  snprintf(sbuf, sizeof(sbuf), "DEF %d", def_);
  disp.drawText(sbuf, sx + 18, mapY + 42, COL_CYAN, 1);

  disp.drawMask16(rogue_spr::POTION_MASK, sx, mapY + 57, COL_CRIMSON);
  snprintf(sbuf, sizeof(sbuf), "x%d", potions_);
  disp.drawText(sbuf, sx + 18, mapY + 61, COL_CREAM, 1);

  disp.drawMask16(rogue_spr::SCROLL_MASK, sx, mapY + 76, COL_CYAN);
  snprintf(sbuf, sizeof(sbuf), "x%d", scrolls_);
  disp.drawText(sbuf, sx + 18, mapY + 80, COL_CREAM, 1);

  // Legend & close hint
  disp.drawText("GRN:You  GLD:Exit  RED:Foe", mx + 22, my + 134, COL_MUTED, 1);
  disp.drawCenteredText("SELECT / B : Close Map", my + 150, COL_GOLD, 1);
}

void RoguelikeGame::renderGameOver(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  // Centered 16x10 Kenney rounded RPG modal (256x160)
  constexpr int mx = 32, my = 40, mw = 256;
  drawKenneyPanel(disp, mx, my, 16, 10, COL_HUD_BG, COL_CRIMSON, false);

  disp.drawMask16(rogue_spr::UI_SKULL, mx + 20, my + 15, COL_CRIMSON);
  disp.drawMask16(rogue_spr::UI_SKULL, mx + mw - 36, my + 15, COL_CRIMSON);
  disp.drawCenteredText("YOU PERISHED", my + 16, COL_CRIMSON, 2);

  char buf[36];
  snprintf(buf, sizeof(buf), "Floor: F%d   Level: %d   Kills: %d", floor_, level_, kills_);
  disp.drawCenteredText(buf, my + 46, COL_CREAM, 1);

  snprintf(buf, sizeof(buf), "Score: %lu   Gold: $%d",
           static_cast<unsigned long>(computeScore()), gold_);
  disp.drawCenteredText(buf, my + 62, COL_GOLD, 1);

  snprintf(buf, sizeof(buf), "Best: F%u  |  High Score: %lu",
           static_cast<unsigned>(bestFloor_), static_cast<unsigned long>(bestScore_));
  disp.drawCenteredText(buf, my + 80, newRecord_ ? COL_HP_GREEN : COL_TAN, 1);

  if (newRecord_) {
    disp.drawMask16(rogue_spr::UI_CROWN, mx + 44, my + 92, COL_GOLD);
    disp.drawMask16(rogue_spr::UI_CROWN, mx + mw - 60, my + 92, COL_GOLD);
    disp.drawCenteredText("NEW HIGH SCORE!", my + 96, COL_GOLD, 1);
  }

  g.drawFastHLine(mx + 18, my + 114, mw - 36, COL_HUD_BORDER);
  disp.drawCenteredText("A / SELECT: Delve Again", my + 123, COL_GOLD, 1);
  disp.drawCenteredText("HOME: Main Menu", my + 137, COL_MUTED, 1);
}
