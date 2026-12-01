#pragma once

#include "../../sdk/Game.h"
#include "../../sdk/Console.h"
#include <stdint.h>

/**
 * @brief Crypt Crawl — Endless procedural turn-based mini roguelike built with
 *        the Handheld SDK (30 FPS framebuffer, FOV torchlight, bump combat,
 *        chests/loot, Nova scrolls, minimap, piezo SFX, NVS high scores).
 */
class RoguelikeGame : public sdk::Game {
public:
  const char* title() const override { return "Crypt Crawl"; }
  sdk::Sprite icon() const override;
  bool usesFramebuffer() const override { return true; }
  uint16_t renderIntervalMs() const override { return 33; }
  bool shouldRender() const override { return dirty_; }

  void onEnter(sdk::Console& console) override;
  void onUpdate(sdk::Console& console, float dt) override;
  void onRender(sdk::Console& console) override;
  void onExit(sdk::Console& console) override;

private:
  static constexpr int MAP_W = 32;
  static constexpr int MAP_H = 24;
  static constexpr int TILE_SIZE = 16;
  static constexpr int VIEW_W = 20;   // 20 * 16 = 320
  static constexpr int VIEW_H = 12;   // 12 * 16 = 192
  static constexpr int VIEW_Y = 22;   // Below 22px top HUD

  static constexpr int MAX_ROOMS = 10;
  static constexpr int MAX_ENEMIES = 18;
  static constexpr int MAX_ITEMS = 18;
  static constexpr int MAX_FLOATERS = 8;

  enum Phase : uint8_t {
    PHASE_TITLE = 0,
    PHASE_PLAYING,
    PHASE_GAME_OVER
  };

  enum TileType : uint8_t {
    TILE_WALL = 0,
    TILE_FLOOR,
    TILE_STAIRS,
    TILE_CHEST_CLOSED,
    TILE_CHEST_OPEN
  };

  enum VisState : uint8_t {
    VIS_UNSEEN = 0,
    VIS_EXPLORED,
    VIS_VISIBLE
  };

  enum EnemyType : uint8_t {
    ENEMY_SLIME = 0,
    ENEMY_BAT,
    ENEMY_SKELETON,
    ENEMY_GOBLIN,
    ENEMY_BOSS
  };

  enum ItemType : uint8_t {
    ITEM_GOLD = 0,
    ITEM_POTION,
    ITEM_SCROLL,
    ITEM_SWORD,
    ITEM_SHIELD
  };

  struct Room {
    int8_t x, y, w, h;
    int cx() const { return x + w / 2; }
    int cy() const { return y + h / 2; }
  };

  struct Enemy {
    bool alive;
    EnemyType type;
    int8_t x, y;
    int16_t hp, maxHp;
    int8_t atk, def;
    int8_t xpValue;
    bool facingLeft;
    bool alerted;
    uint8_t turnParity;
    float bumpX, bumpY;
  };

  struct FloorItem {
    bool active;
    ItemType type;
    int8_t x, y;
    int16_t value;
  };

  struct FloatingText {
    bool active;
    float worldX, worldY;
    float timer;
    uint16_t color;
    char text[12];
  };

  // Run & UI state
  Phase phase_ = PHASE_TITLE;
  bool showMinimap_ = false;
  bool dirty_ = true;
  bool lastTitleBlink_ = false;
  float animTime_ = 0.0f;
  float hitFlashTimer_ = 0.0f;
  float novaRingTimer_ = 0.0f;

  // Map & FOV
  uint8_t tiles_[MAP_H][MAP_W] = {};
  uint8_t vis_[MAP_H][MAP_W] = {};
  Room rooms_[MAX_ROOMS] = {};
  int roomCount_ = 0;

  // Entities
  Enemy enemies_[MAX_ENEMIES] = {};
  FloorItem items_[MAX_ITEMS] = {};
  FloatingText floaters_[MAX_FLOATERS] = {};

  // Player stats
  int playerX_ = 1, playerY_ = 1;
  bool playerFacingLeft_ = false;
  float playerBumpX_ = 0.0f, playerBumpY_ = 0.0f;
  int hp_ = 20, maxHp_ = 20;
  int atk_ = 4, def_ = 1;
  int level_ = 1, xp_ = 0, xpToNext_ = 15;
  int potions_ = 1, scrolls_ = 1;
  int gold_ = 0, kills_ = 0, floor_ = 1, turns_ = 0;

  // Persistent NVS records
  uint16_t bestFloor_ = 1;
  uint32_t bestScore_ = 0;
  bool newRecord_ = false;

  // Combat log
  char logText_[40] = "Welcome to the Crypt!";
  uint16_t logColor_ = sdk::Colors::LightGray;

  // Persistence
  void loadRecords();
  void saveRecordsIfBest();
  uint32_t computeScore() const;

  // World generation & FOV
  void startNewRun(sdk::Console& console);
  void generateFloor(int floorNum);
  void carveRoom(const Room& r);
  void carveCorridor(int x0, int y0, int x1, int y1);
  void spawnEnemy(EnemyType type, int x, int y, int floorNum);
  void spawnItem(ItemType type, int x, int y, int value);
  void recomputeFov();
  bool hasLineOfSight(int x0, int y0, int x1, int y1) const;

  // Gameplay & combat
  bool isWalkable(int x, int y) const;
  int findEnemyAt(int x, int y) const;
  void setLog(const char* msg, uint16_t color);
  void addFloater(int tileX, int tileY, const char* txt, uint16_t color);
  void grantXp(sdk::Console& console, int amount);
  void openChest(sdk::Console& console, int x, int y);
  void pickupItemsAt(sdk::Console& console, int x, int y);
  void attackEnemy(sdk::Console& console, int enemyIdx, int dx, int dy);
  void castNovaScroll(sdk::Console& console);
  void tryPlayerMove(sdk::Console& console, int dx, int dy);
  void runEnemyTurns(sdk::Console& console);
  void handlePlayerDeath(sdk::Console& console);

  // Rendering
  void renderTitle(sdk::Console& console);
  void renderHud(sdk::Console& console);
  void renderDungeon(sdk::Console& console);
  void renderBottomBar(sdk::Console& console);
  void renderMinimap(sdk::Console& console);
  void renderGameOver(sdk::Console& console);
};
