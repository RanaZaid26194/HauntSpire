#pragma once
#include "Constants.h"
#include "AssetManager.h"
#include <SFML/Graphics.hpp>
#include <string>
#include <cstdint>
#include <algorithm>
#include <cmath>

// ============================================================
//  HUD  -  Floating card overlay (Option C).
//
//  No bottom strip — the map fills the full window.
//
//  LEFT SIDE  : 3 stat cards stacked vertically (top-left).
//               Each card: dark semi-transparent panel,
//               coloured left-edge accent stripe, icon + number.
//
//  RIGHT SIDE : 3 circular action buttons in a horizontal row
//               (top-right): Mute · Restart · Pause.
//               Hover → pulsing accent ring.
//
//  CENTRE-TOP : Wave label + build-mode hint (subtle, small).
//
//  ── TUNING ───────────────────────────────────────────────────
//  All sizes, positions and colours live in the LAYOUT CONSTANTS
//  block immediately below. No need to touch the class body.
// ============================================================


// ════════════════════════════════════════════════════════════
//  LAYOUT CONSTANTS  –  edit freely
// ════════════════════════════════════════════════════════════

// ── Stat cards (top-left, stacked vertically) ────────────────
static constexpr float CARD_MARGIN_X = 12.f;   // gap from left screen edge
static constexpr float CARD_MARGIN_Y = 12.f;   // gap from top screen edge
static constexpr float CARD_W = 158.f;  // card width  (px)
static constexpr float CARD_H = 52.f;   // card height (px)
static constexpr float CARD_GAP = 8.f;    // vertical gap between cards
static constexpr float CARD_BG_ALPHA = 195.f;  // card background opacity (0-255)
static constexpr float CARD_STRIPE_W = 4.f;    // left accent stripe width (px)
static constexpr float CARD_ICON_SIZE = 50.f;   // icon longest-edge size (px)
static constexpr float CARD_ICON_PAD = 10.f;   // padding: stripe → icon centre
static constexpr unsigned CARD_TEXT_SZ = 22;    // stat value font size

// Accent colours per stat
static constexpr sf::Color ACCENT_GOLD{ 255, 200,  40, 255 };
static constexpr sf::Color ACCENT_LIVES{ 220,  60,  60, 255 };
static constexpr sf::Color ACCENT_SCORE{ 60, 190, 255, 255 };

// ── Action buttons (top-right, horizontal row) ───────────────
static constexpr float BTN_RADIUS = 26.5f;   // circle radius (px)
static constexpr float BTN_ICON_SIZE = 65.f;   // icon size inside circle (px)
static constexpr float BTN_MARGIN_X = 14.f;   // gap from right screen edge
static constexpr float BTN_MARGIN_Y = 14.f;   // gap from top screen edge
static constexpr float BTN_GAP = 10.f;   // gap between circle edges
static constexpr float BTN_BG_ALPHA = 195.f;  // circle bg opacity
// Accent colours per button (left→right: Mute, Restart, Pause)
static constexpr sf::Color BTN_ACCENT_MUTE{ 100, 180, 255, 255 };
static constexpr sf::Color BTN_ACCENT_RESTART{ 255, 160,  60, 255 };
static constexpr sf::Color BTN_ACCENT_PAUSE{ 80, 220, 120, 255 };

// ── Centre-top wave badge image ───────────────────────────────
static constexpr float     WAVE_IMG_H = 110.f;   // ← displayed height (px) — edit to resize the badge
static constexpr float     WAVE_IMG_Y = 2.f;    // ← Y gap from top of screen

// ── Centre-top wave / build text ─────────────────────────────
static constexpr float     WAVE_TEXT_Y = 14.f;  // Y from top of screen (build-hint only now)
static constexpr unsigned  WAVE_TEXT_SZ = 17;    // font size

// ── Transient "SPACE" hint (bottom-centre) ───────────────────
static constexpr float    HINT_TEXT_X = WIN_W * 0.5f;
static constexpr float    HINT_TEXT_Y = WIN_H - 52.f;
static constexpr unsigned HINT_TEXT_SZ = 20;
static constexpr float    HINT_DURATION = 4.0f;   // seconds visible
static constexpr float    HINT_FADE_TIME = 1.2f;   // fade-out duration

// Legacy constant — keeps any Game.h code that references HUD_Y compiling.
// With MAP_H == WIN_H there is no bottom strip, so this is just WIN_H.
static constexpr float HUD_Y = (float)WIN_H;

// ════════════════════════════════════════════════════════════


class HUD
{
private:
    // ── Texture pointers (non-owning, from AssetManager) ──────
    sf::Texture* m_pCoinTex = nullptr;
    sf::Texture* m_pLivesTex = nullptr;
    sf::Texture* m_pScoreTex = nullptr;
    sf::Texture* m_pPauseTex = nullptr;   // pause.png   – shown while Playing
    sf::Texture* m_pPlayTex = nullptr;   // play.png    – shown while Paused
    sf::Texture* m_pRestartTex = nullptr;
    sf::Texture* m_pMuteTex = nullptr;   // mute_uncut.png  (sound ON)
    sf::Texture* m_pMuteCutTex = nullptr;   // mute_cut.png    (sound OFF / muted)
    sf::Texture* m_pWaveCountTex[5] = {};   // wave badges 1-5 (non-owning)
    sf::Font* m_pFont = nullptr;   // gothic / main font
    sf::Font* m_pFontUI = nullptr;   // orbitron / ui font

    // ── Sprites (one per icon — positioned every render call) ──
    sf::Sprite* m_coinSpr = nullptr;
    sf::Sprite* m_livesSpr = nullptr;
    sf::Sprite* m_scoreSpr = nullptr;
    sf::Sprite* m_muteSpr = nullptr;
    sf::Sprite* m_restartSpr = nullptr;
    sf::Sprite* m_pauseSpr = nullptr;
    sf::Sprite* m_waveCountSpr = nullptr;   // current wave badge

    // ── Text objects ──────────────────────────────────────────
    sf::Text* m_goldText = nullptr;
    sf::Text* m_livesText = nullptr;
    sf::Text* m_scoreText = nullptr;
    sf::Text* m_waveText = nullptr;
    sf::Text* m_buildText = nullptr;
    sf::Text* m_hintText = nullptr;

    // ── State ─────────────────────────────────────────────────
    float m_hintTimer = 0.f;
    bool  m_hintActive = false;
    int   m_btnHover = -1;    // 0=mute 1=restart 2=pause; -1=none
    float m_hoverPulse = 0.f;   // time accumulator for ring pulse
    int   m_lastWave = -1;     // tracks which badge is currently loaded

    // Cached values — only rebuild sf::Text strings when they change
    int m_lastGold = -9999;
    int m_lastLives = -9999;
    int m_lastScore = -9999;

    // ── Button hit rects (computed once, reused for hit-testing) ──
    sf::FloatRect m_btnRects[3];

    // ─────────────────────────────────────────────────────────
    //  Internal helpers
    // ─────────────────────────────────────────────────────────

    static sf::Sprite* makeSprite(sf::Texture* tex)
    {
        return new sf::Sprite(*tex);
    }

    static sf::Text* makeText(sf::Font* font, unsigned sz, sf::Color col,
        const std::string& str = "")
    {
        auto* t = new sf::Text(*font);
        t->setCharacterSize(sz);
        t->setFillColor(col);
        if (!str.empty()) t->setString(str);
        return t;
    }

    // Place a sprite so its longest edge == targetPx, centred on (cx, cy).
    static void placeIcon(sf::Sprite* spr, sf::Texture* tex,
        float cx, float cy, float targetPx)
    {
        if (!spr || !tex) return;
        sf::Vector2u sz = tex->getSize();
        float big = (float)std::max(sz.x, sz.y);
        float sc = targetPx / big;
        spr->setScale({ sc, sc });
        spr->setOrigin({ sz.x * 0.5f, sz.y * 0.5f });
        spr->setPosition({ cx, cy });
    }

    // Returns the screen-centre of button[idx].
    // Layout: idx 0=Mute (leftmost) → idx 2=Pause (rightmost).
    sf::Vector2f btnCentre(int idx) const
    {
        float diameter = BTN_RADIUS * 2.f;
        // Rightmost edge of the button row
        float rowRight = (float)WIN_W - BTN_MARGIN_X - BTN_RADIUS;
        float rowY = BTN_MARGIN_Y + BTN_RADIUS;
        // idx 2 is at rowRight, idx 1 one step left, idx 0 two steps left
        float cx = rowRight - (float)(2 - idx) * (diameter + BTN_GAP);
        return { cx, rowY };
    }

    // ── Draw one stat card ─────────────────────────────────────
    void drawStatCard(sf::RenderWindow& win,
        sf::Sprite* icon, sf::Texture* tex,
        sf::Text* valTxt,
        float x, float y,
        sf::Color accent) const
    {
        // Shadow
        {
            sf::RectangleShape sh({ CARD_W, CARD_H });
            sh.setPosition({ x + 3.f, y + 3.f });
            sh.setFillColor(sf::Color(0, 0, 0, 70));
            win.draw(sh);
        }

        // Background
        {
            sf::RectangleShape bg({ CARD_W, CARD_H });
            bg.setPosition({ x, y });
            bg.setFillColor(sf::Color(8, 10, 20,
                static_cast<uint8_t>(CARD_BG_ALPHA)));
            win.draw(bg);
        }

        // Left accent stripe
        {
            sf::RectangleShape stripe({ CARD_STRIPE_W, CARD_H });
            stripe.setPosition({ x, y });
            stripe.setFillColor(sf::Color(accent.r, accent.g, accent.b, 235));
            win.draw(stripe);
        }

        // Subtle top-edge highlight
        {
            sf::RectangleShape hi({ CARD_W, 1.f });
            hi.setPosition({ x, y });
            hi.setFillColor(sf::Color(255, 255, 255, 22));
            win.draw(hi);
        }

        // Icon
        float iconCX = x + CARD_STRIPE_W + CARD_ICON_PAD + CARD_ICON_SIZE * 0.5f;
        float iconCY = y + CARD_H * 0.5f;
        placeIcon(icon, tex, iconCX, iconCY, CARD_ICON_SIZE);
        if (icon) win.draw(*icon);

        // Value text — vertically centred inside card
        if (valTxt)
        {
            sf::FloatRect tb = valTxt->getLocalBounds();
            float tx = iconCX + CARD_ICON_SIZE * 0.5f + 10.f;
            float ty = y + (CARD_H - tb.size.y) * 0.5f - tb.position.y;
            valTxt->setPosition({ tx, ty });
            win.draw(*valTxt);
        }
    }

    // ── Draw one circular action button ───────────────────────
    void drawActionBtn(sf::RenderWindow& win,
        sf::Sprite* icon, sf::Texture* tex,
        float cx, float cy,
        int idx, sf::Color accent) const
    {
        bool hovered = (m_btnHover == idx);

        // Shadow
        {
            sf::CircleShape sh(BTN_RADIUS);
            sh.setOrigin({ BTN_RADIUS, BTN_RADIUS });
            sh.setPosition({ cx + 2.f, cy + 3.f });
            sh.setFillColor(sf::Color(0, 0, 0, 65));
            win.draw(sh);
        }

        // Circle background
        {
            uint8_t a = hovered
                ? static_cast<uint8_t>(std::min(255.f, BTN_BG_ALPHA + 45.f))
                : static_cast<uint8_t>(BTN_BG_ALPHA);
            sf::CircleShape circ(BTN_RADIUS);
            circ.setOrigin({ BTN_RADIUS, BTN_RADIUS });
            circ.setPosition({ cx, cy });
            circ.setFillColor(sf::Color(8, 10, 20, a));
            win.draw(circ);
        }

        // Accent ring
        if (hovered)
        {
            // Pulsing glow ring when hovered
            float pulse = 0.65f + 0.35f * std::sin(m_hoverPulse * 4.5f);
            uint8_t ra = static_cast<uint8_t>(220.f * pulse);
            sf::CircleShape ring(BTN_RADIUS + 2.5f);
            ring.setOrigin({ BTN_RADIUS + 2.5f, BTN_RADIUS + 2.5f });
            ring.setPosition({ cx, cy });
            ring.setFillColor(sf::Color(0, 0, 0, 0));
            ring.setOutlineColor(sf::Color(accent.r, accent.g, accent.b, ra));
            ring.setOutlineThickness(2.f);
            win.draw(ring);
        }
        else
        {
            // Always-visible faint static ring
            sf::CircleShape ring(BTN_RADIUS);
            ring.setOrigin({ BTN_RADIUS, BTN_RADIUS });
            ring.setPosition({ cx, cy });
            ring.setFillColor(sf::Color(0, 0, 0, 0));
            ring.setOutlineColor(sf::Color(255, 255, 255, 30));
            ring.setOutlineThickness(1.f);
            win.draw(ring);
        }

        // Icon
        placeIcon(icon, tex, cx, cy, BTN_ICON_SIZE);
        if (icon)
        {
            icon->setColor(sf::Color(255, 255, 255, hovered ? 255 : 200));
            win.draw(*icon);
        }
    }

public:
    // ── Constructor ───────────────────────────────────────────
    explicit HUD(AssetManager& assets)
    {
        m_pCoinTex = &assets.getCoin();
        m_pLivesTex = &assets.getLives();
        m_pScoreTex = &assets.getScore();
        m_pPauseTex = &assets.getPauseIcon();
        m_pPlayTex = &assets.getPlayIcon();
        m_pRestartTex = &assets.getRestartIcon();
        m_pMuteTex = &assets.getMuteIcon();
        m_pMuteCutTex = &assets.getMuteCutIcon();
        for (int i = 0; i < 5; ++i)
            m_pWaveCountTex[i] = &assets.getWaveCount(i + 1);
        m_pFont = &assets.getFontGothic();
        m_pFontUI = &assets.getFontOrbitron();

        // Stat sprites
        m_coinSpr = makeSprite(m_pCoinTex);
        m_livesSpr = makeSprite(m_pLivesTex);
        m_scoreSpr = makeSprite(m_pScoreTex);

        // Button sprites
        m_muteSpr = makeSprite(m_pMuteTex);
        m_restartSpr = makeSprite(m_pRestartTex);
        m_pauseSpr = makeSprite(m_pPauseTex);

        // Wave badge sprite — starts on wave 1
        m_waveCountSpr = makeSprite(m_pWaveCountTex[0]);
        m_lastWave = 1;

        // Stat value texts
        m_goldText = makeText(m_pFont, CARD_TEXT_SZ, ACCENT_GOLD);
        m_livesText = makeText(m_pFont, CARD_TEXT_SZ, ACCENT_LIVES);
        m_scoreText = makeText(m_pFont, CARD_TEXT_SZ, ACCENT_SCORE);

        // Wave + build texts
        m_waveText = makeText(m_pFontUI, WAVE_TEXT_SZ,
            sf::Color(210, 210, 210, 185));
        m_buildText = makeText(m_pFontUI, 15,
            sf::Color(190, 190, 190, 200));

        // Hint text
        m_hintText = makeText(m_pFont, HINT_TEXT_SZ,
            sf::Color(255, 255, 255, 255),
            "SPACE -> Opens Tower Menu");
        {
            sf::FloatRect hb = m_hintText->getLocalBounds();
            m_hintText->setOrigin({ hb.size.x * 0.5f, 0.f });
            m_hintText->setPosition({ HINT_TEXT_X, HINT_TEXT_Y });
        }

        // Pre-compute button hit rects
        for (int i = 0; i < 3; ++i)
        {
            sf::Vector2f c = btnCentre(i);
            m_btnRects[i] = sf::FloatRect(
                { c.x - BTN_RADIUS, c.y - BTN_RADIUS },
                { BTN_RADIUS * 2.f,  BTN_RADIUS * 2.f });
        }
    }

    // ── Destructor ────────────────────────────────────────────
    ~HUD()
    {
        delete m_coinSpr;    delete m_livesSpr;   delete m_scoreSpr;
        delete m_muteSpr;    delete m_restartSpr;  delete m_pauseSpr;
        delete m_waveCountSpr;
        delete m_goldText;   delete m_livesText;   delete m_scoreText;
        delete m_waveText;   delete m_buildText;   delete m_hintText;
    }

    // ── resetHint ─────────────────────────────────────────────
    void resetHint()
    {
        m_hintTimer = 0.f;
        m_hintActive = true;
    }

    // ── notifyMouseMoved ──────────────────────────────────────
    // Forward every MouseMoved event from Game so hover works.
    void notifyMouseMoved(sf::Vector2f pos)
    {
        m_btnHover = -1;
        for (int i = 0; i < 3; ++i)
            if (m_btnRects[i].contains(pos)) { m_btnHover = i; break; }
    }

    // ── update ────────────────────────────────────────────────
    void update(float dt,
        int gold, int lives, int score,
        int wave, int totalWaves, const std::string& waveName,
        bool buildMode = false,
        const std::string& selectedName = "")
    {
        m_hoverPulse += dt;

        // Stat strings — only rebuild when values change
        if (gold != m_lastGold)
        {
            m_lastGold = gold;  if (m_goldText)  m_goldText->setString(std::to_string(gold));
        }
        if (lives != m_lastLives)
        {
            m_lastLives = lives; if (m_livesText) m_livesText->setString(std::to_string(lives));
        }
        if (score != m_lastScore)
        {
            m_lastScore = score; if (m_scoreText) m_scoreText->setString(std::to_string(score));
        }

        if (m_waveText)
            m_waveText->setString("Wave " + std::to_string(wave)
                + " / " + std::to_string(totalWaves)
                + "   " + waveName);

        // Swap the wave-count badge if the wave changed
        if (wave != m_lastWave && m_waveCountSpr)
        {
            int idx = std::max(0, std::min(4, wave - 1));
            m_waveCountSpr->setTexture(*m_pWaveCountTex[idx], /*resetRect=*/true);
            m_lastWave = wave;
        }

        if (m_buildText)
        {
            if (buildMode && !selectedName.empty())
                m_buildText->setString(
                    "Placing: " + selectedName
                    + "   \u2502   click a tile   \u2502   ESC to cancel");
            else
                m_buildText->setString("");
        }

        // Hint timer / fade
        if (m_hintActive && m_hintText)
        {
            m_hintTimer += dt;
            float total = HINT_DURATION + HINT_FADE_TIME;
            if (m_hintTimer >= total)
            {
                m_hintActive = false;
            }
            else if (m_hintTimer >= HINT_DURATION)
            {
                float fp = (m_hintTimer - HINT_DURATION) / HINT_FADE_TIME;
                uint8_t a = static_cast<uint8_t>(255.f * (1.f - fp));
                m_hintText->setFillColor(sf::Color(255, 255, 255, a));
            }
            else
            {
                m_hintText->setFillColor(sf::Color(255, 255, 255, 255));
            }
        }
    }

    // ── render ────────────────────────────────────────────────
    void render(sf::RenderWindow& win, bool isMuted = false, bool isPaused = false)
    {
        // ── Stat cards (top-left) ─────────────────────────────
        float cy = CARD_MARGIN_Y;

        drawStatCard(win, m_coinSpr, m_pCoinTex,
            m_goldText, CARD_MARGIN_X, cy, ACCENT_GOLD);
        cy += CARD_H + CARD_GAP;

        drawStatCard(win, m_livesSpr, m_pLivesTex,
            m_livesText, CARD_MARGIN_X, cy, ACCENT_LIVES);
        cy += CARD_H + CARD_GAP;

        drawStatCard(win, m_scoreSpr, m_pScoreTex,
            m_scoreText, CARD_MARGIN_X, cy, ACCENT_SCORE);

        // ── Wave count badge (top-centre) ────────────────────────
        if (m_waveCountSpr && m_pWaveCountTex[0])
        {
            sf::Vector2u tsz = m_pWaveCountTex[std::max(0, std::min(4, m_lastWave - 1))]->getSize();
            // Scale so height == WAVE_IMG_H (preserves aspect ratio)
            float sc = WAVE_IMG_H / (float)std::max(1u, tsz.y);
            m_waveCountSpr->setScale({ sc, sc });
            m_waveCountSpr->setOrigin({ tsz.x * 0.5f, 0.f });
            m_waveCountSpr->setPosition({ WIN_W * 0.5f, WAVE_IMG_Y });
            win.draw(*m_waveCountSpr);
        }

        // ── Action buttons (top-right) ─────────────────────────
        // Swap mute icon: mute_cut when muted, mute_uncut when sound is on
        if (m_muteSpr && m_pMuteTex && m_pMuteCutTex)
        {
            sf::Texture* muteTexToUse = isMuted ? m_pMuteCutTex : m_pMuteTex;
            m_muteSpr->setTexture(*muteTexToUse, /*resetRect=*/true);
        }
        // Swap pause/play icon: play.png when paused (to resume), pause.png when playing
        if (m_pauseSpr && m_pPauseTex && m_pPlayTex)
        {
            sf::Texture* pauseTexToUse = isPaused ? m_pPlayTex : m_pPauseTex;
            m_pauseSpr->setTexture(*pauseTexToUse, /*resetRect=*/true);
        }

        const sf::Color accents[3] = {
            BTN_ACCENT_MUTE, BTN_ACCENT_RESTART, BTN_ACCENT_PAUSE
        };
        sf::Sprite* sprites[3] = { m_muteSpr,    m_restartSpr,  m_pauseSpr };
        sf::Texture* textures[3] = { m_pMuteTex,   m_pRestartTex, m_pPauseTex };

        for (int i = 0; i < 3; ++i)
        {
            sf::Vector2f c = btnCentre(i);
            drawActionBtn(win, sprites[i], textures[i],
                c.x, c.y, i, accents[i]);
        }

        // ── Transient hint ────────────────────────────────────
        if (m_hintActive && m_hintText)
            win.draw(*m_hintText);
    }

    // ── Hit-test helpers (call from Game on mouse-press) ──────
    bool isPauseClicked(sf::Vector2f p) const { return m_btnRects[2].contains(p); }
    bool isRestartClicked(sf::Vector2f p) const { return m_btnRects[1].contains(p); }
    bool isMuteClicked(sf::Vector2f p) const { return m_btnRects[0].contains(p); }

    // isClickOnHUD: no strip exists, so nothing blocks map clicks.
    bool isClickOnHUD(sf::Vector2f) const { return false; }
};