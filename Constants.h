#pragma once

// ── Window dimensions ──────────────────────────────────────────
const int WIN_W = 1650;
const int WIN_H = 1000;
const int MAP_H = WIN_H;

const int WINW = WIN_W;
const int WINH = WIN_H;

// ── Grid geometry  (25 × 25) ───────────────────────────────────
const int   ROWS = 25;
const int   COLS = 25;
const float TILE_W = (float)WIN_W / COLS;   // 66.0 px  world-space cell width
const float TILE_H = (float)MAP_H / ROWS;   // 40.0 px  world-space cell height

// ── Timing ────────────────────────────────────────────────────
const float BETWEEN_WAVE_DELAY = 5.0f;
const float TOWER_LIFETIME = 45.0f;

// ── Tile characters ────────────────────────────────────────────
// These must match the characters used in the map .txt files.
const char CH_GROUND = 'G';   // mossy/grass ground
const char CH_PATH = 'P';   // walkable enemy path
const char CH_TOWER = 'R';   // tower placement slot (grey cobblestone)
const char CH_SPAWN = 'S';   // enemy spawn / map entry
const char CH_EXIT = 'E';   // enemy exit / map end
const char CH_BUILT = 'b';   // built tower (set at runtime, not in map file)
const char CH_WALL = 'X';   // impassable wall (reserved)
// Additional terrain tiles (appear in map .txt files):
// 'D' = dark/charred ground    'L' = lava    'B' = water/ocean

// ── Spritesheet ───────────────────────────────────────────────
const int SHEET_COLS = 5;
const int SHEET_ROWS = 5;

// ── Screens ────────────────────────────────────────────────────
namespace Screen
{
    const int Loading = 0;
    const int Menu = 1;
    const int NameEntry = 2;
    const int MapSelect = 3;
    const int Instructions = 4;
    const int Leaderboard = 5;
    const int Playing = 6;
    const int Paused = 7;
    const int BetweenWaves = 8;
    const int GameOver = 9;
    const int Victory = 10;
}

namespace EKind { const int Basic = 0, Fast = 1, Tank = 2, Flying = 3, Boss = 4, Custom = 5; }
namespace TKind { const int Cannon = 1, MachineGun = 2, Slow = 3, Sniper = 4, Summoner = 5; }
namespace TCost { const int Cannon = 75, MachineGun = 80, Slow = 90, Sniper = 80, Summoner = 120; }  // Sniper reduced 20% (100→80)
namespace PKind { const int Cannon = 0, Bullet = 1, Sniper = 2, Slow = 3, Summon = 4; }

const int   START_GOLD = 150;
const int   START_LIVES = 20;