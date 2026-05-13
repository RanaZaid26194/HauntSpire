#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <iostream>
#include <algorithm>

// Central store for every texture and font used in the game.
// Call loadAll() once at startup, then grab references wherever needed.
// Missing files print a warning but do not crash the game.

class AssetManager
{
private:
    // Screen backgrounds
    sf::Texture texLoading, texMenu, texNameEntry;
    sf::Texture texMapSelect, texInstructions, texLeaderboard;
    sf::Texture texIntermediate, texHUD;
    sf::Texture texGameOver, texVictory, texPause;

    // Map images
    sf::Texture texMap[3];

    // Tower bases and weapon heads
    sf::Texture texTowerCannon, texTowerMG, texTowerSlow;
    sf::Texture texTowerSniper, texTowerSummoner;
    sf::Texture texCannonCannon, texCannonMG, texCannonSlow;
    sf::Texture texCannonSniper, texCannonSummoner;

    // Basic enemy (Skeleton): walking down, walking up, attacking
    sf::Texture texBasicMovDown, texBasicMovUp, texBasicAtk;

    // Fast enemy (Wraith): single sheet covers both movement and attack
    sf::Texture texFastSheet;

    // Tank enemy (Golem): walking right, attacking
    sf::Texture texTankMovRight, texTankAtk;

    // Flying enemy (DemonBat): gliding right, up, down and attacking right
    sf::Texture texFlyGlideRight, texFlyGlideUp, texFlyGlideDown, texFlyAtkRight;

    // Boss enemy (InfernalOverlord): walking up, walking down, attacking right
    sf::Texture texBossMovUp, texBossMovDown, texBossAtkRight;

    // Custom enemy (PlagueSpecter): walking right, attacking
    sf::Texture texCustomMovRight, texCustomAtk;

    // Projectiles
    sf::Texture texProjCannon, texProjBullet;
    sf::Texture texProjSniper, texProjSlow;

    // HUD elements
    sf::Texture texCoin, texLives, texLogo;
    sf::Texture texScore;
    sf::Texture texRestartIcon;
    sf::Texture texPauseIcon;
    sf::Texture texPlayIcon;
    sf::Texture texMute;
    sf::Texture texMuteCut;
    sf::Texture texWaveCount[5];

    // Fonts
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

        ok &= load(texMap[0], "assets/sprites/maps/map1.png");
        ok &= load(texMap[1], "assets/sprites/maps/map2.png");
        ok &= load(texMap[2], "assets/sprites/maps/map3.png");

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

        ok &= load(texBasicMovDown, "assets/sprites/enemy_spritesheet/normal_movement_down1.png");
        ok &= load(texBasicMovUp, "assets/sprites/enemy_spritesheet/normal_movement_up1.png");
        ok &= load(texBasicAtk, "assets/sprites/enemy_spritesheet/normal_attack.png");

        ok &= load(texFastSheet, "assets/sprites/enemy_spritesheet/fast_attack.png");

        ok &= load(texTankMovRight, "assets/sprites/enemy_spritesheet/tank_movement_right.png");
        ok &= load(texTankAtk, "assets/sprites/enemy_spritesheet/tank_attack.png");

        ok &= load(texFlyGlideRight, "assets/sprites/enemy_spritesheet/fly_glide_right.png");
        ok &= load(texFlyGlideUp, "assets/sprites/enemy_spritesheet/fly_glide_up.png");
        ok &= load(texFlyGlideDown, "assets/sprites/enemy_spritesheet/fly_glide_down.png");
        ok &= load(texFlyAtkRight, "assets/sprites/enemy_spritesheet/fly_attack_right.png");

        ok &= load(texBossMovUp, "assets/sprites/enemy_spritesheet/boss_movement_up1.png");
        ok &= load(texBossMovDown, "assets/sprites/enemy_spritesheet/boss_movement_down1.png");
        ok &= load(texBossAtkRight, "assets/sprites/enemy_spritesheet/boss_attack_right.png");

        ok &= load(texCustomMovRight, "assets/sprites/enemy_spritesheet/custom_movement.png");
        ok &= load(texCustomAtk, "assets/sprites/enemy_spritesheet/custom_attack.png");

        ok &= load(texProjCannon, "assets/sprites/projectiles/cannon_ball.png");
        ok &= load(texProjBullet, "assets/sprites/projectiles/machine-gun_bullet.png");
        ok &= load(texProjSniper, "assets/sprites/projectiles/sniper_bolt.png");
        ok &= load(texProjSlow, "assets/sprites/projectiles/slow-posion_bob.png");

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

        ok &= load(fontGothic, "assets/fonts/gothic.ttf");
        ok &= load(fontGotik, "assets/fonts/gothic.TTF");
        ok &= load(fontCinzel, "assets/fonts/Cinzel.ttf");
        ok &= load(fontOrbitron, "assets/fonts/Orbitron.ttf");
        ok &= load(fontBlackOps, "assets/fonts/BlackOps.ttf");
        ok &= load(fontGothFeratu, "assets/fonts/goth_feratu.ttf");

        return ok;
    }

    // Fonts
    sf::Font& getFontCinzel() { return fontCinzel; }
    sf::Font& getFontOrbitron() { return fontOrbitron; }
    sf::Font& getFontBlackOps() { return fontBlackOps; }
    sf::Font& getFontGothFeratu() { return fontGothFeratu; }
    sf::Font& getFontGothic() { return fontGothic; }
    sf::Font& getFontGotik() { return fontGotik; }

    // Screens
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

    // Towers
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

    // Enemies
    sf::Texture& getBasicMovDown() { return texBasicMovDown; }
    sf::Texture& getBasicMovUp() { return texBasicMovUp; }
    sf::Texture& getBasicAtk() { return texBasicAtk; }
    sf::Texture& getFastSheet() { return texFastSheet; }
    sf::Texture& getTankMovRight() { return texTankMovRight; }
    sf::Texture& getTankAtk() { return texTankAtk; }
    sf::Texture& getFlyGlideRight() { return texFlyGlideRight; }
    sf::Texture& getFlyGlideUp() { return texFlyGlideUp; }
    sf::Texture& getFlyGlideDown() { return texFlyGlideDown; }
    sf::Texture& getFlyAtkRight() { return texFlyAtkRight; }
    sf::Texture& getBossMovUp() { return texBossMovUp; }
    sf::Texture& getBossMovDown() { return texBossMovDown; }
    sf::Texture& getBossAtkRight() { return texBossAtkRight; }
    sf::Texture& getCustomMovRight() { return texCustomMovRight; }
    sf::Texture& getCustomAtk() { return texCustomAtk; }

    // Projectiles
    sf::Texture& getProjCannon() { return texProjCannon; }
    sf::Texture& getProjBullet() { return texProjBullet; }
    sf::Texture& getProjSniper() { return texProjSniper; }
    sf::Texture& getProjSlow() { return texProjSlow; }
    sf::Texture& getProjSummon() { return texProjSlow; }  // summoner reuses the slow orb sprite

    // HUD elements
    sf::Texture& getCoin() { return texCoin; }
    sf::Texture& getLives() { return texLives; }
    sf::Texture& getLogo() { return texLogo; }
    sf::Texture& getScore() { return texScore; }
    sf::Texture& getRestartIcon() { return texRestartIcon; }
    sf::Texture& getPauseIcon() { return texPauseIcon; }
    sf::Texture& getPlayIcon() { return texPlayIcon; }
    sf::Texture& getMuteIcon() { return texMute; }
    sf::Texture& getMuteCutIcon() { return texMuteCut; }

    // wave is 1-based; values outside 1-5 are clamped
    sf::Texture& getWaveCount(int wave)
    {
        int i = std::max(0, std::min(4, wave - 1));
        return texWaveCount[i];
    }
};
