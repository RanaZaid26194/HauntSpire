#pragma once
#include "Constants.h"
#include "IsoHelper.h"
#include "AssetManager.h"
#include "AudioManager.h"
#include "GameMap.h"
#include "Enemy.h"
#include "Tower.h"
#include "Projectile.h"
#include "WaveManager.h"
#include "Leaderboard.h"
#include "Splash.h"
#include "HUD.h"
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <iostream>

// ============================================================
//  Game  -  Top-level controller.
//
//  Screen flow:
//    Loading -> Menu -> NameEntry -> MapSelect -> Instructions
//    -> Playing <-> Paused -> GameOver / Victory -> Leaderboard -> Menu
//
//  Tower build flow (SPACE-based, no HUD):
//    [SPACE] opens a picker overlay showing 5 tower options
//    Click a row  --> tower type selected, overlay closes
//    Click a highlighted T tile on the map --> tower placed
//    [SPACE] / ESC / right-click --> cancel at any stage
//
//  Wave flow (fully automatic):
//    startGame() calls beginFirstWave() which arms the auto-start timer
//    WaveManager counts down and starts wave 1 automatically
//    After each wave clears, notifyCleared() arms the next countdown
//    No SPACE required to advance waves
// ============================================================

// One entry in the SPACE tower-picker overlay
struct TowerOption
{
    int         kind;
    int         cost;
    std::string name;
    std::string desc;
};

class Game
{
private:
    sf::RenderWindow m_win;
    sf::Clock        m_clock;
    AssetManager     m_assets;
    AudioManager     m_audio;

    int m_screen;

    // Reused for all full-screen background images
    sf::Sprite* m_fullSprite = nullptr;

    // ── Core gameplay objects ─────────────────────────────────
    GameMap      m_map;
    WaveManager  m_waves;
    Leaderboard  m_scores;
    HUD* m_hud = nullptr;

    std::vector<Enemy*>      m_enemies;
    std::vector<Tower*>      m_towers;
    std::vector<Projectile*> m_projs;

    int m_gold;
    int m_lives;
    int m_score;
    int m_mapIdx = 0;

    // ── Tower selection state ─────────────────────────────────
    // m_selectedTower: -1 = nothing selected, else a TKind:: value
    int  m_selectedTower = -1;
    bool m_pickerOpen = false;   // true while the SPACE overlay is on screen

    TowerOption m_towerOptions[5] =
    {
        { TKind::Cannon,     TCost::Cannon,     "Hellfire Cannon",
          "High dmg  |  Slow fire  |  Good vs Tanks" },
        { TKind::MachineGun, TCost::MachineGun, "Chainfire Turret",
          "Low dmg   |  Rapid fire |  Good vs Swarms" },
        { TKind::Slow,       TCost::Slow,       "Curse of Lethargy",
          "Slows enemies in area  |  No direct dmg" },
        { TKind::Sniper,     TCost::Sniper,     "Deadeye Tower",
          "Very long range  |  Single target  |  High dmg" },
        { TKind::Summoner,   TCost::Summoner,   "Necromantic Altar",
          "Twin homing bolts  |  Unique mechanic" },
    };

    // ── Fan-spread picker state ───────────────────────────────
    //
    //  Layout: 5 cards arranged in a fan arc at the bottom-centre
    //  of the screen.  The "active" card lifts up and grows;
    //  the others stay fanned behind it.
    //
    //  Animation phases (m_fanPhase):
    //    0 = IDLE     – fan is visible, player browsing
    //    1 = CONFIRM  – chosen card flies to centre, others
    //                   slide behind it then everything fades out
    //
    //  m_pickerHover  – index 0-4 of the keyboard-highlighted card
    //                   (also set by mouse move)

    int   m_pickerHover = -1;          // -1 = nothing highlighted until mouse/arrow
    int   m_fanPhase = 0;          // 0=idle, 1=confirm anim
    float m_fanTimer = 0.f;        // seconds since confirm started
    int   m_fanConfirmIdx = -1;         // which card was chosen (for anim)

    // Card-sprite textures (loaded from assets/tower_cards/)
    sf::Texture m_cardTex[5];
    bool        m_cardTexLoaded[5] = {};

    // Background texture (assets/tower_cards/bg.png) — optional
    sf::Texture m_pickerBgTex;
    bool        m_pickerBgLoaded = false;

    // Glow animation timer (runs continuously while picker is open)
    float m_glowTimer = 0.f;

    // Per-card animation state (driven every frame)
    struct FanCard
    {
        float x = 0.f, y = 0.f;       // current screen position (card centre)
        float angle = 0.f;            // current rotation in degrees
        float scale = 1.f;            // current uniform scale
        float alpha = 255.f;          // 0-255
    };
    FanCard m_fanCards[5];

    // Title text for the fan overlay
    sf::Text* m_pickerTitle = nullptr;

    // Small "cost / name" label beneath each card (reused per frame)
    sf::Text* m_fanLabel = nullptr;

    // ── Legacy fields kept so old code that touches them still compiles ──
    // (initUI no longer fills these; they are never drawn)
    sf::FloatRect      m_pickerPanel;
    sf::FloatRect      m_pickerRows[5];
    sf::RectangleShape m_pickerBg;
    sf::RectangleShape m_pickerRowHover;
    sf::Text* m_pickerRows_t[5] = {};

    // ── Timers / animation ────────────────────────────────────
    float m_loadTimer = 0.f;   // drives loading bar + menu pulse animations
    float m_endScreenTimer = 0.f;  // auto-return to menu after GameOver/Victory

    // ── Player name ───────────────────────────────────────────
    std::string m_playerName;
    sf::Text* m_nameInputText = nullptr;
    sf::Text* m_namePromptText = nullptr;
    bool        m_ignoreNextNameEnter = false;

    // ── In-game text ──────────────────────────────────────────
    sf::Text* m_statusText = nullptr;   // top-left status bar
    sf::Text* m_betweenText = nullptr;   // "next wave in Xs" countdown overlay
    sf::Text* m_pauseInfo = nullptr;   // pause screen hint
    sf::Text* m_lbNames = nullptr;   // leaderboard name column
    sf::Text* m_lbScores = nullptr;   // leaderboard score column

    // ── Wave announcement overlay (Option D: Skull Drop) ──────
    //
    //  Phases (m_waveAnnPhase):
    //    0 = IDLE        – not showing
    //    1 = DROP_IN     – panel sweeps down from above, eases out
    //    2 = SKULL_FLASH – skull icon pops (scale + brightness pulse)
    //    3 = TEXT_FADE   – wave label fades in, panel holds
    //    4 = HOLD        – everything visible, counting down
    //    5 = FLOAT_OUT   – panel drifts up + fades out
    //
    //  ── TUNING KNOBS ─────────────────────────────────────────
    static constexpr float WA_DROP_DUR = 0.38f;  // drop-in duration (s)
    static constexpr float WA_SKULL_DUR = 0.30f;  // skull flash duration (s)
    static constexpr float WA_FADE_DUR = 0.25f;  // text fade-in duration (s)
    static constexpr float WA_HOLD_DUR = 1.80f;  // hold duration (s)
    static constexpr float WA_OUT_DUR = 0.45f;  // float-out duration (s)
    static constexpr float WA_PANEL_W = 320.f;  // panel width (px)
    static constexpr float WA_PANEL_H = 280.f;  // panel height (px)
    static constexpr float WA_PANEL_CY = WIN_H * 0.38f; // panel resting Y centre
    static constexpr float WA_SKULL_SZ = 83.f;   // skull icon size (px)
    static constexpr float WA_SKULL_OY = -125.f;  // skull Y offset from panel centre (- = up)
    static constexpr float WA_TEXT_OY = -13.5f;   // wave text Y offset from panel centre
    // ─────────────────────────────────────────────────────────

    int   m_waveAnnPhase = 0;
    float m_waveAnnTimer = 0.f;
    float m_waveAnnPanelY = 0.f;    // current animated Y of panel centre
    float m_waveAnnAlpha = 0.f;    // 0-255, whole overlay
    float m_waveAnnTextAlpha = 0.f;    // 0-255, text only
    float m_waveAnnSkullSc = 0.f;    // skull scale multiplier during flash
    std::string m_waveAnnMsg;          // cached "Wave X" string

    sf::Texture m_waveAnnBgTex;
    bool        m_waveAnnBgLoaded = false;
    sf::Texture m_waveAnnSkullTex;
    bool        m_waveAnnSkullLoaded = false;

    sf::Text* m_waveAnnTitle = nullptr;  // large "WAVE X" label
    sf::Text* m_waveAnnSub = nullptr;  // smaller subtitle / countdown

    // ── Boss split buffer ─────────────────────────────────────
    std::vector<Enemy*> m_spawnQueue;

    // ── Menu / map-select interaction ─────────────────────────
    int  m_mapHover = -1;
    int  m_mapSelected = 0;
    bool m_instrHover = false;
    int  m_prevMenuScreen = Screen::Menu;

    sf::FloatRect      m_mapRects[3];
    sf::RectangleShape m_mapHoverHighlight;
    sf::RectangleShape m_mapSelectedHighlight;
    sf::FloatRect      m_instrBackRect;
    sf::RectangleShape m_instrHighlight;

    struct MenuButton
    {
        sf::FloatRect rect;
        std::string   label;
        int           targetScreen = -1;
    };
    MenuButton         m_menuButtons[5];
    int                m_menuSelected = 0;
    sf::RectangleShape m_menuHighlight;

    // Radius within which an enemy engages a nearby tower.
    // Must be LESS THAN one tile diagonal so enemies only engage
    // towers on the tile immediately next to the path, not two tiles away.
    // TILE_W=66, one tile diagonal ≈ sqrt(66²+40²) ≈ 77.  We use 72
    // (~1.09× TILE_W) so it reliably triggers for the directly adjacent
    // build tile but never reaches the one behind it.
    static constexpr float ENGAGE_RADIUS = 72.f;

public:
    Game() : m_win(sf::VideoMode({ (unsigned)WIN_W, (unsigned)WIN_H }),
        "Haunt Spire",
        sf::Style::Close),
        m_screen(Screen::Loading),
        m_gold(START_GOLD), m_lives(START_LIVES), m_score(0)
    {
        m_win.setFramerateLimit(60);
    }

    ~Game()
    {
        delete m_fullSprite;
        delete m_nameInputText;
        delete m_namePromptText;
        delete m_statusText;
        delete m_betweenText;
        delete m_pauseInfo;
        delete m_lbNames;
        delete m_lbScores;
        delete m_pickerTitle;
        delete m_fanLabel;
        for (int i = 0; i < 5; ++i) delete m_pickerRows_t[i];
        delete m_waveAnnTitle;
        delete m_waveAnnSub;
        delete m_hud;
        clearEntities();
    }

    void run()
    {
        fadingWindow(m_win);      // brief logo splash before the main loop
        m_assets.loadAll();
        m_hud = new HUD(m_assets);   // must be after loadAll() so textures/fonts are ready
        m_audio.loadAll();        // load all SFX buffers
        g_audio = &m_audio;       // set global for Enemy/Tower access
        m_audio.playLoadingBGM(); // start loading screen music
        initUI();
        m_scores.load();           // load highscores from file at startup
        rebuildLeaderboardText();  // populate display ready for menu

        while (m_win.isOpen())
        {
            float dt = m_clock.restart().asSeconds();
            if (dt > 0.05f) dt = 0.05f;   // cap dt so a focus-loss doesn't cause a jump
            handleEvents();
            update(dt);
            render();
        }
    }

private:
    // ─────────────────────────────────────────────────────────
    //  Startup
    // ─────────────────────────────────────────────────────────

    void initUI()
    {
        sf::Font& fontGothic = m_assets.getFontGothic();
        sf::Font& fontGotik = m_assets.getFontGotik();
        sf::Font& fontCinzel = m_assets.getFontCinzel();
        sf::Font& fontOrbitron = m_assets.getFontOrbitron();
        sf::Font& fontBlackOps = m_assets.getFontBlackOps();
        sf::Font& fontFeratu = m_assets.getFontGothFeratu();

        // ── Name entry ───────────────────────────────────────
        m_namePromptText = new sf::Text(fontGotik);
        m_namePromptText->setCharacterSize(28);
        m_namePromptText->setFillColor(sf::Color(255, 230, 100));
        m_namePromptText->setString("Enter your name and press ENTER:");
        m_namePromptText->setPosition({ WIN_W * 0.36f, WIN_H * 0.52f });

        m_nameInputText = new sf::Text(fontGotik);
        m_nameInputText->setCharacterSize(36);
        m_nameInputText->setFillColor(sf::Color::White);
        m_nameInputText->setString("_");
        m_nameInputText->setPosition({ WIN_W * 0.36f, WIN_H * 0.565f });

        // ── In-game status bar (top-left strip) ──────────────
        m_statusText = new sf::Text(fontOrbitron);
        m_statusText->setCharacterSize(18);
        m_statusText->setFillColor(sf::Color(255, 230, 150));
        m_statusText->setPosition({ 12.f, 8.f });

        // ── Between-wave countdown overlay ───────────────────
        m_betweenText = new sf::Text(fontBlackOps);
        m_betweenText->setCharacterSize(32);
        m_betweenText->setFillColor(sf::Color(255, 200, 50));

        // ── Pause overlay ────────────────────────────────────
        m_pauseInfo = new sf::Text(fontCinzel);
        m_pauseInfo->setCharacterSize(24);
        m_pauseInfo->setFillColor(sf::Color(255, 255, 200));
        m_pauseInfo->setString("P / Enter  to Resume   |   R  to Restart   |   ESC  to Menu");
        m_pauseInfo->setPosition({ WIN_W * 0.28f, WIN_H * 0.68f });

        // ── Leaderboard text (two fixed-position columns) ────
        const float LB_Y = WIN_H * 0.34f;
        const float LB_NAME_X = WIN_W * 0.30f;   // name column fixed X
        const float LB_SCORE_X = WIN_W * 0.67f;   // score column fixed X

        m_lbNames = new sf::Text(fontGotik);
        m_lbNames->setCharacterSize(25);
        m_lbNames->setLineSpacing(1.5f);
        m_lbNames->setFillColor(sf::Color(255, 220, 100));
        m_lbNames->setPosition({ LB_NAME_X, LB_Y });

        m_lbScores = new sf::Text(fontGotik);
        m_lbScores->setCharacterSize(25);
        m_lbScores->setLineSpacing(1.5f);
        m_lbScores->setFillColor(sf::Color(255, 220, 100));
        m_lbScores->setPosition({ LB_SCORE_X, LB_Y });

        // ── Fan picker — title & label text ──────────────────
        m_pickerTitle = new sf::Text(fontCinzel);
        m_pickerTitle->setCharacterSize(28);
        m_pickerTitle->setFillColor(sf::Color(255, 220, 60));
        m_pickerTitle->setString("Choose a Tower  |  ENTER  Place  |  ESC  Cancel");

        // Centre the title horizontally
        {
            sf::FloatRect tb = m_pickerTitle->getLocalBounds();
            m_pickerTitle->setOrigin({ tb.size.x * 0.5f, 0.f });
            m_pickerTitle->setPosition({ WIN_W * 0.5f, WIN_H * 0.08f });
        }

        m_fanLabel = new sf::Text(fontOrbitron);
        m_fanLabel->setCharacterSize(16);

        // ── Load card sprites ─────────────────────────────────
        // Expected PNGs (256×256, transparent bg) in assets/tower_cards/
        const char* cardPaths[5] = {
            "assets/sprites/tower_cards/hellfire.png",
            "assets/sprites/tower_cards/chainfire.png",
            "assets/sprites/tower_cards/lethargy.png",
            "assets/sprites/tower_cards/deadeye.png",
            "assets/sprites/tower_cards/necro.png",
        };
        // Note: order matches m_towerOptions[] defined above:
        //   0=Cannon  1=MachineGun  2=Slow  3=Sniper  4=Summoner

        for (int i = 0; i < 5; ++i)
        {
            m_cardTexLoaded[i] = m_cardTex[i].loadFromFile(cardPaths[i]);
            if (m_cardTexLoaded[i])
                m_cardTex[i].setSmooth(true);
        }

        // ── Optional picker background sprite ─────────────────
        m_pickerBgLoaded = m_pickerBgTex.loadFromFile("assets/sprites/tower_cards/bg.png");
        if (m_pickerBgLoaded)
            m_pickerBgTex.setSmooth(true);

        // Initialise resting fan positions
        initFanPositions();

        // ── Menu buttons (hit areas over the menu image) ─────
        float startX = WINW * 0.045f;
        float startY = WINH * 0.47f;
        float btnW = WINW * 0.15f;
        float btnH = WINH * 0.36f;
        float gap = WINH * 0.316f;

        m_menuButtons[0] = { sf::FloatRect({startX + gap * 0, startY},{btnW,btnH}), "Start Game",   Screen::NameEntry };
        m_menuButtons[1] = { sf::FloatRect({startX + gap * 1, startY},{btnW,btnH}), "Map Select",   Screen::MapSelect };
        m_menuButtons[2] = { sf::FloatRect({startX + gap * 2, startY},{btnW,btnH}), "Leaderboard",  Screen::Leaderboard };
        m_menuButtons[3] = { sf::FloatRect({startX + gap * 3, startY},{btnW,btnH}), "Instructions", Screen::Instructions };
        m_menuButtons[4] = { sf::FloatRect({startX + gap * 4, startY},{btnW,btnH}), "Exit",         -1 };

        m_instrBackRect = sf::FloatRect({ WINW * 0.3115f, WINH * 0.897f },
            { WINW * 0.3736f, WINH * 0.042f });

        float boxW = WINW * 0.256f;
        float boxH = WINH * 0.534f;
        float y = WINH * 0.32f;
        m_mapRects[0] = sf::FloatRect({ WINW * 0.06f * 1.35f, y }, { boxW, boxH });
        m_mapRects[1] = sf::FloatRect({ WINW * 0.37f,       y }, { boxW, boxH });
        m_mapRects[2] = sf::FloatRect({ WINW * 0.658f,      y }, { boxW, boxH });

        // ── Wave announcement overlay assets ──────────────────
        m_waveAnnBgLoaded = m_waveAnnBgTex.loadFromFile("assets/sprites/elements/wave_banner.png");
        if (m_waveAnnBgLoaded) m_waveAnnBgTex.setSmooth(true);

        m_waveAnnSkullLoaded = m_waveAnnSkullTex.loadFromFile("assets/sprites/elements/skull.png");
        if (m_waveAnnSkullLoaded) m_waveAnnSkullTex.setSmooth(true);

        // Large "WAVE X" title
        m_waveAnnTitle = new sf::Text(fontBlackOps);
        m_waveAnnTitle->setCharacterSize(34);
        m_waveAnnTitle->setFillColor(sf::Color::White);

        // Smaller subtitle (wave name / flavour)
        m_waveAnnSub = new sf::Text(fontCinzel);
        m_waveAnnSub->setCharacterSize(15);
        m_waveAnnSub->setFillColor(sf::Color(200, 180, 255));

        // Start panel offscreen above
        m_waveAnnPanelY = -WA_PANEL_H;
    }

    // ─────────────────────────────────────────────────────────
    //  Wave announcement helpers
    // ─────────────────────────────────────────────────────────

    // Call this whenever a new wave countdown begins.
    // waveNum  = wave number about to start (1-based)
    // waveName = flavour name from WaveManager (e.g. "The Swarm")
    void triggerWaveAnnouncement(int waveNum, const std::string& waveName)
    {
        m_waveAnnMsg = "WAVE " + std::to_string(waveNum);
        if (m_waveAnnTitle) m_waveAnnTitle->setString(m_waveAnnMsg);
        if (m_waveAnnSub)   m_waveAnnSub->setString(waveName);

        m_waveAnnPhase = 1;
        m_waveAnnTimer = 0.f;
        m_waveAnnPanelY = -WA_PANEL_H;   // start above screen
        m_waveAnnAlpha = 255.f;
        m_waveAnnTextAlpha = 0.f;
        m_waveAnnSkullSc = 0.f;
    }

    // Called every frame from updatePlaying().
    void updateWaveAnn(float dt)
    {
        if (m_waveAnnPhase == 0) return;

        m_waveAnnTimer += dt;

        switch (m_waveAnnPhase)
        {
            // ── Phase 1: DROP IN ─────────────────────────────────
        case 1:
        {
            float t = std::min(1.f, m_waveAnnTimer / WA_DROP_DUR);
            // Ease-out cubic: fast start, soft landing
            float ease = 1.f - (1.f - t) * (1.f - t) * (1.f - t);
            m_waveAnnPanelY = -WA_PANEL_H + (WA_PANEL_CY + WA_PANEL_H) * ease;
            m_waveAnnAlpha = 255.f;
            m_waveAnnTextAlpha = 0.f;
            m_waveAnnSkullSc = 0.f;
            if (m_waveAnnTimer >= WA_DROP_DUR)
            {
                m_waveAnnPanelY = WA_PANEL_CY;
                m_waveAnnPhase = 2;
                m_waveAnnTimer = 0.f;
            }
            break;
        }
        // ── Phase 2: SKULL FLASH ─────────────────────────────
        case 2:
        {
            float t = std::min(1.f, m_waveAnnTimer / WA_SKULL_DUR);
            // Scale pops from 0 → 1.35 → 1.0 (overshoot then settle)
            float overshoot = std::sin(t * 3.14159f) * 0.35f;
            m_waveAnnSkullSc = t + overshoot * (1.f - t);
            m_waveAnnTextAlpha = 0.f;
            if (m_waveAnnTimer >= WA_SKULL_DUR)
            {
                m_waveAnnSkullSc = 1.f;
                m_waveAnnPhase = 3;
                m_waveAnnTimer = 0.f;
            }
            break;
        }
        // ── Phase 3: TEXT FADE IN ────────────────────────────
        case 3:
        {
            float t = std::min(1.f, m_waveAnnTimer / WA_FADE_DUR);
            m_waveAnnTextAlpha = 255.f * t;
            m_waveAnnSkullSc = 1.f;
            if (m_waveAnnTimer >= WA_FADE_DUR)
            {
                m_waveAnnTextAlpha = 255.f;
                m_waveAnnPhase = 4;
                m_waveAnnTimer = 0.f;
            }
            break;
        }
        // ── Phase 4: HOLD ────────────────────────────────────
        case 4:
        {
            m_waveAnnSkullSc = 1.f;
            m_waveAnnTextAlpha = 255.f;
            m_waveAnnAlpha = 255.f;
            if (m_waveAnnTimer >= WA_HOLD_DUR)
            {
                m_waveAnnPhase = 5;
                m_waveAnnTimer = 0.f;
            }
            break;
        }
        // ── Phase 5: FLOAT OUT ───────────────────────────────
        case 5:
        {
            float t = std::min(1.f, m_waveAnnTimer / WA_OUT_DUR);
            // Ease-in: slow start, accelerate upward
            float ease = t * t;
            m_waveAnnPanelY = WA_PANEL_CY - ease * (WA_PANEL_CY + WA_PANEL_H);
            m_waveAnnAlpha = 255.f * (1.f - t);
            m_waveAnnTextAlpha = m_waveAnnAlpha;
            m_waveAnnSkullSc = 1.f;
            if (m_waveAnnTimer >= WA_OUT_DUR)
            {
                m_waveAnnPhase = 0;   // done
                m_waveAnnTimer = 0.f;
            }
            break;
        }
        default: break;
        }
    }

    // Render the wave announcement overlay.
    void renderWaveAnn()
    {
        if (m_waveAnnPhase == 0) return;

        std::uint8_t panelA = static_cast<std::uint8_t>(
            std::min(255.f, std::max(0.f, m_waveAnnAlpha)));
        std::uint8_t textA = static_cast<std::uint8_t>(
            std::min(255.f, std::max(0.f, m_waveAnnTextAlpha)));

        float cx = WIN_W * 0.5f;
        float cy = m_waveAnnPanelY;

        // ── Panel background ─────────────────────────────────
        if (m_waveAnnBgLoaded)
        {
            sf::Sprite bgSpr(m_waveAnnBgTex);
            sf::Vector2u tsz = m_waveAnnBgTex.getSize();
            bgSpr.setScale({ WA_PANEL_W / (float)tsz.x,
                             WA_PANEL_H / (float)tsz.y });
            bgSpr.setOrigin({ tsz.x * 0.5f, tsz.y * 0.5f });
            bgSpr.setPosition({ cx, cy });
            bgSpr.setColor(sf::Color(255, 255, 255, panelA));
            m_win.draw(bgSpr);
        }
        else
        {
            // Fallback: dark rounded rect with accent outline
            sf::RectangleShape panel({ WA_PANEL_W, WA_PANEL_H });
            panel.setOrigin({ WA_PANEL_W * 0.5f, WA_PANEL_H * 0.5f });
            panel.setPosition({ cx, cy });
            panel.setFillColor(sf::Color(10, 6, 22, panelA));
            panel.setOutlineColor(sf::Color(140, 60, 220, panelA));
            panel.setOutlineThickness(2.5f);
            m_win.draw(panel);

            // Subtle top accent stripe
            sf::RectangleShape stripe({ WA_PANEL_W, 3.f });
            stripe.setOrigin({ WA_PANEL_W * 0.5f, 1.5f });
            stripe.setPosition({ cx, cy - WA_PANEL_H * 0.5f + 1.5f });
            stripe.setFillColor(sf::Color(160, 80, 255, panelA));
            m_win.draw(stripe);
        }

        // ── Skull icon ───────────────────────────────────────
        float skullY = cy + WA_SKULL_OY;
        if (m_waveAnnSkullLoaded && m_waveAnnSkullSc > 0.f)
        {
            sf::Sprite skullSpr(m_waveAnnSkullTex);
            sf::Vector2u ssz = m_waveAnnSkullTex.getSize();
            float ss = (WA_SKULL_SZ * m_waveAnnSkullSc) / (float)std::max(ssz.x, ssz.y);
            skullSpr.setScale({ ss, ss });
            skullSpr.setOrigin({ ssz.x * 0.5f, ssz.y * 0.5f });
            skullSpr.setPosition({ cx, skullY });
            skullSpr.setColor(sf::Color(255, 255, 255, panelA));
            m_win.draw(skullSpr);
        }
        else if (m_waveAnnSkullSc > 0.f)
        {
            // Fallback: emoji-style skull via text
            if (m_waveAnnSub)
            {
                // Reuse sub text object temporarily for the skull
                m_waveAnnSub->setString(L"\U0001F480");
                float skullCharSz = static_cast<float>(
                    static_cast<unsigned>(WA_SKULL_SZ * m_waveAnnSkullSc));
                m_waveAnnSub->setCharacterSize(
                    static_cast<unsigned>(std::max(8.f, skullCharSz)));
                sf::FloatRect sb = m_waveAnnSub->getLocalBounds();
                m_waveAnnSub->setOrigin({ sb.size.x * 0.5f, sb.size.y * 0.5f });
                m_waveAnnSub->setPosition({ cx, skullY });
                m_waveAnnSub->setFillColor(sf::Color(255, 255, 255, panelA));
                m_win.draw(*m_waveAnnSub);
                // Restore sub text
                if (m_waveAnnSub) m_waveAnnSub->setCharacterSize(15);
            }
        }

        // ── "WAVE X" title ────────────────────────────────────
        if (m_waveAnnTitle && textA > 0)
        {
            m_waveAnnTitle->setFillColor(sf::Color(255, 230, 255, textA));
            sf::FloatRect tb = m_waveAnnTitle->getLocalBounds();
            m_waveAnnTitle->setOrigin({ tb.size.x * 0.5f, tb.size.y * 0.5f });
            m_waveAnnTitle->setPosition({ cx, cy + WA_TEXT_OY - 10.f });
            m_win.draw(*m_waveAnnTitle);
        }

        // ── Subtitle (wave flavour name) ──────────────────────
        if (m_waveAnnSub && textA > 0)
        {
            m_waveAnnSub->setString(m_waves.waveName());
            m_waveAnnSub->setCharacterSize(15);
            m_waveAnnSub->setFillColor(sf::Color(190, 155, 255, textA));
            sf::FloatRect sb = m_waveAnnSub->getLocalBounds();
            m_waveAnnSub->setOrigin({ sb.size.x * 0.5f, 0.f });
            m_waveAnnSub->setPosition({ cx, cy + WA_TEXT_OY + 18.f });
            m_win.draw(*m_waveAnnSub);
        }
    }

    // ─────────────────────────────────────────────────────────
    //  Fan picker helpers
    // ─────────────────────────────────────────────────────────

    // Card dimensions shown on screen (before per-card scale)
    static constexpr float CARD_W = 155.f;
    static constexpr float CARD_H = 210.f;
    static constexpr float CARD_SCALE_N = 0.78f;   // non-active card scale
    static constexpr float CARD_SCALE_A = 1.12f;   // active (highlighted) card scale

    // Fan geometry — cards share a common origin point far below screen
    // so they spread like a hand of playing cards held in a fist.
    static constexpr float FAN_CX = WIN_W * 0.5f;
    static constexpr float FAN_ORIGIN_Y = WIN_H * 1.55f;  // pivot far below screen
    static constexpr float FAN_RADIUS = WIN_H * 0.88f;  // distance from pivot to card centre
    static constexpr float FAN_BASE_Y = WIN_H * 0.72f;  // fallback y (unused in arc mode)
    // Arc angles from the pivot (degrees from vertical, negative = left)
    // ──────────────────────────────────────────────────────────────────
    // TUNING: Reduce these values to bring cards closer together.
    //   At 0.f all cards overlap at the same point.
    //   Current values give a tight fan — increase up to ~18° for more spread.
    static constexpr float FAN_ARC[5] = { -8.f, -4.f, 0.f, 4.f, 8.f };
    // Visual tilt of each card (matches arc direction)
    // TUNING: Adjust these independently of FAN_ARC to change card rotation.
    static constexpr float FAN_ANGLES[5] = { -7.f, -3.5f, 0.f, 3.5f, 7.f };
    // Legacy spread kept so initFanPositions compiles unchanged
    static constexpr float FAN_SPREAD_X = 130.f;

    void initFanPositions()
    {
        for (int i = 0; i < 5; ++i)
        {
            // Cards radiate from a common pivot far below the screen,
            // producing a "hand of cards held in a fist" look.
            float rad = FAN_ARC[i] * 3.14159f / 180.f;
            m_fanCards[i].x = FAN_CX + std::sin(rad) * FAN_RADIUS;
            m_fanCards[i].y = FAN_ORIGIN_Y - std::cos(rad) * FAN_RADIUS;
            m_fanCards[i].angle = FAN_ANGLES[i];
            m_fanCards[i].scale = (i == m_pickerHover) ? CARD_SCALE_A : CARD_SCALE_N;
            m_fanCards[i].alpha = 255.f;
        }
    }

    // Call every frame while picker is open to animate card positions/scales.
    void updateFanAnim(float dt)
    {
        m_glowTimer += dt;   // drives the pulsing outline on the active card

        if (m_fanPhase == 0)
        {
            for (int i = 0; i < 5; ++i)
            {
                // Arc-pivot target position
                float rad = FAN_ARC[i] * 3.14159f / 180.f;
                float tx = FAN_CX + std::sin(rad) * FAN_RADIUS;
                float ty = FAN_ORIGIN_Y - std::cos(rad) * FAN_RADIUS;
                float ta = FAN_ANGLES[i];
                float ts = CARD_SCALE_N;

                if (m_pickerHover < 0)
                {
                    // No card selected: collapse toward a near-single origin
                    // Cards still slightly fan so they're individually clickable.
                    float collapsedRad = FAN_ARC[i] * 0.25f * 3.14159f / 180.f;
                    tx = FAN_CX + std::sin(collapsedRad) * FAN_RADIUS;
                    ty = FAN_ORIGIN_Y - std::cos(collapsedRad) * FAN_RADIUS;
                    ta = FAN_ANGLES[i] * 0.25f;
                    ts = CARD_SCALE_N * 0.95f;
                }
                else if (i == m_pickerHover)
                {
                    ts = CARD_SCALE_A;
                    // Active card pops up an extra 28 px along its arc direction
                    tx -= std::sin(rad) * 28.f;
                    ty += std::cos(rad) * 28.f - 28.f;
                }

                float sp = 12.f * dt;
                m_fanCards[i].x += (tx - m_fanCards[i].x) * sp;
                m_fanCards[i].y += (ty - m_fanCards[i].y) * sp;
                m_fanCards[i].angle += (ta - m_fanCards[i].angle) * sp;
                m_fanCards[i].scale += (ts - m_fanCards[i].scale) * sp;
                m_fanCards[i].alpha = 255.f;
            }
        }
        else
        {
            // Phase 1: confirm animation
            //   0.00 – 0.20 s : other cards slide toward chosen card
            //   0.20 – 0.45 s : whole stack fades + scales down to nothing
            m_fanTimer += dt;

            float cx = m_fanCards[m_fanConfirmIdx].x;
            float cy = m_fanCards[m_fanConfirmIdx].y;

            if (m_fanTimer < 0.22f)
            {
                float t = m_fanTimer / 0.22f;   // 0→1
                for (int i = 0; i < 5; ++i)
                {
                    if (i == m_fanConfirmIdx) continue;
                    // slide toward chosen card
                    float rad = FAN_ARC[i] * 3.14159f / 180.f;
                    float ox = FAN_CX + std::sin(rad) * FAN_RADIUS;
                    float oy = FAN_ORIGIN_Y - std::cos(rad) * FAN_RADIUS;
                    m_fanCards[i].x = ox + (cx - ox) * t;
                    m_fanCards[i].y = oy + (cy - oy) * t;
                    m_fanCards[i].scale = CARD_SCALE_N * (1.f - t * 0.3f);
                    m_fanCards[i].alpha = 255.f * (1.f - t * 0.6f);
                }
            }
            else
            {
                // All collapse to same spot then fade to zero
                float t = (m_fanTimer - 0.22f) / 0.23f;
                if (t > 1.f) t = 1.f;
                float fadeAlpha = 255.f * (1.f - t);
                float sc = CARD_SCALE_A * (1.f - t * 0.5f);
                for (int i = 0; i < 5; ++i)
                {
                    m_fanCards[i].x = cx;
                    m_fanCards[i].y = cy;
                    m_fanCards[i].scale = sc;
                    m_fanCards[i].alpha = fadeAlpha;
                }
                if (m_fanTimer >= 0.45f)
                {
                    // Animation done — close picker
                    m_pickerOpen = false;
                    m_fanPhase = 0;
                    m_fanTimer = 0.f;
                    initFanPositions();
                }
            }
        }
    }

    // ─────────────────────────────────────────────────────────
    //  Per-card layout offsets  ← ADJUST THESE to reposition
    //  the sprite or name label on any individual card.
    //
    //  CARD_SPR_OFFSET_Y[i] : extra Y shift of the sprite (+ = down, - = up)
    //  CARD_NAME_OFFSET_Y[i]: extra Y shift of the name label (+ = down, - = up)
    //  CARD_SPR_SCALE_MOD[i]: multiply sprite scale by this (1.0 = no change)
    // ─────────────────────────────────────────────────────────
    //                          Cannon  Chain  Leth  Sniper  Necro
    static constexpr float CARD_SPR_OFFSET_Y[5] = { 0.f,   0.f,   0.f,   0.f,   0.f };
    static constexpr float CARD_NAME_OFFSET_Y[5] = { 0.f,   0.f,   0.f,   0.f,   0.f };
    static constexpr float CARD_SPR_SCALE_MOD[5] = { 1.f,   1.f,   1.f,   1.f,   1.f };

    // Draw one card at its current animated state.
    void drawFanCard(int i)
    {
        if (m_fanCards[i].alpha <= 0.f) return;

        std::uint8_t al = static_cast<std::uint8_t>(
            std::min(255.f, std::max(0.f, m_fanCards[i].alpha)));

        float cx = m_fanCards[i].x;
        float cy = m_fanCards[i].y;
        float sc = m_fanCards[i].scale;
        float ag = m_fanCards[i].angle;

        float hw = CARD_W * 0.5f * sc;
        float hh = CARD_H * 0.5f * sc;

        bool active = (i == m_pickerHover && m_fanPhase == 0);
        bool canAfford = (m_gold >= m_towerOptions[i].cost);

        // ── Per-tower accent colours (used for outline & sprite tint) ──
        // Each tower has a unique identity colour; the card bg is always
        // the same rich dark-slate so they look like a matching set.
        const sf::Color accentCol[5] = {
            sf::Color(230, 90,  30),   // 0 Hellfire   – ember orange
            sf::Color(40,  160, 230),   // 1 ChainFire  – electric blue
            sf::Color(160, 60,  220),   // 2 Lethargy   – arcane violet
            sf::Color(220, 195, 30),   // 3 Deadeye    – brass gold
            sf::Color(45,  200, 110),   // 4 Necro      – toxic green
        };
        sf::Color accent = accentCol[i];

        // ── Animated glow pulse (active card only) ────────────
        //   Minimal subtle pulse: brightness oscillates between 0.75 and 1.0 at ~1.2 Hz
        float glowT = (std::sin(m_glowTimer * 7.5f) * 0.5f + 0.5f); // 0→1
        float glowBri = 0.75f + glowT * 0.25f;

        // ── Card background: bg.png if loaded, else solid dark rect ──
        //   bg.png is tiled/scaled to fill each card individually.
        sf::RectangleShape bg({ CARD_W * sc, CARD_H * sc });
        bg.setOrigin({ CARD_W * sc * 0.5f, CARD_H * sc * 0.5f });
        bg.setPosition({ cx, cy });
        bg.setRotation(sf::degrees(ag));

        if (m_pickerBgLoaded)
        {
            sf::Sprite bgSpr(m_pickerBgTex);
            sf::Vector2u tsz = m_pickerBgTex.getSize();
            float bsx = (CARD_W * sc) / (float)tsz.x;
            float bsy = (CARD_H * sc) / (float)tsz.y;
            bgSpr.setScale({ bsx, bsy });
            bgSpr.setOrigin({ tsz.x * 0.5f, tsz.y * 0.5f });
            bgSpr.setPosition({ cx, cy });
            bgSpr.setRotation(sf::degrees(ag));
            bgSpr.setColor(sf::Color(255, 255, 255, al));
            bg.setFillColor(sf::Color(0, 0, 0, 0));   // transparent — sprite handles fill
        }
        else
        {
            sf::Color bgFill = active
                ? sf::Color(13, 27, 42, al)
                : sf::Color(17, 21, 32, al);
            bg.setFillColor(bgFill);
        }

        if (active)
        {
            // Subtle thin outline — no extra glow ring
            std::uint8_t gr = static_cast<std::uint8_t>(accent.r * glowBri);
            std::uint8_t gg = static_cast<std::uint8_t>(accent.g * glowBri);
            std::uint8_t gb = static_cast<std::uint8_t>(accent.b * glowBri);
            std::uint8_t outA = static_cast<std::uint8_t>(al * 0.85f);
            bg.setOutlineColor(sf::Color(gr, gg, gb, outA));
            bg.setOutlineThickness(2.f);
        }
        else
        {
            // Subtle dim outline — affordable cards get a faint accent tint
            std::uint8_t oa = static_cast<std::uint8_t>(al * (canAfford ? 0.35f : 0.18f));
            bg.setOutlineColor(sf::Color(accent.r, accent.g, accent.b, oa));
            bg.setOutlineThickness(1.f);
        }

        // Draw bg.png sprite first (behind the outline rect)
        if (m_pickerBgLoaded)
        {
            sf::Sprite bgSpr2(m_pickerBgTex);
            sf::Vector2u tsz = m_pickerBgTex.getSize();
            float bsx = (CARD_W * sc) / (float)tsz.x;
            float bsy = (CARD_H * sc) / (float)tsz.y;
            bgSpr2.setScale({ bsx, bsy });
            bgSpr2.setOrigin({ tsz.x * 0.5f, tsz.y * 0.5f });
            bgSpr2.setPosition({ cx, cy });
            bgSpr2.setRotation(sf::degrees(ag));
            bgSpr2.setColor(sf::Color(255, 255, 255, al));
            m_win.draw(bgSpr2);
        }
        m_win.draw(bg);

        // ── Thin accent stripe at top of card ─────────────────
        {
            float stripeH = 3.5f * sc;
            sf::RectangleShape stripe({ CARD_W * sc, stripeH });
            stripe.setOrigin({ CARD_W * sc * 0.5f, stripeH * 0.5f });
            stripe.setPosition({ cx, cy - hh + stripeH * 0.5f + 1.5f * sc });
            stripe.setRotation(sf::degrees(ag));
            std::uint8_t sa = static_cast<std::uint8_t>(al * (active ? glowBri : 0.35f));
            stripe.setFillColor(sf::Color(accent.r, accent.g, accent.b, sa));
            m_win.draw(stripe);
        }

        // ── Tower sprite ──────────────────────────────────────
        float sprH = CARD_H * 0.60f * sc;

        if (m_cardTexLoaded[i])
        {
            sf::Sprite spr(m_cardTex[i]);
            sf::Vector2u tsz = m_cardTex[i].getSize();
            float sprScale = (sprH / (float)tsz.y) * CARD_SPR_SCALE_MOD[i];
            spr.setScale({ sprScale, sprScale });
            spr.setOrigin({ tsz.x * 0.5f, tsz.y * 0.5f });
            spr.setPosition({ cx, cy - hh + sprH * 0.5f + 10.f * sc + CARD_SPR_OFFSET_Y[i] * sc });
            spr.setRotation(sf::degrees(ag));
            spr.setColor(sf::Color(255, 255, 255, al));
            m_win.draw(spr);
        }
        else
        {
            // Fallback: accent-coloured rounded square placeholder
            sf::RectangleShape ph({ sprH * 0.68f, sprH * 0.68f });
            ph.setOrigin({ sprH * 0.34f, sprH * 0.34f });
            ph.setPosition({ cx, cy - hh + sprH * 0.5f + 10.f * sc });
            ph.setRotation(sf::degrees(ag));
            std::uint8_t pa = static_cast<std::uint8_t>(al * 0.85f);
            ph.setFillColor(sf::Color(accent.r, accent.g, accent.b, pa));
            ph.setOutlineColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(al * 0.3f)));
            ph.setOutlineThickness(1.5f);
            m_win.draw(ph);
        }

        // ── Name label ────────────────────────────────────────
        if (m_fanLabel)
        {
            m_fanLabel->setString(m_towerOptions[i].name);
            m_fanLabel->setCharacterSize(static_cast<unsigned>(13 * sc));
            sf::FloatRect lb = m_fanLabel->getLocalBounds();
            m_fanLabel->setOrigin({ lb.size.x * 0.5f, 0.f });
            m_fanLabel->setPosition({ cx, cy + hh - 52.f * sc + CARD_NAME_OFFSET_Y[i] * sc });
            m_fanLabel->setRotation(sf::degrees(ag));
            if (active)
            {
                // Name matches the tower's accent colour when active
                std::uint8_t na = static_cast<std::uint8_t>(al * glowBri);
                m_fanLabel->setFillColor(sf::Color(accent.r, accent.g, accent.b, na));
            }
            else
                m_fanLabel->setFillColor(sf::Color(185, 195, 210, al));
            m_win.draw(*m_fanLabel);
        }

        // ── Cost label ────────────────────────────────────────
        if (m_fanLabel)
        {
            m_fanLabel->setString(std::to_string(m_towerOptions[i].cost) + " gold");
            m_fanLabel->setCharacterSize(static_cast<unsigned>(11 * sc));
            sf::FloatRect lb = m_fanLabel->getLocalBounds();
            m_fanLabel->setOrigin({ lb.size.x * 0.5f, 0.f });
            m_fanLabel->setPosition({ cx, cy + hh - 33.f * sc });
            m_fanLabel->setRotation(sf::degrees(ag));
            m_fanLabel->setFillColor(
                canAfford ? sf::Color(100, 210, 130, al)
                : sf::Color(190, 75, 75, al));
            m_win.draw(*m_fanLabel);
        }

        // ── "Can't afford" cross-hatch dim ────────────────────
        if (!canAfford)
        {
            sf::RectangleShape dim({ CARD_W * sc, CARD_H * sc });
            dim.setOrigin({ CARD_W * sc * 0.5f, CARD_H * sc * 0.5f });
            dim.setPosition({ cx, cy });
            dim.setRotation(sf::degrees(ag));
            dim.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(al * 0.48f)));
            m_win.draw(dim);
        }
    }

    // Refresh the text colour / content of each picker row based on current gold
    void updatePickerText()
    {
        for (int i = 0; i < 5; ++i)
        {
            if (!m_pickerRows_t[i]) continue;
            const TowerOption& opt = m_towerOptions[i];
            std::string s = opt.name
                + "   [" + std::to_string(opt.cost) + " gold]\n"
                + "  " + opt.desc;
            m_pickerRows_t[i]->setString(s);
            m_pickerRows_t[i]->setFillColor(
                (m_gold >= opt.cost) ? sf::Color(230, 230, 230)
                : sf::Color(100, 100, 100));
        }
    }

    // ─────────────────────────────────────────────────────────
    //  Event dispatch
    // ─────────────────────────────────────────────────────────

    void handleEvents()
    {
        while (auto ev = m_win.pollEvent())
        {
            if (ev->is<sf::Event::Closed>()) { m_win.close(); return; }

            if (m_screen == Screen::NameEntry)
                handleNameEntry(*ev);
            else if (m_screen == Screen::Playing || m_screen == Screen::Paused)
                handlePlayingInput(*ev);
            else
                handleMenuInput(*ev);
        }
    }

    // ─────────────────────────────────────────────────────────
    //  Name entry screen
    // ─────────────────────────────────────────────────────────

    void handleNameEntry(const sf::Event& ev)
    {
        // ESC at any point on the name screen returns to main menu
        if (auto* kp = ev.getIf<sf::Event::KeyPressed>())
        {
            if (kp->code == sf::Keyboard::Key::Escape)
            {
                m_playerName.clear();
                if (m_nameInputText) m_nameInputText->setString("_");
                m_ignoreNextNameEnter = false;
                m_screen = Screen::Menu;
                return;
            }
        }

        if (auto* te = ev.getIf<sf::Event::TextEntered>())
        {
            char32_t c = te->unicode;

            // Swallow the ENTER that opened the name screen from the menu
            if (c == 13 && m_ignoreNextNameEnter)
            {
                m_ignoreNextNameEnter = false;
                return;
            }

            if (c == 8 && !m_playerName.empty())       // backspace
                m_playerName.pop_back();
            else if (c == 13)                           // confirm
            {
                if (m_playerName.empty()) m_playerName = "Player";
                startGame();
                m_screen = Screen::Playing;
            }
            else if (c >= 32 && c < 127 && (int)m_playerName.size() < 16)
                m_playerName += (char)c;

            if (m_nameInputText)
                m_nameInputText->setString(m_playerName + "_");
        }
    }

    // ─────────────────────────────────────────────────────────
    //  Menu-screen input
    // ─────────────────────────────────────────────────────────

    void handleMenuInput(const sf::Event& ev)
    {
        auto* kp = ev.getIf<sf::Event::KeyPressed>();
        auto* mp = ev.getIf<sf::Event::MouseButtonPressed>();
        bool anyClick = (mp && mp->button == sf::Mouse::Button::Left);
        bool anyKey = (kp != nullptr);

        switch (m_screen)
        {
        case Screen::Loading:
            break;

            // ── Main menu ────────────────────────────────────────
        case Screen::Menu:
        {
            if (auto* mm = ev.getIf<sf::Event::MouseMoved>())
            {
                sf::Vector2f pos = m_win.mapPixelToCoords(mm->position);
                for (int i = 0; i < 5; ++i)
                    if (m_menuButtons[i].rect.contains(pos)) { m_menuSelected = i; break; }
            }
            if (auto* kp2 = ev.getIf<sf::Event::KeyPressed>())
            {
                if (kp2->code == sf::Keyboard::Key::Left)
                    m_menuSelected = (m_menuSelected + 4) % 5;
                else if (kp2->code == sf::Keyboard::Key::Right)
                    m_menuSelected = (m_menuSelected + 1) % 5;
                else if (kp2->code == sf::Keyboard::Key::Enter)
                    activateMenuButton(m_menuSelected, /*fromKeyboard=*/true);
            }
            if (auto* mp2 = ev.getIf<sf::Event::MouseButtonPressed>())
                if (mp2->button == sf::Mouse::Button::Left)
                {
                    sf::Vector2f pos = m_win.mapPixelToCoords(mp2->position);
                    for (int i = 0; i < 5; ++i)
                        if (m_menuButtons[i].rect.contains(pos)) { activateMenuButton(i); break; }
                }
            break;
        }

        // ── Map selection ─────────────────────────────────────
        case Screen::MapSelect:
        {
            if (auto* mm = ev.getIf<sf::Event::MouseMoved>())
            {
                sf::Vector2f pos = m_win.mapPixelToCoords(mm->position);
                m_mapHover = -1;
                for (int i = 0; i < 3; ++i)
                    if (m_mapRects[i].contains(pos)) { m_mapHover = i; break; }
            }
            if (auto* mp2 = ev.getIf<sf::Event::MouseButtonPressed>())
                if (mp2->button == sf::Mouse::Button::Left)
                {
                    sf::Vector2f pos = m_win.mapPixelToCoords(mp2->position);
                    for (int i = 0; i < 3; ++i)
                        if (m_mapRects[i].contains(pos)) { m_audio.playClickSoft(); m_mapSelected = i; m_mapIdx = i; break; }
                }
            if (auto* kp2 = ev.getIf<sf::Event::KeyPressed>())
            {
                if (kp2->code == sf::Keyboard::Key::Left)
                    m_mapHover = ((m_mapHover < 0 ? m_mapSelected : m_mapHover) + 2) % 3;
                else if (kp2->code == sf::Keyboard::Key::Right)
                    m_mapHover = ((m_mapHover < 0 ? m_mapSelected : m_mapHover) + 1) % 3;
                else if (kp2->code == sf::Keyboard::Key::Enter)
                {
                    if (m_mapHover >= 0) { m_mapSelected = m_mapHover; m_mapIdx = m_mapSelected; }
                }
                else if (kp2->code == sf::Keyboard::Key::Escape)
                    m_screen = Screen::Menu;
            }
            break;
        }

        // ── Instructions ──────────────────────────────────────
        case Screen::Instructions:
        {
            if (auto* mm = ev.getIf<sf::Event::MouseMoved>())
                m_instrHover = m_instrBackRect.contains(m_win.mapPixelToCoords(mm->position));
            if (kp && kp->code == sf::Keyboard::Key::Escape)
                m_screen = m_prevMenuScreen;
            if (anyClick && m_instrHover)
            {
                m_audio.playClickSoft(); m_screen = m_prevMenuScreen;
            }
            break;
        }

        // ── End screens ───────────────────────────────────────
        case Screen::GameOver:
            renderCentered(m_assets.getGameOver(), 1.f, 1.f);
            break;
        case Screen::Victory:
            renderCentered(m_assets.getVictory(), 0.45f, 0.45f);
            if (anyClick || anyKey)
            {
                m_audio.playClickSoft();
                m_scores.addEntry(m_playerName, m_score);
                rebuildLeaderboardText();
                m_screen = Screen::Leaderboard;
            }
            break;

        case Screen::Leaderboard:
            if (anyClick || anyKey)
            {
                m_audio.playClickSoft();
                resetGame();
                m_screen = Screen::Menu;
            }
            break;
        }
    }

    // fromKeyboard = true means Enter key was pressed; only then swallow
    // the first TextEntered '' on the name screen to avoid double-enter.
    void activateMenuButton(int idx, bool fromKeyboard = false)
    {
        m_audio.playClick();   // UI click feedback
        if (m_menuButtons[idx].targetScreen == -1) { m_win.close(); return; }
        if (m_menuButtons[idx].targetScreen == Screen::NameEntry && fromKeyboard)
            m_ignoreNextNameEnter = true;
        m_screen = m_menuButtons[idx].targetScreen;
    }

    // ─────────────────────────────────────────────────────────
    //  Playing / Paused input
    // ─────────────────────────────────────────────────────────

    void handlePlayingInput(const sf::Event& ev)
    {
        if (auto* kp = ev.getIf<sf::Event::KeyPressed>())
        {
            // ── Pause (P or ESC while playing, P/Enter while paused) ─────
            bool pressingPause = (kp->code == sf::Keyboard::Key::P);
            bool pressingEsc = (kp->code == sf::Keyboard::Key::Escape);
            bool pressingEnter = (kp->code == sf::Keyboard::Key::Enter);

            if (m_screen == Screen::Playing && (pressingPause || pressingEsc))
            {
                // ESC only pauses if picker is closed AND no tower selected
                bool escCanPause = pressingEsc && !m_pickerOpen && m_selectedTower < 0;
                if (pressingPause || escCanPause)
                {
                    m_screen = Screen::Paused;
                    m_audio.pauseBGM();
                    m_audio.stopMovement();
                    return;
                }
                // ESC with picker open or tower selected: fall through to cancel logic
            }

            if (m_screen == Screen::Paused && (pressingPause || pressingEnter))
            {
                m_screen = Screen::Playing;
                m_audio.resumeBGM();
                return;
            }

            // ── Pause-screen commands ─────────────────────────
            if (m_screen == Screen::Paused)
            {
                if (kp->code == sf::Keyboard::Key::R)
                {
                    startGame(); m_screen = Screen::Playing;
                }
                else if (kp->code == sf::Keyboard::Key::Escape)
                {
                    resetGame(); m_screen = Screen::Menu;
                }
                return;
            }

            // ── In-game keys ──────────────────────────────────
            if (kp->code == sf::Keyboard::Key::R)
            {
                startGame(); return;
            }

            if (kp->code == sf::Keyboard::Key::Space)
            {
                if (m_pickerOpen)
                {
                    // Close without selecting
                    m_pickerOpen = false;
                    m_fanPhase = 0;
                    m_fanTimer = 0.f;
                    initFanPositions();
                }
                else if (m_selectedTower > 0)
                    m_selectedTower = -1;
                else
                {
                    m_pickerOpen = true;
                    m_pickerHover = -1;  // no card selected until mouse/arrow pressed
                    m_fanPhase = 0;
                    m_fanTimer = 0.f;
                    initFanPositions();
                }
                return;
            }

            // ── Arrow keys: browse fan cards ──────────────────
            if (m_pickerOpen && m_fanPhase == 0)
            {
                if (kp->code == sf::Keyboard::Key::Left)
                {
                    if (m_pickerHover < 0) m_pickerHover = 2;   // start from centre
                    else m_pickerHover = std::max(0, m_pickerHover - 1);
                    return;
                }
                if (kp->code == sf::Keyboard::Key::Right)
                {
                    if (m_pickerHover < 0) m_pickerHover = 2;   // start from centre
                    else m_pickerHover = std::min(4, m_pickerHover + 1);
                    return;
                }
                if (kp->code == sf::Keyboard::Key::Enter)
                {
                    if (m_pickerHover < 0) return;   // nothing selected yet
                    if (m_gold >= m_towerOptions[m_pickerHover].cost)
                    {
                        m_fanConfirmIdx = m_pickerHover;
                        m_fanPhase = 1;
                        m_fanTimer = 0.f;
                        m_selectedTower = m_towerOptions[m_pickerHover].kind;
                        // picker closes automatically at end of confirm anim
                    }
                    return;
                }
            }

            if (kp->code == sf::Keyboard::Key::Escape)
            {
                m_pickerOpen = false;
                m_selectedTower = -1;
                m_fanPhase = 0;
                m_fanTimer = 0.f;
                initFanPositions();
                return;
            }
        }

        // ── Right-click: cancel build ─────────────────────────
        if (auto* mp = ev.getIf<sf::Event::MouseButtonPressed>())
        {
            if (mp->button == sf::Mouse::Button::Right)
            {
                m_pickerOpen = false;
                m_selectedTower = -1;
                return;
            }

            sf::Vector2f mpos = m_win.mapPixelToCoords({ mp->position.x, mp->position.y });

            if (mp->button == sf::Mouse::Button::Left)
            {
                // ── HUD button hit-test (checked first, before map/picker) ──
                if (m_hud)
                {
                    if (m_hud->isPauseClicked(mpos))
                    {
                        if (m_screen == Screen::Playing && !m_pickerOpen)
                        {
                            m_screen = Screen::Paused;
                            m_audio.pauseBGM();
                            m_audio.stopMovement();
                        }
                        else if (m_screen == Screen::Paused)
                        {
                            m_screen = Screen::Playing;
                            m_audio.resumeBGM();
                        }
                        return;
                    }
                    if (m_hud->isRestartClicked(mpos))
                    {
                        startGame(); m_screen = Screen::Playing; return;
                    }
                    if (m_hud->isMuteClicked(mpos))
                    {
                        m_audio.toggleMute(); return;
                    }
                }

                if (m_pickerOpen && m_fanPhase == 0)
                {
                    // Hit-test each card (axis-aligned rect around card centre)
                    bool hit = false;
                    for (int i = 0; i < 5; ++i)
                    {
                        float hw = CARD_W * m_fanCards[i].scale * 0.5f;
                        float hh = CARD_H * m_fanCards[i].scale * 0.5f;
                        sf::FloatRect cr(
                            { m_fanCards[i].x - hw, m_fanCards[i].y - hh },
                            { hw * 2.f,             hh * 2.f });
                        if (cr.contains(mpos))
                        {
                            hit = true;
                            if (m_gold >= m_towerOptions[i].cost)
                            {
                                m_pickerHover = i;
                                m_fanConfirmIdx = i;
                                m_fanPhase = 1;
                                m_fanTimer = 0.f;
                                m_selectedTower = m_towerOptions[i].kind;
                            }
                            return;
                        }
                    }
                    // Click outside all cards = dismiss
                    if (!hit)
                    {
                        m_pickerOpen = false;
                        m_fanPhase = 0;
                        m_fanTimer = 0.f;
                        initFanPositions();
                    }
                    return;
                }

                // Click on the map: try placing a tower
                if (m_screen == Screen::Playing)
                    tryPlaceTower(mpos);
            }
        }

        // ── Fan picker: mouse hover ───────────────────────────
        if (m_pickerOpen && m_fanPhase == 0)
        {
            if (auto* mm = ev.getIf<sf::Event::MouseMoved>())
            {
                sf::Vector2f pos = m_win.mapPixelToCoords(mm->position);
                int newHover = -1;
                for (int i = 0; i < 5; ++i)
                {
                    float hw = CARD_W * m_fanCards[i].scale * 0.5f;
                    float hh = CARD_H * m_fanCards[i].scale * 0.5f;
                    sf::FloatRect cr(
                        { m_fanCards[i].x - hw, m_fanCards[i].y - hh },
                        { hw * 2.f,             hh * 2.f });
                    if (cr.contains(pos)) { newHover = i; break; }
                }
                m_pickerHover = newHover;   // -1 if mouse not over any card
            }
        }

        // ── HUD hover (always forward, regardless of picker state) ───
        if (auto* mm = ev.getIf<sf::Event::MouseMoved>())
            if (m_hud) m_hud->notifyMouseMoved(m_win.mapPixelToCoords(mm->position));
    }

    // ─────────────────────────────────────────────────────────
    //  Update
    // ─────────────────────────────────────────────────────────

    void update(float dt)
    {
        m_loadTimer += dt;

        switch (m_screen)
        {
        case Screen::Loading:
            if (m_loadTimer >= 3.5f) { m_screen = Screen::Menu; m_audio.playMenuBGM(); }
            break;
        case Screen::Playing:
            updatePlaying(dt);
            break;
        case Screen::GameOver:
            m_endScreenTimer += dt;
            if (m_endScreenTimer >= 3.f)
            {
                m_scores.addEntry(m_playerName, m_score);
                rebuildLeaderboardText();
                resetGame();
                m_screen = Screen::Menu;
                m_endScreenTimer = 0.f;
            }
            break;
        case Screen::Victory:
            m_endScreenTimer += dt;
            if (m_endScreenTimer >= 3.f)
            {
                m_scores.addEntry(m_playerName, m_score);
                rebuildLeaderboardText();
                resetGame();
                m_screen = Screen::Menu;
                m_endScreenTimer = 0.f;
            }
            break;
        default:
            break;
        }
    }

    void updatePlaying(float dt)
    {
        // Fan picker animation (runs even while game is paused for picker)
        if (m_pickerOpen) updateFanAnim(dt);

        // Wave announcement animation (always ticks)
        updateWaveAnn(dt);

        // HUD update — always ticks (hover pulse, hint fade, stat cache)
        if (m_hud)
        {
            bool bm = (m_selectedTower > 0);
            std::string selName;
            if (bm)
                for (auto& opt : m_towerOptions)
                    if (opt.kind == m_selectedTower) { selName = opt.name; break; }
            m_hud->update(dt, m_gold, m_lives, m_score,
                m_waves.currentWave(), m_waves.totalWaves(),
                m_waves.waveName(), bm, selName);
        }

        // While the tower picker is open the game world is paused
        if (m_pickerOpen) return;

        // ── Spawn enemies from the wave manager ──────────────
        int kindToSpawn = -1;
        if (m_waves.update(dt, kindToSpawn))
            spawnEnemy(kindToSpawn);

        // Add any deferred spawns (e.g. boss splits)
        for (Enemy* e : m_spawnQueue) m_enemies.push_back(e);
        m_spawnQueue.clear();

        // ── Update every enemy ────────────────────────────────
        for (Enemy* e : m_enemies)
        {
            if (!e) continue;
            e->update(dt);

            // Lives penalty when an enemy reaches the exit
            if (e->reachedEnd())
            {
                m_lives--;
                m_score = (m_score - 10 > 0) ? m_score - 10 : 0;
            }

            // Boss splits into two basics when it dies on the path
            if (BossEnemy* boss = dynamic_cast<BossEnemy*>(e))
                if (boss->shouldSplit())
                {
                    boss->markSplit();
                    m_spawnQueue.push_back(
                        new BasicEnemy(m_assets.getBasicMovDown(), m_assets.getBasicMovUp(), m_assets.getBasicAtk(), m_map.waypoints));
                    m_spawnQueue.push_back(
                        new BasicEnemy(m_assets.getBasicMovDown(), m_assets.getBasicMovUp(), m_assets.getBasicAtk(), m_map.waypoints));
                }
        }

        // ── Enemy <-> tower proximity engagement ──────────────
        // Enemy <-> tower proximity engagement.
        // Ground enemies use a tight 1-tile radius (adjacent tower only).
        // Dragon uses a wider radius so it attacks towers one cell away too.
        for (Enemy* e : m_enemies)
        {
            if (!e || !e->isAlive()) continue;

            // If already engaged, keep it until the tower dies.
            if (e->isEngaged())
            {
                Tower* t = e->getEngagedTower();
                if (!t || !t->isAlive()) e->disengageTower();
                continue;
            }

            // Dragon gets a wider engage radius — one full tile diagonal beyond itself
            // so it attacks towers on adjacent AND one-cell-away tiles.
            // Ground enemies keep the original tight radius (adjacent only).
            bool isDragon = (dynamic_cast<DragonEnemy*>(e) != nullptr);
            float radius = isDragon ? TILE_W * 1.8f : ENGAGE_RADIUS;
            float r2 = radius * radius;

            // Scan for the nearest tower within engage range.
            for (Tower* t : m_towers)
            {
                if (!t || !t->isAlive()) continue;
                sf::Vector2f d = t->getPosition() - e->getPosition();
                if (d.x * d.x + d.y * d.y < r2)
                {
                    e->engageTower(t);
                    break;
                }
            }
        }

        // ── Remove dead / escaped enemies ─────────────────────
        for (int i = (int)m_enemies.size() - 1; i >= 0; --i)
        {
            if (!m_enemies[i]) continue;
            bool dead = !m_enemies[i]->isAlive();
            bool escaped = m_enemies[i]->reachedEnd();
            if (dead || escaped)
            {
                // Award gold & score only for kills, not escapes
                if (dead && !escaped)
                {
                    m_gold += (int)(m_enemies[i]->getReward() * 1.2f);  // +20% gold bonus
                    m_score += m_enemies[i]->getReward() * 2;
                }
                delete m_enemies[i];
                m_enemies.erase(m_enemies.begin() + i);
            }
        }

        // ── Update towers (cooldown + lifetime) + fire ────────
        for (Tower* t : m_towers)
        {
            if (!t || !t->isAlive()) continue;
            t->update(dt);
            t->attack(m_enemies, m_projs);
        }

        // ── Remove expired / destroyed towers ─────────────────
        for (int i = (int)m_towers.size() - 1; i >= 0; --i)
        {
            Tower* t = m_towers[i];
            if (t && !t->isAlive())
            {
                // Disengage any enemy that was attacking this tower
                for (Enemy* e : m_enemies)
                    if (e && e->getEngagedTower() == t) e->disengageTower();

                // Free the grid slot so a new tower can be built there
                m_map.markFree(t->getGridRow(), t->getGridCol());
                delete t;
                m_towers.erase(m_towers.begin() + i);
            }
        }

        // ── Move & collide projectiles ────────────────────────
        // Collision is fully handled inside p->update() in projectile.cpp.
        for (Projectile* p : m_projs)
        {
            if (!p || !p->isAlive()) continue;
            p->update(dt, m_enemies);
        }
        for (int i = (int)m_projs.size() - 1; i >= 0; --i)
            if (m_projs[i] && !m_projs[i]->isAlive())
            {
                delete m_projs[i]; m_projs.erase(m_projs.begin() + i);
            }

        // ── Refresh the status-bar text ───────────────────────
        updateStatusText();

        // ── Wave completion check ─────────────────────────────
        if (m_waves.isActive() && m_waves.queueExhausted() && m_enemies.empty())
        {
            m_waves.notifyCleared();    // arms the auto-start timer for next wave
            m_audio.stopMovement();     // no more enemies — silence the movement loop

            if (m_waves.isAllDone())
            {
                m_screen = Screen::Victory;
                m_endScreenTimer = 0.f;
            }
            else
            {
                // Bonus for clearing a wave
                m_gold += 50;
                m_score += 100;
                // Announce the upcoming wave
                triggerWaveAnnouncement(
                    m_waves.currentWave() + 1,
                    m_waves.waveName());
            }
        }

        // ── Start movement ambient when enemies are on the field ──
        if (!m_enemies.empty())
            m_audio.startMovement();

        // ── Game-over check ───────────────────────────────────
        if (m_lives <= 0)
        {
            m_audio.stopMovement();
            m_screen = Screen::GameOver;
            m_endScreenTimer = 0.f;
        }
    }

    void updateStatusText()
    {
        if (!m_statusText) return;

        std::string s;
        s += "Wave: " + std::to_string(m_waves.currentWave())
            + "/" + std::to_string(m_waves.totalWaves());
        s += "   |   Gold: " + std::to_string(m_gold);
        s += "   |   Lives: " + std::to_string(m_lives);
        s += "   |   Score: " + std::to_string(m_score);

        if (m_waves.autoStartPending())
        {
            int secs = (int)std::ceil(m_waves.autoStartCountdown());
            s += "\n" + m_waves.waveName() + "  -  Next wave in " + std::to_string(secs) + "s";
        }
        else if (m_waves.isActive())
        {
            s += "\n" + m_waves.waveName();
        }

        if (m_selectedTower > 0)
            for (auto& opt : m_towerOptions)
                if (opt.kind == m_selectedTower)
                {
                    s += "\nPlacing: " + opt.name + "  [SPACE / ESC to cancel]"; break;
                }

        if (!m_pickerOpen && m_selectedTower < 0)
            s += "\n[SPACE] Tower menu   [P] Pause   [R] Restart";

        m_statusText->setString(s);
    }

    // ─────────────────────────────────────────────────────────
    //  Render dispatch
    // ─────────────────────────────────────────────────────────

    void render()
    {
        m_win.clear(sf::Color(0, 0, 0));

        switch (m_screen)
        {
        case Screen::Loading:      renderLoading();                        break;
        case Screen::Menu:         renderMenu();                           break;
        case Screen::NameEntry:    renderNameEntry();                      break;
        case Screen::MapSelect:    renderMapSelect();                      break;
        case Screen::Instructions: renderInstructions();                   break;
        case Screen::Playing:      renderPlaying();                        break;
        case Screen::Paused:       renderPaused();                         break;
        case Screen::GameOver:     renderCentered(m_assets.getGameOver(), 1.f, 1.f);   break;
        case Screen::Victory:      renderCentered(m_assets.getVictory(), 0.45f, 0.45f); break;
        case Screen::Leaderboard:  renderLeaderboard();                    break;
        }

        m_win.display();
    }

    // Draw a texture scaled to fill the entire window
    void renderFull(sf::Texture& tex)
    {
        delete m_fullSprite;
        m_fullSprite = new sf::Sprite(tex);
        sf::Vector2u sz = tex.getSize();
        m_fullSprite->setScale({ (float)WIN_W / sz.x, (float)WIN_H / sz.y });
        m_fullSprite->setPosition({ 0.f, 0.f });
        m_win.draw(*m_fullSprite);
    }

    void renderCentered(sf::Texture& tex, float scaleX = 1.f, float scaleY = 1.f)
    {
        delete m_fullSprite;
        m_fullSprite = new sf::Sprite(tex);
        sf::Vector2u sz = tex.getSize();
        float w = sz.x * scaleX;
        float h = sz.y * scaleY;
        m_fullSprite->setScale({ scaleX, scaleY });
        m_fullSprite->setPosition({ (WIN_W - w) / 2.f, (WIN_H - h) / 2.f });
        m_win.draw(*m_fullSprite);
    }

    // ─────────────────────────────────────────────────────────
    //  Individual screen renders
    // ─────────────────────────────────────────────────────────

    void renderLoading()
    {
        renderFull(m_assets.getLoading());

        // Animated progress bar
        float progress = std::min(m_loadTimer / 3.5f, 1.f);
        float barX = WINW * 0.22f, barY = WINH * 0.91f;
        float barW = WINW * 0.555f, barH = WINH * 0.04f;
        float currentW = barW * progress;
        float pulse = 0.92f + std::sin(m_loadTimer * 6.f) * 0.08f;
        int   redGlow = 90 + (int)(std::sin(m_loadTimer * 8.f) * 25);

        sf::RectangleShape fillBg({ currentW, barH });
        fillBg.setPosition({ barX, barY });
        fillBg.setFillColor(sf::Color(8, 3, 18, 235));
        m_win.draw(fillBg);

        sf::RectangleShape fill({ currentW * pulse, barH });
        fill.setPosition({ barX + (currentW - currentW * pulse) * 0.5f, barY });
        fill.setFillColor(sf::Color(redGlow, 0, 20, 245));
        m_win.draw(fill);

        sf::RectangleShape glow({ currentW, barH * 0.35f });
        glow.setPosition({ barX, barY });
        float ga = 60.f + std::sin(m_loadTimer * 7.f) * 35.f;
        glow.setFillColor(sf::Color(255, 50, 80, (int)ga));
        m_win.draw(glow);

        for (float x = barX + 12.f; x < barX + currentW; x += 38.f)
        {
            float offset = std::sin(m_loadTimer * 4.f + x) * 2.5f;
            sf::RectangleShape vein({ 2.5f, barH * 0.75f });
            vein.setPosition({ x, barY + barH * 0.15f + offset });
            vein.setFillColor(sf::Color(40, 0, 10, 140));
            m_win.draw(vein);
        }
    }

    void renderMenu()
    {
        renderFull(m_assets.getMenu());
        int pulseAlpha = 55 + (int)(std::sin(m_loadTimer * 8.5f) * 28.f);
        m_menuHighlight.setFillColor(sf::Color(155, 15, 40, pulseAlpha));
        m_menuHighlight.setPosition(m_menuButtons[m_menuSelected].rect.position);
        m_menuHighlight.setSize(m_menuButtons[m_menuSelected].rect.size);
        m_win.draw(m_menuHighlight);
    }

    void renderInstructions()
    {
        renderFull(m_assets.getInstructions());
        if (m_instrHover)
        {
            int pa = 55 + (int)(std::sin(m_loadTimer * 8.5f) * 28.f);
            m_instrHighlight.setFillColor(sf::Color(155, 15, 40, pa));
            m_instrHighlight.setPosition(m_instrBackRect.position);
            m_instrHighlight.setSize(m_instrBackRect.size);
            m_win.draw(m_instrHighlight);
        }
    }

    void renderMapSelect()
    {
        renderFull(m_assets.getMapSelect());
        int sa = std::max(20, 45 + (int)(std::sin(m_loadTimer * 8.5f) * 25.f));

        m_mapSelectedHighlight.setOutlineColor(sf::Color(155, 15, 40, 220));
        m_mapSelectedHighlight.setFillColor(sf::Color(155, 15, 40, sa));
        m_mapSelectedHighlight.setPosition(m_mapRects[m_mapSelected].position);
        m_mapSelectedHighlight.setSize(m_mapRects[m_mapSelected].size);
        m_win.draw(m_mapSelectedHighlight);

        if (m_mapHover != -1 && m_mapHover != m_mapSelected)
        {
            m_mapHoverHighlight.setOutlineColor(sf::Color(255, 220, 90, 255));
            m_mapHoverHighlight.setFillColor(sf::Color(255, 220, 90, 35));
            m_mapHoverHighlight.setPosition(m_mapRects[m_mapHover].position);
            m_mapHoverHighlight.setSize(m_mapRects[m_mapHover].size);
            m_win.draw(m_mapHoverHighlight);
        }
    }

    void renderNameEntry()
    {
        renderFull(m_assets.getNameEntry());
        if (m_namePromptText) m_win.draw(*m_namePromptText);
        if (m_nameInputText)  m_win.draw(*m_nameInputText);
    }

    // Main gameplay screen
    void renderPlaying()
    {
        // 1. Isometric map tiles
        m_map.render(m_win);

        // 2. Highlight free T tiles when a tower type is selected
        if (m_selectedTower > 0)
            m_map.renderBuildHighlights(m_win);

        // 3. Depth-sort all entities so nearer objects draw on top
        struct DrawCmd { float depth; int kind; int idx; };
        std::vector<DrawCmd> cmds;
        cmds.reserve(m_towers.size() + m_enemies.size() + m_projs.size());

        for (int i = 0; i < (int)m_towers.size(); ++i)
            if (m_towers[i])
            {
                sf::Vector2f p = m_towers[i]->getPosition();
                cmds.push_back({ Iso::depthKey(p.x, p.y), 0, i });
            }
        for (int i = 0; i < (int)m_enemies.size(); ++i)
            if (m_enemies[i] && m_enemies[i]->isAlive())
            {
                sf::Vector2f p = m_enemies[i]->getPosition();
                cmds.push_back({ Iso::depthKey(p.x, p.y), 1, i });
            }
        for (int i = 0; i < (int)m_projs.size(); ++i)
            if (m_projs[i] && m_projs[i]->isAlive())
            {
                sf::Vector2f p = m_projs[i]->getPosition();
                cmds.push_back({ Iso::depthKey(p.x, p.y), 2, i });
            }

        std::sort(cmds.begin(), cmds.end(),
            [](const DrawCmd& a, const DrawCmd& b) { return a.depth < b.depth; });

        for (const DrawCmd& cmd : cmds)
        {
            if (cmd.kind == 0) m_towers[cmd.idx]->render(m_win);
            else if (cmd.kind == 1) m_enemies[cmd.idx]->render(m_win);
            else                    m_projs[cmd.idx]->render(m_win);
        }

        // 4. HUD overlay (floating card style — replaces the old status bar strip)
        if (m_hud) m_hud->render(m_win, m_audio.isMuted(), /*isPaused=*/false);

        // 5. Wave announcement overlay (Skull Drop animation)
        renderWaveAnn();

        // 5b. Between-wave countdown (compact, shown in status bar only — see updateStatusText)
        // The large centred m_betweenText is replaced by the skull-drop overlay above.
        // Kept as a subtle fallback for edge cases (never shown if waveAnn is active).

        // 6. Tower picker overlay (drawn last, on top of everything)
        if (m_pickerOpen) renderTowerPicker();
    }

    // Fan-spread tower picker overlay
    void renderTowerPicker()
    {
        // ── Background overlay: always use dark dim (bg.png is used per-card) ──
        {
            sf::RectangleShape dim({ (float)WIN_W, (float)WIN_H });
            dim.setPosition({ 0.f, 0.f });
            dim.setFillColor(sf::Color(5, 8, 18, 185));
            m_win.draw(dim);
        }

        // Title
        if (m_pickerTitle) m_win.draw(*m_pickerTitle);

        // Draw non-active cards first (back-to-front pass)
        for (int i = 0; i < 5; ++i)
            if (i != m_pickerHover) drawFanCard(i);

        // Active card on top (only if one is selected)
        if (m_pickerHover >= 0 && m_pickerHover < 5)
            drawFanCard(m_pickerHover);

        // Description text for the hovered card (shown below fan)
        if (m_fanPhase == 0 && m_fanLabel && m_pickerHover >= 0)
        {
            const TowerOption& opt = m_towerOptions[m_pickerHover];
            m_fanLabel->setString(opt.desc);
            m_fanLabel->setCharacterSize(16);
            m_fanLabel->setRotation(sf::degrees(0.f));
            sf::FloatRect lb = m_fanLabel->getLocalBounds();
            m_fanLabel->setOrigin({ lb.size.x * 0.5f, 0.f });
            m_fanLabel->setPosition({ WIN_W * 0.5f, WIN_H * 0.875f });
            m_fanLabel->setFillColor(sf::Color(170, 185, 210, 210));
            m_win.draw(*m_fanLabel);
        }
    }

    void renderPaused()
    {
        renderPlaying();   // show live game underneath

        sf::RectangleShape veil({ (float)WIN_W, (float)WIN_H });
        veil.setFillColor(sf::Color(0, 0, 0, 140));
        m_win.draw(veil);

        delete m_fullSprite;
        m_fullSprite = new sf::Sprite(m_assets.getPause());
        sf::Vector2u sz = m_assets.getPause().getSize();
        float scaleX = 1.25f, scaleY = 1.25f;
        m_fullSprite->setScale({ scaleX, scaleY });
        m_fullSprite->setPosition({ (WIN_W - sz.x * scaleX) / 2.f, (WIN_H - sz.y * scaleY) / 2.f });
        m_fullSprite->setColor(sf::Color(255, 255, 255, 200));
        m_win.draw(*m_fullSprite);
        m_fullSprite->setColor(sf::Color::White);

        if (m_hud) m_hud->render(m_win, m_audio.isMuted(), /*isPaused=*/true);

        if (m_pauseInfo)
            m_win.draw(*m_pauseInfo);
    }

    void renderLeaderboard()
    {
        renderFull(m_assets.getLeaderboard());
        if (m_lbNames)  m_win.draw(*m_lbNames);
        if (m_lbScores) m_win.draw(*m_lbScores);
    }

    // ─────────────────────────────────────────────────────────
    //  Helpers
    // ─────────────────────────────────────────────────────────

    void startGame()
    {
        clearEntities();
        m_gold = START_GOLD;
        m_lives = START_LIVES;
        m_score = 0;
        m_selectedTower = -1;
        m_pickerOpen = false;
        m_waves = WaveManager();

        // Load the map chosen on the map-select screen.
        // m_mapIdx is 0/1/2 (set when the player clicks a map), so we load
        // map1.txt, map2.txt, or map3.txt accordingly.
        std::string mapFile = "assets/text_files/map"
            + std::to_string(m_mapIdx + 1) + ".txt";
        m_map.load(mapFile, "", m_mapIdx);

        m_audio.playMapBGM(m_mapIdx);   // map1/2/3.mp3 per selected map

        // Arm the auto-start timer so wave 1 begins after BETWEEN_WAVE_DELAY seconds
        m_waves.beginFirstWave();

        // Announce wave 1 immediately
        triggerWaveAnnouncement(1, m_waves.waveName());

        // Show the SPACE hint on HUD
        if (m_hud) m_hud->resetHint();
    }

    void resetGame()
    {
        clearEntities();
        m_gold = START_GOLD;
        m_lives = START_LIVES;
        m_score = 0;
        m_playerName.clear();
        if (m_nameInputText) m_nameInputText->setString("_");
        m_waves = WaveManager();
        m_selectedTower = -1;
        m_pickerOpen = false;
        m_ignoreNextNameEnter = false;
        m_audio.stopMovement();   // kill enemy movement ambient
        m_audio.playMenuBGM();    // return to menu music
    }

    void clearEntities()
    {
        for (auto* e : m_enemies)    delete e;
        for (auto* t : m_towers)     delete t;
        for (auto* p : m_projs)      delete p;
        for (auto* e : m_spawnQueue) delete e;
        m_enemies.clear();
        m_towers.clear();
        m_projs.clear();
        m_spawnQueue.clear();
    }

    void spawnEnemy(int kind)
    {
        if (m_map.waypoints.empty()) return;
        Enemy* e = nullptr;
        switch (kind)
        {
        case EKind::Basic:  e = new BasicEnemy(m_assets.getBasicMovDown(), m_assets.getBasicMovUp(), m_assets.getBasicAtk(), m_map.waypoints); break;
        case EKind::Fast:   e = new FastEnemy(m_assets.getFastSheet(), m_map.waypoints); break;
        case EKind::Tank:   e = new TankEnemy(m_assets.getTankMovRight(), m_assets.getTankAtk(), m_map.waypoints); break;
        case EKind::Flying: e = new DragonEnemy(m_assets.getFlyGlideRight(), m_assets.getFlyGlideUp(), m_assets.getFlyGlideDown(), m_assets.getFlyAtkRight(), m_map.waypoints, m_map.exitPt); break;
        case EKind::Boss:   e = new BossEnemy(m_assets.getBossMovUp(), m_assets.getBossMovDown(), m_assets.getBossAtkRight(), m_map.waypoints); break;
        case EKind::Custom: e = new CustomEnemy(m_assets.getCustomMovRight(), m_assets.getCustomAtk(), m_map.waypoints); break;
        }
        if (e)
        {
            e->setEnemyList(&m_enemies);   // enable peer-separation steering
            m_enemies.push_back(e);
        }
    }

    void tryPlaceTower(sf::Vector2f mousePos)
    {
        if (m_selectedTower < 0) return;

        // Find the cost for the selected type
        int cost = 9999;
        for (auto& opt : m_towerOptions)
            if (opt.kind == m_selectedTower) { cost = opt.cost; break; }

        if (m_gold < cost) return;   // not enough gold – silently ignore

        // Convert screen coordinates to isometric grid cell
        int row, col;
        Iso::screenToTile(mousePos.x, mousePos.y, row, col);

        if (!m_map.canBuild(row, col)) return;

        sf::Vector2f pos = GameMap::tileCentre(row, col);
        Tower* t = nullptr;

        switch (m_selectedTower)
        {
        case TKind::Cannon:
            t = new HellfireCannon(m_assets.getTowerCannon(), m_assets.getCannonCannon(),
                m_assets.getProjCannon(), pos); break;
        case TKind::MachineGun:
            t = new ChainFireTurret(m_assets.getTowerMG(), m_assets.getCannonMG(),
                m_assets.getProjBullet(), pos); break;
        case TKind::Slow:
            t = new CurseOfLethargy(m_assets.getTowerSlow(), m_assets.getCannonSlow(),
                m_assets.getProjSlow(), pos); break;
        case TKind::Sniper:
            t = new DeadeyeTower(m_assets.getTowerSniper(), m_assets.getCannonSniper(),
                m_assets.getProjSniper(), pos); break;
        case TKind::Summoner:
            t = new NecromanticAltar(m_assets.getTowerSummoner(), m_assets.getCannonSummoner(),
                m_assets.getProjSummon(), pos); break;
        }

        if (t)
        {
            t->setGridPos(row, col);     // tower remembers its cell for markFree on death
            m_towers.push_back(t);
            m_map.markBuilt(row, col);
            m_gold -= cost;
            m_audio.playClickSoft();     // satisfying placement click
            // Keep the same tower type selected so the player can keep building
        }
    }

    void rebuildLeaderboardText()
    {
        std::string names, scores;
        for (auto& e : m_scores.entries())
        {
            names += e.name + "\n";
            scores += std::to_string(e.score) + "\n";
        }
        if (m_lbNames)  m_lbNames->setString(names);
        if (m_lbScores) m_lbScores->setString(scores);
    }
};