#pragma once

#include "../../sdk/Game.h"
#include "../../sdk/Console.h"
#include "pokemon.h"
#include <stdint.h>

class PokemonGame : public sdk::Game {
public:
  const char* title() const override { return "Pokemon"; }
  sdk::Sprite icon() const override;
  bool usesFramebuffer() const override { return true; }
  uint16_t renderIntervalMs() const override { return 33; }
  bool shouldRender() const override { return dirty_; }

  void onEnter(sdk::Console& console) override;
  void onUpdate(sdk::Console& console, float dt) override;
  void onRender(sdk::Console& console) override;
  void onExit(sdk::Console& console) override;

private:
  static constexpr int PARTY_SIZE = 3;
  static constexpr int MAX_EVENTS = 12;
  static constexpr int MAX_FLOATERS = 4;

  enum GamePhase : uint8_t {
    PHASE_SELECT = 0,
    PHASE_BATTLE,
    PHASE_EVOLVE,
    PHASE_GAME_OVER
  };

  enum BattleMenu : uint8_t {
    MENU_MAIN = 0,
    MENU_MOVES,
    MENU_BAG,
    MENU_PARTY,
    MENU_RUN
  };

  enum EventType : uint8_t {
    EV_NONE = 0,
    EV_MESSAGE,
    EV_ATTACK,
    EV_HP_DRAIN,
    EV_FAINT,
    EV_SWITCH,
    EV_USE_ITEM,
    EV_BALL_THROW,
    EV_ENEMY_TURN,
    EV_CHECK_END
  };

  struct BattleEvent {
    EventType type = EV_NONE;
    bool actorIsPlayer = true;
    int param = 0;         // move index, party slot, item index, or damage amount
    float duration = 0.0f;
    char text[72] = {0};
  };

  struct FloatingText {
    bool active = false;
    float x = 0.0f;
    float y = 0.0f;
    float timer = 0.0f;
    float duration = 0.85f;
    uint16_t color = 0xFFFF;
    char text[16] = {0};
  };

  // Core game state
  GamePhase phase_ = PHASE_SELECT;
  BattleMenu menu_ = MENU_MAIN;
  bool dirty_ = true;
  bool forcedSwitch_ = false;
  bool playerWon_ = false;
  bool capturedWin_ = false;
  bool championReached_ = false;

  // Starter selection & progression
  int starterCursor_ = 0;     // 0=Grass, 1=Water, 2=Fire
  int startTier_ = 0;         // 0=Rookie(Lv5), 1=Rival(Lv15), 2=Boss(Lv30)
  int currentStage_ = 0;      // 0, 1, 2
  int roundNum_ = 1;          // 1..3+
  int winsCount_ = 0;
  int turnsCount_ = 0;
  int capturesCount_ = 0;

  // Party & enemy
  Pokemon party_[PARTY_SIZE];
  int partyLines_[PARTY_SIZE] = {0, 1, 2}; // Elemental line index (0=Grass,1=Water,2=Fire)
  int activePartyIdx_ = 0;
  Pokemon enemy_;
  int enemyLine_ = 1;

  // Bag item counts: 0=Potion, 1=SuperPot, 2=Ether, 3=PokeBall
  int bagCounts_[4] = {3, 1, 2, 2};

  // Menu cursors & inline feedback toast
  int mainCursor_ = 0;
  int moveCursor_ = 0;
  int bagCursor_ = 0;
  int partyCursor_ = 0;
  int runCursor_ = 0; // 0=NO, 1=YES
  char toastText_[40] = {0};
  float toastTimer_ = 0.0f;

  // Non-blocking event queue
  BattleEvent events_[MAX_EVENTS];
  int eventHead_ = 0;
  int eventCount_ = 0;
  bool eventActive_ = false;
  float eventTimer_ = 0.0f;
  bool eventEffectApplied_ = false;
  bool ballCaught_ = false;
  int ballShakes_ = 0;
  int ballLastShakeSound_ = 0;
  char currentMessage_[72] = {0};
  char pendingResultMsg_[72] = {0};

  // Animation states
  float animClock_ = 0.0f;
  int lastIdleTick_ = -1;
  float playerDispHP_ = 1.0f;
  float enemyDispHP_ = 1.0f;
  float playerOffsetX_ = 0.0f;
  float playerOffsetY_ = 0.0f;
  float enemyOffsetX_ = 0.0f;
  float enemyOffsetY_ = 0.0f;
  float playerFlashTimer_ = 0.0f;
  float enemyFlashTimer_ = 0.0f;
  float vfxTimer_ = 0.0f;
  bool vfxOnEnemy_ = true;
  ElementType vfxType_ = ElementType::Normal;
  MoveEffect vfxEffect_ = MoveEffect::Damage;
  bool enemyHidden_ = false;
  bool playerHidden_ = false;
  FloatingText floaters_[MAX_FLOATERS];

  // Helpers — game logic
  Pokemon makeMonster(int line, int stage) const;
  int stageLevel(int stage) const;
  void initNewRun(int leadLine, int tier);
  void startBattle(int stage);
  void evolveParty(int nextStage);
  int countHealthyParty() const;
  int firstHealthyParty(int excludeIdx = -1) const;
  void syncDisplayHPImmediate();

  // Helpers — event queue
  void clearEvents();
  void pushEvent(const BattleEvent& ev);
  void pushMessage(const char* msg, float duration = 1.05f);
  void startNextEvent(sdk::Console& console);
  void updateEvents(sdk::Console& console, float dt);
  void applyMoveEffect(sdk::Console& console, bool actorIsPlayer, int moveIdx);
  int chooseEnemyMove() const;
  void spawnFloater(bool onEnemy, const char* text, uint16_t color);
  void showToast(const char* text);

  // Helpers — updates per phase
  void updateSelect(sdk::Console& console, float dt);
  void updateBattle(sdk::Console& console, float dt);
  void updateEvolve(sdk::Console& console, float dt);
  void updateGameOver(sdk::Console& console, float dt);

  // Helpers — rendering
  void renderSelect(sdk::Console& console);
  void renderBattle(sdk::Console& console);
  void renderEvolve(sdk::Console& console);
  void renderGameOver(sdk::Console& console);

  void drawBattleBackdrop(sdk::Display& disp) const;
  void drawFilledEllipse(Adafruit_GFX& g, int cx, int cy, int rx, int ry, uint16_t color) const;
  void drawTypePill(Adafruit_GFX& g, int x, int y, ElementType type, bool compact) const;
  void drawHUDCard(sdk::Display& disp, int x, int y, int w, int h,
                   const Pokemon& mon, float dispHP, bool isPlayer) const;
  void drawMonsterSprite(sdk::Display& disp, const Pokemon& mon, int x, int y,
                         bool flipX, float flashTimer, bool hidden) const;
  void drawBattleVFX(Adafruit_GFX& g) const;
  void drawCaptureBall(Adafruit_GFX& g) const;
  void drawFloaters(Adafruit_GFX& g) const;
  void drawBottomPanel(sdk::Display& disp) const;
  void drawDialogueBox(sdk::Display& disp, const char* text, bool showContinue) const;
  void drawWrappedText(Adafruit_GFX& g, const char* text, int x, int y,
                       int maxWidth, uint8_t size, uint16_t color, int lineHeight) const;
};
