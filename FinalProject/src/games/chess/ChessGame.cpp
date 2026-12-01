#include "ChessGame.h"
#include "../../sdk/BoardConfig.h"
#include "assets/icon.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Chess piece sprites (26x26 RGB565 PROGMEM, 0x0000 transparent key)
#include "assets/White_King.h"
#include "assets/White_Queen.h"
#include "assets/White_Rook.h"
#include "assets/White_Bishop.h"
#include "assets/White_Knight.h"
#include "assets/White_Pawn.h"
#include "assets/Black_King.h"
#include "assets/Black_Queen.h"
#include "assets/Black_Rook.h"
#include "assets/Black_Bishop.h"
#include "assets/Black_Knight.h"
#include "assets/Black_Pawn.h"

namespace {

// ==============================================================================
// COLOR PALETTE & LAYOUT CONSTANTS (320x240 Landscape)
// ==============================================================================

constexpr uint16_t COL_BG_DARK      = sdk::Colors::rgb(14, 18, 28);
constexpr uint16_t COL_PANEL_BG     = sdk::Colors::PanelBg;
constexpr uint16_t COL_PANEL_SEL    = sdk::Colors::rgb(30, 42, 62);
constexpr uint16_t COL_PANEL_BORDER = sdk::Colors::PanelLine;
constexpr uint16_t COL_WHITE        = sdk::Colors::White;
constexpr uint16_t COL_BLACK        = sdk::Colors::Black;
constexpr uint16_t COL_LIGHT_GRAY   = sdk::Colors::LightGray;
constexpr uint16_t COL_MID_GRAY     = sdk::Colors::MidGray;
constexpr uint16_t COL_GOLD         = sdk::Colors::rgb(245, 200, 75);
constexpr uint16_t COL_RED          = sdk::Colors::rgb(225, 62, 62);
constexpr uint16_t COL_GREEN        = sdk::Colors::rgb(52, 220, 108);
constexpr uint16_t COL_BLUE         = sdk::Colors::rgb(78, 160, 248);

constexpr uint16_t COL_SQ_LIGHT     = sdk::Colors::rgb(235, 224, 200);
constexpr uint16_t COL_SQ_DARK      = sdk::Colors::rgb(104, 134, 166);
constexpr uint16_t COL_SQ_LAST_LT   = sdk::Colors::rgb(236, 222, 132);
constexpr uint16_t COL_SQ_LAST_DK   = sdk::Colors::rgb(168, 162, 90);
constexpr uint16_t COL_SQ_CHECK     = sdk::Colors::rgb(212, 56, 56);
constexpr uint16_t COL_CURSOR       = sdk::Colors::Yellow;
constexpr uint16_t COL_DOT_FILL     = sdk::Colors::rgb(46, 198, 96);
constexpr uint16_t COL_DOT_RING     = sdk::Colors::rgb(20, 48, 32);

// Board geometry: 8 x 28px = 224x224 on the left, 76px HUD panel on the right
constexpr int SQUARE_SIZE = 28;
constexpr int PIECE_SIZE  = 26;
constexpr int BOARD_X     = 12;
constexpr int BOARD_Y     = 4;
constexpr int BOARD_DIM   = SQUARE_SIZE * 8; // 224

constexpr int HUD_X       = 240;
constexpr int HUD_W       = 76;

// Piece encoding: >0 White, <0 Black
// 1=Pawn, 2=Bishop, 3=Knight, 4=Rook, 5=Queen, 6=King
constexpr int8_t INITIAL_CELLS[8][8] = {
  {-4, -3, -2, -5, -6, -2, -3, -4},
  {-1, -1, -1, -1, -1, -1, -1, -1},
  { 0,  0,  0,  0,  0,  0,  0,  0},
  { 0,  0,  0,  0,  0,  0,  0,  0},
  { 0,  0,  0,  0,  0,  0,  0,  0},
  { 0,  0,  0,  0,  0,  0,  0,  0},
  { 1,  1,  1,  1,  1,  1,  1,  1},
  { 4,  3,  2,  5,  6,  2,  3,  4}
};

constexpr uint8_t CASTLE_WK = 0x01;
constexpr uint8_t CASTLE_WQ = 0x02;
constexpr uint8_t CASTLE_BK = 0x04;
constexpr uint8_t CASTLE_BQ = 0x08;
constexpr uint8_t CASTLE_ALL = CASTLE_WK | CASTLE_WQ | CASTLE_BK | CASTLE_BQ;

struct BoardState {
  int8_t cells[8][8];
  uint8_t castlingMask;
  int8_t enPassantSq; // -1 if none, else 0..63
};

struct MoveInfo {
  bool captured;
  bool wasEnPassant;
  int8_t epCapturedSq;
  bool wasCastle;
  int8_t rookFromSq;
  int8_t rookToSq;
  bool promoted;
};

enum GameMode : uint8_t {
  MODE_CPU = 0,
  MODE_LOCAL_2P = 1,
  MODE_WIRED = 2,
  MODE_WIRELESS = 3
};

enum GamePhase : uint8_t {
  PHASE_MODE_SELECT = 0,
  PHASE_SIDE_SELECT,
  PHASE_PLAYING,
  PHASE_PROMOTING,
  PHASE_GAME_OVER
};

enum GameOutcome : uint8_t {
  OUTCOME_ONGOING = 0,
  OUTCOME_CHECKMATE_WHITE_WINS,
  OUTCOME_CHECKMATE_BLACK_WINS,
  OUTCOME_STALEMATE,
  OUTCOME_INSUFFICIENT_MAT
};

struct ChessMessage {
  uint8_t header;    // 'M'
  uint8_t magic;     // 0x5A
  uint8_t fromIdx;   // 0..63
  uint8_t toIdx;     // 0..63
  uint8_t promoType; // 2..5 (5 = Queen)
};

// ==============================================================================
// RUNTIME STATE
// ==============================================================================

sdk::Console* gConsole = nullptr;
Adafruit_ILI9341* gTft = nullptr;
volatile bool gGameActive = false;

GameMode gameMode = MODE_CPU;
GamePhase phase = PHASE_MODE_SELECT;
GameOutcome gameOutcome = OUTCOME_ONGOING;

int modeMenuSel = 0;
int sideMenuSel = 0; // 0 = White, 1 = Black
bool playingAsWhite = true;
bool boardFlipped = false;

BoardState boardState = {};
int turnNumber = 0; // Even = White, Odd = Black

int cursorRow = 6;
int cursorCol = 4;
int selectedSq = -1;
bool legalMoveCache[64] = {};

int lastMoveFrom = -1;
int lastMoveTo = -1;
int checkedKingSq = -1;

// Pawn promotion modal state
int promoFromSq = -1;
int promoToSq = -1;
int promoChoiceIdx = 0;
constexpr int PROMO_TYPES[4] = {5, 4, 2, 3}; // Queen, Rook, Bishop, Knight
constexpr const char* PROMO_LABELS[4] = {"Q", "R", "B", "N"};

// Brief status toast inside HUD
char hudToast[16] = "";
uint16_t hudToastColor = COL_GOLD;
unsigned long hudToastUntilMs = 0;

// CPU turn delay (non-blocking)
bool cpuMovePending = false;
unsigned long cpuThinkStartMs = 0;
constexpr unsigned long CPU_DELAY_MS = 320;

// Wireless / ESP-NOW state
bool espNowInitialized = false;
uint8_t broadcastAddress[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
ChessMessage txMessage = {};
ChessMessage rxWirelessMsg = {};
volatile bool wirelessMoveReady = false;

// Menu definitions
constexpr int NUM_MODES = 4;
const char* MODE_TITLES[NUM_MODES]    = {"vs CPU", "Pass & Play", "Wired", "Wireless"};
const char* MODE_SUBTITLES[NUM_MODES] = {"Solo AI", "2P Local", "Serial", "ESP-NOW"};
const char* MODE_TAGS[NUM_MODES]      = {"CPU", "2P", "WIRE", "WIFI"};

// ==============================================================================
// SPRITE & NAMING HELPERS
// ==============================================================================

const uint16_t* getPieceSpriteData(int piece) {
  if (piece > 0) {
    switch (piece) {
      case 1: return whitePawnSprite;
      case 2: return whiteBishopSprite;
      case 3: return whiteKnightSprite;
      case 4: return whiteRookSprite;
      case 5: return whiteQueenSprite;
      case 6: return whiteKingSprite;
      default: return nullptr;
    }
  } else if (piece < 0) {
    switch (-piece) {
      case 1: return blackPawnSprite;
      case 2: return blackBishopSprite;
      case 3: return blackKnightSprite;
      case 4: return blackRookSprite;
      case 5: return blackQueenSprite;
      case 6: return blackKingSprite;
      default: return nullptr;
    }
  }
  return nullptr;
}

void drawPieceSprite(int x, int y, int piece) {
  const uint16_t* data = getPieceSpriteData(piece);
  if (!data || !gConsole) return;
  sdk::Sprite spr = {data, PIECE_SIZE, PIECE_SIZE, 0x0000, true};
  gConsole->display.drawSprite(spr, x, y, 1);
}

const char* getPieceShortName(int piece) {
  if (piece == 0) return "Empty";
  bool isWhite = (piece > 0);
  switch (abs(piece)) {
    case 1: return isWhite ? "W Pawn"   : "B Pawn";
    case 2: return isWhite ? "W Bishop" : "B Bishop";
    case 3: return isWhite ? "W Knight" : "B Knight";
    case 4: return isWhite ? "W Rook"   : "B Rook";
    case 5: return isWhite ? "W Queen"  : "B Queen";
    case 6: return isWhite ? "W King"   : "B King";
    default: return "";
  }
}

void formatSquareName(int sqIdx, char out[3]) {
  int r = sqIdx / 8;
  int c = sqIdx % 8;
  out[0] = static_cast<char>('a' + c);
  out[1] = static_cast<char>('8' - r);
  out[2] = '\0';
}

inline int cursorIndex() {
  return cursorRow * 8 + cursorCol;
}

inline int currentTurnColor() {
  return (turnNumber % 2 == 0) ? 1 : -1;
}

bool isLocalPlayersTurn() {
  if (gameMode == MODE_LOCAL_2P) return true;
  bool whiteTurn = (turnNumber % 2 == 0);
  return (whiteTurn == playingAsWhite);
}

// ==============================================================================
// CHESS RULES ENGINE (PURE ON BoardState)
// ==============================================================================

inline bool inBounds(int r, int c) {
  return r >= 0 && r < 8 && c >= 0 && c < 8;
}

int findKingSquare(const BoardState& st, int color) {
  int8_t kingVal = (color > 0) ? 6 : -6;
  for (int r = 0; r < 8; ++r) {
    for (int c = 0; c < 8; ++c) {
      if (st.cells[r][c] == kingVal) return r * 8 + c;
    }
  }
  return -1;
}

// Checks whether targetIdx is attacked by (-defenderColor), regardless of occupancy
bool isSquareAttacked(const BoardState& st, int targetIdx, int defenderColor) {
  int tr = targetIdx / 8;
  int tc = targetIdx % 8;
  int attacker = (defenderColor > 0) ? -1 : 1;

  // 1. Pawn attacks
  // White pawns (+1) sit at tr+1 and attack upward to tr
  // Black pawns (-1) sit at tr-1 and attack downward to tr
  int pawnRow = (attacker > 0) ? (tr + 1) : (tr - 1);
  if (pawnRow >= 0 && pawnRow < 8) {
    int8_t enemyPawn = static_cast<int8_t>(attacker);
    if (tc > 0 && st.cells[pawnRow][tc - 1] == enemyPawn) return true;
    if (tc < 7 && st.cells[pawnRow][tc + 1] == enemyPawn) return true;
  }

  // 2. Knight attacks
  static constexpr int8_t KNIGHT_DR[8] = {-2, -2, -1, -1, 1, 1, 2, 2};
  static constexpr int8_t KNIGHT_DC[8] = {-1,  1, -2,  2,-2, 2,-1, 1};
  int8_t enemyKnight = static_cast<int8_t>(attacker * 3);
  for (int i = 0; i < 8; ++i) {
    int r = tr + KNIGHT_DR[i];
    int c = tc + KNIGHT_DC[i];
    if (inBounds(r, c) && st.cells[r][c] == enemyKnight) return true;
  }

  // 3. King attacks
  int8_t enemyKing = static_cast<int8_t>(attacker * 6);
  for (int dr = -1; dr <= 1; ++dr) {
    for (int dc = -1; dc <= 1; ++dc) {
      if (dr == 0 && dc == 0) continue;
      int r = tr + dr;
      int c = tc + dc;
      if (inBounds(r, c) && st.cells[r][c] == enemyKing) return true;
    }
  }

  // 4. Diagonal rays (Bishop / Queen)
  static constexpr int8_t DIAG_DR[4] = {-1, -1, 1, 1};
  static constexpr int8_t DIAG_DC[4] = {-1,  1,-1, 1};
  int8_t enemyBishop = static_cast<int8_t>(attacker * 2);
  int8_t enemyQueen  = static_cast<int8_t>(attacker * 5);
  for (int d = 0; d < 4; ++d) {
    int r = tr + DIAG_DR[d];
    int c = tc + DIAG_DC[d];
    while (inBounds(r, c)) {
      int8_t p = st.cells[r][c];
      if (p != 0) {
        if (p == enemyBishop || p == enemyQueen) return true;
        break;
      }
      r += DIAG_DR[d];
      c += DIAG_DC[d];
    }
  }

  // 5. Orthogonal rays (Rook / Queen)
  static constexpr int8_t ORTH_DR[4] = {-1, 1, 0, 0};
  static constexpr int8_t ORTH_DC[4] = { 0, 0,-1, 1};
  int8_t enemyRook = static_cast<int8_t>(attacker * 4);
  for (int d = 0; d < 4; ++d) {
    int r = tr + ORTH_DR[d];
    int c = tc + ORTH_DC[d];
    while (inBounds(r, c)) {
      int8_t p = st.cells[r][c];
      if (p != 0) {
        if (p == enemyRook || p == enemyQueen) return true;
        break;
      }
      r += ORTH_DR[d];
      c += ORTH_DC[d];
    }
  }

  return false;
}

bool isInCheck(const BoardState& st, int color) {
  int kSq = findKingSquare(st, color);
  if (kSq < 0) return false;
  return isSquareAttacked(st, kSq, color);
}

bool isPathClear(const BoardState& st, int startRow, int startCol, int endRow, int endCol) {
  int dRow = (endRow == startRow) ? 0 : ((endRow > startRow) ? 1 : -1);
  int dCol = (endCol == startCol) ? 0 : ((endCol > startCol) ? 1 : -1);
  int r = startRow + dRow;
  int c = startCol + dCol;
  while (r != endRow || c != endCol) {
    if (st.cells[r][c] != 0) return false;
    r += dRow;
    c += dCol;
  }
  return true;
}

bool isPseudoLegalMove(const BoardState& st, int fromIdx, int toIdx) {
  if (fromIdx < 0 || fromIdx >= 64 || toIdx < 0 || toIdx >= 64 || fromIdx == toIdx) {
    return false;
  }

  int sr = fromIdx / 8, sc = fromIdx % 8;
  int er = toIdx / 8, ec = toIdx % 8;
  int8_t piece = st.cells[sr][sc];
  if (piece == 0) return false;

  int8_t target = st.cells[er][ec];
  if (target != 0 && ((piece > 0) == (target > 0))) return false;

  int dRow = er - sr;
  int dCol = ec - sc;
  int absRow = abs(dRow);
  int absCol = abs(dCol);
  int type = abs(piece);
  int color = (piece > 0) ? 1 : -1;

  switch (type) {
    case 1: { // Pawn
      int dir = (color > 0) ? -1 : 1;
      int startRow = (color > 0) ? 6 : 1;
      if (dCol == 0 && dRow == dir && target == 0) return true;
      if (dCol == 0 && dRow == dir * 2 && sr == startRow && target == 0) {
        return st.cells[sr + dir][sc] == 0;
      }
      if (absCol == 1 && dRow == dir) {
        if (target != 0) return true;
        // En passant
        if (toIdx == st.enPassantSq && st.cells[sr][ec] == static_cast<int8_t>(-piece)) {
          return true;
        }
      }
      return false;
    }
    case 2: // Bishop
      return (absRow == absCol) && isPathClear(st, sr, sc, er, ec);
    case 3: // Knight
      return (absRow == 2 && absCol == 1) || (absRow == 1 && absCol == 2);
    case 4: // Rook
      return (dRow == 0 || dCol == 0) && isPathClear(st, sr, sc, er, ec);
    case 5: // Queen
      return (dRow == 0 || dCol == 0 || absRow == absCol) && isPathClear(st, sr, sc, er, ec);
    case 6: { // King + Castling
      if (absRow <= 1 && absCol <= 1) return true;
      if (dRow == 0 && absCol == 2) {
        if (color > 0 && sr == 7 && sc == 4) {
          if (ec == 6 && (st.castlingMask & CASTLE_WK)) {
            if (st.cells[7][7] == 4 && st.cells[7][5] == 0 && st.cells[7][6] == 0 &&
                !isSquareAttacked(st, 7 * 8 + 4, 1) &&
                !isSquareAttacked(st, 7 * 8 + 5, 1) &&
                !isSquareAttacked(st, 7 * 8 + 6, 1)) {
              return true;
            }
          } else if (ec == 2 && (st.castlingMask & CASTLE_WQ)) {
            if (st.cells[7][0] == 4 && st.cells[7][1] == 0 && st.cells[7][2] == 0 && st.cells[7][3] == 0 &&
                !isSquareAttacked(st, 7 * 8 + 4, 1) &&
                !isSquareAttacked(st, 7 * 8 + 3, 1) &&
                !isSquareAttacked(st, 7 * 8 + 2, 1)) {
              return true;
            }
          }
        } else if (color < 0 && sr == 0 && sc == 4) {
          if (ec == 6 && (st.castlingMask & CASTLE_BK)) {
            if (st.cells[0][7] == -4 && st.cells[0][5] == 0 && st.cells[0][6] == 0 &&
                !isSquareAttacked(st, 0 * 8 + 4, -1) &&
                !isSquareAttacked(st, 0 * 8 + 5, -1) &&
                !isSquareAttacked(st, 0 * 8 + 6, -1)) {
              return true;
            }
          } else if (ec == 2 && (st.castlingMask & CASTLE_BQ)) {
            if (st.cells[0][0] == -4 && st.cells[0][1] == 0 && st.cells[0][2] == 0 && st.cells[0][3] == 0 &&
                !isSquareAttacked(st, 0 * 8 + 4, -1) &&
                !isSquareAttacked(st, 0 * 8 + 3, -1) &&
                !isSquareAttacked(st, 0 * 8 + 2, -1)) {
              return true;
            }
          }
        }
      }
      return false;
    }
  }
  return false;
}

MoveInfo applyMoveToState(BoardState& st, int fromIdx, int toIdx, int promoType = 5) {
  MoveInfo info = {false, false, -1, false, -1, -1, false};

  int sr = fromIdx / 8, sc = fromIdx % 8;
  int er = toIdx / 8, ec = toIdx % 8;
  int8_t piece = st.cells[sr][sc];
  int8_t target = st.cells[er][ec];
  int color = (piece > 0) ? 1 : -1;

  if (target != 0) {
    info.captured = true;
  }

  // En passant capture
  if (abs(piece) == 1 && toIdx == st.enPassantSq && target == 0 && sc != ec) {
    info.captured = true;
    info.wasEnPassant = true;
    info.epCapturedSq = static_cast<int8_t>(sr * 8 + ec);
    st.cells[sr][ec] = 0;
  }

  // Move piece
  st.cells[er][ec] = piece;
  st.cells[sr][sc] = 0;

  // Castling rook shift
  if (abs(piece) == 6 && abs(ec - sc) == 2) {
    info.wasCastle = true;
    if (ec == 6) {
      st.cells[er][5] = st.cells[er][7];
      st.cells[er][7] = 0;
      info.rookFromSq = static_cast<int8_t>(er * 8 + 7);
      info.rookToSq   = static_cast<int8_t>(er * 8 + 5);
    } else if (ec == 2) {
      st.cells[er][3] = st.cells[er][0];
      st.cells[er][0] = 0;
      info.rookFromSq = static_cast<int8_t>(er * 8 + 0);
      info.rookToSq   = static_cast<int8_t>(er * 8 + 3);
    }
  }

  // Pawn promotion
  if (abs(piece) == 1 && ((color > 0 && er == 0) || (color < 0 && er == 7))) {
    int pType = (promoType >= 2 && promoType <= 5) ? promoType : 5;
    st.cells[er][ec] = static_cast<int8_t>(color * pType);
    info.promoted = true;
  }

  // Update en passant target square
  st.enPassantSq = -1;
  if (abs(piece) == 1 && abs(er - sr) == 2) {
    int midRow = (sr + er) / 2;
    st.enPassantSq = static_cast<int8_t>(midRow * 8 + sc);
  }

  // Update castling rights
  if (piece == 6)  st.castlingMask &= ~(CASTLE_WK | CASTLE_WQ);
  if (piece == -6) st.castlingMask &= ~(CASTLE_BK | CASTLE_BQ);
  if (fromIdx == 7 * 8 + 0 || toIdx == 7 * 8 + 0) st.castlingMask &= ~CASTLE_WQ;
  if (fromIdx == 7 * 8 + 7 || toIdx == 7 * 8 + 7) st.castlingMask &= ~CASTLE_WK;
  if (fromIdx == 0 * 8 + 0 || toIdx == 0 * 8 + 0) st.castlingMask &= ~CASTLE_BQ;
  if (fromIdx == 0 * 8 + 7 || toIdx == 0 * 8 + 7) st.castlingMask &= ~CASTLE_BK;

  return info;
}

bool isMoveSafe(const BoardState& st, int fromIdx, int toIdx) {
  int8_t piece = st.cells[fromIdx / 8][fromIdx % 8];
  if (piece == 0) return false;
  int color = (piece > 0) ? 1 : -1;

  BoardState copy = st;
  applyMoveToState(copy, fromIdx, toIdx, 5);
  return !isInCheck(copy, color);
}

bool isLegalMove(const BoardState& st, int fromIdx, int toIdx) {
  return isPseudoLegalMove(st, fromIdx, toIdx) && isMoveSafe(st, fromIdx, toIdx);
}

bool isPawnPromotionMove(const BoardState& st, int fromIdx, int toIdx) {
  int8_t piece = st.cells[fromIdx / 8][fromIdx % 8];
  if (abs(piece) != 1) return false;
  int er = toIdx / 8;
  return (piece > 0 && er == 0) || (piece < 0 && er == 7);
}

bool isInsufficientMaterial(const BoardState& st) {
  int whiteMinors = 0;
  int blackMinors = 0;
  for (int r = 0; r < 8; ++r) {
    for (int c = 0; c < 8; ++c) {
      int p = st.cells[r][c];
      if (p == 0) continue;
      int t = abs(p);
      if (t == 1 || t == 4 || t == 5) return false; // Pawn, Rook, or Queen can mate
      if (t == 2 || t == 3) {
        if (p > 0) whiteMinors++;
        else blackMinors++;
      }
    }
  }
  return (whiteMinors <= 1 && blackMinors <= 1 && (whiteMinors + blackMinors) <= 1);
}

bool hasAnyLegalMove(const BoardState& st, int color) {
  for (int src = 0; src < 64; ++src) {
    int8_t p = st.cells[src / 8][src % 8];
    if (p == 0 || ((p > 0) != (color > 0))) continue;
    for (int dst = 0; dst < 64; ++dst) {
      if (src != dst && isLegalMove(st, src, dst)) {
        return true;
      }
    }
  }
  return false;
}

GameOutcome evaluateOutcome(const BoardState& st, int colorToMove) {
  if (isInsufficientMaterial(st)) {
    return OUTCOME_INSUFFICIENT_MAT;
  }
  if (hasAnyLegalMove(st, colorToMove)) {
    return OUTCOME_ONGOING;
  }
  if (isInCheck(st, colorToMove)) {
    return (colorToMove > 0) ? OUTCOME_CHECKMATE_BLACK_WINS : OUTCOME_CHECKMATE_WHITE_WINS;
  }
  return OUTCOME_STALEMATE;
}

int computeMaterialAdvantageWhite(const BoardState& st) {
  static constexpr int VALUES[7] = {0, 1, 3, 3, 5, 9, 0};
  int diff = 0;
  for (int r = 0; r < 8; ++r) {
    for (int c = 0; c < 8; ++c) {
      int p = st.cells[r][c];
      if (p > 0) diff += VALUES[p];
      else if (p < 0) diff -= VALUES[-p];
    }
  }
  return diff;
}

// ==============================================================================
// COMPACT 2-PLY ALPHA-BETA CPU OPPONENT
// ==============================================================================

int evaluatePosition(const BoardState& st, int perspectiveColor) {
  static constexpr int PIECE_VAL[7] = {0, 100, 330, 320, 500, 900, 20000};
  // Simple center-control bonus table (row 0 = top, mirrored for white/black)
  static constexpr int8_t CENTER_BONUS[8][8] = {
    { 0,  0,  2,  4,  4,  2,  0,  0},
    { 0,  4,  6,  8,  8,  6,  4,  0},
    { 2,  6, 12, 16, 16, 12,  6,  2},
    { 4,  8, 16, 22, 22, 16,  8,  4},
    { 4,  8, 16, 22, 22, 16,  8,  4},
    { 2,  6, 12, 16, 16, 12,  6,  2},
    { 0,  4,  6,  8,  8,  6,  4,  0},
    { 0,  0,  2,  4,  4,  2,  0,  0}
  };

  int scoreWhite = 0;
  for (int r = 0; r < 8; ++r) {
    for (int c = 0; c < 8; ++c) {
      int p = st.cells[r][c];
      if (p == 0) continue;
      int t = abs(p);
      int val = PIECE_VAL[t];

      if (t == 1) {
        // Reward pawn advancement + center
        int adv = (p > 0) ? (6 - r) : (r - 1);
        val += adv * 10 + (CENTER_BONUS[r][c] / 2);
      } else if (t == 2 || t == 3) {
        val += CENTER_BONUS[r][c];
      } else if (t == 5) {
        val += CENTER_BONUS[r][c] / 3;
      } else if (t == 6) {
        // Slightly prefer king tucked away on back rank corners early
        if ((p > 0 && r == 7 && (c <= 2 || c >= 6)) ||
            (p < 0 && r == 0 && (c <= 2 || c >= 6))) {
          val += 18;
        }
      }

      scoreWhite += (p > 0) ? val : -val;
    }
  }
  return (perspectiveColor > 0) ? scoreWhite : -scoreWhite;
}

struct SimpleMove {
  int8_t from;
  int8_t to;
  int16_t orderScore;
};

int generateLegalMoves(const BoardState& st, int color, SimpleMove* outMoves, int maxMoves) {
  static constexpr int VAL[7] = {0, 10, 33, 32, 50, 90, 200};
  int count = 0;
  for (int src = 0; src < 64; ++src) {
    int8_t p = st.cells[src / 8][src % 8];
    if (p == 0 || ((p > 0) != (color > 0))) continue;
    for (int dst = 0; dst < 64; ++dst) {
      if (src == dst) continue;
      if (isLegalMove(st, src, dst)) {
        if (count < maxMoves) {
          int8_t cap = st.cells[dst / 8][dst % 8];
          int16_t ord = 0;
          if (cap != 0) ord += static_cast<int16_t>(VAL[abs(cap)] * 10 - VAL[abs(p)]);
          if (isPawnPromotionMove(st, src, dst)) ord += 800;
          outMoves[count++] = {static_cast<int8_t>(src), static_cast<int8_t>(dst), ord};
        }
      }
    }
  }
  // Insertion sort high-value captures first for strong alpha-beta cutoffs
  for (int i = 1; i < count; ++i) {
    SimpleMove key = outMoves[i];
    int j = i - 1;
    while (j >= 0 && outMoves[j].orderScore < key.orderScore) {
      outMoves[j + 1] = outMoves[j];
      --j;
    }
    outMoves[j + 1] = key;
  }
  return count;
}

int negamax(const BoardState& st, int depth, int alpha, int beta, int color) {
  if (depth == 0) {
    return evaluatePosition(st, color);
  }

  SimpleMove moves[128];
  int count = generateLegalMoves(st, color, moves, 128);
  if (count == 0) {
    if (isInCheck(st, color)) {
      return -30000 - depth; // Checkmate (prefer faster mates)
    }
    return 0; // Stalemate
  }

  int best = -40000;
  for (int i = 0; i < count; ++i) {
    BoardState next = st;
    applyMoveToState(next, moves[i].from, moves[i].to, 5);
    int score = -negamax(next, depth - 1, -beta, -alpha, -color);
    if (score > best) best = score;
    if (best > alpha) alpha = best;
    if (alpha >= beta) break;
  }
  return best;
}

bool pickBestCpuMove(const BoardState& st, int cpuColor, int& outFrom, int& outTo) {
  SimpleMove moves[128];
  int count = generateLegalMoves(st, cpuColor, moves, 128);
  if (count == 0) return false;

  int bestScore = -50000;
  int bestIdx = 0;
  int alpha = -50000;
  const int beta = 50000;

  for (int i = 0; i < count; ++i) {
    BoardState next = st;
    applyMoveToState(next, moves[i].from, moves[i].to, 5);
    int score = -negamax(next, 1, -beta, -alpha, -cpuColor);
    // Tiny jitter among nearly-tied moves so openings have variety
    score += static_cast<int>(random(-2, 3));
    if (score > bestScore) {
      bestScore = score;
      bestIdx = i;
    }
    if (score > alpha) alpha = score;
  }

  outFrom = moves[bestIdx].from;
  outTo   = moves[bestIdx].to;
  return true;
}

// ==============================================================================
// WIRED (SERIAL) & WIRELESS (ESP-NOW) MULTIPLAYER
// ==============================================================================

void onEspNowRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  (void)info;
  if (!gGameActive || !data || wirelessMoveReady) return;

  if (len == static_cast<int>(sizeof(ChessMessage))) {
    ChessMessage msg = {};
    memcpy(&msg, data, sizeof(ChessMessage));
    if (msg.header == 'M' && msg.magic == 0x5A && msg.fromIdx < 64 && msg.toIdx < 64) {
      rxWirelessMsg = msg;
      wirelessMoveReady = true;
    }
  }
}

bool ensureWirelessReady() {
  if (espNowInitialized) return true;
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    return false;
  }
  esp_now_register_recv_cb(onEspNowRecv);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  esp_now_add_peer(&peerInfo);

  espNowInitialized = true;
  return true;
}

void sendRemoteMove(int fromIdx, int toIdx, int promoType) {
  txMessage.header    = 'M';
  txMessage.magic     = 0x5A;
  txMessage.fromIdx   = static_cast<uint8_t>(fromIdx);
  txMessage.toIdx     = static_cast<uint8_t>(toIdx);
  txMessage.promoType = static_cast<uint8_t>(promoType);

  if (gameMode == MODE_WIRED) {
    Serial.write(reinterpret_cast<const uint8_t*>(&txMessage), sizeof(txMessage));
  } else if (gameMode == MODE_WIRELESS && espNowInitialized) {
    esp_now_send(broadcastAddress, reinterpret_cast<const uint8_t*>(&txMessage), sizeof(txMessage));
  }
}

bool pollRemoteMove(int& outFrom, int& outTo, int& outPromo) {
  if (gameMode == MODE_WIRED) {
    // Discard any stray ASCII debug bytes until we see our 2-byte sync ('M', 0x5A)
    while (Serial.available() >= 1 && Serial.peek() != 'M') {
      Serial.read();
    }
    if (Serial.available() >= static_cast<int>(sizeof(ChessMessage))) {
      uint8_t header = static_cast<uint8_t>(Serial.read());
      if (header == 'M' && Serial.peek() == 0x5A) {
        Serial.read(); // consume magic
        uint8_t f = static_cast<uint8_t>(Serial.read());
        uint8_t t = static_cast<uint8_t>(Serial.read());
        uint8_t p = static_cast<uint8_t>(Serial.read());
        if (f < 64 && t < 64) {
          outFrom  = f;
          outTo    = t;
          outPromo = (p >= 2 && p <= 5) ? p : 5;
          return true;
        }
      }
    }
  } else if (gameMode == MODE_WIRELESS) {
    if (wirelessMoveReady) {
      outFrom  = rxWirelessMsg.fromIdx;
      outTo    = rxWirelessMsg.toIdx;
      outPromo = (rxWirelessMsg.promoType >= 2 && rxWirelessMsg.promoType <= 5)
                   ? rxWirelessMsg.promoType : 5;
      wirelessMoveReady = false;
      return true;
    }
  }
  return false;
}

// ==============================================================================
// SCREEN COORDINATES & BOARD RENDERING (PARTIAL, FLICKER-FREE)
// ==============================================================================

void squareToScreen(int sqIdx, int& outX, int& outY) {
  int r = sqIdx / 8;
  int c = sqIdx % 8;
  int dr = boardFlipped ? (7 - r) : r;
  int dc = boardFlipped ? (7 - c) : c;
  outX = BOARD_X + dc * SQUARE_SIZE;
  outY = BOARD_Y + dr * SQUARE_SIZE;
}

uint16_t getSquareBgColor(int sqIdx) {
  if (sqIdx == checkedKingSq) {
    return COL_SQ_CHECK;
  }
  int r = sqIdx / 8;
  int c = sqIdx % 8;
  bool isLight = ((r + c) % 2 == 0);
  if (sqIdx == lastMoveFrom || sqIdx == lastMoveTo) {
    return isLight ? COL_SQ_LAST_LT : COL_SQ_LAST_DK;
  }
  return isLight ? COL_SQ_LIGHT : COL_SQ_DARK;
}

void drawSquare(int sqIdx) {
  if (sqIdx < 0 || sqIdx >= 64 || !gTft) return;
  auto& tft = *gTft;

  int x = 0, y = 0;
  squareToScreen(sqIdx, x, y);
  uint16_t bg = getSquareBgColor(sqIdx);

  // 1. Fill square background
  tft.fillRect(x, y, SQUARE_SIZE, SQUARE_SIZE, bg);

  // 2. Draw chess piece centered inside 28x28 square (1px margin for 26x26 sprite)
  int8_t piece = boardState.cells[sqIdx / 8][sqIdx % 8];
  if (piece != 0) {
    drawPieceSprite(x + 1, y + 1, piece);
  }

  // 3. Legal move hint overlay when a piece is selected
  if (selectedSq != -1 && legalMoveCache[sqIdx]) {
    if (piece == 0) {
      int cx = x + SQUARE_SIZE / 2;
      int cy = y + SQUARE_SIZE / 2;
      tft.fillCircle(cx, cy, 4, COL_DOT_RING);
      tft.fillCircle(cx, cy, 3, COL_DOT_FILL);
    } else {
      // Corner capture brackets so piece remains crisp & visible
      constexpr int L = 6;
      // Top-left
      tft.fillRect(x + 1, y + 1, L, 2, COL_RED);
      tft.fillRect(x + 1, y + 1, 2, L, COL_RED);
      // Top-right
      tft.fillRect(x + SQUARE_SIZE - 1 - L, y + 1, L, 2, COL_RED);
      tft.fillRect(x + SQUARE_SIZE - 3, y + 1, 2, L, COL_RED);
      // Bottom-left
      tft.fillRect(x + 1, y + SQUARE_SIZE - 3, L, 2, COL_RED);
      tft.fillRect(x + 1, y + SQUARE_SIZE - 1 - L, 2, L, COL_RED);
      // Bottom-right
      tft.fillRect(x + SQUARE_SIZE - 1 - L, y + SQUARE_SIZE - 3, L, 2, COL_RED);
      tft.fillRect(x + SQUARE_SIZE - 3, y + SQUARE_SIZE - 1 - L, 2, L, COL_RED);
    }
  }

  // 4. Selection & cursor frames
  bool isSel = (sqIdx == selectedSq);
  bool isCur = (phase == PHASE_PLAYING && sqIdx == cursorIndex());

  if (isSel && isCur) {
    tft.drawRect(x, y, SQUARE_SIZE, SQUARE_SIZE, COL_CURSOR);
    tft.drawRect(x + 1, y + 1, SQUARE_SIZE - 2, SQUARE_SIZE - 2, COL_GREEN);
  } else if (isSel) {
    tft.drawRect(x, y, SQUARE_SIZE, SQUARE_SIZE, COL_GREEN);
    tft.drawRect(x + 1, y + 1, SQUARE_SIZE - 2, SQUARE_SIZE - 2, COL_GREEN);
  } else if (isCur) {
    tft.drawRect(x, y, SQUARE_SIZE, SQUARE_SIZE, COL_CURSOR);
    tft.drawRect(x + 1, y + 1, SQUARE_SIZE - 2, SQUARE_SIZE - 2, COL_CURSOR);
  }
}

void drawBoardCoordinates() {
  auto& tft = *gTft;
  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(COL_MID_GRAY);

  // Rank labels 8..1 on left margin (x=3)
  for (int dr = 0; dr < 8; ++dr) {
    int r = boardFlipped ? (7 - dr) : dr;
    char lbl[2] = {static_cast<char>('8' - r), '\0'};
    tft.setCursor(3, BOARD_Y + dr * SQUARE_SIZE + 10);
    tft.print(lbl);
  }

  // File labels a..h along bottom margin (y=231)
  for (int dc = 0; dc < 8; ++dc) {
    int c = boardFlipped ? (7 - dc) : dc;
    char lbl[2] = {static_cast<char>('a' + c), '\0'};
    tft.setCursor(BOARD_X + dc * SQUARE_SIZE + 11, BOARD_Y + BOARD_DIM + 3);
    tft.print(lbl);
  }
}

// ==============================================================================
// RIGHT SIDE HUD PANEL (x = 240..315, w = 76)
// ==============================================================================

void drawHudHeader() {
  auto& tft = *gTft;
  tft.fillRect(HUD_X, 4, HUD_W, 24, COL_PANEL_BG);
  tft.drawRect(HUD_X, 4, HUD_W, 24, COL_PANEL_BORDER);

  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(COL_WHITE);
  tft.setCursor(HUD_X + 5, 12);
  tft.print("CHESS");

  const char* tag = MODE_TAGS[gameMode];
  int tagW = static_cast<int>(strlen(tag)) * 6;
  tft.setTextColor(COL_GOLD);
  tft.setCursor(HUD_X + HUD_W - 5 - tagW, 12);
  tft.print(tag);
}

void drawHudTurnCard() {
  auto& tft = *gTft;
  const int y = 32;
  const int h = 56;

  tft.fillRect(HUD_X, y, HUD_W, h, COL_PANEL_BG);
  tft.drawRect(HUD_X, y, HUD_W, h, COL_PANEL_BORDER);

  bool whiteTurn = (turnNumber % 2 == 0);
  uint16_t bandBg  = whiteTurn ? sdk::Colors::rgb(236, 236, 236) : sdk::Colors::rgb(42, 48, 62);
  uint16_t bandTxt = whiteTurn ? COL_BLACK : COL_WHITE;

  tft.fillRect(HUD_X + 1, y + 1, HUD_W - 2, 15, bandBg);
  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(bandTxt);
  tft.setCursor(HUD_X + 8, y + 5);
  tft.print(whiteTurn ? "WHITE TURN" : "BLACK TURN");

  // Sub-status line
  const char* sub = "";
  uint16_t subCol = COL_LIGHT_GRAY;
  if (phase == PHASE_GAME_OVER) {
    sub = "GAME OVER";
    subCol = COL_RED;
  } else if (gameMode == MODE_LOCAL_2P) {
    sub = "PASS PLAY";
    subCol = COL_GOLD;
  } else if (isLocalPlayersTurn()) {
    sub = "YOUR MOVE";
    subCol = COL_GREEN;
  } else if (gameMode == MODE_CPU) {
    sub = "CPU THINK";
    subCol = COL_GOLD;
  } else {
    sub = "WAIT OPP.";
    subCol = COL_BLUE;
  }

  int subW = static_cast<int>(strlen(sub)) * 6;
  tft.setTextColor(subCol);
  tft.setCursor(HUD_X + (HUD_W - subW) / 2, y + 23);
  tft.print(sub);

  // Move number
  char moveBuf[16];
  snprintf(moveBuf, sizeof(moveBuf), "Move: %d", (turnNumber / 2) + 1);
  int mW = static_cast<int>(strlen(moveBuf)) * 6;
  tft.setTextColor(COL_WHITE);
  tft.setCursor(HUD_X + (HUD_W - mW) / 2, y + 39);
  tft.print(moveBuf);
}

void drawHudStatusCard() {
  auto& tft = *gTft;
  const int y = 92;
  const int h = 56;

  tft.fillRect(HUD_X, y, HUD_W, h, COL_PANEL_BG);
  tft.drawRect(HUD_X, y, HUD_W, h, (checkedKingSq != -1) ? COL_RED : COL_PANEL_BORDER);
  tft.setFont();
  tft.setTextSize(1);

  bool toastActive = (hudToast[0] != '\0' && millis() < hudToastUntilMs);

  if (checkedKingSq != -1) {
    tft.fillRect(HUD_X + 1, y + 1, HUD_W - 2, 14, COL_RED);
    tft.setTextColor(COL_WHITE);
    tft.setCursor(HUD_X + 12, y + 4);
    tft.print("! CHECK !");
  } else if (toastActive) {
    tft.fillRect(HUD_X + 1, y + 1, HUD_W - 2, 14, COL_PANEL_SEL);
    int tw = static_cast<int>(strlen(hudToast)) * 6;
    tft.setTextColor(hudToastColor);
    tft.setCursor(HUD_X + max(2, (HUD_W - tw) / 2), y + 4);
    tft.print(hudToast);
  } else {
    tft.fillRect(HUD_X + 1, y + 1, HUD_W - 2, 14, COL_PANEL_SEL);
    tft.setTextColor(selectedSq != -1 ? COL_GREEN : COL_LIGHT_GRAY);
    tft.setCursor(HUD_X + (selectedSq != -1 ? 14 : 20), y + 4);
    tft.print(selectedSq != -1 ? "SELECTED" : "CURSOR");
  }

  // Show hovered square & piece (or selected square info)
  int inspectSq = cursorIndex();
  char sqName[3];
  formatSquareName(inspectSq, sqName);

  char line1[16];
  if (selectedSq != -1) {
    char selName[3];
    formatSquareName(selectedSq, selName);
    snprintf(line1, sizeof(line1), "%s -> %s", selName, sqName);
  } else {
    snprintf(line1, sizeof(line1), "Square: %s", sqName);
  }
  int w1 = static_cast<int>(strlen(line1)) * 6;
  tft.setTextColor(COL_WHITE);
  tft.setCursor(HUD_X + max(2, (HUD_W - w1) / 2), y + 22);
  tft.print(line1);

  int8_t piece = boardState.cells[inspectSq / 8][inspectSq % 8];
  const char* pName = getPieceShortName(piece);
  int w2 = static_cast<int>(strlen(pName)) * 6;
  tft.setTextColor(piece != 0 ? COL_GOLD : COL_MID_GRAY);
  tft.setCursor(HUD_X + max(2, (HUD_W - w2) / 2), y + 38);
  tft.print(pName);
}

void drawHudScoreCard() {
  auto& tft = *gTft;
  const int y = 152;
  const int h = 36;

  tft.fillRect(HUD_X, y, HUD_W, h, COL_PANEL_BG);
  tft.drawRect(HUD_X, y, HUD_W, h, COL_PANEL_BORDER);
  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(COL_LIGHT_GRAY);
  tft.setCursor(HUD_X + 14, y + 5);
  tft.print("MATERIAL");

  int diff = computeMaterialAdvantageWhite(boardState);
  char buf[16];
  uint16_t col = COL_WHITE;
  if (diff > 0) {
    snprintf(buf, sizeof(buf), "White +%d", diff);
    col = COL_WHITE;
  } else if (diff < 0) {
    snprintf(buf, sizeof(buf), "Black +%d", -diff);
    col = COL_GOLD;
  } else {
    snprintf(buf, sizeof(buf), "Even");
    col = COL_MID_GRAY;
  }
  int w = static_cast<int>(strlen(buf)) * 6;
  tft.setTextColor(col);
  tft.setCursor(HUD_X + max(2, (HUD_W - w) / 2), y + 20);
  tft.print(buf);
}

void drawHudControlsCard() {
  auto& tft = *gTft;
  const int y = 192;
  const int h = 44;

  tft.fillRect(HUD_X, y, HUD_W, h, COL_PANEL_BG);
  tft.drawRect(HUD_X, y, HUD_W, h, COL_PANEL_BORDER);
  tft.setFont();
  tft.setTextSize(1);

  tft.setTextColor(COL_LIGHT_GRAY);
  tft.setCursor(HUD_X + 6, y + 6);
  tft.print("A: Pick/Go");
  tft.setCursor(HUD_X + 6, y + 18);
  tft.print("B: Cancel");
  tft.setCursor(HUD_X + 6, y + 30);
  tft.print("SEL: Menu");
}

void drawFullGameScreen() {
  auto& tft = *gTft;
  tft.fillScreen(COL_BG_DARK);

  // Subtle board frame
  tft.drawRect(BOARD_X - 1, BOARD_Y - 1, BOARD_DIM + 2, BOARD_DIM + 2, COL_PANEL_BORDER);
  drawBoardCoordinates();

  for (int sq = 0; sq < 64; ++sq) {
    drawSquare(sq);
  }

  drawHudHeader();
  drawHudTurnCard();
  drawHudStatusCard();
  drawHudScoreCard();
  drawHudControlsCard();
}

void setHudToast(const char* text, uint16_t color, unsigned long durationMs = 1500) {
  strncpy(hudToast, text, sizeof(hudToast) - 1);
  hudToast[sizeof(hudToast) - 1] = '\0';
  hudToastColor = color;
  hudToastUntilMs = millis() + durationMs;
  drawHudStatusCard();
}

// ==============================================================================
// MENUS & OVERLAY MODALS
// ==============================================================================

void drawFooterBar(const char* text) {
  auto& tft = *gTft;
  tft.fillRect(0, 220, SCREEN_WIDTH, 20, COL_PANEL_BG);
  tft.drawFastHLine(0, 220, SCREEN_WIDTH, COL_PANEL_BORDER);
  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(COL_LIGHT_GRAY);
  int w = static_cast<int>(strlen(text)) * 6;
  tft.setCursor(max(4, (SCREEN_WIDTH - w) / 2), 227);
  tft.print(text);
}

void drawMenuHeader(const char* subtitle) {
  auto& tft = *gTft;
  tft.fillRect(0, 0, SCREEN_WIDTH, 38, COL_PANEL_BG);
  tft.drawFastHLine(0, 38, SCREEN_WIDTH, COL_PANEL_BORDER);

  drawPieceSprite(66, 6, 6);   // White King
  drawPieceSprite(228, 6, -6); // Black King

  tft.setFont();
  tft.setTextSize(3);
  tft.setTextColor(COL_WHITE);
  tft.setCursor(115, 8);
  tft.print("CHESS");

  if (subtitle && subtitle[0] != '\0') {
    tft.setTextSize(1);
    tft.setTextColor(COL_GOLD);
    int sw = static_cast<int>(strlen(subtitle)) * 6;
    tft.setCursor(SCREEN_WIDTH - sw - 8, 15);
    tft.print(subtitle);
  }
}

void drawModeMenuItem(int index, bool selected) {
  auto& tft = *gTft;
  constexpr int x = 36;
  constexpr int w = 248;
  constexpr int h = 34;
  int y = 50 + index * 40;

  tft.fillRect(x, y, w, h, selected ? COL_PANEL_SEL : COL_PANEL_BG);
  tft.drawRect(x, y, w, h, selected ? COL_GOLD : COL_PANEL_BORDER);
  if (selected) {
    tft.fillRect(x + 1, y + 1, 5, h - 2, COL_GOLD);
  }

  tft.setFont();
  tft.setTextSize(2);
  tft.setTextColor(selected ? COL_WHITE : COL_LIGHT_GRAY);
  tft.setCursor(x + 16, y + 9);
  tft.print(MODE_TITLES[index]);

  tft.setTextSize(1);
  tft.setTextColor(selected ? COL_GOLD : COL_MID_GRAY);
  int subW = static_cast<int>(strlen(MODE_SUBTITLES[index])) * 6;
  tft.setCursor(x + w - 12 - subW, y + 13);
  tft.print(MODE_SUBTITLES[index]);
}

void drawModeSelectScreen() {
  auto& tft = *gTft;
  tft.fillScreen(COL_BG_DARK);
  drawMenuHeader(nullptr);
  for (int i = 0; i < NUM_MODES; ++i) {
    drawModeMenuItem(i, i == modeMenuSel);
  }
  drawFooterBar("D-PAD: Move   A: Select   HOME: Menu");
}

void drawSideCard(int index, bool selected) {
  auto& tft = *gTft;
  int x = (index == 0) ? 34 : 170;
  constexpr int y = 92;
  constexpr int w = 116;
  constexpr int h = 96;

  tft.fillRect(x, y, w, h, selected ? COL_PANEL_SEL : COL_PANEL_BG);
  tft.drawRect(x, y, w, h, selected ? COL_GOLD : COL_PANEL_BORDER);
  if (selected) {
    tft.drawRect(x + 1, y + 1, w - 2, h - 2, COL_GOLD);
  }

  // Piece preview badge
  int badgeX = x + (w - 34) / 2;
  int badgeY = y + 12;
  tft.fillRect(badgeX, badgeY, 34, 34, (index == 0) ? COL_SQ_DARK : COL_SQ_LIGHT);
  tft.drawRect(badgeX, badgeY, 34, 34, COL_PANEL_BORDER);
  drawPieceSprite(badgeX + 4, badgeY + 4, (index == 0) ? 6 : -6);

  tft.setFont();
  tft.setTextSize(2);
  tft.setTextColor(selected ? COL_WHITE : COL_LIGHT_GRAY);
  const char* label = (index == 0) ? "WHITE" : "BLACK";
  int lw = static_cast<int>(strlen(label)) * 12;
  tft.setCursor(x + (w - lw) / 2, y + 54);
  tft.print(label);

  tft.setTextSize(1);
  tft.setTextColor(selected ? COL_GOLD : COL_MID_GRAY);
  const char* hint = (index == 0) ? "Moves 1st" : "Moves 2nd";
  int hw = static_cast<int>(strlen(hint)) * 6;
  tft.setCursor(x + (w - hw) / 2, y + 76);
  tft.print(hint);
}

void drawSideSelectScreen() {
  auto& tft = *gTft;
  tft.fillScreen(COL_BG_DARK);
  drawMenuHeader(MODE_TAGS[gameMode]);

  tft.setFont();
  tft.setTextSize(2);
  tft.setTextColor(COL_WHITE);
  const char* prompt = "CHOOSE SIDE";
  int pw = static_cast<int>(strlen(prompt)) * 12;
  tft.setCursor((SCREEN_WIDTH - pw) / 2, 56);
  tft.print(prompt);

  drawSideCard(0, sideMenuSel == 0);
  drawSideCard(1, sideMenuSel == 1);
  drawFooterBar("LEFT/RIGHT: Side   A: Play   B: Back");
}

void drawPromotionModal() {
  auto& tft = *gTft;
  constexpr int mx = 24;
  constexpr int my = 72;
  constexpr int mw = 200;
  constexpr int mh = 90;

  tft.fillRect(mx, my, mw, mh, COL_PANEL_BG);
  tft.drawRect(mx, my, mw, mh, COL_GOLD);
  tft.drawRect(mx + 1, my + 1, mw - 2, mh - 2, COL_GOLD);

  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(COL_GOLD);
  tft.setCursor(mx + 64, my + 9);
  tft.print("PROMOTE PAWN");

  int color = currentTurnColor();
  for (int i = 0; i < 4; ++i) {
    int sx = mx + 15 + i * 44;
    int sy = my + 26;
    bool sel = (i == promoChoiceIdx);
    uint16_t slotBg = (color > 0) ? COL_SQ_DARK : COL_SQ_LIGHT;
    tft.fillRect(sx, sy, 38, 38, slotBg);
    tft.drawRect(sx, sy, 38, 38, sel ? COL_GOLD : COL_PANEL_BORDER);
    if (sel) {
      tft.drawRect(sx + 1, sy + 1, 36, 36, COL_GOLD);
    }
    drawPieceSprite(sx + 6, sy + 6, color * PROMO_TYPES[i]);

    tft.setTextColor(sel ? COL_GOLD : COL_LIGHT_GRAY);
    tft.setCursor(sx + 16, sy + 42);
    tft.print(PROMO_LABELS[i]);
  }

  tft.setTextColor(COL_MID_GRAY);
  tft.setCursor(mx + 37, my + 78);
  tft.print("A: Choose   B: Cancel");
}

void drawGameOverModal() {
  auto& tft = *gTft;
  constexpr int mx = 26;
  constexpr int my = 66;
  constexpr int mw = 196;
  constexpr int mh = 104;

  const char* title = "GAME OVER";
  const char* sub   = "";
  uint16_t accent   = COL_GOLD;

  switch (gameOutcome) {
    case OUTCOME_CHECKMATE_WHITE_WINS:
      title = "CHECKMATE";
      sub = "WHITE WINS!";
      accent = COL_RED;
      break;
    case OUTCOME_CHECKMATE_BLACK_WINS:
      title = "CHECKMATE";
      sub = "BLACK WINS!";
      accent = COL_RED;
      break;
    case OUTCOME_STALEMATE:
      title = "STALEMATE";
      sub = "DRAW - NO MOVES";
      accent = COL_GOLD;
      break;
    case OUTCOME_INSUFFICIENT_MAT:
      title = "DRAW GAME";
      sub = "INSUFFICIENT MAT.";
      accent = COL_GOLD;
      break;
    default:
      break;
  }

  tft.fillRect(mx, my, mw, mh, COL_PANEL_BG);
  tft.drawRect(mx, my, mw, mh, accent);
  tft.drawRect(mx + 1, my + 1, mw - 2, mh - 2, accent);

  tft.setFont();
  tft.setTextSize(2);
  tft.setTextColor(accent);
  int tw = static_cast<int>(strlen(title)) * 12;
  tft.setCursor(mx + (mw - tw) / 2, my + 14);
  tft.print(title);

  tft.setTextSize(1);
  tft.setTextColor(COL_WHITE);
  int sw = static_cast<int>(strlen(sub)) * 6;
  tft.setCursor(mx + (mw - sw) / 2, my + 40);
  tft.print(sub);

  tft.drawFastHLine(mx + 14, my + 58, mw - 28, COL_PANEL_BORDER);

  tft.setTextColor(COL_GOLD);
  tft.setCursor(mx + 50, my + 68);
  tft.print("A / SEL: Rematch");

  tft.setTextColor(COL_LIGHT_GRAY);
  tft.setCursor(mx + 62, my + 84);
  tft.print("B: Mode Menu");
}

// ==============================================================================
// SELECTION, MOVE EXECUTION & GAME LIFECYCLE
// ==============================================================================

void clearLegalHighlightsAndRedraw() {
  int prevSel = selectedSq;
  selectedSq = -1;
  bool hadLegal[64];
  memcpy(hadLegal, legalMoveCache, sizeof(hadLegal));
  memset(legalMoveCache, 0, sizeof(legalMoveCache));

  if (prevSel != -1) {
    drawSquare(prevSel);
  }
  for (int i = 0; i < 64; ++i) {
    if (hadLegal[i]) drawSquare(i);
  }
}

void selectSourceSquare(int sqIdx) {
  if (selectedSq != -1) {
    clearLegalHighlightsAndRedraw();
  }
  selectedSq = sqIdx;
  memset(legalMoveCache, 0, sizeof(legalMoveCache));

  int legalCount = 0;
  for (int dst = 0; dst < 64; ++dst) {
    if (dst != sqIdx && isLegalMove(boardState, sqIdx, dst)) {
      legalMoveCache[dst] = true;
      legalCount++;
    }
  }

  drawSquare(sqIdx);
  for (int i = 0; i < 64; ++i) {
    if (legalMoveCache[i]) drawSquare(i);
  }

  if (legalCount == 0) {
    setHudToast("No Moves!", COL_GOLD, 1100);
  } else {
    drawHudStatusCard();
  }
}

void commitMove(int fromIdx, int toIdx, int promoType, bool sendOverLink) {
  // Remember squares that need redrawing
  int oldLastFrom = lastMoveFrom;
  int oldLastTo = lastMoveTo;
  int oldCheckedKing = checkedKingSq;

  // Clear selection highlights first (without redundant redraws of squares we'll redraw anyway)
  bool prevLegal[64];
  memcpy(prevLegal, legalMoveCache, sizeof(prevLegal));
  int prevSel = selectedSq;
  selectedSq = -1;
  memset(legalMoveCache, 0, sizeof(legalMoveCache));

  MoveInfo info = applyMoveToState(boardState, fromIdx, toIdx, promoType);
  lastMoveFrom = fromIdx;
  lastMoveTo = toIdx;
  turnNumber++;

  if (sendOverLink && (gameMode == MODE_WIRED || gameMode == MODE_WIRELESS)) {
    sendRemoteMove(fromIdx, toIdx, promoType);
  }

  // Update check state for the side now to move
  int nextColor = currentTurnColor();
  checkedKingSq = isInCheck(boardState, nextColor) ? findKingSquare(boardState, nextColor) : -1;

  // Clear any transient toast
  hudToast[0] = '\0';

  // Partial board redraw of every affected square
  bool dirty[64] = {};
  if (oldLastFrom >= 0) dirty[oldLastFrom] = true;
  if (oldLastTo >= 0) dirty[oldLastTo] = true;
  if (oldCheckedKing >= 0) dirty[oldCheckedKing] = true;
  if (prevSel >= 0) dirty[prevSel] = true;
  for (int i = 0; i < 64; ++i) {
    if (prevLegal[i]) dirty[i] = true;
  }
  dirty[fromIdx] = true;
  dirty[toIdx] = true;
  if (info.wasEnPassant && info.epCapturedSq >= 0) dirty[info.epCapturedSq] = true;
  if (info.wasCastle) {
    if (info.rookFromSq >= 0) dirty[info.rookFromSq] = true;
    if (info.rookToSq >= 0) dirty[info.rookToSq] = true;
  }
  if (checkedKingSq >= 0) dirty[checkedKingSq] = true;

  // Move cursor to the destination square for smooth follow-up in Pass & Play
  int oldCursor = cursorIndex();
  if (gameMode == MODE_LOCAL_2P) {
    // Keep cursor near active side's king/center? Leaving cursor at toIdx is intuitive & fast.
    cursorRow = toIdx / 8;
    cursorCol = toIdx % 8;
    dirty[oldCursor] = true;
    dirty[cursorIndex()] = true;
  }

  for (int i = 0; i < 64; ++i) {
    if (dirty[i]) drawSquare(i);
  }

  // Evaluate end-of-game conditions
  gameOutcome = evaluateOutcome(boardState, nextColor);
  if (gameOutcome != OUTCOME_ONGOING) {
    phase = PHASE_GAME_OVER;
    cpuMovePending = false;
    drawSquare(cursorIndex()); // Remove active cursor outline cleanly
    drawHudTurnCard();
    drawHudStatusCard();
    drawHudScoreCard();
    drawGameOverModal();

    if (gConsole) {
      bool localWon =
        (gameMode == MODE_LOCAL_2P) ||
        (playingAsWhite && gameOutcome == OUTCOME_CHECKMATE_WHITE_WINS) ||
        (!playingAsWhite && gameOutcome == OUTCOME_CHECKMATE_BLACK_WINS);
      if (gameOutcome == OUTCOME_STALEMATE || gameOutcome == OUTCOME_INSUFFICIENT_MAT) {
        gConsole->audio.playSelect();
      } else if (localWon) {
        gConsole->audio.playWin();
      } else {
        gConsole->audio.playLose();
      }
    }
    return;
  }

  // Audio feedback
  if (gConsole) {
    if (checkedKingSq != -1) {
      gConsole->audio.playHit();
    } else if (info.captured || info.promoted) {
      gConsole->audio.playPickup();
    } else {
      gConsole->audio.playMove();
    }
  }

  // Schedule CPU turn if applicable
  if (gameMode == MODE_CPU && !isLocalPlayersTurn()) {
    cpuMovePending = true;
    cpuThinkStartMs = millis();
  } else {
    cpuMovePending = false;
  }

  drawHudTurnCard();
  drawHudStatusCard();
  drawHudScoreCard();
}

void startMatch() {
  memcpy(boardState.cells, INITIAL_CELLS, sizeof(INITIAL_CELLS));
  boardState.castlingMask = CASTLE_ALL;
  boardState.enPassantSq = -1;

  turnNumber = 0;
  selectedSq = -1;
  memset(legalMoveCache, 0, sizeof(legalMoveCache));
  lastMoveFrom = -1;
  lastMoveTo = -1;
  checkedKingSq = -1;
  gameOutcome = OUTCOME_ONGOING;
  hudToast[0] = '\0';
  hudToastUntilMs = 0;
  wirelessMoveReady = false;

  boardFlipped = (gameMode != MODE_LOCAL_2P && !playingAsWhite);

  // Start cursor on e2 (White) or e7 (Black)
  if (boardFlipped) {
    cursorRow = 1;
    cursorCol = 4;
  } else {
    cursorRow = 6;
    cursorCol = 4;
  }

  // Initialize wireless lazily when chosen
  if (gameMode == MODE_WIRELESS) {
    if (!ensureWirelessReady()) {
      strncpy(hudToast, "WiFi Err!", sizeof(hudToast) - 1);
      hudToastColor = COL_RED;
      hudToastUntilMs = millis() + 2500;
    }
  }

  // Flush any stale bytes from Serial when starting a wired match
  if (gameMode == MODE_WIRED) {
    while (Serial.available() > 0) {
      Serial.read();
    }
  }

  phase = PHASE_PLAYING;
  cpuMovePending = (gameMode == MODE_CPU && !playingAsWhite);
  cpuThinkStartMs = millis();

  drawFullGameScreen();
}

void enterModeSelect() {
  phase = PHASE_MODE_SELECT;
  cpuMovePending = false;
  selectedSq = -1;
  memset(legalMoveCache, 0, sizeof(legalMoveCache));
  drawModeSelectScreen();
}

// ==============================================================================
// PHASE UPDATE HANDLERS
// ==============================================================================

void updateModeSelect(sdk::Console& console) {
  int prev = modeMenuSel;
  if (console.input.repeated(sdk::BTN_UP, 240, 130)) {
    modeMenuSel = (modeMenuSel + NUM_MODES - 1) % NUM_MODES;
  } else if (console.input.repeated(sdk::BTN_DOWN, 240, 130)) {
    modeMenuSel = (modeMenuSel + 1) % NUM_MODES;
  }

  if (modeMenuSel != prev) {
    console.audio.playMove();
    drawModeMenuItem(prev, false);
    drawModeMenuItem(modeMenuSel, true);
  }

  if (console.input.pressed(sdk::BTN_A)) {
    console.audio.playSelect();
    gameMode = static_cast<GameMode>(modeMenuSel);
    if (gameMode == MODE_LOCAL_2P) {
      playingAsWhite = true;
      startMatch();
    } else {
      phase = PHASE_SIDE_SELECT;
      drawSideSelectScreen();
    }
  }
}

void updateSideSelect(sdk::Console& console) {
  int prev = sideMenuSel;
  if (console.input.pressed(sdk::BTN_LEFT) || console.input.pressed(sdk::BTN_UP)) {
    sideMenuSel = 0;
  } else if (console.input.pressed(sdk::BTN_RIGHT) || console.input.pressed(sdk::BTN_DOWN)) {
    sideMenuSel = 1;
  }

  if (sideMenuSel != prev) {
    console.audio.playMove();
    drawSideCard(prev, false);
    drawSideCard(sideMenuSel, true);
  }

  if (console.input.pressed(sdk::BTN_B)) {
    console.audio.playMove();
    enterModeSelect();
    return;
  }

  if (console.input.pressed(sdk::BTN_A)) {
    console.audio.playSelect();
    playingAsWhite = (sideMenuSel == 0);
    startMatch();
  }
}

void updatePromotionModal(sdk::Console& console) {
  int prev = promoChoiceIdx;
  if (console.input.pressed(sdk::BTN_LEFT)) {
    promoChoiceIdx = (promoChoiceIdx + 3) % 4;
  } else if (console.input.pressed(sdk::BTN_RIGHT)) {
    promoChoiceIdx = (promoChoiceIdx + 1) % 4;
  }

  if (promoChoiceIdx != prev) {
    console.audio.playMove();
    drawPromotionModal();
  }

  if (console.input.pressed(sdk::BTN_B)) {
    console.audio.playMove();
    phase = PHASE_PLAYING;
    // Restore board underneath modal
    for (int sq = 0; sq < 64; ++sq) {
      drawSquare(sq);
    }
    return;
  }

  if (console.input.pressed(sdk::BTN_A)) {
    console.audio.playSelect();
    int chosen = PROMO_TYPES[promoChoiceIdx];
    phase = PHASE_PLAYING;
    // Redraw board area that was covered by modal before committing
    for (int sq = 0; sq < 64; ++sq) {
      drawSquare(sq);
    }
    commitMove(promoFromSq, promoToSq, chosen, true);
  }
}

void updatePlaying(sdk::Console& console) {
  // Clear expired HUD toast
  if (hudToast[0] != '\0' && millis() >= hudToastUntilMs) {
    hudToast[0] = '\0';
    drawHudStatusCard();
  }

  // SELECT returns to Mode Menu
  if (console.input.pressed(sdk::BTN_SELECT)) {
    console.audio.playSelect();
    enterModeSelect();
    return;
  }

  // 1. Check CPU move
  if (gameMode == MODE_CPU && cpuMovePending) {
    if (millis() - cpuThinkStartMs >= CPU_DELAY_MS) {
      cpuMovePending = false;
      int f = -1, t = -1;
      if (pickBestCpuMove(boardState, currentTurnColor(), f, t)) {
        commitMove(f, t, 5, false);
      }
      return;
    }
  }

  // 2. Check remote opponent move (Wired / Wireless)
  if ((gameMode == MODE_WIRED || gameMode == MODE_WIRELESS) && !isLocalPlayersTurn()) {
    int rxFrom = -1, rxTo = -1, rxPromo = 5;
    if (pollRemoteMove(rxFrom, rxTo, rxPromo)) {
      int turnCol = currentTurnColor();
      int8_t moving = boardState.cells[rxFrom / 8][rxFrom % 8];
      if (moving != 0 && ((moving > 0) == (turnCol > 0)) && isLegalMove(boardState, rxFrom, rxTo)) {
        commitMove(rxFrom, rxTo, rxPromo, false);
        return;
      }
    }
  }

  // 3. Cursor movement (allowed anytime so player can inspect board smoothly)
  int oldRow = cursorRow;
  int oldCol = cursorCol;
  int dirStep = boardFlipped ? -1 : 1;

  if (console.input.repeated(sdk::BTN_UP, 220, 95)) {
    cursorRow = constrain(cursorRow - dirStep, 0, 7);
  } else if (console.input.repeated(sdk::BTN_DOWN, 220, 95)) {
    cursorRow = constrain(cursorRow + dirStep, 0, 7);
  } else if (console.input.repeated(sdk::BTN_LEFT, 220, 95)) {
    cursorCol = constrain(cursorCol - dirStep, 0, 7);
  } else if (console.input.repeated(sdk::BTN_RIGHT, 220, 95)) {
    cursorCol = constrain(cursorCol + dirStep, 0, 7);
  }

  if (cursorRow != oldRow || cursorCol != oldCol) {
    console.audio.playMove();
    drawSquare(oldRow * 8 + oldCol);
    drawSquare(cursorIndex());
    drawHudStatusCard();
  }

  // 4. B button cancels current piece selection
  if (console.input.pressed(sdk::BTN_B)) {
    if (selectedSq != -1) {
      console.audio.playMove();
      clearLegalHighlightsAndRedraw();
      drawHudStatusCard();
    }
    return;
  }

  // 5. A button selects / moves piece
  if (console.input.pressed(sdk::BTN_A)) {
    if (!isLocalPlayersTurn()) {
      setHudToast("Not Turn!", COL_GOLD, 900);
      return;
    }

    int curSq = cursorIndex();
    int8_t clicked = boardState.cells[cursorRow][cursorCol];
    int turnCol = currentTurnColor();
    bool isOwn = (clicked != 0) && ((clicked > 0) == (turnCol > 0));

    if (selectedSq == -1) {
      if (isOwn) {
        console.audio.playSelect();
        selectSourceSquare(curSq);
      }
      return;
    }

    // Clicking the already-selected square deselects it
    if (curSq == selectedSq) {
      console.audio.playMove();
      clearLegalHighlightsAndRedraw();
      drawHudStatusCard();
      return;
    }

    // Legal destination!
    if (legalMoveCache[curSq]) {
      if (isPawnPromotionMove(boardState, selectedSq, curSq)) {
        promoFromSq = selectedSq;
        promoToSq = curSq;
        promoChoiceIdx = 0; // Default Queen
        phase = PHASE_PROMOTING;
        console.audio.playSelect();
        drawPromotionModal();
      } else {
        commitMove(selectedSq, curSq, 5, true);
      }
      return;
    }

    // Clicking another friendly piece switches selection smoothly
    if (isOwn) {
      console.audio.playSelect();
      selectSourceSquare(curSq);
      return;
    }

    // Illegal target: explain if it would leave King in check
    if (isPseudoLegalMove(boardState, selectedSq, curSq) && !isMoveSafe(boardState, selectedSq, curSq)) {
      console.audio.playHit();
      setHudToast("In Check!", COL_RED, 1300);
    } else {
      setHudToast("Illegal!", COL_GOLD, 900);
    }
  }
}

void updateGameOver(sdk::Console& console) {
  if (console.input.pressed(sdk::BTN_A) || console.input.pressed(sdk::BTN_SELECT)) {
    console.audio.playSelect();
    startMatch();
  } else if (console.input.pressed(sdk::BTN_B)) {
    console.audio.playMove();
    enterModeSelect();
  }
}

} // namespace

// ==============================================================================
// sdk::Game INTERFACE
// ==============================================================================

sdk::Sprite ChessGame::icon() const {
  return CHESS_ICON;
}

void ChessGame::onEnter(sdk::Console& console) {
  gConsole = &console;
  gTft = &console.display.rawTft();
  gGameActive = true;
  randomSeed(micros());
  enterModeSelect();
}

void ChessGame::onUpdate(sdk::Console& console, float dt) {
  (void)dt;
  switch (phase) {
    case PHASE_MODE_SELECT:
      updateModeSelect(console);
      break;
    case PHASE_SIDE_SELECT:
      updateSideSelect(console);
      break;
    case PHASE_PLAYING:
      updatePlaying(console);
      break;
    case PHASE_PROMOTING:
      updatePromotionModal(console);
      break;
    case PHASE_GAME_OVER:
      updateGameOver(console);
      break;
  }
}

void ChessGame::onExit(sdk::Console& console) {
  (void)console;
  gGameActive = false;
  wirelessMoveReady = false;
  cpuMovePending = false;
}
