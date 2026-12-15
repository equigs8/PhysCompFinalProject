#include "PokemonGame.h"
#include "../../sdk/BoardConfig.h"
#include "assets/icon.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Monsters (3 evolutionary lines x 3 stages = 9 custom monsters)
#include "assets/leafle.h"
#include "assets/mantiscyth.h"
#include "assets/katanid.h"
#include "assets/finpup.h"
#include "assets/hammerfat.h"
#include "assets/anchorjaw.h"
#include "assets/kitflare.h"
#include "assets/spiritail.h"
#include "assets/omenmask.h"

namespace {

using sdk::Colors::rgb;

// Battlefield palette
constexpr uint16_t COL_SKY_TOP      = rgb(96, 176, 244);
constexpr uint16_t COL_SKY_MID      = rgb(138, 204, 252);
constexpr uint16_t COL_SKY_LOW      = rgb(188, 228, 255);
constexpr uint16_t COL_CLOUD        = rgb(246, 250, 255);
constexpr uint16_t COL_HILL_FAR     = rgb(92, 162, 110);
constexpr uint16_t COL_HILL_NEAR    = rgb(66, 138, 82);
constexpr uint16_t COL_GRASS_TOP    = rgb(104, 190, 96);
constexpr uint16_t COL_GRASS_MID    = rgb(88, 174, 84);
constexpr uint16_t COL_GRASS_BOT    = rgb(72, 152, 70);
constexpr uint16_t COL_PAD_SHADOW   = rgb(52, 114, 52);
constexpr uint16_t COL_PAD_RIM      = rgb(164, 196, 128);
constexpr uint16_t COL_PAD_FILL     = rgb(216, 234, 174);

// HUD & UI palette
constexpr uint16_t COL_HUD_BG       = rgb(248, 246, 234);
constexpr uint16_t COL_HUD_BORDER   = rgb(34, 42, 58);
constexpr uint16_t COL_HUD_SHADOW   = rgb(44, 92, 46);
constexpr uint16_t COL_HUD_MUTED    = rgb(102, 110, 126);
constexpr uint16_t COL_HP_TRACK     = rgb(62, 70, 82);
constexpr uint16_t COL_HP_GREEN     = rgb(46, 196, 88);
constexpr uint16_t COL_HP_YELLOW    = rgb(242, 194, 48);
constexpr uint16_t COL_HP_RED       = rgb(232, 66, 66);

// Bottom command panel palette
constexpr uint16_t COL_PANEL_BG     = rgb(22, 28, 42);
constexpr uint16_t COL_PANEL_BORDER = rgb(74, 90, 118);
constexpr uint16_t COL_CARD_BG      = rgb(34, 42, 62);
constexpr uint16_t COL_CARD_SEL     = rgb(54, 70, 102);
constexpr uint16_t COL_CARD_BORDER  = rgb(66, 80, 108);
constexpr uint16_t COL_SEL_BORDER   = rgb(250, 214, 76);
constexpr uint16_t COL_TEXT_LIGHT   = rgb(244, 246, 252);
constexpr uint16_t COL_TEXT_SUB     = rgb(168, 180, 204);
constexpr uint16_t COL_TEXT_DIM     = rgb(116, 128, 150);

// Dialogue box palette
constexpr uint16_t COL_DLG_BG       = rgb(250, 248, 238);
constexpr uint16_t COL_DLG_ACCENT   = rgb(56, 142, 166);
constexpr uint16_t COL_DLG_INK      = rgb(26, 32, 44);

// Elemental type colors
constexpr uint16_t COL_TYPE_GRASS   = rgb(48, 164, 76);
constexpr uint16_t COL_TYPE_WATER   = rgb(46, 130, 224);
constexpr uint16_t COL_TYPE_FIRE    = rgb(226, 88, 44);
constexpr uint16_t COL_TYPE_NORM    = rgb(124, 130, 144);

// Action button accents
constexpr uint16_t COL_ACT_FIGHT    = rgb(214, 68, 68);
constexpr uint16_t COL_ACT_BAG      = rgb(224, 164, 42);
constexpr uint16_t COL_ACT_PARTY    = rgb(48, 174, 96);
constexpr uint16_t COL_ACT_RUN      = rgb(76, 132, 206);

// Screen geometry constants
constexpr int PANEL_Y       = 164;
constexpr int PANEL_H       = 76;
constexpr int ENEMY_PAD_X   = 238;
constexpr int ENEMY_PAD_Y   = 90;
constexpr int PLAYER_PAD_X  = 80;
constexpr int PLAYER_PAD_Y  = 148;

uint16_t typeColor(ElementType t) {
  switch (t) {
    case ElementType::Grass:  return COL_TYPE_GRASS;
    case ElementType::Water:  return COL_TYPE_WATER;
    case ElementType::Fire:   return COL_TYPE_FIRE;
    default:                  return COL_TYPE_NORM;
  }
}

uint16_t hpBarColor(float ratio) {
  if (ratio <= 0.22f) return COL_HP_RED;
  if (ratio <= 0.50f) return COL_HP_YELLOW;
  return COL_HP_GREEN;
}

const char* tierLabel(int tier) {
  switch (tier) {
    case 0: return "ROOKIE (Lv.5)";
    case 1: return "RIVAL (Lv.15)";
    default: return "BOSS (Lv.30)";
  }
}

const char* itemName(int idx) {
  switch (idx) {
    case 0: return "Potion";
    case 1: return "SuperPot";
    case 2: return "Ether";
    default: return "PokeBall";
  }
}

const char* itemDescLine1(int idx) {
  switch (idx) {
    case 0: return "Heals 35%";
    case 1: return "Heals 70%";
    case 2: return "Restores";
    default: return "Catch wild";
  }
}

const char* itemDescLine2(int idx) {
  switch (idx) {
    case 0: return "of max HP";
    case 1: return "of max HP";
    case 2: return "+5 PP all";
    default: return "opponent!";
  }
}

} // namespace

sdk::Sprite PokemonGame::icon() const {
  return POKEMON_ICON;
}

int PokemonGame::stageLevel(int stage) const {
  if (stage <= 0) return 5;
  if (stage == 1) return 15;
  return 30;
}

Pokemon PokemonGame::makeMonster(int line, int stage) const {
  int lv = stageLevel(stage);
  line = ((line % 3) + 3) % 3;
  if (stage < 0) stage = 0;
  if (stage > 2) stage = 2;

  Pokemon m;
  int id = line * 3 + stage;
  switch (id) {
    case 0: m = createLeafle(lv); break;
    case 1: m = createMantiscythe(lv); break;
    case 2: m = createKatanid(lv); break;
    case 3: m = createFinpup(lv); break;
    case 4: m = createHammerfat(lv); break;
    case 5: m = createAnchorjaw(lv); break;
    case 6: m = createKitflare(lv); break;
    case 7: m = createSpiritail(lv); break;
    case 8: m = createOmenmask(lv); break;
    default: m = createLeafle(lv); break;
  }
  m.setSpeciesId(id);
  return m;
}

void PokemonGame::onEnter(sdk::Console& console) {
  (void)console;
  randomSeed(micros());
  phase_ = PHASE_SELECT;
  starterCursor_ = 0;
  startTier_ = 0;
  animClock_ = 0.0f;
  lastIdleTick_ = -1;
  toastTimer_ = 0.0f;
  toastText_[0] = '\0';
  clearEvents();
  dirty_ = true;
}

void PokemonGame::onExit(sdk::Console& console) {
  console.audio.stop();
  clearEvents();
}

void PokemonGame::initNewRun(int leadLine, int tier) {
  currentStage_ = tier;
  roundNum_ = 1;
  winsCount_ = 0;
  turnsCount_ = 0;
  capturesCount_ = 0;
  championReached_ = false;
  playerWon_ = false;
  capturedWin_ = false;

  // Build balanced 3-monster party with chosen starter first
  partyLines_[0] = leadLine;
  partyLines_[1] = (leadLine + 1) % 3;
  partyLines_[2] = (leadLine + 2) % 3;
  for (int i = 0; i < PARTY_SIZE; ++i) {
    party_[i] = makeMonster(partyLines_[i], currentStage_);
  }
  activePartyIdx_ = 0;

  // Reset bag inventory
  bagCounts_[0] = 3; // Potion
  bagCounts_[1] = 1; // SuperPot
  bagCounts_[2] = 2; // Ether
  bagCounts_[3] = 2; // PokeBall

  startBattle(currentStage_);
}

void PokemonGame::startBattle(int stage) {
  currentStage_ = stage;
  phase_ = PHASE_BATTLE;
  menu_ = MENU_MAIN;
  forcedSwitch_ = false;
  capturedWin_ = false;
  mainCursor_ = 0;
  moveCursor_ = 0;
  bagCursor_ = 0;
  partyCursor_ = 0;
  runCursor_ = 0;
  toastTimer_ = 0.0f;
  toastText_[0] = '\0';

  // Ensure active party member is healthy
  if (party_[activePartyIdx_].isFainted()) {
    int next = firstHealthyParty();
    if (next >= 0) activePartyIdx_ = next;
  }
  party_[activePartyIdx_].resetStages();

  // Pick opponent of matching stage (different elemental line from lead for variety)
  int leadLine = partyLines_[activePartyIdx_];
  int pick = random(0, 2);
  enemyLine_ = (leadLine + 1 + pick) % 3;
  enemy_ = makeMonster(enemyLine_, currentStage_);

  // Reset visual animation state
  playerOffsetX_ = 0.0f;
  playerOffsetY_ = 0.0f;
  enemyOffsetX_ = 0.0f;
  enemyOffsetY_ = 0.0f;
  playerFlashTimer_ = 0.0f;
  enemyFlashTimer_ = 0.0f;
  vfxTimer_ = 0.0f;
  enemyHidden_ = false;
  playerHidden_ = false;
  for (int i = 0; i < MAX_FLOATERS; ++i) {
    floaters_[i].active = false;
  }
  syncDisplayHPImmediate();

  clearEvents();
  char intro[72];
  snprintf(intro, sizeof(intro), "Wild %s (Lv.%d) appeared!",
           enemy_.getName(), enemy_.getLevel());
  pushMessage(intro, 1.05f);
  dirty_ = true;
}

void PokemonGame::evolveParty(int nextStage) {
  currentStage_ = nextStage;
  for (int i = 0; i < PARTY_SIZE; ++i) {
    party_[i] = makeMonster(partyLines_[i], currentStage_);
  }
  activePartyIdx_ = 0;
  // Supply reward between rounds
  bagCounts_[0] = min(9, bagCounts_[0] + 1);
  bagCounts_[3] = min(9, bagCounts_[3] + 1);
}

int PokemonGame::countHealthyParty() const {
  int count = 0;
  for (int i = 0; i < PARTY_SIZE; ++i) {
    if (!party_[i].isFainted()) ++count;
  }
  return count;
}

int PokemonGame::firstHealthyParty(int excludeIdx) const {
  for (int i = 0; i < PARTY_SIZE; ++i) {
    if (i != excludeIdx && !party_[i].isFainted()) return i;
  }
  return -1;
}

void PokemonGame::syncDisplayHPImmediate() {
  playerDispHP_ = static_cast<float>(party_[activePartyIdx_].getHealth());
  enemyDispHP_ = static_cast<float>(enemy_.getHealth());
}

void PokemonGame::clearEvents() {
  eventHead_ = 0;
  eventCount_ = 0;
  eventActive_ = false;
  eventTimer_ = 0.0f;
  eventEffectApplied_ = false;
  currentMessage_[0] = '\0';
  pendingResultMsg_[0] = '\0';
}

void PokemonGame::pushEvent(const BattleEvent& ev) {
  if (eventCount_ >= MAX_EVENTS) return;
  int tail = (eventHead_ + eventCount_) % MAX_EVENTS;
  events_[tail] = ev;
  ++eventCount_;
}

void PokemonGame::pushMessage(const char* msg, float duration) {
  BattleEvent ev;
  ev.type = EV_MESSAGE;
  ev.duration = duration;
  snprintf(ev.text, sizeof(ev.text), "%s", msg ? msg : "");
  pushEvent(ev);
}

void PokemonGame::spawnFloater(bool onEnemy, const char* text, uint16_t color) {
  int slot = 0;
  for (int i = 0; i < MAX_FLOATERS; ++i) {
    if (!floaters_[i].active) {
      slot = i;
      break;
    }
  }
  FloatingText& f = floaters_[slot];
  f.active = true;
  f.x = onEnemy ? (float)(ENEMY_PAD_X - 16) : (float)(PLAYER_PAD_X - 16);
  f.y = onEnemy ? 42.0f : 96.0f;
  // Offset slightly if another floater is already near that spot
  for (int i = 0; i < MAX_FLOATERS; ++i) {
    if (i != slot && floaters_[i].active && fabsf(floaters_[i].x - f.x) < 30.0f) {
      f.y -= 13.0f;
    }
  }
  f.timer = 0.0f;
  f.duration = 0.90f;
  f.color = color;
  snprintf(f.text, sizeof(f.text), "%s", text ? text : "");
}

void PokemonGame::showToast(const char* text) {
  snprintf(toastText_, sizeof(toastText_), "%s", text ? text : "");
  toastTimer_ = 1.25f;
  dirty_ = true;
}

void PokemonGame::startNextEvent(sdk::Console& console) {
  if (eventCount_ <= 0) {
    eventActive_ = false;
    return;
  }

  BattleEvent& ev = events_[eventHead_];
  eventActive_ = true;
  eventTimer_ = 0.0f;
  eventEffectApplied_ = false;
  dirty_ = true;

  if (ev.text[0] != '\0') {
    snprintf(currentMessage_, sizeof(currentMessage_), "%s", ev.text);
  }

  switch (ev.type) {
    case EV_ATTACK: {
      Pokemon& attacker = ev.actorIsPlayer ? party_[activePartyIdx_] : enemy_;
      const char* moveName = "Struggle";
      if (ev.param >= 0 && ev.param < 4) {
        moveName = attacker.getMove(ev.param).getName();
      }
      pendingResultMsg_[0] = '\0';
      snprintf(currentMessage_, sizeof(currentMessage_), "%s used %s!",
               attacker.getName(), moveName);
      console.audio.tone(ev.actorIsPlayer ? 660 : 420, 45);
      break;
    }
    case EV_HP_DRAIN: {
      if (pendingResultMsg_[0] != '\0') {
        snprintf(currentMessage_, sizeof(currentMessage_), "%s", pendingResultMsg_);
        pendingResultMsg_[0] = '\0';
      }
      break;
    }
    case EV_FAINT: {
      Pokemon& target = ev.actorIsPlayer ? party_[activePartyIdx_] : enemy_;
      snprintf(currentMessage_, sizeof(currentMessage_), "%s fainted!", target.getName());
      console.audio.tone(240, 180);
      break;
    }
    case EV_SWITCH: {
      activePartyIdx_ = ev.param;
      party_[activePartyIdx_].resetStages();
      playerHidden_ = false;
      playerOffsetY_ = -24.0f;
      playerDispHP_ = static_cast<float>(party_[activePartyIdx_].getHealth());
      snprintf(currentMessage_, sizeof(currentMessage_), "Go! %s!",
               party_[activePartyIdx_].getName());
      console.audio.playPickup();
      break;
    }
    case EV_USE_ITEM: {
      Pokemon& active = party_[activePartyIdx_];
      if (ev.param == 0 || ev.param == 1) {
        int pct = (ev.param == 0) ? 35 : 70;
        int minHeal = (ev.param == 0) ? 25 : 60;
        int amt = max(minHeal, (active.getMaxHealth() * pct) / 100);
        int before = active.getHealth();
        active.heal(amt);
        int actual = active.getHealth() - before;
        snprintf(currentMessage_, sizeof(currentMessage_), "Used %s! %s +%d HP!",
                 itemName(ev.param), active.getName(), actual);
        char pop[16];
        snprintf(pop, sizeof(pop), "+%d HP", actual);
        spawnFloater(false, pop, COL_HP_GREEN);
        vfxOnEnemy_ = false;
        vfxEffect_ = MoveEffect::Heal;
        vfxType_ = ElementType::Grass;
        vfxTimer_ = 0.45f;
        console.audio.playPickup();
      } else if (ev.param == 2) {
        active.restoreAllPP(5);
        snprintf(currentMessage_, sizeof(currentMessage_), "Used Ether! %s PP +5!",
                 active.getName());
        spawnFloater(false, "+5 PP", sdk::Colors::Cyan);
        vfxOnEnemy_ = false;
        vfxEffect_ = MoveEffect::BuffDef;
        vfxType_ = ElementType::Water;
        vfxTimer_ = 0.45f;
        console.audio.playPickup();
      }
      break;
    }
    case EV_BALL_THROW: {
      float hpRatio = (enemy_.getMaxHealth() > 0)
                          ? ((float)enemy_.getHealth() / (float)enemy_.getMaxHealth())
                          : 1.0f;
      int catchPct = (int)(28.0f + (1.0f - hpRatio) * 60.0f);
      if (catchPct > 90) catchPct = 90;
      ballCaught_ = (random(0, 100) < catchPct);
      ballShakes_ = ballCaught_ ? 3 : random(1, 3);
      ballLastShakeSound_ = 0;
      snprintf(currentMessage_, sizeof(currentMessage_), "Threw a PokeBall at %s!",
               enemy_.getName());
      console.audio.tone(740, 55);
      break;
    }
    case EV_ENEMY_TURN: {
      if (!enemy_.isFainted() && !capturedWin_) {
        int eMove = chooseEnemyMove();
        BattleEvent atk;
        atk.type = EV_ATTACK;
        atk.actorIsPlayer = false;
        atk.param = eMove;
        atk.duration = 0.55f;
        pushEvent(atk);

        BattleEvent drain;
        drain.type = EV_HP_DRAIN;
        drain.duration = 0.75f;
        pushEvent(drain);
      }
      BattleEvent chk;
      chk.type = EV_CHECK_END;
      chk.duration = 0.05f;
      pushEvent(chk);
      break;
    }
    case EV_CHECK_END:
      break;
    default:
      break;
  }
}

void PokemonGame::applyMoveEffect(sdk::Console& console, bool actorIsPlayer, int moveIdx) {
  Pokemon& attacker = actorIsPlayer ? party_[activePartyIdx_] : enemy_;
  Pokemon& defender = actorIsPlayer ? enemy_ : party_[activePartyIdx_];

  Move move(10, "Struggle", 1, ElementType::Normal, MoveEffect::Damage);
  if (moveIdx >= 0 && moveIdx < 4) {
    attacker.getMoveRef(moveIdx).usePP();
    move = attacker.getMove(moveIdx);
  }

  MoveEffect eff = move.getEffect();
  ElementType mType = move.getType();
  vfxType_ = mType;
  vfxEffect_ = eff;
  vfxTimer_ = 0.38f;

  if (eff == MoveEffect::Heal) {
    int baseHeal = abs(move.getDamage());
    int healAmt = max(baseHeal, (attacker.getMaxHealth() * 35) / 100);
    int before = attacker.getHealth();
    attacker.heal(healAmt);
    int actual = attacker.getHealth() - before;
    vfxOnEnemy_ = !actorIsPlayer;
    char pop[16];
    snprintf(pop, sizeof(pop), "+%d HP", actual);
    spawnFloater(!actorIsPlayer, pop, COL_HP_GREEN);
    console.audio.playPickup();
    snprintf(pendingResultMsg_, sizeof(pendingResultMsg_), "%s recovered %d HP!",
             attacker.getName(), actual);
    return;
  }

  if (eff == MoveEffect::BuffDef) {
    vfxOnEnemy_ = !actorIsPlayer;
    bool changed = attacker.modifyDefStage(+1);
    spawnFloater(!actorIsPlayer, changed ? "DEF UP!" : "MAX DEF", sdk::Colors::Cyan);
    console.audio.tone(820, 70);
    snprintf(pendingResultMsg_, sizeof(pendingResultMsg_),
             changed ? "%s's Defense rose!" : "%s's Defense is maxed!",
             attacker.getName());
    return;
  }

  if (eff == MoveEffect::DebuffAtk) {
    vfxOnEnemy_ = actorIsPlayer;
    bool changed = defender.modifyAtkStage(-1);
    spawnFloater(actorIsPlayer, changed ? "ATK DN!" : "MIN ATK", COL_HP_YELLOW);
    console.audio.tone(360, 80);
    snprintf(pendingResultMsg_, sizeof(pendingResultMsg_),
             changed ? "%s's Attack fell!" : "%s's Attack won't go lower!",
             defender.getName());
    return;
  }

  // Damage move (and optional Attack debuff for ConfuseRay)
  vfxOnEnemy_ = actorIsPlayer;
  float effMult = typeEffectiveness(mType, defender.getType());
  float stab = (mType != ElementType::Normal && mType == attacker.getType()) ? 1.12f : 1.0f;
  float statRatio = attacker.getAtkMultiplier() / defender.getDefMultiplier();
  float variance = 0.92f + (float)random(0, 15) * 0.01f;
  bool isCrit = (random(0, 100) < 10);
  float critMult = isCrit ? 1.45f : 1.0f;

  int rawDmg = move.getDamage();
  int finalDmg = (int)lroundf((float)rawDmg * effMult * stab * statRatio * variance * critMult);
  if (finalDmg < 1) finalDmg = 1;

  defender.takeDamage(finalDmg);
  if (actorIsPlayer) {
    enemyFlashTimer_ = 0.36f;
  } else {
    playerFlashTimer_ = 0.36f;
  }

  char pop[16];
  uint16_t popColor = sdk::Colors::White;
  if (isCrit) {
    snprintf(pop, sizeof(pop), "CRIT -%d", finalDmg);
    popColor = COL_HP_YELLOW;
  } else if (effMult > 1.1f) {
    snprintf(pop, sizeof(pop), "SUPER -%d", finalDmg);
    popColor = COL_HP_GREEN;
  } else if (effMult < 0.9f) {
    snprintf(pop, sizeof(pop), "-%d", finalDmg);
    popColor = COL_TEXT_SUB;
  } else {
    snprintf(pop, sizeof(pop), "-%d", finalDmg);
  }
  spawnFloater(actorIsPlayer, pop, popColor);

  if (eff == MoveEffect::DamageDebuffAtk && !defender.isFainted()) {
    if (defender.modifyAtkStage(-1)) {
      spawnFloater(actorIsPlayer, "ATK DN!", COL_HP_YELLOW);
    }
  }

  if (effMult > 1.1f || isCrit) {
    console.audio.tone(240, 130);
    snprintf(pendingResultMsg_, sizeof(pendingResultMsg_), "%s! %s took %d dmg!",
             isCrit ? "Critical hit" : "Super effective", defender.getName(), finalDmg);
  } else if (effMult < 0.9f) {
    console.audio.tone(150, 80);
    snprintf(pendingResultMsg_, sizeof(pendingResultMsg_), "Not very effective... (-%d)", finalDmg);
  } else {
    console.audio.playHit();
  }
}

int PokemonGame::chooseEnemyMove() const {
  int usable[4];
  int usableCount = 0;
  const Pokemon& player = party_[activePartyIdx_];

  int bestIdx = -1;
  int bestScore = -999;

  for (int i = 0; i < 4; ++i) {
    Move m = enemy_.getMove(i);
    if (!m.hasPP()) continue;
    usable[usableCount++] = i;

    int score = 10;
    if (m.getEffect() == MoveEffect::Heal) {
      float ratio = (float)enemy_.getHealth() / (float)enemy_.getMaxHealth();
      score = (ratio < 0.45f) ? 95 : 5;
    } else if (m.getEffect() == MoveEffect::BuffDef || m.getEffect() == MoveEffect::DebuffAtk) {
      score = (enemy_.getDefStage() < 2 && player.getAtkStage() > -2) ? 28 : 5;
    } else {
      float mult = typeEffectiveness(m.getType(), player.getType());
      score = (int)((float)m.getDamage() * mult) + random(0, 14);
    }

    if (score > bestScore) {
      bestScore = score;
      bestIdx = i;
    }
  }

  if (usableCount == 0) return -1; // Struggle
  // 70% smart choice, 30% random usable move so battles stay lively
  if (bestIdx >= 0 && random(0, 100) < 70) {
    return bestIdx;
  }
  return usable[random(0, usableCount)];
}

void PokemonGame::updateEvents(sdk::Console& console, float dt) {
  if (!eventActive_) {
    if (eventCount_ > 0) {
      startNextEvent(console);
    }
    return;
  }

  BattleEvent& ev = events_[eventHead_];
  eventTimer_ += dt;
  dirty_ = true;

  bool done = false;

  switch (ev.type) {
    case EV_MESSAGE: {
      bool skip = (eventTimer_ >= 0.25f) && console.input.pressed(sdk::BTN_A);
      if (eventTimer_ >= ev.duration || skip) {
        done = true;
      }
      break;
    }
    case EV_ATTACK: {
      float t = (ev.duration > 0.0f) ? min(1.0f, eventTimer_ / ev.duration) : 1.0f;
      // Lunge forward in first 35%, hold/recoil back
      float lunge = (t < 0.35f) ? (t / 0.35f) : max(0.0f, 1.0f - (t - 0.35f) / 0.35f);
      if (ev.actorIsPlayer) {
        playerOffsetX_ = lunge * 20.0f;
        playerOffsetY_ = -lunge * 8.0f;
      } else {
        enemyOffsetX_ = -lunge * 20.0f;
        enemyOffsetY_ = lunge * 8.0f;
      }

      if (!eventEffectApplied_ && t >= 0.35f) {
        eventEffectApplied_ = true;
        applyMoveEffect(console, ev.actorIsPlayer, ev.param);
      }

      if (t >= 1.0f) {
        playerOffsetX_ = 0.0f;
        playerOffsetY_ = 0.0f;
        enemyOffsetX_ = 0.0f;
        enemyOffsetY_ = 0.0f;
        done = true;
      }
      break;
    }
    case EV_HP_DRAIN: {
      float targetP = static_cast<float>(party_[activePartyIdx_].getHealth());
      float targetE = static_cast<float>(enemy_.getHealth());
      float speedP = max(30.0f, (float)party_[activePartyIdx_].getMaxHealth() * 1.6f);
      float speedE = max(30.0f, (float)enemy_.getMaxHealth() * 1.6f);

      if (playerDispHP_ > targetP) {
        playerDispHP_ = max(targetP, playerDispHP_ - speedP * dt);
      } else if (playerDispHP_ < targetP) {
        playerDispHP_ = min(targetP, playerDispHP_ + speedP * dt);
      }

      if (enemyDispHP_ > targetE) {
        enemyDispHP_ = max(targetE, enemyDispHP_ - speedE * dt);
      } else if (enemyDispHP_ < targetE) {
        enemyDispHP_ = min(targetE, enemyDispHP_ + speedE * dt);
      }

      bool settled = (fabsf(playerDispHP_ - targetP) < 0.25f) &&
                     (fabsf(enemyDispHP_ - targetE) < 0.25f);
      bool skip = settled && (eventTimer_ >= 0.30f) && console.input.pressed(sdk::BTN_A);
      if (settled && (eventTimer_ >= ev.duration || skip)) {
        playerDispHP_ = targetP;
        enemyDispHP_ = targetE;
        done = true;
      }
      break;
    }
    case EV_FAINT: {
      float t = (ev.duration > 0.0f) ? min(1.0f, eventTimer_ / ev.duration) : 1.0f;
      if (ev.actorIsPlayer) {
        playerOffsetY_ = t * 34.0f;
        if (t >= 0.9f) playerHidden_ = true;
      } else {
        enemyOffsetY_ = t * 34.0f;
        if (t >= 0.9f) enemyHidden_ = true;
      }
      if (t >= 1.0f) {
        playerOffsetY_ = 0.0f;
        enemyOffsetY_ = 0.0f;
        done = true;
      }
      break;
    }
    case EV_SWITCH: {
      float t = (ev.duration > 0.0f) ? min(1.0f, eventTimer_ / ev.duration) : 1.0f;
      playerOffsetY_ = -(1.0f - t) * 22.0f;
      if (t >= 1.0f) {
        playerOffsetY_ = 0.0f;
        done = true;
      }
      break;
    }
    case EV_USE_ITEM: {
      // Also smoothly animate HP refill
      float targetP = static_cast<float>(party_[activePartyIdx_].getHealth());
      float speedP = max(35.0f, (float)party_[activePartyIdx_].getMaxHealth() * 1.8f);
      if (playerDispHP_ < targetP) {
        playerDispHP_ = min(targetP, playerDispHP_ + speedP * dt);
      }
      if (eventTimer_ >= ev.duration) {
        playerDispHP_ = targetP;
        done = true;
      }
      break;
    }
    case EV_BALL_THROW: {
      // 0..0.42s flight arc; 0.42..1.55s shakes; 1.55s resolve
      if (eventTimer_ >= 0.42f) {
        enemyHidden_ = true;
      }
      if (eventTimer_ >= 0.55f && ballLastShakeSound_ < 1 && ballShakes_ >= 1) {
        ballLastShakeSound_ = 1;
        console.audio.tone(420, 40);
      }
      if (eventTimer_ >= 0.90f && ballLastShakeSound_ < 2 && ballShakes_ >= 2) {
        ballLastShakeSound_ = 2;
        console.audio.tone(460, 40);
      }
      if (eventTimer_ >= 1.25f && ballLastShakeSound_ < 3 && ballShakes_ >= 3) {
        ballLastShakeSound_ = 3;
        console.audio.tone(520, 45);
      }

      if (eventTimer_ >= ev.duration) {
        if (ballCaught_) {
          capturedWin_ = true;
          ++capturesCount_;
          console.audio.playWin();
          spawnFloater(true, "CAUGHT!", COL_HP_YELLOW);
          char msg[72];
          snprintf(msg, sizeof(msg), "Gotcha! %s was caught!", enemy_.getName());
          pushMessage(msg, 1.25f);
          BattleEvent chk;
          chk.type = EV_CHECK_END;
          chk.duration = 0.05f;
          pushEvent(chk);
        } else {
          enemyHidden_ = false;
          console.audio.tone(240, 90);
          char msg[72];
          snprintf(msg, sizeof(msg), "Oh no! %s broke free!", enemy_.getName());
          pushMessage(msg, 0.95f);
          BattleEvent enemyTurn;
          enemyTurn.type = EV_ENEMY_TURN;
          enemyTurn.duration = 0.02f;
          pushEvent(enemyTurn);
        }
        done = true;
      }
      break;
    }
    case EV_ENEMY_TURN: {
      done = true;
      break;
    }
    case EV_CHECK_END: {
      // Did enemy faint or get caught?
      if (enemy_.isFainted() || capturedWin_) {
        if (!capturedWin_ && !enemyHidden_) {
          // Run enemy faint animation first, then check again
          BattleEvent faint;
          faint.type = EV_FAINT;
          faint.actorIsPlayer = false;
          faint.duration = 0.85f;
          pushEvent(faint);

          BattleEvent chk;
          chk.type = EV_CHECK_END;
          chk.duration = 0.05f;
          pushEvent(chk);
          done = true;
          break;
        }

        ++winsCount_;
        clearEvents();
        console.audio.playWin();

        if (currentStage_ < 2) {
          evolveParty(currentStage_ + 1);
          ++roundNum_;
          phase_ = PHASE_EVOLVE;
        } else {
          championReached_ = true;
          playerWon_ = true;
          phase_ = PHASE_GAME_OVER;
        }
        dirty_ = true;
        return;
      }

      // Did active player monster faint?
      if (party_[activePartyIdx_].isFainted()) {
        if (!playerHidden_) {
          BattleEvent faint;
          faint.type = EV_FAINT;
          faint.actorIsPlayer = true;
          faint.duration = 0.85f;
          pushEvent(faint);

          BattleEvent chk;
          chk.type = EV_CHECK_END;
          chk.duration = 0.05f;
          pushEvent(chk);
          done = true;
          break;
        }

        if (countHealthyParty() > 0) {
          clearEvents();
          forcedSwitch_ = true;
          menu_ = MENU_PARTY;
          partyCursor_ = firstHealthyParty();
          if (partyCursor_ < 0) partyCursor_ = 0;
          dirty_ = true;
          return;
        } else {
          clearEvents();
          playerWon_ = false;
          phase_ = PHASE_GAME_OVER;
          console.audio.playLose();
          dirty_ = true;
          return;
        }
      }

      // Battle continues -> return to player command menu
      clearEvents();
      menu_ = MENU_MAIN;
      forcedSwitch_ = false;
      dirty_ = true;
      return;
    }
    default:
      done = true;
      break;
  }

  if (done) {
    eventHead_ = (eventHead_ + 1) % MAX_EVENTS;
    --eventCount_;
    eventActive_ = false;
    if (eventCount_ > 0) {
      startNextEvent(console);
    }
  }
}

void PokemonGame::onUpdate(sdk::Console& console, float dt) {
  animClock_ += dt;

  // Periodic subtle idle animation tick (~8 Hz) for gentle bobbing & cursor glow
  int idleTick = (int)(animClock_ * 8.0f);
  if (idleTick != lastIdleTick_) {
    lastIdleTick_ = idleTick;
    dirty_ = true;
  }

  if (toastTimer_ > 0.0f) {
    toastTimer_ -= dt;
    if (toastTimer_ <= 0.0f) {
      toastTimer_ = 0.0f;
      toastText_[0] = '\0';
      dirty_ = true;
    }
  }

  if (playerFlashTimer_ > 0.0f) {
    playerFlashTimer_ = max(0.0f, playerFlashTimer_ - dt);
    dirty_ = true;
  }
  if (enemyFlashTimer_ > 0.0f) {
    enemyFlashTimer_ = max(0.0f, enemyFlashTimer_ - dt);
    dirty_ = true;
  }
  if (vfxTimer_ > 0.0f) {
    vfxTimer_ = max(0.0f, vfxTimer_ - dt);
    dirty_ = true;
  }

  for (int i = 0; i < MAX_FLOATERS; ++i) {
    if (floaters_[i].active) {
      floaters_[i].timer += dt;
      floaters_[i].y -= 18.0f * dt;
      if (floaters_[i].timer >= floaters_[i].duration) {
        floaters_[i].active = false;
      }
      dirty_ = true;
    }
  }

  switch (phase_) {
    case PHASE_SELECT:    updateSelect(console, dt); break;
    case PHASE_BATTLE:    updateBattle(console, dt); break;
    case PHASE_EVOLVE:    updateEvolve(console, dt); break;
    case PHASE_GAME_OVER: updateGameOver(console, dt); break;
  }
}

void PokemonGame::updateSelect(sdk::Console& console, float dt) {
  (void)dt;
  if (console.input.repeated(sdk::BTN_LEFT, 240, 140)) {
    starterCursor_ = (starterCursor_ + 2) % 3;
    console.audio.playMove();
    dirty_ = true;
  } else if (console.input.repeated(sdk::BTN_RIGHT, 240, 140)) {
    starterCursor_ = (starterCursor_ + 1) % 3;
    console.audio.playMove();
    dirty_ = true;
  }

  if (console.input.pressed(sdk::BTN_UP) || console.input.pressed(sdk::BTN_SELECT)) {
    startTier_ = (startTier_ + 1) % 3;
    console.audio.playMove();
    dirty_ = true;
  } else if (console.input.pressed(sdk::BTN_DOWN)) {
    startTier_ = (startTier_ + 2) % 3;
    console.audio.playMove();
    dirty_ = true;
  }

  if (console.input.pressed(sdk::BTN_A)) {
    console.audio.playSelect();
    initNewRun(starterCursor_, startTier_);
  }
}

void PokemonGame::updateBattle(sdk::Console& console, float dt) {
  if (eventActive_ || eventCount_ > 0) {
    updateEvents(console, dt);
    return;
  }

  // Handle menu navigation
  if (menu_ == MENU_MAIN) {
    int prev = mainCursor_;
    if (console.input.repeated(sdk::BTN_UP, 240, 140) && mainCursor_ >= 2) mainCursor_ -= 2;
    if (console.input.repeated(sdk::BTN_DOWN, 240, 140) && mainCursor_ <= 1) mainCursor_ += 2;
    if (console.input.repeated(sdk::BTN_LEFT, 240, 140) && (mainCursor_ & 1)) mainCursor_ -= 1;
    if (console.input.repeated(sdk::BTN_RIGHT, 240, 140) && !(mainCursor_ & 1)) mainCursor_ += 1;
    if (mainCursor_ != prev) {
      console.audio.playMove();
      dirty_ = true;
    }

    if (console.input.pressed(sdk::BTN_A)) {
      console.audio.playSelect();
      if (mainCursor_ == 0) {
        menu_ = MENU_MOVES;
      } else if (mainCursor_ == 1) {
        menu_ = MENU_BAG;
      } else if (mainCursor_ == 2) {
        menu_ = MENU_PARTY;
        partyCursor_ = activePartyIdx_;
      } else {
        menu_ = MENU_RUN;
        runCursor_ = 0; // Default to NO
      }
      dirty_ = true;
    }
    return;
  }

  if (menu_ == MENU_MOVES) {
    int prev = moveCursor_;
    if (console.input.repeated(sdk::BTN_UP, 240, 140) && moveCursor_ >= 2) moveCursor_ -= 2;
    if (console.input.repeated(sdk::BTN_DOWN, 240, 140) && moveCursor_ <= 1) moveCursor_ += 2;
    if (console.input.repeated(sdk::BTN_LEFT, 240, 140) && (moveCursor_ & 1)) moveCursor_ -= 1;
    if (console.input.repeated(sdk::BTN_RIGHT, 240, 140) && !(moveCursor_ & 1)) moveCursor_ += 1;
    if (moveCursor_ != prev) {
      console.audio.playMove();
      dirty_ = true;
    }

    if (console.input.pressed(sdk::BTN_B)) {
      console.audio.tone(360, 30);
      menu_ = MENU_MAIN;
      dirty_ = true;
      return;
    }

    if (console.input.pressed(sdk::BTN_A)) {
      Pokemon& active = party_[activePartyIdx_];
      int chosenMove = moveCursor_;
      if (!active.hasAnyPP()) {
        chosenMove = -1; // Struggle fallback
      } else if (!active.getMove(chosenMove).hasPP()) {
        console.audio.tone(200, 60);
        showToast("No PP left for this move!");
        return;
      }

      console.audio.playSelect();
      ++turnsCount_;
      clearEvents();

      BattleEvent pAtk;
      pAtk.type = EV_ATTACK;
      pAtk.actorIsPlayer = true;
      pAtk.param = chosenMove;
      pAtk.duration = 0.55f;
      pushEvent(pAtk);

      BattleEvent pDrain;
      pDrain.type = EV_HP_DRAIN;
      pDrain.duration = 0.75f;
      pushEvent(pDrain);

      BattleEvent eTurn;
      eTurn.type = EV_ENEMY_TURN;
      eTurn.duration = 0.02f;
      pushEvent(eTurn);

      startNextEvent(console);
    }
    return;
  }

  if (menu_ == MENU_BAG) {
    int prev = bagCursor_;
    if (console.input.repeated(sdk::BTN_UP, 240, 140) && bagCursor_ >= 2) bagCursor_ -= 2;
    if (console.input.repeated(sdk::BTN_DOWN, 240, 140) && bagCursor_ <= 1) bagCursor_ += 2;
    if (console.input.repeated(sdk::BTN_LEFT, 240, 140) && (bagCursor_ & 1)) bagCursor_ -= 1;
    if (console.input.repeated(sdk::BTN_RIGHT, 240, 140) && !(bagCursor_ & 1)) bagCursor_ += 1;
    if (bagCursor_ != prev) {
      console.audio.playMove();
      dirty_ = true;
    }

    if (console.input.pressed(sdk::BTN_B)) {
      console.audio.tone(360, 30);
      menu_ = MENU_MAIN;
      dirty_ = true;
      return;
    }

    if (console.input.pressed(sdk::BTN_A)) {
      if (bagCounts_[bagCursor_] <= 0) {
        console.audio.tone(200, 60);
        showToast("Out of stock!");
        return;
      }

      Pokemon& active = party_[activePartyIdx_];
      if ((bagCursor_ == 0 || bagCursor_ == 1) && active.getHealth() >= active.getMaxHealth()) {
        console.audio.tone(200, 60);
        showToast("HP is already full!");
        return;
      }
      if (bagCursor_ == 2) {
        bool needsPP = false;
        for (int i = 0; i < 4; ++i) {
          if (active.getMove(i).getPP() < active.getMove(i).getMaxPP()) needsPP = true;
        }
        if (!needsPP) {
          console.audio.tone(200, 60);
          showToast("PP is already full!");
          return;
        }
      }

      --bagCounts_[bagCursor_];
      ++turnsCount_;
      clearEvents();

      if (bagCursor_ == 3) {
        BattleEvent ball;
        ball.type = EV_BALL_THROW;
        ball.duration = 1.65f;
        pushEvent(ball);
      } else {
        BattleEvent use;
        use.type = EV_USE_ITEM;
        use.param = bagCursor_;
        use.duration = 0.95f;
        pushEvent(use);

        BattleEvent eTurn;
        eTurn.type = EV_ENEMY_TURN;
        eTurn.duration = 0.02f;
        pushEvent(eTurn);
      }
      startNextEvent(console);
    }
    return;
  }

  if (menu_ == MENU_PARTY) {
    int prev = partyCursor_;
    if (console.input.repeated(sdk::BTN_LEFT, 240, 140)) {
      partyCursor_ = (partyCursor_ + PARTY_SIZE - 1) % PARTY_SIZE;
    } else if (console.input.repeated(sdk::BTN_RIGHT, 240, 140)) {
      partyCursor_ = (partyCursor_ + 1) % PARTY_SIZE;
    }
    if (partyCursor_ != prev) {
      console.audio.playMove();
      dirty_ = true;
    }

    if (!forcedSwitch_ && console.input.pressed(sdk::BTN_B)) {
      console.audio.tone(360, 30);
      menu_ = MENU_MAIN;
      dirty_ = true;
      return;
    }

    if (console.input.pressed(sdk::BTN_A)) {
      if (partyCursor_ == activePartyIdx_ && !forcedSwitch_) {
        console.audio.tone(200, 60);
        showToast("Already in battle!");
        return;
      }
      if (party_[partyCursor_].isFainted()) {
        console.audio.tone(200, 60);
        showToast("No energy left!");
        return;
      }

      bool wasForced = forcedSwitch_;
      forcedSwitch_ = false;
      clearEvents();

      BattleEvent sw;
      sw.type = EV_SWITCH;
      sw.param = partyCursor_;
      sw.duration = 0.80f;
      pushEvent(sw);

      if (!wasForced) {
        ++turnsCount_;
        BattleEvent eTurn;
        eTurn.type = EV_ENEMY_TURN;
        eTurn.duration = 0.02f;
        pushEvent(eTurn);
      } else {
        BattleEvent chk;
        chk.type = EV_CHECK_END;
        chk.duration = 0.02f;
        pushEvent(chk);
      }

      startNextEvent(console);
    }
    return;
  }

  if (menu_ == MENU_RUN) {
    if (console.input.pressed(sdk::BTN_LEFT) || console.input.pressed(sdk::BTN_RIGHT)) {
      runCursor_ = 1 - runCursor_;
      console.audio.playMove();
      dirty_ = true;
    }

    if (console.input.pressed(sdk::BTN_B)) {
      console.audio.tone(360, 30);
      menu_ = MENU_MAIN;
      dirty_ = true;
      return;
    }

    if (console.input.pressed(sdk::BTN_A)) {
      if (runCursor_ == 0) {
        console.audio.tone(360, 30);
        menu_ = MENU_MAIN;
        dirty_ = true;
      } else {
        console.audio.tone(300, 120);
        phase_ = PHASE_SELECT;
        dirty_ = true;
      }
    }
  }
}

void PokemonGame::updateEvolve(sdk::Console& console, float dt) {
  (void)dt;
  if (console.input.pressed(sdk::BTN_A) || console.input.pressed(sdk::BTN_SELECT)) {
    console.audio.playSelect();
    startBattle(currentStage_);
  }
}

void PokemonGame::updateGameOver(sdk::Console& console, float dt) {
  (void)dt;
  if (console.input.pressed(sdk::BTN_A)) {
    console.audio.playSelect();
    // Restore party & start next / retry battle
    for (int i = 0; i < PARTY_SIZE; ++i) {
      party_[i].fullRestore();
    }
    if (playerWon_) {
      ++roundNum_;
      bagCounts_[0] = min(9, bagCounts_[0] + 1);
      bagCounts_[3] = min(9, bagCounts_[3] + 1);
    }
    activePartyIdx_ = 0;
    startBattle(currentStage_);
  } else if (console.input.pressed(sdk::BTN_SELECT)) {
    console.audio.playSelect();
    phase_ = PHASE_SELECT;
    dirty_ = true;
  } else if (console.input.pressed(sdk::BTN_B)) {
    console.audio.tone(360, 40);
    console.requestExit();
  }
}

// ==============================================================================
// RENDERING
// ==============================================================================

void PokemonGame::onRender(sdk::Console& console) {
  dirty_ = false;
  switch (phase_) {
    case PHASE_SELECT:    renderSelect(console); break;
    case PHASE_BATTLE:    renderBattle(console); break;
    case PHASE_EVOLVE:    renderEvolve(console); break;
    case PHASE_GAME_OVER: renderGameOver(console); break;
  }
}

void PokemonGame::drawFilledEllipse(Adafruit_GFX& g, int cx, int cy, int rx, int ry, uint16_t color) const {
  if (rx <= 0 || ry <= 0) return;
  for (int y = -ry; y <= ry; ++y) {
    float norm = (float)(y * y) / (float)(ry * ry);
    if (norm > 1.0f) continue;
    int halfW = (int)(rx * sqrtf(1.0f - norm));
    if (halfW > 0) {
      g.drawFastHLine(cx - halfW, cy + y, halfW * 2, color);
    }
  }
}

void PokemonGame::drawTypePill(Adafruit_GFX& g, int x, int y, ElementType type, bool compact) const {
  const char* label = compact ? elementTypeShort(type) : elementTypeName(type);
  int w = compact ? 24 : 38;
  int h = 11;
  uint16_t col = typeColor(type);
  g.fillRoundRect(x, y, w, h, 3, col);
  g.setFont();
  g.setTextSize(1);
  g.setTextColor(sdk::Colors::White);
  int tw = (int)strlen(label) * 6;
  g.setCursor(x + (w - tw) / 2, y + 2);
  g.print(label);
}

void PokemonGame::drawMonsterSprite(sdk::Display& disp, const Pokemon& mon, int x, int y,
                                    bool flipX, float flashTimer, bool hidden) const {
  if (hidden) return;
  if (flashTimer > 0.0f && (((int)(flashTimer * 22.0f) & 1) == 0)) {
    return; // Classic hit blink
  }
  sdk::Sprite spr = {
    mon.getSprite(),
    (uint16_t)mon.getSpriteWidth(),
    (uint16_t)mon.getSpriteHeight(),
    0x0000,
    true
  };
  disp.drawSprite(spr, x, y, 1, flipX);
}

void PokemonGame::drawBattleBackdrop(sdk::Display& disp) const {
  auto& g = disp.gfx();

  // Soft banded daytime sky
  g.fillRect(0, 0, 320, 26, COL_SKY_TOP);
  g.fillRect(0, 26, 320, 26, COL_SKY_MID);
  g.fillRect(0, 52, 320, 24, COL_SKY_LOW);

  // Stylized pixel clouds
  g.fillRoundRect(172, 12, 46, 10, 4, COL_CLOUD);
  g.fillRoundRect(182, 7, 26, 9, 4, COL_CLOUD);
  g.fillRoundRect(274, 24, 34, 8, 3, COL_CLOUD);
  g.fillRoundRect(280, 20, 18, 7, 3, COL_CLOUD);

  // Distant rolling hills
  drawFilledEllipse(g, 52, 78, 74, 20, COL_HILL_FAR);
  drawFilledEllipse(g, 195, 78, 86, 22, COL_HILL_FAR);
  drawFilledEllipse(g, 300, 78, 60, 16, COL_HILL_NEAR);
  drawFilledEllipse(g, 122, 80, 62, 14, COL_HILL_NEAR);

  // Layered battlefield meadow
  g.fillRect(0, 74, 320, 32, COL_GRASS_TOP);
  g.fillRect(0, 106, 320, 34, COL_GRASS_MID);
  g.fillRect(0, 140, 320, 24, COL_GRASS_BOT);

  // Enemy platform (top-right)
  drawFilledEllipse(g, ENEMY_PAD_X, ENEMY_PAD_Y + 3, 58, 14, COL_PAD_SHADOW);
  drawFilledEllipse(g, ENEMY_PAD_X, ENEMY_PAD_Y, 56, 13, COL_PAD_RIM);
  drawFilledEllipse(g, ENEMY_PAD_X, ENEMY_PAD_Y - 1, 49, 10, COL_PAD_FILL);

  // Player platform (bottom-left)
  drawFilledEllipse(g, PLAYER_PAD_X, PLAYER_PAD_Y + 3, 62, 15, COL_PAD_SHADOW);
  drawFilledEllipse(g, PLAYER_PAD_X, PLAYER_PAD_Y, 60, 14, COL_PAD_RIM);
  drawFilledEllipse(g, PLAYER_PAD_X, PLAYER_PAD_Y - 1, 52, 11, COL_PAD_FILL);
}

void PokemonGame::drawHUDCard(sdk::Display& disp, int x, int y, int w, int h,
                              const Pokemon& mon, float dispHP, bool isPlayer) const {
  auto& g = disp.gfx();

  // Drop shadow + crisp GBA card
  g.fillRoundRect(x + 2, y + 2, w, h, 5, COL_HUD_SHADOW);
  g.fillRoundRect(x, y, w, h, 5, COL_HUD_BG);
  g.drawRoundRect(x, y, w, h, 5, COL_HUD_BORDER);
  // Subtle colored left accent bar
  g.fillRect(x + 2, y + 4, 3, h - 8, typeColor(mon.getType()));

  // Row 1: Name, Type Pill, Level
  g.setFont();
  g.setTextSize(1);
  g.setTextColor(COL_DLG_INK);
  g.setCursor(x + 8, y + 6);
  g.print(mon.getName());

  drawTypePill(g, x + w - 66, y + 4, mon.getType(), true);

  char lvBuf[10];
  snprintf(lvBuf, sizeof(lvBuf), "Lv%d", mon.getLevel());
  g.setTextColor(COL_HUD_MUTED);
  g.setCursor(x + w - 36, y + 6);
  g.print(lvBuf);

  // Row 2: HP badge + smooth bar
  int barY = y + 20;
  g.fillRoundRect(x + 8, barY - 1, 16, 10, 2, COL_HUD_BORDER);
  g.setTextColor(COL_HP_YELLOW);
  g.setCursor(x + 10, barY);
  g.print("HP");

  int barX = x + 27;
  int barW = w - 35;
  int barH = 8;
  g.fillRoundRect(barX, barY, barW, barH, 3, COL_HP_TRACK);

  float maxHP = (float)max(1, mon.getMaxHealth());
  float ratio = dispHP / maxHP;
  if (ratio < 0.0f) ratio = 0.0f;
  if (ratio > 1.0f) ratio = 1.0f;
  int fillW = (int)lroundf((float)(barW - 2) * ratio);
  if (fillW > 0) {
    uint16_t col = hpBarColor(ratio);
    g.fillRoundRect(barX + 1, barY + 1, fillW, barH - 2, 2, col);
    // Subtle top highlight
    if (fillW > 3) {
      g.drawFastHLine(barX + 2, barY + 1, fillW - 2, sdk::Colors::White);
    }
  }

  // Row 3: Party dots / Round tag + Status buffs + numeric HP
  int footY = y + 33;
  if (isPlayer) {
    // 3 mini Pokeball dots representing party health
    for (int i = 0; i < PARTY_SIZE; ++i) {
      int dx = x + 12 + i * 10;
      int dy = footY + 4;
      uint16_t dotCol = party_[i].isFainted()
                            ? COL_HUD_MUTED
                            : ((i == activePartyIdx_) ? COL_HP_GREEN : COL_ACT_FIGHT);
      g.fillCircle(dx, dy, 3, dotCol);
      g.drawCircle(dx, dy, 3, COL_HUD_BORDER);
    }
  } else {
    char rndBuf[12];
    snprintf(rndBuf, sizeof(rndBuf), "RND %d", roundNum_);
    g.setTextColor(COL_HUD_MUTED);
    g.setCursor(x + 8, footY);
    g.print(rndBuf);
  }

  // Buff / Debuff micro-tag
  if (mon.getDefStage() != 0 || mon.getAtkStage() != 0) {
    char statBuf[12];
    if (mon.getDefStage() > 0) {
      snprintf(statBuf, sizeof(statBuf), "DEF+%d", mon.getDefStage());
      g.setTextColor(COL_TYPE_WATER);
    } else if (mon.getAtkStage() < 0) {
      snprintf(statBuf, sizeof(statBuf), "ATK%d", mon.getAtkStage());
      g.setTextColor(COL_ACT_FIGHT);
    } else {
      statBuf[0] = '\0';
    }
    g.setCursor(x + 48, footY);
    g.print(statBuf);
  }

  // Right-aligned HP fraction
  int shownHP = (int)lroundf(dispHP);
  if (shownHP < 0) shownHP = 0;
  char hpBuf[16];
  snprintf(hpBuf, sizeof(hpBuf), "%d/%d", shownHP, mon.getMaxHealth());
  int tw = (int)strlen(hpBuf) * 6;
  g.setTextColor(COL_DLG_INK);
  g.setCursor(x + w - tw - 8, footY);
  g.print(hpBuf);
}

void PokemonGame::drawBattleVFX(Adafruit_GFX& g) const {
  if (vfxTimer_ <= 0.0f) return;
  float p = 1.0f - (vfxTimer_ / 0.45f);
  if (p < 0.0f) p = 0.0f;
  if (p > 1.0f) p = 1.0f;

  int cx = vfxOnEnemy_ ? ENEMY_PAD_X : PLAYER_PAD_X;
  int cy = vfxOnEnemy_ ? (ENEMY_PAD_Y - 18) : (PLAYER_PAD_Y - 20);
  uint16_t col = typeColor(vfxType_);

  if (vfxEffect_ == MoveEffect::Heal) {
    // Rising green healing pluses
    for (int i = 0; i < 4; ++i) {
      int px = cx - 18 + i * 12;
      int py = cy + 12 - (int)(p * 26.0f) - (i & 1) * 7;
      g.drawFastHLine(px - 3, py, 7, COL_HP_GREEN);
      g.drawFastVLine(px, py - 3, 7, COL_HP_GREEN);
    }
  } else if (vfxEffect_ == MoveEffect::BuffDef || vfxEffect_ == MoveEffect::DebuffAtk) {
    int r = 10 + (int)(p * 22.0f);
    uint16_t ringCol = (vfxEffect_ == MoveEffect::BuffDef) ? sdk::Colors::Cyan : COL_HP_YELLOW;
    g.drawCircle(cx, cy, r, ringCol);
    if (r > 4) g.drawCircle(cx, cy, r - 3, sdk::Colors::White);
  } else {
    // Impact slash & elemental sparks
    int spread = 6 + (int)(p * 24.0f);
    g.drawLine(cx - spread, cy - spread / 2, cx + spread, cy + spread / 2, sdk::Colors::White);
    g.drawLine(cx - spread, cy - spread / 2 + 1, cx + spread, cy + spread / 2 + 1, col);
    g.drawLine(cx + spread, cy - spread / 2, cx - spread, cy + spread / 2, col);
    for (int i = 0; i < 6; ++i) {
      float ang = (float)i * 1.0472f + p * 1.5f;
      int sx = cx + (int)(cosf(ang) * spread);
      int sy = cy + (int)(sinf(ang) * (spread * 0.7f));
      g.fillCircle(sx, sy, 2, (i & 1) ? sdk::Colors::White : col);
    }
  }
}

void PokemonGame::drawCaptureBall(Adafruit_GFX& g) const {
  if (!eventActive_ || events_[eventHead_].type != EV_BALL_THROW) return;

  int bx = ENEMY_PAD_X;
  int by = ENEMY_PAD_Y - 10;

  if (eventTimer_ < 0.42f) {
    float t = eventTimer_ / 0.42f;
    bx = (int)(PLAYER_PAD_X + (ENEMY_PAD_X - PLAYER_PAD_X) * t);
    float arc = 4.0f * t * (1.0f - t) * 56.0f;
    by = (int)(PLAYER_PAD_Y - 18 + ((ENEMY_PAD_Y - 10) - (PLAYER_PAD_Y - 18)) * t - arc);
  } else {
    float wt = eventTimer_ - 0.42f;
    float wobble = sinf(wt * 18.0f) * (wt < 1.1f ? 5.0f : 0.0f);
    bx = ENEMY_PAD_X + (int)wobble;
    by = ENEMY_PAD_Y - 8;
  }

  // Crisp 14px Pokeball sprite
  g.fillCircle(bx, by, 7, sdk::Colors::White);
  for (int dy = -7; dy <= 0; ++dy) {
    int hw = (int)sqrtf((float)(49 - dy * dy));
    g.drawFastHLine(bx - hw, by + dy, hw * 2, COL_ACT_FIGHT);
  }
  g.drawFastHLine(bx - 7, by, 15, COL_HUD_BORDER);
  g.drawCircle(bx, by, 7, COL_HUD_BORDER);
  g.fillCircle(bx, by, 2, sdk::Colors::White);
  g.drawCircle(bx, by, 2, COL_HUD_BORDER);
}

void PokemonGame::drawFloaters(Adafruit_GFX& g) const {
  g.setFont();
  g.setTextSize(1);
  for (int i = 0; i < MAX_FLOATERS; ++i) {
    if (!floaters_[i].active) continue;
    int fx = (int)floaters_[i].x;
    int fy = (int)floaters_[i].y;
    // Crisp dark outline for high contrast over sky/grass
    g.setTextColor(sdk::Colors::Black);
    g.setCursor(fx + 1, fy + 1);
    g.print(floaters_[i].text);
    g.setTextColor(floaters_[i].color);
    g.setCursor(fx, fy);
    g.print(floaters_[i].text);
  }
}

void PokemonGame::drawWrappedText(Adafruit_GFX& g, const char* text, int x, int y,
                                  int maxWidth, uint8_t size, uint16_t color, int lineHeight) const {
  if (!text || !text[0]) return;
  int charW = 6 * size;
  int maxChars = max(1, maxWidth / charW);

  g.setFont();
  g.setTextSize(size);
  g.setTextColor(color);

  const char* p = text;
  int line = 0;
  while (*p && line < 3) {
    while (*p == ' ') ++p;
    if (!*p) break;

    int len = (int)strlen(p);
    int take = min(len, maxChars);
    if (len > maxChars) {
      int sp = take;
      while (sp > 0 && p[sp] != ' ') --sp;
      if (sp > 0) take = sp;
    }

    char lineBuf[56];
    int copyLen = min(take, (int)sizeof(lineBuf) - 1);
    memcpy(lineBuf, p, copyLen);
    lineBuf[copyLen] = '\0';

    g.setCursor(x, y + line * lineHeight);
    g.print(lineBuf);

    p += take;
    ++line;
  }
}

void PokemonGame::drawDialogueBox(sdk::Display& disp, const char* text, bool showContinue) const {
  auto& g = disp.gfx();
  g.fillRoundRect(6, PANEL_Y + 6, 308, PANEL_H - 12, 5, COL_DLG_BG);
  g.drawRoundRect(6, PANEL_Y + 6, 308, PANEL_H - 12, 5, COL_HUD_BORDER);
  g.drawRoundRect(8, PANEL_Y + 8, 304, PANEL_H - 16, 3, COL_DLG_ACCENT);

  int len = text ? (int)strlen(text) : 0;
  if (len <= 44) {
    drawWrappedText(g, text, 16, PANEL_Y + 18, 282, 2, COL_DLG_INK, 20);
  } else {
    drawWrappedText(g, text, 16, PANEL_Y + 18, 282, 1, COL_DLG_INK, 12);
  }

  if (showContinue && (((int)(animClock_ * 4.0f) & 1) == 0)) {
    int tx = 298;
    int ty = PANEL_Y + PANEL_H - 17;
    g.fillTriangle(tx, ty, tx + 8, ty, tx + 4, ty + 5, COL_ACT_FIGHT);
  }
}

void PokemonGame::drawBottomPanel(sdk::Display& disp) const {
  auto& g = disp.gfx();

  // Base dark console frame
  g.fillRect(0, PANEL_Y, 320, PANEL_H, COL_PANEL_BG);
  g.drawFastHLine(0, PANEL_Y, 320, COL_PANEL_BORDER);
  g.drawFastHLine(0, PANEL_Y + 1, 320, COL_HUD_BORDER);

  if (eventActive_ || eventCount_ > 0) {
    bool canSkip = eventActive_ && events_[eventHead_].type == EV_MESSAGE && eventTimer_ >= 0.25f;
    drawDialogueBox(disp, currentMessage_, canSkip);
    return;
  }

  const Pokemon& active = party_[activePartyIdx_];

  // Inline toast overrides prompt cleanly if active
  if (menu_ == MENU_MAIN) {
    // Left prompt card
    g.fillRoundRect(6, PANEL_Y + 6, 156, 64, 4, COL_DLG_BG);
    g.drawRoundRect(6, PANEL_Y + 6, 156, 64, 4, COL_DLG_ACCENT);

    g.setFont();
    g.setTextSize(1);
    if (toastTimer_ > 0.0f) {
      g.setTextColor(COL_ACT_FIGHT);
      drawWrappedText(g, toastText_, 14, PANEL_Y + 20, 140, 1, COL_ACT_FIGHT, 12);
    } else {
      g.setTextColor(COL_HUD_MUTED);
      g.setCursor(14, PANEL_Y + 15);
      g.print("What will");

      g.setTextColor(COL_DLG_INK);
      char nameLine[24];
      snprintf(nameLine, sizeof(nameLine), "%s do?", active.getName());
      g.setCursor(14, PANEL_Y + 29);
      g.print(nameLine);

      g.setTextColor(COL_HUD_MUTED);
      g.setCursor(14, PANEL_Y + 55);
      g.print("[A]Pick [HOME]Quit");
    }

    // Right 2x2 Action buttons
    const char* labels[4] = {"FIGHT", "BAG", "PARTY", "RUN"};
    const uint16_t accents[4] = {COL_ACT_FIGHT, COL_ACT_BAG, COL_ACT_PARTY, COL_ACT_RUN};
    for (int i = 0; i < 4; ++i) {
      int col = i & 1;
      int row = i >> 1;
      int bx = 168 + col * 74;
      int by = PANEL_Y + 7 + row * 32;
      int bw = 70;
      int bh = 28;
      bool sel = (mainCursor_ == i);

      g.fillRoundRect(bx, by, bw, bh, 4, sel ? COL_CARD_SEL : COL_CARD_BG);
      g.drawRoundRect(bx, by, bw, bh, 4, sel ? COL_SEL_BORDER : COL_CARD_BORDER);
      g.fillRect(bx + 2, by + 4, 4, bh - 8, accents[i]);

      g.setFont();
      g.setTextSize(1);
      g.setTextColor(sel ? COL_SEL_BORDER : COL_TEXT_LIGHT);
      g.setCursor(bx + 11, by + 10);
      if (sel) g.print(">");
      else g.print(" ");
      g.setTextColor(sdk::Colors::White);
      g.print(labels[i]);
    }
    return;
  }

  if (menu_ == MENU_MOVES) {
    // Left 2x2 Move Buttons
    for (int i = 0; i < 4; ++i) {
      Move m = active.getMove(i);
      int col = i & 1;
      int row = i >> 1;
      int bx = 6 + col * 107;
      int by = PANEL_Y + 7 + row * 32;
      int bw = 103;
      int bh = 28;
      bool sel = (moveCursor_ == i);
      bool empty = !m.hasPP();

      g.fillRoundRect(bx, by, bw, bh, 4, sel ? COL_CARD_SEL : COL_CARD_BG);
      g.drawRoundRect(bx, by, bw, bh, 4, sel ? COL_SEL_BORDER : COL_CARD_BORDER);
      g.fillRect(bx + 2, by + 4, 3, bh - 8, empty ? COL_TEXT_DIM : typeColor(m.getType()));

      g.setFont();
      g.setTextSize(1);
      g.setTextColor(empty ? COL_TEXT_DIM : (sel ? sdk::Colors::White : COL_TEXT_LIGHT));
      g.setCursor(bx + 8, by + 5);
      g.print(m.getName());

      // PP readout
      char ppBuf[14];
      snprintf(ppBuf, sizeof(ppBuf), "PP %d/%d", m.getPP(), m.getMaxPP());
      uint16_t ppCol = empty ? COL_HP_RED : ((m.getPP() * 4 <= m.getMaxPP()) ? COL_HP_YELLOW : COL_TEXT_SUB);
      g.setTextColor(ppCol);
      g.setCursor(bx + 8, by + 16);
      g.print(ppBuf);

      // Compact power/effect tag on right edge
      char tag[8];
      if (m.getEffect() == MoveEffect::Heal) {
        snprintf(tag, sizeof(tag), "HEAL");
      } else if (m.getEffect() == MoveEffect::BuffDef) {
        snprintf(tag, sizeof(tag), "DEF+");
      } else if (m.getEffect() == MoveEffect::DebuffAtk) {
        snprintf(tag, sizeof(tag), "ATK-");
      } else {
        snprintf(tag, sizeof(tag), "P%d", m.getDamage());
      }
      int tw = (int)strlen(tag) * 6;
      g.setTextColor(COL_TEXT_DIM);
      g.setCursor(bx + bw - tw - 4, by + 16);
      g.print(tag);
    }

    // Right Move Inspector Panel
    int ix = 222;
    int iy = PANEL_Y + 7;
    int iw = 92;
    int ih = 60;
    g.fillRoundRect(ix, iy, iw, ih, 4, COL_CARD_BG);
    g.drawRoundRect(ix, iy, iw, ih, 4, COL_CARD_BORDER);

    if (toastTimer_ > 0.0f) {
      drawWrappedText(g, toastText_, ix + 6, iy + 12, iw - 12, 1, COL_HP_RED, 11);
    } else {
      Move selMove = active.getMove(moveCursor_);
      drawTypePill(g, ix + (iw - 38) / 2, iy + 5, selMove.getType(), false);

      g.setFont();
      g.setTextSize(1);
      char pwrLine[16];
      if (selMove.getEffect() == MoveEffect::Heal) {
        snprintf(pwrLine, sizeof(pwrLine), "HEAL +35%%");
      } else if (selMove.getEffect() == MoveEffect::BuffDef) {
        snprintf(pwrLine, sizeof(pwrLine), "DEF UP +1");
      } else if (selMove.getEffect() == MoveEffect::DebuffAtk) {
        snprintf(pwrLine, sizeof(pwrLine), "FOE ATK-1");
      } else {
        snprintf(pwrLine, sizeof(pwrLine), "POWER: %d", selMove.getDamage());
      }
      int pw = (int)strlen(pwrLine) * 6;
      g.setTextColor(COL_TEXT_LIGHT);
      g.setCursor(ix + (iw - pw) / 2, iy + 21);
      g.print(pwrLine);

      // Live type matchup indicator against current enemy
      const char* matchTxt = "STATUS";
      uint16_t matchCol = sdk::Colors::Cyan;
      if (selMove.getEffect() == MoveEffect::Damage ||
          selMove.getEffect() == MoveEffect::DamageDebuffAtk) {
        float eff = typeEffectiveness(selMove.getType(), enemy_.getType());
        if (eff > 1.1f) {
          matchTxt = "SUPER 1.5x";
          matchCol = COL_HP_GREEN;
        } else if (eff < 0.9f) {
          matchTxt = "WEAK 0.7x";
          matchCol = COL_HP_RED;
        } else {
          matchTxt = "NEUTRAL";
          matchCol = COL_TEXT_SUB;
        }
      }
      int mw = (int)strlen(matchTxt) * 6;
      g.setTextColor(matchCol);
      g.setCursor(ix + (iw - mw) / 2, iy + 34);
      g.print(matchTxt);

      g.setTextColor(COL_TEXT_DIM);
      g.setCursor(ix + 10, iy + 48);
      g.print("[A]Go [B]Bk");
    }
    return;
  }

  if (menu_ == MENU_BAG) {
    // Left 2x2 Item Buttons
    const uint16_t itemColors[4] = {COL_HP_GREEN, sdk::Colors::Cyan, COL_TYPE_WATER, COL_ACT_FIGHT};
    for (int i = 0; i < 4; ++i) {
      int col = i & 1;
      int row = i >> 1;
      int bx = 6 + col * 107;
      int by = PANEL_Y + 7 + row * 32;
      int bw = 103;
      int bh = 28;
      bool sel = (bagCursor_ == i);
      bool empty = (bagCounts_[i] <= 0);

      g.fillRoundRect(bx, by, bw, bh, 4, sel ? COL_CARD_SEL : COL_CARD_BG);
      g.drawRoundRect(bx, by, bw, bh, 4, sel ? COL_SEL_BORDER : COL_CARD_BORDER);
      g.fillRect(bx + 2, by + 4, 3, bh - 8, empty ? COL_TEXT_DIM : itemColors[i]);

      g.setFont();
      g.setTextSize(1);
      g.setTextColor(empty ? COL_TEXT_DIM : sdk::Colors::White);
      g.setCursor(bx + 10, by + 10);
      g.print(itemName(i));

      char cntBuf[8];
      snprintf(cntBuf, sizeof(cntBuf), "x%d", bagCounts_[i]);
      int cw = (int)strlen(cntBuf) * 6;
      g.setTextColor(empty ? COL_HP_RED : COL_HP_YELLOW);
      g.setCursor(bx + bw - cw - 6, by + 10);
      g.print(cntBuf);
    }

    // Right Item Inspector
    int ix = 222;
    int iy = PANEL_Y + 7;
    int iw = 92;
    int ih = 60;
    g.fillRoundRect(ix, iy, iw, ih, 4, COL_CARD_BG);
    g.drawRoundRect(ix, iy, iw, ih, 4, COL_CARD_BORDER);

    if (toastTimer_ > 0.0f) {
      drawWrappedText(g, toastText_, ix + 6, iy + 12, iw - 12, 1, COL_HP_YELLOW, 11);
    } else {
      g.setFont();
      g.setTextSize(1);
      g.setTextColor(COL_SEL_BORDER);
      g.setCursor(ix + 8, iy + 6);
      g.print(itemName(bagCursor_));

      g.setTextColor(COL_TEXT_LIGHT);
      g.setCursor(ix + 8, iy + 20);
      g.print(itemDescLine1(bagCursor_));
      g.setCursor(ix + 8, iy + 31);
      g.print(itemDescLine2(bagCursor_));

      g.setTextColor(COL_TEXT_DIM);
      g.setCursor(ix + 7, iy + 48);
      g.print("[A]Use [B]Bk");
    }
    return;
  }

  if (menu_ == MENU_PARTY) {
    // 3 Party Monster Cards across bottom panel
    for (int i = 0; i < PARTY_SIZE; ++i) {
      const Pokemon& mon = party_[i];
      int cx = 6 + i * 104;
      int cy = PANEL_Y + 6;
      int cw = 100;
      int ch = 53;
      bool sel = (partyCursor_ == i);
      bool isActive = (i == activePartyIdx_);
      bool fainted = mon.isFainted();

      g.fillRoundRect(cx, cy, cw, ch, 4, sel ? COL_CARD_SEL : COL_CARD_BG);
      g.drawRoundRect(cx, cy, cw, ch, 4, sel ? COL_SEL_BORDER : COL_CARD_BORDER);

      g.setFont();
      g.setTextSize(1);
      g.setTextColor(fainted ? COL_TEXT_DIM : sdk::Colors::White);
      // Clip name at 10 chars so type badge never overlaps
      char shortName[12];
      snprintf(shortName, sizeof(shortName), "%.10s", mon.getName());
      g.setCursor(cx + 5, cy + 5);
      g.print(shortName);

      drawTypePill(g, cx + cw - 28, cy + 3, mon.getType(), true);

      // Mini HP bar
      int bx = cx + 5;
      int by = cy + 19;
      int bw = cw - 10;
      g.fillRoundRect(bx, by, bw, 6, 2, COL_HP_TRACK);
      float ratio = (mon.getMaxHealth() > 0)
                        ? ((float)mon.getHealth() / (float)mon.getMaxHealth())
                        : 0.0f;
      int fw = (int)lroundf((float)(bw - 2) * ratio);
      if (fw > 0) {
        g.fillRoundRect(bx + 1, by + 1, fw, 4, 1, hpBarColor(ratio));
      }

      char hpBuf[14];
      snprintf(hpBuf, sizeof(hpBuf), "HP %d/%d", mon.getHealth(), mon.getMaxHealth());
      g.setTextColor(COL_TEXT_SUB);
      g.setCursor(cx + 5, cy + 29);
      g.print(hpBuf);

      // Status footer inside card
      const char* tag = fainted ? "FAINTED" : (isActive ? "ACTIVE" : (sel ? "> SEND IN" : "READY"));
      uint16_t tagCol = fainted ? COL_HP_RED : (isActive ? sdk::Colors::Cyan : (sel ? COL_HP_GREEN : COL_TEXT_DIM));
      g.setTextColor(tagCol);
      g.setCursor(cx + 5, cy + 41);
      g.print(tag);
    }

    // Bottom hint strip
    g.setFont();
    g.setTextSize(1);
    if (toastTimer_ > 0.0f) {
      disp.drawCenteredText(toastText_, PANEL_Y + 63, COL_HP_YELLOW, 1);
    } else if (forcedSwitch_) {
      disp.drawCenteredText("Choose your next monster!  [A] Send In", PANEL_Y + 63, COL_SEL_BORDER, 1);
    } else {
      disp.drawCenteredText("L/R: Select   [A] Switch   [B] Back", PANEL_Y + 63, COL_TEXT_SUB, 1);
    }
    return;
  }

  if (menu_ == MENU_RUN) {
    g.fillRoundRect(16, PANEL_Y + 7, 288, 60, 5, COL_CARD_BG);
    g.drawRoundRect(16, PANEL_Y + 7, 288, 60, 5, COL_CARD_BORDER);
    disp.drawCenteredText("Flee to Starter Select?", PANEL_Y + 15, sdk::Colors::White, 1);

    const char* opts[2] = {"NO (STAY)", "YES (FLEE)"};
    for (int i = 0; i < 2; ++i) {
      int bx = 46 + i * 124;
      int by = PANEL_Y + 34;
      int bw = 104;
      int bh = 24;
      bool sel = (runCursor_ == i);
      g.fillRoundRect(bx, by, bw, bh, 4, sel ? COL_CARD_SEL : COL_PANEL_BG);
      g.drawRoundRect(bx, by, bw, bh, 4, sel ? COL_SEL_BORDER : COL_CARD_BORDER);

      g.setFont();
      g.setTextSize(1);
      int tw = (int)strlen(opts[i]) * 6;
      g.setTextColor(sel ? COL_SEL_BORDER : COL_TEXT_SUB);
      g.setCursor(bx + (bw - tw) / 2, by + 8);
      g.print(opts[i]);
    }
  }
}

void PokemonGame::renderBattle(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  drawBattleBackdrop(disp);

  // Subtle idle breathing bob (0 or 1px)
  int bobP = (((int)(animClock_ * 2.5f)) & 1);
  int bobE = (((int)(animClock_ * 2.5f + 0.5f)) & 1);
  if (eventActive_) {
    bobP = 0;
    bobE = 0;
  }

  // Draw sprites on platforms (player flipped horizontally to face enemy)
  int ex = ENEMY_PAD_X - 28 + (int)enemyOffsetX_;
  int ey = ENEMY_PAD_Y - 46 + (int)enemyOffsetY_ + bobE;
  if (enemyFlashTimer_ > 0.0f) {
    ex += (((int)(enemyFlashTimer_ * 45.0f) & 1) ? 3 : -3);
  }
  drawMonsterSprite(disp, enemy_, ex, ey, false, enemyFlashTimer_, enemyHidden_);

  const Pokemon& active = party_[activePartyIdx_];
  int px = PLAYER_PAD_X - 28 + (int)playerOffsetX_;
  int py = PLAYER_PAD_Y - 46 + (int)playerOffsetY_ + bobP;
  if (playerFlashTimer_ > 0.0f) {
    px += (((int)(playerFlashTimer_ * 45.0f) & 1) ? 3 : -3);
  }
  drawMonsterSprite(disp, active, px, py, true, playerFlashTimer_, playerHidden_);

  // Battle VFX, Capture Ball, and Floating Numbers
  drawBattleVFX(g);
  drawCaptureBall(g);

  // Enemy & Player HUD Cards
  drawHUDCard(disp, 8, 8, 152, 46, enemy_, enemyDispHP_, false);
  drawHUDCard(disp, 160, 110, 152, 48, active, playerDispHP_, true);

  drawFloaters(g);

  // Bottom Command / Dialogue Panel
  drawBottomPanel(disp);
}

void PokemonGame::renderSelect(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  disp.clear(COL_PANEL_BG);

  // Top Header Bar
  g.fillRect(0, 0, 320, 32, rgb(30, 38, 58));
  g.drawFastHLine(0, 32, 320, COL_PANEL_BORDER);
  disp.drawText("MONSTER BATTLER", 12, 7, COL_SEL_BORDER, 2);

  // Type triangle hint on right
  g.setFont();
  g.setTextSize(1);
  g.setTextColor(COL_TYPE_GRASS); g.setCursor(220, 7); g.print("GRS");
  g.setTextColor(COL_TEXT_SUB);   g.print(">");
  g.setTextColor(COL_TYPE_WATER); g.print("WTR");
  g.setTextColor(COL_TEXT_SUB);   g.print(">");
  g.setTextColor(COL_TYPE_FIRE);  g.print("FIR");
  g.setTextColor(COL_TEXT_DIM);
  g.setCursor(220, 19);
  g.print("3-Monster Squad");

  // Tier selector pill bar
  g.fillRoundRect(10, 38, 300, 20, 4, COL_CARD_BG);
  g.drawRoundRect(10, 38, 300, 20, 4, COL_CARD_BORDER);
  g.setTextColor(COL_TEXT_SUB);
  g.setCursor(18, 44);
  g.print("TIER:");
  char tierBuf[28];
  snprintf(tierBuf, sizeof(tierBuf), "< %s >", tierLabel(startTier_));
  g.setTextColor(sdk::Colors::Cyan);
  g.setCursor(56, 44);
  g.print(tierBuf);
  g.setTextColor(COL_TEXT_DIM);
  g.setCursor(214, 44);
  g.print("U/D: Change");

  // 3 Starter Cards side-by-side
  int bounce = (((int)(animClock_ * 4.0f)) & 1) ? -2 : 0;
  for (int i = 0; i < 3; ++i) {
    Pokemon preview = makeMonster(i, startTier_);
    int cx = 8 + i * 103;
    int cy = 64;
    int cw = 98;
    int ch = 148;
    bool sel = (starterCursor_ == i);

    g.fillRoundRect(cx, cy, cw, ch, 6, sel ? COL_CARD_SEL : COL_CARD_BG);
    g.drawRoundRect(cx, cy, cw, ch, 6, sel ? COL_SEL_BORDER : COL_CARD_BORDER);
    if (sel) {
      g.drawRoundRect(cx + 1, cy + 1, cw - 2, ch - 2, 5, COL_SEL_BORDER);
    }

    // Top elemental accent header
    g.fillRoundRect(cx + 3, cy + 3, cw - 6, 18, 4, typeColor(preview.getType()));
    int tw = (int)strlen(elementTypeName(preview.getType())) * 6;
    g.setTextColor(sdk::Colors::White);
    g.setCursor(cx + (cw - tw) / 2, cy + 8);
    g.print(elementTypeName(preview.getType()));

    // Sprite platform + sprite
    int sx = cx + (cw - 56) / 2;
    int sy = cy + 28 + (sel ? bounce : 0);
    drawFilledEllipse(g, cx + cw / 2, cy + 82, 30, 8, rgb(24, 32, 48));
    drawMonsterSprite(disp, preview, sx, sy, false, 0.0f, false);

    // Name & HP
    int nw = (int)strlen(preview.getName()) * 6;
    g.setTextColor(sel ? COL_SEL_BORDER : sdk::Colors::White);
    g.setCursor(cx + (cw - nw) / 2, cy + 98);
    g.print(preview.getName());

    char statBuf[20];
    snprintf(statBuf, sizeof(statBuf), "HP %d  Lv.%d", preview.getMaxHealth(), preview.getLevel());
    int sw = (int)strlen(statBuf) * 6;
    g.setTextColor(COL_TEXT_SUB);
    g.setCursor(cx + (cw - sw) / 2, cy + 112);
    g.print(statBuf);

    // Signature move preview
    Move m0 = preview.getMove(0);
    char mvBuf[18];
    snprintf(mvBuf, sizeof(mvBuf), "%.13s", m0.getName());
    int mw = (int)strlen(mvBuf) * 6;
    g.setTextColor(COL_TEXT_DIM);
    g.setCursor(cx + (cw - mw) / 2, cy + 125);
    g.print(mvBuf);

    if (sel) {
      g.setTextColor(COL_HP_GREEN);
      g.setCursor(cx + 22, cy + 137);
      g.print("[ LEAD ]");
    }
  }

  // Bottom Controls Bar
  g.fillRect(0, 218, 320, 22, rgb(16, 20, 32));
  g.drawFastHLine(0, 218, 320, COL_PANEL_BORDER);
  disp.drawCenteredText("L/R: Pick Lead   U/D: Tier   [A] Start Battle", 225, COL_TEXT_LIGHT, 1);
}

void PokemonGame::renderEvolve(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  disp.clear(COL_PANEL_BG);

  // Celebratory Header
  g.fillRect(0, 0, 320, 40, rgb(32, 48, 76));
  g.drawFastHLine(0, 40, 320, COL_SEL_BORDER);
  disp.drawCenteredText("VICTORY! PARTY EVOLVED!", 12, COL_SEL_BORDER, 2);

  // Spotlight card for evolved lead monster
  const Pokemon& lead = party_[0];
  int cx = 160;
  int cy = 104;
  drawFilledEllipse(g, cx, cy + 28, 48, 12, rgb(44, 62, 92));

  // Animated sparkle stars
  for (int i = 0; i < 6; ++i) {
    float ang = animClock_ * 2.2f + i * 1.0472f;
    int sx = cx + (int)(cosf(ang) * 44.0f);
    int sy = cy + (int)(sinf(ang) * 26.0f);
    g.fillCircle(sx, sy, 2, (i & 1) ? COL_SEL_BORDER : sdk::Colors::White);
  }

  int bob = (((int)(animClock_ * 4.0f)) & 1) ? -2 : 0;
  drawMonsterSprite(disp, lead, cx - 28, cy - 28 + bob, false, 0.0f, false);

  // Squad list showing all 3 evolved forms
  for (int i = 0; i < PARTY_SIZE; ++i) {
    const Pokemon& m = party_[i];
    int bx = 8 + i * 103;
    int by = 148;
    g.fillRoundRect(bx, by, 98, 42, 4, COL_CARD_BG);
    g.drawRoundRect(bx, by, 98, 42, 4, typeColor(m.getType()));

    g.setFont();
    g.setTextSize(1);
    int nw = (int)strlen(m.getName()) * 6;
    g.setTextColor(sdk::Colors::White);
    g.setCursor(bx + (98 - nw) / 2, by + 7);
    g.print(m.getName());

    char info[20];
    snprintf(info, sizeof(info), "Lv.%d  HP %d", m.getLevel(), m.getMaxHealth());
    int iw = (int)strlen(info) * 6;
    g.setTextColor(COL_HP_GREEN);
    g.setCursor(bx + (98 - iw) / 2, by + 23);
    g.print(info);
  }

  disp.drawCenteredText("Squad fully healed! +1 Potion, +1 PokeBall", 198, sdk::Colors::Cyan, 1);

  // Prompt footer
  g.fillRect(0, 216, 320, 24, rgb(16, 20, 32));
  g.drawFastHLine(0, 216, 320, COL_PANEL_BORDER);
  char nextBuf[36];
  snprintf(nextBuf, sizeof(nextBuf), "[A] Start Round %d Battle", roundNum_);
  disp.drawCenteredText(nextBuf, 224, COL_SEL_BORDER, 1);
}

void PokemonGame::renderGameOver(sdk::Console& console) {
  auto& disp = console.display;
  auto& g = disp.gfx();

  disp.clear(COL_PANEL_BG);

  uint16_t accent = playerWon_ ? COL_SEL_BORDER : COL_ACT_FIGHT;
  uint16_t headerBg = playerWon_ ? rgb(46, 44, 24) : rgb(56, 22, 26);

  g.fillRect(0, 0, 320, 44, headerBg);
  g.drawFastHLine(0, 44, 320, accent);

  disp.drawCenteredText(playerWon_ ? "CHAMPION!" : "DEFEATED", 12, accent, 3);

  // Center card with lead monster & battle stats
  g.fillRoundRect(20, 56, 280, 122, 6, COL_CARD_BG);
  g.drawRoundRect(20, 56, 280, 122, 6, accent);

  const Pokemon& lead = party_[0];
  drawFilledEllipse(g, 74, 142, 34, 9, rgb(24, 32, 48));
  drawMonsterSprite(disp, lead, 46, 86, false, 0.0f, false);

  g.setFont();
  g.setTextSize(1);
  g.setTextColor(sdk::Colors::White);
  g.setCursor(128, 68);
  if (playerWon_) {
    g.print(capturedWin_ ? "Wild boss captured!" : "You conquered the arena!");
  } else {
    g.print("Your squad ran out of HP!");
  }

  char stat1[32], stat2[32], stat3[32];
  snprintf(stat1, sizeof(stat1), "Battles Won : %d", winsCount_);
  snprintf(stat2, sizeof(stat2), "Total Turns : %d", turnsCount_);
  snprintf(stat3, sizeof(stat3), "Captures    : %d", capturesCount_);

  g.setTextColor(COL_SEL_BORDER);
  g.setCursor(128, 92);  g.print(stat1);
  g.setTextColor(COL_TEXT_LIGHT);
  g.setCursor(128, 110); g.print(stat2);
  g.setTextColor(sdk::Colors::Cyan);
  g.setCursor(128, 128); g.print(stat3);

  g.setTextColor(COL_TEXT_SUB);
  g.setCursor(128, 152);
  g.print("Lead: ");
  g.setTextColor(sdk::Colors::White);
  g.print(lead.getName());

  // Clean action hints
  g.fillRoundRect(20, 188, 280, 40, 5, rgb(18, 24, 36));
  g.drawRoundRect(20, 188, 280, 40, 5, COL_PANEL_BORDER);
  disp.drawCenteredText(playerWon_ ? "[A] Next Champion Battle" : "[A] Retry Battle",
                        196, COL_HP_GREEN, 1);
  disp.drawCenteredText("[SELECT] Starter Select   [B/HOME] Exit", 212, COL_TEXT_SUB, 1);
}
