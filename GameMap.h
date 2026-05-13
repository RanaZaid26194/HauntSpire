#pragma once
#include "Constants.h"
#include "IsoHelper.h"
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <fstream>
#include <iostream>

// ============================================================
//  GameMap — Isometric tile map, 3-face depth rendering.
//
//  Legend (map .txt characters):
//    G  = Ground          (green mossy stone — ground.png / ground2.png)
//    D  = Dark ground     (charred/rusted earth — ground_black, ground_hot, ground_rusted)
//    L  = Lava            (lava.png)
//    B  = Water           (ocean_blue.png / ocean_sky.png)
//    R  = Tower slot      (grey cobblestone — grey.png, available for building)
//    P  = Path            (walkable path — path1.png / path2.png)
//    S  = Spawn / Entry   (path tile + golden tint)
//    E  = Exit            (path tile + red tint)
//    T  = Tower slot      (same as R — alias used internally)
//    *  = Built tower     (grey.png + cyan tint, set after player builds)
//
//  Each tile = TOP FACE (textured diamond) + LEFT WALL + RIGHT WALL.
//  Wall colours are sampled to match each tile PNG.
//
//  Per-map texture sets (mapIdx 0/1/2 → map 1/2/3):
//    map1: ground.png,  path1.png, grey.png, ground_black.png, ocean_blue.png, lava.png
//    map2: ground2.png, path2.png, grey.png, ground_hot.png,   ocean_sky.png,  lava.png
//    map3: ground.png,  path1.png, grey.png, ground_rusted.png,ocean_blue.png, lava.png
// ============================================================

// ── Wall depth (screen pixels) ────────────────────────────────
static constexpr float WALL_D = Iso::TH * 0.55f;


class GameMap
{
private:
    char m_grid[ROWS][COLS] = {};
    bool m_loaded = false;

    sf::Texture m_texBg;
    sf::Sprite* m_bgSprite = nullptr;

    // ── Textures for every tile type ─────────────────────────
    sf::Texture m_texGround;     // G  — mossy/grass stone
    sf::Texture m_texDark;       // D  — dark/charred/rusted ground
    sf::Texture m_texLava;       // L  — lava pool
    sf::Texture m_texWater;      // B  — water/ocean
    sf::Texture m_texGrey;       // R / T / CH_BUILT — grey cobblestone (tower slot)
    sf::Texture m_texPath;       // P / S / E — walkable path
    bool        m_spritesLoaded = false;

    // One reusable shape per face — points overwritten each draw call
    sf::ConvexShape m_top, m_left, m_right, m_hlTop, m_hlLeft, m_hlRight;

    // ── Wall colours per tile type ────────────────────────────
    // leftWall  = deep shadow face  (almost no light)
    // rightWall = ambient face      (slightly more light than left)
    struct TileColours { sf::Color top, leftWall, rightWall; };

    static TileColours tilecolours(char ch)
    {
        switch (ch)
        {
            // ── Path / Spawn / Exit ───────────────────────────────
        case CH_PATH:
            return { sf::Color(190,100, 45),
                     sf::Color(38, 18,  5),
                     sf::Color(62, 30, 10) };
        case CH_SPAWN:
            return { sf::Color(210,160, 40),
                     sf::Color(48, 30,  4),
                     sf::Color(72, 48,  8) };
        case CH_EXIT:
            return { sf::Color(190, 40, 40),
                     sf::Color(44,  6,  6),
                     sf::Color(68, 12, 12) };

            // ── Tower slot (R) and built tower ───────────────────
        case CH_TOWER:   // 'R' — available tower slot
            return { sf::Color(155,155,148),
                     sf::Color(26, 26, 24),
                     sf::Color(46, 46, 42) };
        case CH_BUILT:   // 'b' — placed tower (set at runtime, never in map file)
            return { sf::Color(90,160,155),
                     sf::Color(12, 28, 26),
                     sf::Color(22, 48, 44) };

            // ── Lava (L) ─────────────────────────────────────────
        case 'L':
            return { sf::Color(220, 60,  0),
                     sf::Color(80, 10,  0),
                     sf::Color(120, 20,  0) };

            // ── Water (B) ────────────────────────────────────────
        case 'B':
            return { sf::Color(20, 80, 180),
                     sf::Color(5, 18,  55),
                     sf::Color(10, 30,  90) };

            // ── Dark ground (D) ──────────────────────────────────
        case 'D':
            return { sf::Color(55, 40, 30),
                     sf::Color(12,  8,  5),
                     sf::Color(22, 16, 10) };

            // ── Ground (G) — default ─────────────────────────────
        default:
            return { sf::Color(85, 95, 55),
                     sf::Color(18, 22, 10),
                     sf::Color(32, 38, 18) };
        }
    }

    // ── Tint applied to the TOP FACE texture ─────────────────
    // White = no tint (show texture as-is).
    // Coloured = blend / highlight for special tiles.
    static sf::Color topTint(char ch)
    {
        switch (ch)
        {
        case CH_SPAWN: return sf::Color(255, 215, 80);   // golden entry glow
        case CH_EXIT:  return sf::Color(255, 80, 80);   // red exit glow
        case CH_BUILT: return sf::Color(120, 190, 170);   // cyan tower-built tint ('b')
        default:       return sf::Color::White;
        }
    }

    // ── Pick the right loaded texture for a tile ─────────────
    sf::Texture* textureFor(char ch)
    {
        if (!m_spritesLoaded) return nullptr;
        switch (ch)
        {
        case CH_PATH:
        case CH_SPAWN:
        case CH_EXIT:   return &m_texPath;
        case CH_TOWER:
        case CH_BUILT:  return &m_texGrey;
        case 'L':       return &m_texLava;
        case 'B':       return &m_texWater;
        case 'D':       return &m_texDark;
        default:        return &m_texGround;   // G and anything unknown
        }
    }

public:
    std::vector<sf::Vector2f> waypoints;
    sf::Vector2f spawnPt, exitPt;

    GameMap()
    {
        m_top.setPointCount(4);
        m_left.setPointCount(4);
        m_right.setPointCount(4);
        m_hlTop.setPointCount(4);
        m_hlLeft.setPointCount(4);
        m_hlRight.setPointCount(4);
    }

    // ── load ──────────────────────────────────────────────────
    // mapIdx: 0 = map1, 1 = map2, 2 = map3
    //
    // Asset paths (relative to executable, place PNGs here):
    //   assets/sprites/tiles/ground.png        ground2.png
    //   assets/sprites/tiles/ground_black.png  ground_hot.png  ground_rusted.png
    //   assets/sprites/tiles/lava.png
    //   assets/sprites/tiles/ocean_blue.png    ocean_sky.png
    //   assets/sprites/tiles/grey.png
    //   assets/sprites/tiles/path1.png         path2.png
    bool load(const std::string& txtFile, const std::string& /*unused*/, int mapIdx = 0)
    {
        m_loaded = false;
        std::ifstream in(txtFile);
        if (!in) { std::cout << "Cannot open: " << txtFile << "\n"; return false; }

        std::string line; int row = 0;
        while (std::getline(in, line) && row < ROWS)
        {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            for (int c = 0; c < COLS && c < (int)line.size(); ++c) m_grid[row][c] = line[c];
            for (int c = (int)line.size(); c < COLS; ++c) m_grid[row][c] = CH_GROUND;
            ++row;
        }
        for (; row < ROWS; ++row) for (int c = 0; c < COLS; ++c) m_grid[row][c] = CH_GROUND;

        // ── Select per-map texture variants ──────────────────
        //  Map1 (idx 0): classic green ground, tan path, black dark, blue ocean
        //  Map2 (idx 1): alternate green ground2, sandy path2, hot dark, sky ocean
        //  Map3 (idx 2): green ground again, tan path, rusted dark, blue ocean
        const std::string base = "assets/sprites/tiles/";

        std::string groundFile, darkFile, waterFile, pathFile;

        switch (mapIdx)
        {
        case 1:   // map2 — warmer, more desert/sky feel
            groundFile = base + "ground2.png";
            darkFile = base + "ground_hot.png";
            waterFile = base + "ocean_sky.png";
            pathFile = base + "path2.png";
            break;
        case 2:   // map3 — rusted, battle-worn
            groundFile = base + "ground.png";
            darkFile = base + "ground_rusted.png";
            waterFile = base + "ocean_blue.png";
            pathFile = base + "path1.png";
            break;
        default:  // map1 — standard dungeon
            groundFile = base + "ground.png";
            darkFile = base + "ground_black.png";
            waterFile = base + "ocean_blue.png";
            pathFile = base + "path1.png";
            break;
        }

        // Shared across all maps
        std::string lavaFile = base + "lava.png";
        std::string greyFile = base + "grey.png";

        bool ok = true;
        ok &= m_texGround.loadFromFile(groundFile);
        ok &= m_texDark.loadFromFile(darkFile);
        ok &= m_texLava.loadFromFile(lavaFile);
        ok &= m_texWater.loadFromFile(waterFile);
        ok &= m_texGrey.loadFromFile(greyFile);
        ok &= m_texPath.loadFromFile(pathFile);
        m_spritesLoaded = ok;

        if (m_spritesLoaded)
        {
            // Keep pixel-art crisp — no bilinear blur
            for (sf::Texture* t : { &m_texGround, &m_texDark, &m_texLava,
                                     &m_texWater, &m_texGrey, &m_texPath })
                t->setSmooth(false);
            std::cout << "[GameMap] All tile textures loaded (mapIdx=" << mapIdx << ").\n";
        }
        else
        {
            std::cout << "[GameMap] One or more tile PNGs missing — shape fallback.\n";
        }

        // ── Load background image for this map ───────────────
        delete m_bgSprite;
        m_bgSprite = nullptr;
        std::string bgFile = "assets/sprites/map_bg/map" + std::to_string(mapIdx + 1) + ".png";
        if (m_texBg.loadFromFile(bgFile))
        {
            m_bgSprite = new sf::Sprite(m_texBg);
            sf::Vector2u texSize = m_texBg.getSize();
            m_bgSprite->setScale({ (float)WIN_W / texSize.x, (float)WIN_H / texSize.y });
        }

        buildPath();
        m_loaded = true;
        return true;
    }

    // ── render ────────────────────────────────────────────────
    // Painter's algorithm: back rows first, left columns first.
    // Per tile: LEFT WALL → RIGHT WALL → TOP FACE.
    void render(sf::RenderWindow& win)
    {
        if (m_bgSprite) 
            win.draw(*m_bgSprite);

        for (int r = 0; r < ROWS; ++r)
            for (int c = 0; c < COLS; ++c)
                drawTile(win, m_grid[r][c], Iso::tileToScreen(r, c));
    }

    void renderBuildHighlights(sf::RenderWindow& win)
    {
        for (int r = 0; r < ROWS; ++r)
            for (int c = 0; c < COLS; ++c)
                if (m_grid[r][c] == CH_TOWER)
                    drawHighlight(win, Iso::tileToScreen(r, c));
    }

    bool canBuild(int r, int c) const
    {
        return r >= 0 && r < ROWS && c >= 0 && c < COLS && m_grid[r][c] == CH_TOWER;
    }
    void markBuilt(int r, int c)
    {
        if (r >= 0 && r < ROWS && c >= 0 && c < COLS) m_grid[r][c] = CH_BUILT;
    }
    void markFree(int r, int c)
    {
        if (r >= 0 && r < ROWS && c >= 0 && c < COLS) m_grid[r][c] = CH_TOWER;
    }

    static sf::Vector2f tileCentre(int row, int col)
    {
        return { (col + 0.5f) * TILE_W, (row + 0.5f) * TILE_H };
    }

    static void pixelToTile(float px, float py, int& outRow, int& outCol)
    {
        Iso::screenToTile(px, py, outRow, outCol);
    }

    bool isLoaded() const { return m_loaded; }

    ~GameMap()
    { 
       if(m_bgSprite) delete m_bgSprite;
    }

private:

    // ── Geometry helpers ──────────────────────────────────────
    // sc = tileToScreen result = ISO CENTRE of the tile's top diamond.
    //
    // Diamond vertices:
    //   Vtop   = sc + (  0,  -TH/2 )
    //   Vright = sc + (+TW/2,  0   )
    //   Vbot   = sc + (  0,  +TH/2 )   ← front point / waist
    //   Vleft  = sc + (-TW/2,  0   )
    //
    // Left wall  = Vleft, Vbot,   Vbot+(0,D),   Vleft+(0,D)
    // Right wall = Vbot,  Vright, Vright+(0,D), Vbot+(0,D)

    static void setTopPoints(sf::ConvexShape& s, sf::Vector2f sc)
    {
        const float hw = Iso::TW * 0.5f, hh = Iso::TH * 0.5f;
        s.setPoint(0, { sc.x,      sc.y - hh });   // top
        s.setPoint(1, { sc.x + hw, sc.y });   // right
        s.setPoint(2, { sc.x,      sc.y + hh });   // bottom
        s.setPoint(3, { sc.x - hw, sc.y });   // left
    }

    static void setLeftWall(sf::ConvexShape& s, sf::Vector2f sc)
    {
        const float hw = Iso::TW * 0.5f, hh = Iso::TH * 0.5f;
        sf::Vector2f tl{ sc.x - hw, sc.y };   // Vleft
        sf::Vector2f tr{ sc.x,      sc.y + hh };   // Vbot
        s.setPoint(0, tl);
        s.setPoint(1, tr);
        s.setPoint(2, { tr.x, tr.y + WALL_D });
        s.setPoint(3, { tl.x, tl.y + WALL_D });
    }

    static void setRightWall(sf::ConvexShape& s, sf::Vector2f sc)
    {
        const float hw = Iso::TW * 0.5f, hh = Iso::TH * 0.5f;
        sf::Vector2f tl{ sc.x,      sc.y + hh };   // Vbot
        sf::Vector2f tr{ sc.x + hw, sc.y };   // Vright
        s.setPoint(0, tl);
        s.setPoint(1, tr);
        s.setPoint(2, { tr.x, tr.y + WALL_D });
        s.setPoint(3, { tl.x, tl.y + WALL_D });
    }

    // ── drawTile ──────────────────────────────────────────────
    // Draw order: left wall → right wall → top face (painter's algorithm).
    // Walls use solid dark colours only — no texture — so shadows stay deep.
    // Top face is textured from the appropriate PNG for this tile type.
    void drawTile(sf::RenderWindow& win, char ch, sf::Vector2f sc)
    {
        TileColours col = tilecolours(ch);
        sf::Texture* tex = textureFor(ch);

        // --- Left wall (shadow face — darkest) ---
        setLeftWall(m_left, sc);
        m_left.setTexture(nullptr);
        m_left.setOutlineThickness(0.f);
        m_left.setFillColor(col.leftWall);
        win.draw(m_left);

        // --- Right wall (ambient face — slightly lighter) ---
        setRightWall(m_right, sc);
        m_right.setTexture(nullptr);
        m_right.setOutlineThickness(0.f);
        m_right.setFillColor(col.rightWall);
        win.draw(m_right);

        // --- Top face (fully lit, textured) ---
        setTopPoints(m_top, sc);
        m_top.setOutlineThickness(0.f);
        if (tex)
        {
            sf::Vector2u sz = tex->getSize();
            m_top.setTexture(tex);
            m_top.setTextureRect(sf::IntRect({ 0, 0 }, (sf::Vector2i)sz));
            m_top.setFillColor(topTint(ch));
        }
        else
        {
            m_top.setTexture(nullptr);
            m_top.setFillColor(col.top);
        }
        win.draw(m_top);
    }

    // ── drawHighlight (tower placement overlay) ───────────────
    void drawHighlight(sf::RenderWindow& win, sf::Vector2f sc)
    {
        setLeftWall(m_hlLeft, sc);
        m_hlLeft.setTexture(nullptr);
        m_hlLeft.setFillColor(sf::Color(180, 160, 0, 120));
        m_hlLeft.setOutlineThickness(0.f);
        win.draw(m_hlLeft);

        setRightWall(m_hlRight, sc);
        m_hlRight.setTexture(nullptr);
        m_hlRight.setFillColor(sf::Color(200, 180, 0, 120));
        m_hlRight.setOutlineThickness(0.f);
        win.draw(m_hlRight);

        setTopPoints(m_hlTop, sc);
        m_hlTop.setTexture(nullptr);
        m_hlTop.setFillColor(sf::Color(255, 220, 50, 90));
        m_hlTop.setOutlineColor(sf::Color(255, 220, 50, 220));
        m_hlTop.setOutlineThickness(1.5f);
        win.draw(m_hlTop);
    }

    // ── buildPath ─────────────────────────────────────────────
    // BFS from S → E along P/S/E tiles to extract ordered waypoints.
    void buildPath()
    {
        waypoints.clear();
        int sr = -1, sc_ = -1;
        for (int r = 0; r < ROWS && sr < 0; ++r)
            for (int c = 0; c < COLS && sr < 0; ++c)
                if (m_grid[r][c] == CH_SPAWN) { sr = r; sc_ = c; }
        if (sr < 0) { std::cout << "No S tile found!\n"; return; }
        spawnPt = tileCentre(sr, sc_);

        int er = -1, ec = -1;
        for (int r = 0; r < ROWS && er < 0; ++r)
            for (int c = 0; c < COLS && er < 0; ++c)
                if (m_grid[r][c] == CH_EXIT) { er = r; ec = c; }
        if (er < 0) { std::cout << "No E tile found!\n"; return; }
        exitPt = tileCentre(er, ec);

        int  par[ROWS][COLS][2];
        bool vis[ROWS][COLS] = {};
        for (int r = 0; r < ROWS; ++r)
            for (int c = 0; c < COLS; ++c)
                par[r][c][0] = par[r][c][1] = -1;

        std::vector<std::pair<int, int>> q;
        q.reserve(ROWS * COLS);
        q.push_back({ sr, sc_ }); vis[sr][sc_] = true;
        int head = 0; bool found = false;
        const int dr[] = { 0, 0, 1,-1 }, dc[] = { 1,-1, 0, 0 };

        while (head < (int)q.size() && !found)
        {
            auto [r, c] = q[head++];
            for (int d = 0; d < 4; ++d)
            {
                int nr = r + dr[d], nc = c + dc[d];
                if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS || vis[nr][nc]) continue;
                char ch = m_grid[nr][nc];
                if (ch == CH_PATH || ch == CH_EXIT || ch == CH_SPAWN)
                {
                    vis[nr][nc] = true;
                    par[nr][nc][0] = r; par[nr][nc][1] = c;
                    q.push_back({ nr, nc });
                    if (ch == CH_EXIT) { found = true; break; }
                }
            }
        }
        if (!found) { std::cout << "BFS path-finding failed!\n"; return; }

        // Reconstruct path from exit back to spawn, then reverse
        std::vector<std::pair<int, int>> raw;
        int r = er, c = ec;
        while (r >= 0) { raw.push_back({ r,c }); int pr = par[r][c][0], pc = par[r][c][1]; r = pr; c = pc; }
        for (int lo = 0, hi = (int)raw.size() - 1; lo < hi; ++lo, --hi) std::swap(raw[lo], raw[hi]);

        if (raw.size() < 2) return;

        // Emit only corner waypoints (direction changes) + start + end
        waypoints.push_back(tileCentre(raw[0].first, raw[0].second));
        for (int i = 1; i < (int)raw.size() - 1; ++i)
        {
            int dr1 = raw[i].first - raw[i - 1].first, dc1 = raw[i].second - raw[i - 1].second;
            int dr2 = raw[i + 1].first - raw[i].first, dc2 = raw[i + 1].second - raw[i].second;
            if (dr1 != dr2 || dc1 != dc2)
                waypoints.push_back(tileCentre(raw[i].first, raw[i].second));
        }
        waypoints.push_back(tileCentre(raw.back().first, raw.back().second));
        std::cout << "[GameMap] Path built: " << waypoints.size() << " waypoints.\n";
    }
};