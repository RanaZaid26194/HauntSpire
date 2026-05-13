#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <iostream>
#include <algorithm>

// ============================================================
//  AssetManager  –  Central store for every texture and font.
//  Call loadAll() once at startup; then grab refs wherever needed.
//  If a file is missing we print a warning but don't crash.
// ============================================================
class AssetManager
{
private:
    // ── Screen backgrounds ────────────────────────────────────
    sf::Texture texLoading, texMenu, texNameEntry;
    sf::Texture texMapSelect, texInstructions, texLeaderboard;
    sf::Texture texIntermediate, texHUD;
    sf::Texture texGameOver, texVictory, texPause;

    // ── Map images ────────────────────────────────────────────
    sf::Texture texMap[3];

    // ── Towers ────────────────────────────────────────────────
    sf::Texture texTowerCannon, texTowerMG, texTowerSlow;
    sf::Texture texTowerSniper, texTowerSummoner;
    sf::Texture texCannonCannon, texCannonMG, texCannonSlow;
    sf::Texture texCannonSniper, texCannonSummoner;

    // ── Enemy spritesheets ────────────────────────────────────
    // BasicEnemy ("Skeleton"): movement down, movement up, attack
    sf::Texture texBasicMovDown, texBasicMovUp, texBasicAtk;

    // FastEnemy ("Wraith"): single sheet used for both move and attack
    sf::Texture texFastSheet;

    // TankEnemy ("Golem"): movement right, attack
    sf::Texture texTankMovRight, texTankAtk;

    // FlyingEnemy ("DemonBat"): glide right, glide up, glide down, attack right
    sf::Texture texFlyGlideRight, texFlyGlideUp, texFlyGlideDown, texFlyAtkRight;

    // BossEnemy ("InfernalOverlord"): movement up, movement down, attack right
    sf::Texture texBossMovUp, texBossMovDown, texBossAtkRight;

    // CustomEnemy ("PlagueSpecter"): movement right, attack
    sf::Texture texCustomMovRight, texCustomAtk;

    // ── Projectiles ───────────────────────────────────────────
    sf::Texture texProjCannon, texProjBullet;
    sf::Texture texProjSniper, texProjSlow;

    // ── UI elements ───────────────────────────────────────────
    sf::Texture texCoin, texLives, texLogo;
    sf::Texture texScore;
    sf::Texture texRestartIcon;
    sf::Texture texPauseIcon;   // pause.png  – shown while game is Playing
    sf::Texture texPlayIcon;    // play.png   – shown while game is Paused
    sf::Texture texMute;       // mute_uncut.png  (sound ON icon)
    sf::Texture texMuteCut;    // mute_cut.png    (sound OFF / muted icon)
    sf::Texture texWaveCount[5];   // wave_count/1.png … wave_count/5.png

    // ── Fonts ─────────────────────────────────────────────────
    sf::Font fontGothic, fontGotik, fontCinzel, fontOrbitron, fontBlackOps, fontGothFeratu;

    static bool load(sf::Texture& t, const std::string& path)
    {
        if (!t.loadFromFile(path))
        {
            std::cout << "[AssetManager] Missing: " << path << "\n";
            return false;
        }
        return true;
    }
    static bool load(sf::Font& f, const std::string& path)
    {
        if (!f.openFromFile(path))
        {
            std::cout << "[AssetManager] Missing font: " << path << "\n";
            return false;
        }
        return true;
    }

public:
    bool loadAll()
    {
        bool ok = true;

        // Screens
        ok &= load(texLoading, "assets/sprites/screens/loading_screen.png");
        ok &= load(texMenu, "assets/sprites/screens/menu.png");
        ok &= load(texNameEntry, "assets/sprites/screens/name_screen.png");
        ok &= load(texMapSelect, "assets/sprites/screens/choose_map_screen.png");
        ok &= load(texInstructions, "assets/sprites/screens/instructions_screen.png");
        ok &= load(texLeaderboard, "assets/sprites/screens/leaderboard.png");
        ok &= load(texIntermediate, "assets/sprites/screens/intermediate_screen.png");
        ok &= load(texHUD, "assets/sprites/screens/HUD.png");
        ok &= load(texGameOver, "assets/sprites/elements/game-over.png");
        ok &= load(texVictory, "assets/sprites/elements/victory.png");
        ok &= load(texPause, "assets/sprites/elements/pause.png");

        // Maps
        ok &= load(texMap[0], "assets/sprites/maps/map1.png");
        ok &= load(texMap[1], "assets/sprites/maps/map2.png");
        ok &= load(texMap[2], "assets/sprites/maps/map3.png");

        // Towers
        ok &= load(texTowerCannon, "assets/sprites/towers/cannon_base.png");
        ok &= load(texTowerMG, "assets/sprites/towers/machinegun_base.png");
        ok &= load(texTowerSlow, "assets/sprites/towers/slow_base.png");
        ok &= load(texTowerSniper, "assets/sprites/towers/sniper_base.png");
        ok &= load(texTowerSummoner, "assets/sprites/towers/summoner_base.png");
        ok &= load(texCannonCannon, "assets/sprites/towers/cannon_weapon.png");
        ok &= load(texCannonMG, "assets/sprites/towers/machinegun_weapon.png");
        ok &= load(texCannonSlow, "assets/sprites/towers/slow_weapon.png");
        ok &= load(texCannonSniper, "assets/sprites/towers/sniper_weapon.png");
        ok &= load(texCannonSummoner, "assets/sprites/towers/summoner_weapon.png");

        // ── Enemy spritesheets ────────────────────────────────

        // Basic ("Skeleton")
        ok &= load(texBasicMovDown, "assets/sprites/enemy_spritesheet/normal_movement_down1.png");
        ok &= load(texBasicMovUp, "assets/sprites/enemy_spritesheet/normal_movement_up1.png");
        ok &= load(texBasicAtk, "assets/sprites/enemy_spritesheet/normal_attack.png");

        // Fast ("Wraith") — single sheet for movement and attack
        ok &= load(texFastSheet, "assets/sprites/enemy_spritesheet/fast_attack.png");

        // Tank ("Golem")
        ok &= load(texTankMovRight, "assets/sprites/enemy_spritesheet/tank_movement_right.png");
        ok &= load(texTankAtk, "assets/sprites/enemy_spritesheet/tank_attack.png");

        // Flying ("DemonBat")
        ok &= load(texFlyGlideRight, "assets/sprites/enemy_spritesheet/fly_glide_right.png");
        ok &= load(texFlyGlideUp, "assets/sprites/enemy_spritesheet/fly_glide_up.png");
        ok &= load(texFlyGlideDown, "assets/sprites/enemy_spritesheet/fly_glide_down.png");
        ok &= load(texFlyAtkRight, "assets/sprites/enemy_spritesheet/fly_attack_right.png");

        // Boss ("InfernalOverlord")
        ok &= load(texBossMovUp, "assets/sprites/enemy_spritesheet/boss_movement_up1.png");
        ok &= load(texBossMovDown, "assets/sprites/enemy_spritesheet/boss_movement_down1.png");
        ok &= load(texBossAtkRight, "assets/sprites/enemy_spritesheet/boss_attack_right.png");

        // Custom ("PlagueSpecter")
        ok &= load(texCustomMovRight, "assets/sprites/enemy_spritesheet/custom_movement.png");
        ok &= load(texCustomAtk, "assets/sprites/enemy_spritesheet/custom_attack.png");

        // Projectiles
        ok &= load(texProjCannon, "assets/sprites/projectiles/cannon_ball.png");
        ok &= load(texProjBullet, "assets/sprites/projectiles/machine-gun_bullet.png");
        ok &= load(texProjSniper, "assets/sprites/projectiles/sniper_bolt.png");
        ok &= load(texProjSlow, "assets/sprites/projectiles/slow-posion_bob.png");

        // UI - HUD
        ok &= load(texCoin, "assets/sprites/elements/coin.png");
        ok &= load(texLives, "assets/sprites/elements/lives.png");
        ok &= load(texLogo, "assets/sprites/elements/logo.png");
        ok &= load(texScore, "assets/sprites/elements/score.png");
        ok &= load(texRestartIcon, "assets/sprites/elements/restart_icon.png");
        ok &= load(texPauseIcon, "assets/sprites/elements/pause_icon.png");
        ok &= load(texPlayIcon, "assets/sprites/elements/play_icon.png");
        ok &= load(texMute, "assets/sprites/elements/mute_uncut.png");
        ok &= load(texMuteCut, "assets/sprites/elements/mute_cut.png");
        for (int i = 0; i < 5; ++i)
        {
            ok &= load(texWaveCount[i],
                "assets/sprites/wave_count/" + std::to_string(i + 1) + ".png");
            texWaveCount[i].setSmooth(true);
        }

        // Fonts
        ok &= load(fontGothic, "assets/fonts/gothic.ttf");
        ok &= load(fontGotik, "assets/fonts/gothic.TTF");
        ok &= load(fontCinzel, "assets/fonts/Cinzel.ttf");
        ok &= load(fontOrbitron, "assets/fonts/Orbitron.ttf");
        ok &= load(fontBlackOps, "assets/fonts/BlackOps.ttf");
        ok &= load(fontGothFeratu, "assets/fonts/goth_feratu.ttf");

        return ok;
    }

    // ── Font ──────────────────────────────────────────────────
    sf::Font& getFontCinzel() { return fontCinzel; }
    sf::Font& getFontOrbitron() { return fontOrbitron; }
    sf::Font& getFontBlackOps() { return fontBlackOps; }
    sf::Font& getFontGothFeratu() { return fontGothFeratu; }

    // ── Screen getters ────────────────────────────────────────
    sf::Texture& getLoading() { return texLoading; }
    sf::Texture& getMenu() { return texMenu; }
    sf::Texture& getNameEntry() { return texNameEntry; }
    sf::Texture& getMapSelect() { return texMapSelect; }
    sf::Texture& getInstructions() { return texInstructions; }
    sf::Texture& getLeaderboard() { return texLeaderboard; }
    sf::Texture& getIntermediate() { return texIntermediate; }
    sf::Texture& getHUD() { return texHUD; }
    sf::Texture& getGameOver() { return texGameOver; }
    sf::Texture& getVictory() { return texVictory; }
    sf::Texture& getPause() { return texPause; }

    sf::Texture& getMap(int idx) { return texMap[idx % 3]; }

    // ── Tower getters ─────────────────────────────────────────
    sf::Texture& getTowerCannon() { return texTowerCannon; }
    sf::Texture& getTowerMG() { return texTowerMG; }
    sf::Texture& getTowerSlow() { return texTowerSlow; }
    sf::Texture& getTowerSniper() { return texTowerSniper; }
    sf::Texture& getTowerSummoner() { return texTowerSummoner; }
    sf::Texture& getCannonCannon() { return texCannonCannon; }
    sf::Texture& getCannonMG() { return texCannonMG; }
    sf::Texture& getCannonSlow() { return texCannonSlow; }
    sf::Texture& getCannonSniper() { return texCannonSniper; }
    sf::Texture& getCannonSummoner() { return texCannonSummoner; }

    // ── Enemy texture getters ─────────────────────────────────

    // BasicEnemy
    sf::Texture& getBasicMovDown() { return texBasicMovDown; }
    sf::Texture& getBasicMovUp() { return texBasicMovUp; }
    sf::Texture& getBasicAtk() { return texBasicAtk; }

    // FastEnemy (single sheet)
    sf::Texture& getFastSheet() { return texFastSheet; }

    // TankEnemy
    sf::Texture& getTankMovRight() { return texTankMovRight; }
    sf::Texture& getTankAtk() { return texTankAtk; }

    // FlyingEnemy
    sf::Texture& getFlyGlideRight() { return texFlyGlideRight; }
    sf::Texture& getFlyGlideUp() { return texFlyGlideUp; }
    sf::Texture& getFlyGlideDown() { return texFlyGlideDown; }
    sf::Texture& getFlyAtkRight() { return texFlyAtkRight; }

    // BossEnemy
    sf::Texture& getBossMovUp() { return texBossMovUp; }
    sf::Texture& getBossMovDown() { return texBossMovDown; }
    sf::Texture& getBossAtkRight() { return texBossAtkRight; }

    // CustomEnemy
    sf::Texture& getCustomMovRight() { return texCustomMovRight; }
    sf::Texture& getCustomAtk() { return texCustomAtk; }

    // ── Projectile getters ────────────────────────────────────
    sf::Texture& getProjCannon() { return texProjCannon; }
    sf::Texture& getProjBullet() { return texProjBullet; }
    sf::Texture& getProjSniper() { return texProjSniper; }
    sf::Texture& getProjSlow() { return texProjSlow; }
    sf::Texture& getProjSummon() { return texProjSlow; }  // reuses slow-orb

    // ── UI getters ────────────────────────────────────────────
    sf::Texture& getCoin() { return texCoin; }
    sf::Texture& getLives() { return texLives; }
    sf::Texture& getLogo() { return texLogo; }
    sf::Texture& getScore() { return texScore; }
    sf::Texture& getRestartIcon() { return texRestartIcon; }
    sf::Texture& getPauseIcon() { return texPauseIcon; }   // shown while Playing
    sf::Texture& getPlayIcon() { return texPlayIcon; }    // shown while Paused
    sf::Texture& getMuteIcon() { return texMute; }       // sound-ON icon
    sf::Texture& getMuteCutIcon() { return texMuteCut; }    // sound-OFF (muted) icon
    sf::Texture& getWaveCount(int wave)   // wave is 1-based; clamps to [1,5]
    {
        int i = std::max(0, std::min(4, wave - 1));
        return texWaveCount[i];
    }

    sf::Font& getFontGothic() { return fontGothic; }
    sf::Font& getFontGotik() { return fontGotik; }
};