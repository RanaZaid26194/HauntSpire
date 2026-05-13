#pragma once
#include "Constants.h"
#include <SFML/Graphics.hpp>
#include <cmath>

// ============================================================
//  IsoHelper.h  —  Isometric coordinate helpers  (25×25 grid)
//
//  TW=66, TH=32  →  diamond 66px wide, 32px tall (TH even = no fractional-pixel gaps)
//  TILE_W=66, TILE_H=40  (world-space cell size from Constants)
//
//  OX = ROWS * TW/2 = 825  → grid perfectly centred in WIN_W=1650
//  OY = 100                 → map starts BELOW the 3-line HUD (~90px)
//
//  worldToScreen and tileToScreen are kept CONSISTENT:
//    tileToScreen(r,c) == worldToScreen((c+0.5)*TILE_W, (r+0.5)*TILE_H)
//  Both place the CENTRE of the tile diamond at the returned point.
// ============================================================

namespace Iso
{
    constexpr float TW = 66.f;    // iso diamond full width
    constexpr float TH = 32.f;    // iso diamond full height — MUST be even so TH/2 is integer (avoids fractional-pixel gaps)

    // Horizontal centre: ROWS*TW/2 = 25*33 = 825  (fills WIN_W exactly)
    constexpr float OX = ROWS * TW * 0.5f;   // 825

    // Vertical offset: push map below HUD (3 text lines ≈ 90px, +10 breathing room)
    constexpr float OY = 100.f;

    // ── worldToScreen ────────────────────────────────────────
    // wx,wy in world-space (pixels, where 1 cell = TILE_W × TILE_H).
    // Returns the iso screen-space CENTRE of whatever world position.
    inline sf::Vector2f worldToScreen(float wx, float wy)
    {
        // Normalise to fractional cell coords (0=left/top edge, 1=right/bottom)
        float cf = wx / TILE_W;
        float rf = wy / TILE_H;
        return {
            OX + (cf - rf) * (TW * 0.5f),
            OY + (cf + rf) * (TH * 0.5f)
        };
    }

    // ── tileToScreen ─────────────────────────────────────────
    // Returns iso screen CENTRE for tile (row, col).
    // Equivalent to worldToScreen((col+0.5)*TILE_W, (row+0.5)*TILE_H).
    inline sf::Vector2f tileToScreen(int row, int col)
    {
        // cf = col+0.5, rf = row+0.5
        float cf = col + 0.5f;
        float rf = row + 0.5f;
        return {
            OX + (cf - rf) * (TW * 0.5f),
            OY + (cf + rf) * (TH * 0.5f)
        };
    }

    // ── screenToTile ─────────────────────────────────────────
    inline void screenToTile(float sx, float sy, int& outRow, int& outCol)
    {
        // Inverse of tileToScreen (ignoring the +0.5 offset — gives floor)
        float relX = (sx - OX) / (TW * 0.5f);
        float relY = (sy - OY) / (TH * 0.5f);
        outCol = (int)std::floor((relX + relY) * 0.5f);
        outRow = (int)std::floor((relY - relX) * 0.5f);
    }

    // ── worldDirToScreen ─────────────────────────────────────
    // Converts a normalised world-space direction vector into the
    // corresponding iso screen-space direction vector.
    // Use this for facing decisions — the screen X component tells you
    // left vs right in the player's view, which is what matters for
    // sprite flipping, not the raw world-space X.
    //
    // Derivation: worldToScreen maps (wx,wy) using cf=wx/TW, rf=wy/TH.
    // The linear part (ignoring offsets OX,OY) is:
    //   sx = (cf - rf) * TW/2 = wx/2 - wy * (TW/(2*TH))
    //   sy = (cf + rf) * TH/2 = wx * (TH/(2*TW)) + wy/2    (simplified)
    // For a unit direction (dx,dy) in world space:
    //   screen.x = dx * TW/(2*TW) - dy * TW/(2*TH)   i.e. dx/2 - dy*(TW/TH)/2
    //   screen.y = dx * TH/(2*TW) + dy * TH/(2*TH)         dx*(TH/TW)/2 + dy/2
    inline sf::Vector2f worldDirToScreen(sf::Vector2f worldDir)
    {
        float ratio = TW / TH;   // = 2.0 for a standard 2:1 iso grid
        return {
             worldDir.x * 0.5f - worldDir.y * ratio * 0.5f,
             worldDir.x * 0.5f / ratio + worldDir.y * 0.5f
        };
    }

    // ── depthKey ─────────────────────────────────────────────
    inline float depthKey(float wx, float wy) { return wx + wy; }

    // ── shadowEllipse ─────────────────────────────────────────
    inline sf::CircleShape shadowEllipse(sf::Vector2f isoPos, float r = 10.f)
    {
        sf::CircleShape s(r);
        s.setOrigin({ r, r * 0.45f });
        s.setScale({ 1.f, 0.45f });
        s.setFillColor(sf::Color(0, 0, 0, 65));
        s.setPosition(isoPos + sf::Vector2f{ 0.f, r * 0.6f });
        return s;
    }

} // namespace Iso