#ifndef POKEMON_H
#define POKEMON_H

#include <Arduino.h>
#include <string.h>
#include "move.h"

class Pokemon {
private:
  const char* _name;
  int _health;
  int _maxHealth;
  int _level;
  Move _moveSet[4];

  const uint16_t* _sprite;
  int _spriteWidth;
  int _spriteHeight;

  ElementType _type;
  int _speciesId;
  int _atkStage; // -3 to +3
  int _defStage; // -3 to +3

  static ElementType inferSpeciesType(const char* name) {
    if (!name) return ElementType::Normal;
    if (strcmp(name, "Leafle") == 0 || strcmp(name, "Mantiscythe") == 0 ||
        strcmp(name, "Katanid") == 0) {
      return ElementType::Grass;
    }
    if (strcmp(name, "Finpup") == 0 || strcmp(name, "Hammerfat") == 0 ||
        strcmp(name, "Anchorjaw") == 0) {
      return ElementType::Water;
    }
    if (strcmp(name, "Kitflare") == 0 || strcmp(name, "Spiritail") == 0 ||
        strcmp(name, "Omenmask") == 0) {
      return ElementType::Fire;
    }
    return ElementType::Normal;
  }

public:
  Pokemon()
      : _name("None"),
        _health(0),
        _maxHealth(1),
        _level(1),
        _sprite(nullptr),
        _spriteWidth(0),
        _spriteHeight(0),
        _type(ElementType::Normal),
        _speciesId(-1),
        _atkStage(0),
        _defStage(0) {}

  Pokemon(const char* name, int maxHealth, int level, Move moves[],
          const uint16_t* sprite, int spriteWidth, int spriteHeight)
      : _name(name ? name : "None"),
        _health(maxHealth > 0 ? maxHealth : 1),
        _maxHealth(maxHealth > 0 ? maxHealth : 1),
        _level(level > 0 ? level : 1),
        _sprite(sprite),
        _spriteWidth(spriteWidth),
        _spriteHeight(spriteHeight),
        _type(inferSpeciesType(name)),
        _speciesId(-1),
        _atkStage(0),
        _defStage(0) {
    for (int i = 0; i < 4; i++) {
      _moveSet[i] = moves[i];
    }
  }

  const char* getName() const { return _name; }
  char* getNonConstName() const { return const_cast<char*>(_name); }

  const uint16_t* getSprite() const { return _sprite; }
  int getSpriteWidth() const { return _spriteWidth; }
  int getSpriteHeight() const { return _spriteHeight; }

  int getHealth() const { return _health; }
  int getMaxHealth() const { return _maxHealth; }
  int getLevel() const { return _level; }
  bool isFainted() const { return _health <= 0; }

  ElementType getType() const { return _type; }
  void setType(ElementType type) { _type = type; }

  int getSpeciesId() const { return _speciesId; }
  void setSpeciesId(int id) { _speciesId = id; }

  int getAtkStage() const { return _atkStage; }
  int getDefStage() const { return _defStage; }

  void resetStages() {
    _atkStage = 0;
    _defStage = 0;
  }

  bool modifyAtkStage(int delta) {
    int prev = _atkStage;
    _atkStage += delta;
    if (_atkStage > 3) _atkStage = 3;
    if (_atkStage < -3) _atkStage = -3;
    return _atkStage != prev;
  }

  bool modifyDefStage(int delta) {
    int prev = _defStage;
    _defStage += delta;
    if (_defStage > 3) _defStage = 3;
    if (_defStage < -3) _defStage = -3;
    return _defStage != prev;
  }

  float getAtkMultiplier() const {
    return (_atkStage >= 0) ? (1.0f + 0.20f * _atkStage)
                            : (1.0f / (1.0f - 0.25f * _atkStage));
  }

  float getDefMultiplier() const {
    return (_defStage >= 0) ? (1.0f + 0.22f * _defStage)
                            : (1.0f / (1.0f - 0.25f * _defStage));
  }

  void takeDamage(int damage) {
    if (damage < 0) damage = 0;
    _health -= damage;
    if (_health < 0) _health = 0;
  }

  void heal(int amount) {
    if (amount <= 0) return;
    _health += amount;
    if (_health > _maxHealth) _health = _maxHealth;
  }

  void fullRestore() {
    _health = _maxHealth;
    resetStages();
    for (int i = 0; i < 4; i++) {
      _moveSet[i].resetPP();
    }
  }

  void restoreAllPP(int amount) {
    for (int i = 0; i < 4; i++) {
      _moveSet[i].restorePP(amount);
    }
  }

  bool hasAnyPP() const {
    for (int i = 0; i < 4; i++) {
      if (_moveSet[i].hasPP()) return true;
    }
    return false;
  }

  Move getMove(int index) const {
    if (index >= 0 && index < 4) {
      return _moveSet[index];
    }
    return Move();
  }

  Move& getMoveRef(int index) {
    if (index < 0 || index >= 4) index = 0;
    return _moveSet[index];
  }

  Move getMoveByName(const char* name) const {
    if (!name) return Move(0, "None", 0);
    for (int i = 0; i < 4; i++) {
      if (strcmp(_moveSet[i].getName(), name) == 0) {
        return _moveSet[i];
      }
    }
    return Move(0, "None", 0);
  }
};

#endif // POKEMON_H
