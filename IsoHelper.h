#pragma once
#include "Constants.h"
#include <SFML/Graphics.hpp>
#include <cmath>

// Isometric coordinate conversion helpers for the 25x25 grid.
// Diamond tiles are 66 px wide and 32 px tall.
//
// The horizontal origin (OX = 825) perfectly centres the grid in a 1650px window.
// The vertical origin (OY = 100) pushes the map below the HUD.
//
// tileToScreen and worldToScreen are consistent:
//   tileToScreen(r, c) == worldToScreen((c + 0.5) * TILE_W, (r + 0.5) * TILE_H)
// Both return the screen-space centre of the tile diamond.

namespace Iso
{
    constexpr float TW = 66.f;    // full width of one iso diamond
    constexpr float TH = 32.f;    // full height of one iso diamond (must be even to avoid pixel gaps)

    constexpr float OX = ROWS * TW * 0.5f;   // 825 px, horizontally centres the grid
    constexpr float OY = 100.f;               // vertical offset below the HUD

    // Convert a world-space position (pixels, where one cell = TILE_W x TILE_H)
    // to the iso screen-space centre of that position.
    inline sf::Vector2f worldToScreen(float wx, float wy)
    {
        float cf = wx / TILE_W;
        float rf = wy / TILE_H;
        return {
            OX + (cf - rf) * (TW * 0.5f),
            OY + (cf + rf) * (TH * 0.5f)
        };
    }

    // Returns the iso screen centre for the tile at (row, col).
    // Equivalent to worldToScreen((col + 0.5) * TILE_W, (row + 0.5) * TILE_H).
    inline sf::Vector2f tileToScreen(int row, int col)
    {
        float cf = col + 0.5f;
        float rf = row + 0.5f;
        return {
            OX + (cf - rf) * (TW * 0.5f),
            OY + (cf + rf) * (TH * 0.5f)
        };
    }

    // Inverse of tileToScreen. Converts a screen position to a tile row and column.
    inline void screenToTile(float sx, float sy, int& outRow, int& outCol)
    {
        float relX = (sx - OX) / (TW * 0.5f);
        float relY = (sy - OY) / (TH * 0.5f);
        outCol = (int)std::floor((relX + relY) * 0.5f);
        outRow = (int)std::floor((relY - relX) * 0.5f);
    }

    // Converts a normalised world-space direction vector to iso screen-space.
    // Useful for deciding left vs right in the player's view when flipping sprites.
    inline sf::Vector2f worldDirToScreen(sf::Vector2f worldDir)
    {
        float ratio = TW / TH;   // 2.0 for a standard 2:1 iso grid
        return {
             worldDir.x * 0.5f - worldDir.y * ratio * 0.5f,
             worldDir.x * 0.5f / ratio + worldDir.y * 0.5f
        };
    }

    // Depth sort key. Larger value = drawn later = appears in front.
    inline float depthKey(float wx, float wy) { return wx + wy; }

    // Creates a flattened circle that looks like a ground shadow under a sprite.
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
