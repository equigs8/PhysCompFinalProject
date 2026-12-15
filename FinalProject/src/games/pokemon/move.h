#ifndef MOVE_H
#define MOVE_H

#include <Arduino.h>
#include <stdint.h>
#include <string.h>

enum class ElementType : uint8_t {
  Normal = 0,
  Grass  = 1,
  Water  = 2,
  Fire   = 3
};

enum class MoveEffect : uint8_t {
  Damage = 0,
  Heal,
  BuffDef,
  DebuffAtk,
  DamageDebuffAtk
};

inline const char* elementTypeName(ElementType t) {
  switch (t) {
    case ElementType::Grass:  return "GRASS";
    case ElementType::Water:  return "WATER";
    case ElementType::Fire:   return "FIRE";
    default:                  return "NORM";
  }
}

inline const char* elementTypeShort(ElementType t) {
  switch (t) {
    case ElementType::Grass:  return "GRS";
    case ElementType::Water:  return "WTR";
    case ElementType::Fire:   return "FIR";
    default:                  return "NRM";
  }
}

inline float typeEffectiveness(ElementType atk, ElementType def) {
  if (atk == ElementType::Grass) {
    if (def == ElementType::Water) return 1.5f;
    if (def == ElementType::Fire)  return 0.67f;
  } else if (atk == ElementType::Water) {
    if (def == ElementType::Fire)  return 1.5f;
    if (def == ElementType::Grass) return 0.67f;
  } else if (atk == ElementType::Fire) {
    if (def == ElementType::Grass) return 1.5f;
    if (def == ElementType::Water) return 0.67f;
  }
  return 1.0f;
}

// A base class for pokemon moves (backward-compatible with asset header 3-arg constructor)
class Move {
private:
  int _damage;        // Negative heals user, 0 triggers status effect
  const char* _name;
  int _pp;            // Current remaining PP
  int _maxPP;         // Maximum PP
  ElementType _type;
  MoveEffect _effect;

  static ElementType inferType(const char* name) {
    if (!name) return ElementType::Normal;
    if (strcmp(name, "VineWhip") == 0 || strcmp(name, "RazorLeaf") == 0 ||
        strcmp(name, "LeafBlade") == 0 || strcmp(name, "SolarBeam") == 0 ||
        strcmp(name, "BugBite") == 0 || strcmp(name, "X-Scissor") == 0) {
      return ElementType::Grass;
    }
    if (strcmp(name, "Bubble") == 0 || strcmp(name, "WaterGun") == 0 ||
        strcmp(name, "AquaJet") == 0 || strcmp(name, "HydroPump") == 0 ||
        strcmp(name, "Tsunami") == 0) {
      return ElementType::Water;
    }
    if (strcmp(name, "Ember") == 0 || strcmp(name, "FlameWheel") == 0 ||
        strcmp(name, "FoxFire") == 0 || strcmp(name, "Inferno") == 0 ||
        strcmp(name, "Hex") == 0 || strcmp(name, "ShadowBall") == 0 ||
        strcmp(name, "NightShade") == 0 || strcmp(name, "SpiritBomb") == 0 ||
        strcmp(name, "ConfuseRay") == 0) {
      return ElementType::Fire;
    }
    return ElementType::Normal;
  }

  static MoveEffect inferEffect(int damage, const char* name) {
    if (damage < 0) return MoveEffect::Heal;
    if (name) {
      if (strcmp(name, "Harden") == 0)     return MoveEffect::BuffDef;
      if (strcmp(name, "Charm") == 0)      return MoveEffect::DebuffAtk;
      if (strcmp(name, "ConfuseRay") == 0) return MoveEffect::DamageDebuffAtk;
    }
    return (damage == 0) ? MoveEffect::BuffDef : MoveEffect::Damage;
  }

public:
  Move()
      : _damage(0),
        _name("None"),
        _pp(0),
        _maxPP(0),
        _type(ElementType::Normal),
        _effect(MoveEffect::Damage) {}

  Move(int damage, const char* name, int pp)
      : _damage(damage),
        _name(name ? name : "None"),
        _pp(pp),
        _maxPP(pp),
        _type(inferType(name)),
        _effect(inferEffect(damage, name)) {}

  Move(int damage, const char* name, int pp, ElementType type, MoveEffect effect)
      : _damage(damage),
        _name(name ? name : "None"),
        _pp(pp),
        _maxPP(pp),
        _type(type),
        _effect(effect) {}

  int getDamage() const { return _damage; }
  const char* getName() const { return _name; }
  int getPP() const { return _pp; }
  int getMaxPP() const { return _maxPP; }
  ElementType getType() const { return _type; }
  MoveEffect getEffect() const { return _effect; }

  bool hasPP() const { return _pp > 0; }

  bool usePP() {
    if (_pp <= 0) return false;
    --_pp;
    return true;
  }

  void restorePP(int amount) {
    if (amount <= 0) return;
    _pp += amount;
    if (_pp > _maxPP) _pp = _maxPP;
  }

  void resetPP() { _pp = _maxPP; }
};

#endif // MOVE_H
