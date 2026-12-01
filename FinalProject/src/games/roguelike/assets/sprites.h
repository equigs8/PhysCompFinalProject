#pragma once

#include <Arduino.h>
#include "../../../sdk/Sprite.h"

namespace rogue_spr {

constexpr uint16_t _ = 0xF81F; // Transparent key (magenta)
constexpr uint16_t K = 0x0841; // Crisp dark outline
constexpr uint16_t W = 0xFFFF; // Pure white highlight
constexpr uint16_t S = 0xCE79; // Bright steel
constexpr uint16_t P = 0x7BEF; // Mid steel/bone shadow
constexpr uint16_t D = 0x39E7; // Dark iron/slate
constexpr uint16_t B = 0x2D7F; // Hero tunic blue
constexpr uint16_t C = 0x1A52; // Dark blue shade
constexpr uint16_t F = 0xFDE8; // Warm skin / bone light
constexpr uint16_t G = 0xFEA0; // Gold
constexpr uint16_t Y = 0xFFE0; // Bright yellow
constexpr uint16_t O = 0xE3A0; // Amber / bronze
constexpr uint16_t N = 0x8240; // Wood brown
constexpr uint16_t R = 0xF144; // Bright crimson
constexpr uint16_t M = 0x9042; // Dark red
constexpr uint16_t E = 0x2EA6; // Slime/Goblin bright green
constexpr uint16_t H = 0x1C64; // Dark green
constexpr uint16_t V = 0x91DF; // Purple / bat / boss cape
constexpr uint16_t U = 0x50D0; // Deep purple
constexpr uint16_t Q = 0x3F3F; // Cyan arcane glow

// 1. HERO KNIGHT (16x16, facing right; flipX for left)
static const uint16_t HERO_BITS[256] PROGMEM = {
  _,_,_,_,_,K,K,K,K,_,_,_,_,_,_,_,
  _,_,_,_,K,R,R,R,K,_,_,_,_,_,W,_,
  _,_,_,K,S,S,W,S,S,K,_,_,_,W,S,_,
  _,_,_,K,S,K,K,K,S,K,_,_,_,S,P,_,
  _,_,_,K,S,K,W,K,S,K,_,_,K,S,_,_,
  _,_,_,_,K,S,S,S,K,_,_,_,K,G,_,_,
  _,_,_,K,B,B,G,B,B,K,_,K,G,K,_,_,
  _,_,K,B,B,B,G,B,B,B,K,G,N,_,_,_,
  _,_,K,C,B,B,G,B,B,C,K,K,_,_,_,_,
  _,_,K,K,C,B,B,B,C,K,_,_,_,_,_,_,
  _,_,_,_,K,G,Y,G,K,_,_,_,_,_,_,_,
  _,_,_,_,K,C,C,C,K,_,_,_,_,_,_,_,
  _,_,_,_,K,C,K,C,K,_,_,_,_,_,_,_,
  _,_,_,_,K,D,K,D,K,_,_,_,_,_,_,_,
  _,_,_,K,D,D,K,D,D,K,_,_,_,_,_,_,
  _,_,_,K,K,K,_,K,K,K,_,_,_,_,_,_,
};

// 2. SLIME (16x16)
static const uint16_t SLIME_BITS[256] PROGMEM = {
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,K,K,K,K,K,K,_,_,_,_,_,
  _,_,_,_,K,E,E,E,E,E,E,K,_,_,_,_,
  _,_,_,K,E,W,W,E,E,E,E,E,K,_,_,_,
  _,_,K,E,W,E,E,E,E,E,E,E,E,K,_,_,
  _,_,K,E,E,K,K,E,E,K,K,E,E,K,_,_,
  _,K,E,E,E,K,W,E,E,K,W,E,E,E,K,_,
  _,K,E,E,E,E,E,E,E,E,E,E,E,H,K,_,
  _,K,E,E,E,E,H,H,H,H,E,E,H,H,K,_,
  _,K,H,E,E,E,E,E,E,E,E,H,H,H,K,_,
  _,K,H,H,H,H,H,H,H,H,H,H,H,H,K,_,
  _,_,K,K,K,K,K,K,K,K,K,K,K,K,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
};

// 3. CAVE BAT (16x16)
static const uint16_t BAT_BITS[256] PROGMEM = {
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,K,_,_,_,_,K,_,_,K,_,_,_,_,K,_,
  K,V,K,_,_,K,V,K,K,V,K,_,_,K,V,K,
  K,V,V,K,_,K,V,V,V,V,K,_,K,V,V,K,
  K,U,V,V,K,V,R,V,V,R,V,K,V,V,U,K,
  _,K,U,V,V,V,V,V,V,V,V,V,V,U,K,_,
  _,K,U,U,V,V,W,V,V,W,V,V,U,U,K,_,
  _,_,K,U,K,U,V,V,V,V,U,K,U,K,_,_,
  _,_,_,K,_,K,U,U,U,U,K,_,K,_,_,_,
  _,_,_,_,_,_,K,U,U,K,_,_,_,_,_,_,
  _,_,_,_,_,_,K,_,K,K,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
};

// 4. SKELETON (16x16)
static const uint16_t SKELETON_BITS[256] PROGMEM = {
  _,_,_,_,_,K,K,K,K,K,_,_,_,_,_,_,
  _,_,_,_,K,W,W,W,W,W,K,_,_,_,_,_,
  _,_,_,_,K,W,F,F,F,W,K,_,_,_,_,_,
  _,_,_,_,K,K,R,F,R,K,K,_,_,_,_,_,
  _,_,_,_,K,F,F,K,F,F,K,_,_,_,_,_,
  _,_,_,_,_,K,W,K,W,K,_,_,_,_,_,_,
  _,_,_,_,K,K,F,F,F,K,K,_,_,_,S,_,
  _,_,_,K,P,K,W,W,W,K,P,K,_,S,W,_,
  _,_,_,K,P,K,K,F,K,K,P,K,S,P,_,_,
  _,_,_,_,K,_,K,W,K,_,K,N,K,_,_,_,
  _,_,_,_,_,_,K,P,K,_,_,_,_,_,_,_,
  _,_,_,_,_,K,F,K,F,K,_,_,_,_,_,_,
  _,_,_,_,_,K,P,_,P,K,_,_,_,_,_,_,
  _,_,_,_,_,K,F,_,F,K,_,_,_,_,_,_,
  _,_,_,_,K,P,P,_,P,P,K,_,_,_,_,_,
  _,_,_,_,K,K,K,_,K,K,K,_,_,_,_,_,
};

// 5. GOBLIN RAIDER (16x16)
static const uint16_t GOBLIN_BITS[256] PROGMEM = {
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,K,K,K,K,K,_,_,_,_,_,_,
  _,K,K,_,K,E,E,E,E,E,K,_,K,K,_,_,
  _,K,E,K,E,E,E,E,E,E,E,K,E,K,_,_,
  _,_,K,E,E,Y,K,E,K,Y,E,E,K,_,_,_,
  _,_,_,K,E,E,E,H,E,E,E,K,_,_,_,_,
  _,_,_,_,K,H,W,K,W,H,K,_,_,_,W,_,
  _,_,_,K,N,N,O,O,O,N,N,K,_,S,S,_,
  _,_,K,E,N,N,N,O,N,N,N,E,K,P,_,_,
  _,_,K,E,K,N,N,N,N,N,K,E,K,_,_,_,
  _,_,_,K,_,K,O,G,O,K,_,K,_,_,_,_,
  _,_,_,_,_,K,N,K,N,K,_,_,_,_,_,_,
  _,_,_,_,_,K,H,K,H,K,_,_,_,_,_,_,
  _,_,_,_,K,N,N,_,N,N,K,_,_,_,_,_,
  _,_,_,_,K,K,K,_,K,K,K,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
};

// 6. CRYPT LORD BOSS (16x16, Crowned Lich/Demon)
static const uint16_t BOSS_BITS[256] PROGMEM = {
  _,_,_,K,_,_,K,K,K,_,_,K,_,_,_,_,
  _,_,_,K,G,K,G,Y,G,K,G,K,_,_,_,_,
  _,_,_,K,G,G,G,R,G,G,G,K,_,_,_,_,
  _,_,_,K,U,V,V,V,V,V,U,K,_,_,_,_,
  _,_,K,U,K,Y,R,V,R,Y,K,U,K,_,_,_,
  _,_,K,U,V,V,V,K,V,V,V,U,K,_,_,_,
  _,_,_,K,U,W,K,W,K,W,U,K,_,_,R,_,
  _,K,K,R,K,U,V,V,V,U,K,R,K,R,Y,_,
  K,R,M,R,R,K,G,Y,G,K,R,R,M,R,K,_,
  K,M,M,R,V,V,V,G,V,V,V,R,M,K,_,_,
  K,M,K,U,V,V,V,G,V,V,V,U,K,_,_,_,
  _,K,_,K,U,U,V,V,V,U,U,K,_,_,_,_,
  _,_,_,K,U,U,K,U,K,U,U,K,_,_,_,_,
  _,_,K,M,M,K,_,_,_,K,M,M,K,_,_,_,
  _,_,K,K,K,_,_,_,_,_,K,K,K,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
};

// 7. HEALTH POTION (16x16)
static const uint16_t POTION_BITS[256] PROGMEM = {
  _,_,_,_,_,_,K,K,K,K,_,_,_,_,_,_,
  _,_,_,_,_,_,K,O,O,K,_,_,_,_,_,_,
  _,_,_,_,_,_,K,S,S,K,_,_,_,_,_,_,
  _,_,_,_,_,K,S,W,S,S,K,_,_,_,_,_,
  _,_,_,_,_,_,K,R,R,K,_,_,_,_,_,_,
  _,_,_,_,_,K,R,R,R,R,K,_,_,_,_,_,
  _,_,_,_,K,R,W,R,R,R,R,K,_,_,_,_,
  _,_,_,K,R,W,W,R,R,R,M,R,K,_,_,_,
  _,_,_,K,R,W,R,R,R,R,M,M,K,_,_,_,
  _,_,_,K,R,R,R,R,R,M,M,M,K,_,_,_,
  _,_,_,K,R,R,R,R,M,M,M,M,K,_,_,_,
  _,_,_,_,K,M,M,M,M,M,M,K,_,_,_,_,
  _,_,_,_,_,K,K,K,K,K,K,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
};

// 8. NOVA SCROLL (16x16)
static const uint16_t SCROLL_BITS[256] PROGMEM = {
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,K,K,K,K,K,K,K,K,_,_,_,_,
  _,_,_,K,O,G,G,G,G,G,G,O,K,_,_,_,
  _,_,_,K,K,F,F,F,F,F,F,K,K,_,_,_,
  _,_,_,_,K,F,F,Q,Q,F,F,K,_,_,_,_,
  _,_,_,_,K,F,Q,W,W,Q,F,K,_,_,_,_,
  _,_,_,_,K,F,Q,Q,Q,Q,F,K,_,_,_,_,
  _,_,_,_,K,F,F,Q,Q,F,F,K,_,_,_,_,
  _,_,_,_,K,F,Q,F,F,Q,F,K,_,_,_,_,
  _,_,_,_,K,F,F,F,F,F,F,K,_,_,_,_,
  _,_,_,K,K,F,F,F,F,F,F,K,K,_,_,_,
  _,_,_,K,O,G,G,G,G,G,G,O,K,_,_,_,
  _,_,_,_,K,K,K,K,K,K,K,K,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
};

// 9. TREASURE CHEST CLOSED (16x16)
static const uint16_t CHEST_BITS[256] PROGMEM = {
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,K,K,K,K,K,K,K,K,K,K,K,K,_,_,
  _,K,G,O,O,O,O,O,O,O,O,O,O,G,K,_,
  _,K,O,N,N,N,N,N,N,N,N,N,N,O,K,_,
  _,K,O,N,N,N,N,N,N,N,N,N,N,O,K,_,
  _,K,G,G,G,G,G,Y,Y,G,G,G,G,G,K,_,
  _,K,K,K,K,K,K,Y,Y,K,K,K,K,K,K,_,
  _,K,O,N,N,N,K,G,G,K,N,N,N,O,K,_,
  _,K,O,N,N,N,N,K,K,N,N,N,N,O,K,_,
  _,K,O,N,N,N,N,N,N,N,N,N,N,O,K,_,
  _,K,G,O,O,O,O,O,O,O,O,O,O,G,K,_,
  _,_,K,K,K,K,K,K,K,K,K,K,K,K,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
};

// 10. GOLD PILE (16x16)
static const uint16_t GOLD_BITS[256] PROGMEM = {
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,K,K,K,K,_,_,_,_,_,_,
  _,_,_,_,_,K,Y,Y,G,G,K,_,_,_,_,_,
  _,_,_,_,K,Y,W,Y,G,G,O,K,_,_,_,_,
  _,_,_,K,K,G,Y,G,O,O,K,K,K,_,_,_,
  _,_,K,Y,Y,G,K,K,K,Y,Y,G,G,K,_,_,
  _,K,Y,W,G,G,Y,Y,G,Y,W,G,O,O,K,_,
  _,K,G,G,O,O,G,G,O,G,G,O,O,O,K,_,
  _,_,K,K,K,K,K,K,K,K,K,K,K,K,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
};

// 11. WEAPON UPGRADE (16x16)
static const uint16_t SWORD_BITS[256] PROGMEM = {
  _,_,_,_,_,_,_,_,_,_,_,_,_,K,K,_,
  _,_,_,_,_,_,_,_,_,_,_,_,K,W,K,_,
  _,_,_,_,_,_,_,_,_,_,_,K,W,S,K,_,
  _,_,_,_,_,_,_,_,_,_,K,W,S,P,K,_,
  _,_,_,_,_,_,_,_,_,K,W,S,P,K,_,_,
  _,_,_,_,_,_,_,_,K,W,S,P,K,_,_,_,
  _,_,_,_,_,_,_,K,W,S,P,K,_,_,_,_,
  _,_,_,_,_,K,K,W,S,P,K,_,_,_,_,_,
  _,_,_,_,K,G,Y,S,P,K,_,_,_,_,_,_,
  _,_,_,_,K,G,G,G,K,_,_,_,_,_,_,_,
  _,_,_,K,N,K,G,Y,K,_,_,_,_,_,_,_,
  _,_,K,N,N,K,K,K,_,_,_,_,_,_,_,_,
  _,K,G,N,K,_,_,_,_,_,_,_,_,_,_,_,
  _,K,Y,G,K,_,_,_,_,_,_,_,_,_,_,_,
  _,_,K,K,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
};

// 12. ARMOR / SHIELD UPGRADE (16x16)
static const uint16_t SHIELD_BITS[256] PROGMEM = {
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,K,K,K,K,K,K,K,K,K,K,_,_,_,
  _,_,K,G,G,G,G,G,G,G,G,G,G,K,_,_,
  _,_,K,G,B,B,B,B,C,C,C,C,G,K,_,_,
  _,_,K,G,B,W,B,B,C,C,C,C,G,K,_,_,
  _,_,K,G,B,B,G,G,G,G,C,C,G,K,_,_,
  _,_,K,G,B,B,G,Y,Y,G,C,C,G,K,_,_,
  _,_,K,G,B,B,G,G,G,G,C,C,G,K,_,_,
  _,_,_,K,G,B,B,B,C,C,C,G,K,_,_,_,
  _,_,_,K,G,B,B,B,C,C,C,G,K,_,_,_,
  _,_,_,_,K,G,B,B,C,C,G,K,_,_,_,_,
  _,_,_,_,_,K,G,B,C,G,K,_,_,_,_,_,
  _,_,_,_,_,_,K,G,G,K,_,_,_,_,_,_,
  _,_,_,_,_,_,_,K,K,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
  _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
};

inline sdk::Sprite makeSprite(const uint16_t* data) {
  return sdk::Sprite{data, 16, 16, 0xF81F, true};
}

} // namespace rogue_spr
