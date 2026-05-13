#pragma once
#include "Entity.h"
#include "Constants.h"
#include "IsoHelper.h"
#include "Enemy.h"
#include "Projectile.h"
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <cmath>
#include <cstdint>

// ============================================================
//  Tower — base class.
//
//  Each tower has TWO sprites:
//    m_baseSpr  — the tower body (static, placed on the tile)
//    m_cannonSpr — the weapon on top (rotates to aim at target)
//
//  2.5D Cannon spin (for Necromantic / Lethargy orb-style weapons):
//    Instead of a flat 2D rotation (which causes a "flipping" look),
//    we simulate a top-down spinning disc viewed at an isometric
//    angle by scaling Y by |cos(angle)| so the orb appears to rotate
//    in 3D space rather than flip like a coin.
//
//  Cannon spin is ALWAYS continuous and INDEPENDENT of firing.
//  The cannon never resets or restarts its spin on attack.
//
//  Sprite layout convention:
//    Base PNG  : tower body centred in image, facing left-front
//    Cannon PNG: symmetric orb/disc centred in image (spin-in-place)
// ============================================================

// -- Tunable speed constants ----------------------------------
// CHANGE THESE to adjust speeds without touching game logic:

// Necromantic Altar orb spin speed (degrees per second)
static constexpr float NECRO_ORB_SPIN_DEG = 120.f;

// Curse of Lethargy orb spin speed (degrees per second)
static constexpr float LETHARGY_ORB_SPIN_DEG = 90.f;

// Projectile speeds are set per-tower in attack() below.
// Search for "/* PROJ_SPEED */" to find all of them.
// -------------------------------------------------------------

static constexpr float CANNON_OFFSET = 0.6f;

class Tower : public Entity
{
protected:
    sf::Texture& m_baseTex;
    sf::Texture& m_cannonTex;
    sf::Sprite   m_baseSpr;
    sf::Sprite   m_cannonSpr;

    sf::Vector2f m_pos;       // world-space centre
    float        m_range;
    float        m_damage;
    float        m_cooldown;
    float        m_fireCD;
    bool         m_alive;

    float        m_health;
    float        m_maxHealth;
    float        m_lifetime;

    float m_weaponYFactor = 0.16f;

    int          m_gridRow = -1;
    int          m_gridCol = -1;

    // Cannon angle state.
    // m_spinInPlace: true = orb/disc weapons (Necro, Lethargy).
    //   These use 2.5D perspective spin (scaleY = |cos(angle)|).
    //   Spin is ALWAYS continuous, never resets on fire.
    // m_spinSpeed: degrees per second for spin-in-place weapons.
    float        m_cannonAngle = -45.f;
    float        m_spinSpeed = 90.f;   // set by subclass
    bool         m_hasTarget = false;
    bool         m_spinInPlace = false;  // overridden by subclass ctors

    sf::Color       m_placeholderCol = sf::Color(180, 80, 20);

    // Range ring — drawn as an iso ellipse, NOT a plain circle.
    // We approximate it with a CircleShape flattened to iso proportions.
    sf::CircleShape m_rangeRing;

public:
    Tower(sf::Texture& baseTex, sf::Texture& cannonTex,
        sf::Vector2f pos,
        float baseScreenW, float cannonScreenW,
        float range, float damage, float cooldown,
        float health = 200.f,
        sf::Color placeholder = sf::Color(180, 80, 20),
        float baseOriginYFactor = 0.60f,
        float weaponYFactor = 0.16f)
        : m_baseTex(baseTex), m_cannonTex(cannonTex),
        m_baseSpr(baseTex), m_cannonSpr(cannonTex),
        m_placeholderCol(placeholder),
        m_pos(pos),
        m_range(range), m_damage(damage),
        m_cooldown(cooldown), m_fireCD(0.f), m_alive(true),
        m_health(health), m_maxHealth(health),
        m_lifetime(TOWER_LIFETIME), m_weaponYFactor(weaponYFactor)
    {
        // Base sprite: scale so width == baseScreenW; pivot at bottom-centre
        sf::Vector2u bsz = baseTex.getSize();
        if (bsz.x > 0)
        {
            float sc = baseScreenW / (float)bsz.x;
            m_baseSpr.setScale({ sc, sc });
            m_baseSpr.setOrigin({ bsz.x * 0.5f, bsz.y * baseOriginYFactor });
        }

        // Cannon sprite: scale so width == cannonScreenW.
        // For DIRECTIONAL cannons (Hellfire, ChainFire, Deadeye):
        //   origin = LEFT END of the barrel (0, 0.5 in texture coords).
        //   The sprite is positioned at the tower's iso centre.
        //   Rotating around this origin makes one end stay fixed at the
        //   tower centre while the barrel tip sweeps to point at enemies.
        // For SPIN-IN-PLACE cannons (Necro, Lethargy):
        //   origin = image centre (0.5, 0.5) so it rotates on-the-spot.
        //   This is overridden in the subclass constructors below.
        sf::Vector2u csz = cannonTex.getSize();
        if (csz.x > 0)
        {
            float sc = cannonScreenW / (float)csz.x;
            m_cannonSpr.setScale({ sc, sc });
            // Default: pivot at LEFT end of barrel (tower centre stays fixed)
            m_cannonSpr.setOrigin({ csz.x * 0.0f, csz.y * 0.5f });
        }

        // -- Range ring (iso ellipse) -------------------------
        // The iso projection maps world coords like:
        //   screen_x = (col - row) * TW/2
        //   screen_y = (col + row) * TH/2
        // A circle of world-space radius R maps to a screen ellipse with:
        //   horizontal radius = R * (TW/2) / TILE_W  * sqrt(2)   (col±1 direction)
        //   vertical   radius = R * (TH/2) / TILE_H  * sqrt(2)   (row±1 direction)
        // Simplified: isoRX = R * TW / (TILE_W * sqrt(2))  but the classic
        // approach is to note that 1 world unit = TW/2 screen px horizontally
        // and TH/2 screen px vertically after the 45° iso rotation.
        // So for a world-space radius R:
        //   isoRX = R * (TW / TILE_W) / sqrt(2)   - half-diagonal in col direction
        //   isoRY = R * (TH / TILE_H) / sqrt(2) * (TH/TW iso squish)
        // Practical simplified form that matches game coordinates:
        //   isoRX = R * (TW * 0.5f) / TILE_W
        //   isoRY = isoRX * (TH / TW)    - iso squish factor
        float isoRX = m_range * (Iso::TW * 0.5f) / TILE_W;
        float isoRY = isoRX * (Iso::TH / Iso::TW);
        m_rangeRing.setRadius(isoRX);
        m_rangeRing.setOrigin({ isoRX, isoRX });
        m_rangeRing.setScale({ 1.f, isoRY / isoRX });   // squish to iso ellipse
        m_rangeRing.setFillColor(sf::Color(255, 255, 255, 10));
        m_rangeRing.setOutlineColor(sf::Color(255, 255, 255, 40));
        m_rangeRing.setOutlineThickness(1.f);
    }

    virtual ~Tower() = default;

    virtual void attack(std::vector<Enemy*>& enemies,
        std::vector<Projectile*>& projs) = 0;
    virtual int  getCost() const = 0;

    sf::Vector2f getPosition()  const override { return m_pos; }
    bool         isAlive()      const override { return m_alive; }
    float        getRange()     const { return m_range; }
    float        getHealth()    const { return m_health; }
    float        getMaxHealth() const { return m_maxHealth; }
    void setGridPos(int r, int c) { m_gridRow = r; m_gridCol = c; }
    int  getGridRow() const { return m_gridRow; }
    int  getGridCol() const { return m_gridCol; }

    void takeDamage(float dmg)
    {
        if (!m_alive) return;
        m_health -= dmg;
        if (m_health <= 0.f) { m_health = 0.f; m_alive = false; }
    }

    void update(float dt) override
    {
        if (!m_alive) return;
        if (m_fireCD > 0.f) m_fireCD -= dt;
        m_lifetime -= dt;
        if (m_lifetime <= 0.f) { m_lifetime = 0.f; m_alive = false; }

        // Spin-in-place weapons (Necro orb, Lethargy ring) rotate
        // continuously and INDEPENDENTLY — firing never resets this.
        if (m_spinInPlace)
            m_cannonAngle += m_spinSpeed * dt;

        m_hasTarget = false;   // reset each frame; aimAt() sets it when firing
    }

    void render(sf::RenderWindow& win) override
    {
        if (!m_alive) return;

        sf::Vector2f isoPos = Iso::worldToScreen(m_pos.x, m_pos.y);

        // Range ring (iso-corrected ellipse)
        m_rangeRing.setPosition(isoPos);
        win.draw(m_rangeRing);

        // Shadow sits at tile surface level
        auto shadow = Iso::shadowEllipse(isoPos, 16.f);
        win.draw(shadow);

        sf::Vector2u bsz2 = m_baseTex.getSize();
        sf::Vector2u csz2 = m_cannonTex.getSize();

        float baseScreenH = (bsz2.y > 0)
            ? bsz2.y * std::abs(m_baseSpr.getScale().y)
            : Iso::TH * 1.2f;

        // -- Base sprite --------------------------------------
        if (bsz2.x > 0 && bsz2.y > 0)
        {
            if (m_health < m_maxHealth * 0.3f)
            {
                float p = std::sin(m_lifetime * 10.f);
                m_baseSpr.setColor(p > 0.f ? sf::Color(255, 100, 100) : sf::Color(200, 80, 80));
            }
            else m_baseSpr.setColor(sf::Color::White);

            m_baseSpr.setPosition(isoPos);
            win.draw(m_baseSpr);
        }
        else
        {
            sf::ConvexShape ph(4);
            float hw = TILE_W * 0.5f, hh = hw * 0.5f;
            ph.setPoint(0, { 0.f,-hh }); ph.setPoint(1, { hw,0.f });
            ph.setPoint(2, { 0.f, hh }); ph.setPoint(3, { -hw,0.f });
            ph.setFillColor(m_placeholderCol);
            ph.setOutlineColor(sf::Color::White);
            ph.setOutlineThickness(1.5f);
            ph.setPosition(isoPos + sf::Vector2f{ 0.f, -Iso::TH });
            win.draw(ph);
        }

        // -- Weapon / cannon sprite ----------------------------
        float weaponY = isoPos.y - baseScreenH * m_weaponYFactor;

        if (csz2.x > 0 && csz2.y > 0)
        {
            if (m_spinInPlace)
            {
                // -- 2.5D iso left-to-right spin --------------
                // Orb origin was set to image-centre in subclass ctors.
                // Position at weaponY so it floats above the base.
                float rad = m_cannonAngle * 3.14159265f / 180.f;
                float scBase = m_cannonSpr.getScale().y;  // Y stays constant
                float scX = scBase * std::abs(std::cos(rad));
                if (scX < scBase * 0.05f) scX = scBase * 0.05f;
                m_cannonSpr.setScale({ scX, scBase });
                m_cannonSpr.setRotation(sf::degrees(0.f));
                m_cannonSpr.setPosition({ isoPos.x, weaponY });
            }
            else
            {
                // -- Directional cannon ----------------------
                // Origin is at the LEFT end of the barrel (set in ctor).
                // Position = isoPos so the pivot is exactly at the tower
                // centre. The barrel then extends outward toward the target.
                m_cannonSpr.setRotation(sf::degrees(m_cannonAngle));
                m_cannonSpr.setPosition({ isoPos.x, weaponY });
            }

            win.draw(m_cannonSpr);
        }
        else
        {
            sf::RectangleShape barrel({ TILE_W * 0.6f, 5.f });
            barrel.setOrigin({ TILE_W * 0.08f, 2.5f });
            barrel.setFillColor(sf::Color(120, 120, 120));
            barrel.setRotation(sf::degrees(m_cannonAngle));
            barrel.setPosition({ isoPos.x, weaponY });
            win.draw(barrel);
        }

        // -- Health bar ---------------------------------------
        const float BW = 38.f, BH = 4.f;
        float ratio = m_health / m_maxHealth;
        float bx = isoPos.x - BW * 0.5f;
        float by = isoPos.y + 16.5f;
        sf::RectangleShape bg({ BW,BH });
        bg.setFillColor(sf::Color(60, 0, 0, 200));
        bg.setPosition({ bx,by });
        win.draw(bg);
        sf::RectangleShape fill({ BW * ratio, BH });
        fill.setFillColor(sf::Color(60, 160, 255));
        fill.setPosition({ bx,by });
        win.draw(fill);

        // -- Lifetime bar -------------------------------------
        float lr = m_lifetime / TOWER_LIFETIME;
        sf::RectangleShape lb({ BW, 3.f });
        lb.setFillColor(sf::Color(30, 30, 30, 150));
        lb.setPosition({ bx, by + BH + 1.f });
        win.draw(lb);
        sf::RectangleShape lf({ BW * lr, 3.f });
        lf.setFillColor(sf::Color(200, 200, 60, 150));
        lf.setPosition({ bx, by + BH + 1.f });
        win.draw(lf);
    }

protected:
    // Aim cannon at a world-space target (directional towers only).
    // NOTE: for spin-in-place towers this is intentionally NOT called,
    // so the orb's spin angle is never overwritten by aimAt().
    float aimAt(sf::Vector2f targetWorld)
    {
        sf::Vector2f isoSelf = Iso::worldToScreen(m_pos.x, m_pos.y);
        sf::Vector2f isoTarget = Iso::worldToScreen(targetWorld.x, targetWorld.y);
        sf::Vector2f screenD = isoTarget - isoSelf;
        float ang = std::atan2(screenD.y, screenD.x) * 180.f / 3.14159265f;
        m_cannonAngle = ang;
        m_hasTarget = true;
        return ang;
    }

    // Bullet spawn from the visual tip of the cannon barrel.
    sf::Vector2f bulletOrigin() const
    {
        sf::Vector2f isoPos = Iso::worldToScreen(m_pos.x, m_pos.y);
        sf::Vector2u csz = m_cannonTex.getSize();
        float cannonScale = (csz.x > 0) ? m_cannonSpr.getScale().x : 0.f;
        // Origin is at left-end (x=0) so the tip is the full texture width away
        // CANNON_OFFSET (0.6) clamps the spawn to 60% of the barrel so that
        // close-range enemies (< barrel-length away) are never skipped.
        float barrelLen = (csz.x > 0) ? csz.x * CANNON_OFFSET * cannonScale : Iso::TW * 0.5f;
        float baseScreenH = (m_baseTex.getSize().y > 0)
            ? m_baseTex.getSize().y * std::abs(m_baseSpr.getScale().y)
            : Iso::TH * 1.2f;
        float weaponY = isoPos.y - baseScreenH * m_weaponYFactor;

        float rad = m_cannonAngle * 3.14159265f / 180.f;
        sf::Vector2f tipScreen = {
            isoPos.x + std::cos(rad) * barrelLen,
            weaponY + std::sin(rad) * barrelLen
        };

        float relX = (tipScreen.x - Iso::OX) / (Iso::TW * 0.5f);
        float relY = (tipScreen.y - Iso::OY) / (Iso::TH * 0.5f);
        float cf = (relX + relY) * 0.5f;
        float rf = (relY - relX) * 0.5f;
        return { cf * TILE_W, rf * TILE_H };
    }

    // For spin-in-place towers (Necro, Lethargy), fire from the tower
    // world-space centre directly — the orb has no directed barrel.
    sf::Vector2f centreOrigin() const { return m_pos; }

    // Find the furthest-along enemy in range.
    Enemy* findTarget(std::vector<Enemy*>& enemies, bool groundOnly = false)
    {
        Enemy* best = nullptr; float bestP = -1.f;
        for (Enemy* e : enemies)
        {
            if (!e || !e->isAlive()) continue;
            if (groundOnly && e->isFlying()) continue;
            sf::Vector2f d = e->getPosition() - m_pos;
            if (d.x * d.x + d.y * d.y <= m_range * m_range)
            {
                float p = e->getProgress();
                if (p > bestP) { bestP = p; best = e; }
            }
        }
        return best;
    }

    float dist(sf::Vector2f p) const
    {
        sf::Vector2f d = p - m_pos; return std::sqrt(d.x * d.x + d.y * d.y);
    }

    sf::Vector2f dirTo(sf::Vector2f p) const
    {
        sf::Vector2f d = p - m_pos;
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        return len < 0.001f ? sf::Vector2f{ 1.f,0.f } : d / len;
    }
};

// -- Enemy::attackTower (must be defined after Tower is complete) -
inline void Enemy::attackTower(float dt)
{
    if (!m_engagedTower || !m_engagedTower->isAlive())
    {
        disengageTower(); return;
    }

    faceToward(m_engagedTower->getPosition());

    if (m_attackCooldown <= 0.f)
    {
        m_engagedTower->takeDamage(m_attackDamage);
        m_attackCooldown = 1.f / m_attackRate;
        playAttackSound();   // - virtual: BasicEnemy-normal, Dragon-dragon, Boss-boss
    }
    m_isAttacking = true;
}

// --------------------------------------------------------------
//  Tower subclasses
// --------------------------------------------------------------

class HellfireCannon : public Tower
{
    sf::Texture& m_projTex;
public:
    HellfireCannon(sf::Texture& baseTex, sf::Texture& cannonTex,
        sf::Texture& projTex, sf::Vector2f pos)
        : Tower(baseTex, cannonTex, pos,
            TILE_W * 1.15f, TILE_W * 0.80f,
            320.f, 80.f, 1.6f, 250.f,
            sf::Color(160, 60, 20),
            0.60f),
        m_projTex(projTex) {
    }

    int getCost() const override { return TCost::Cannon; }
    std::string getName() const override { return "Hellfire Cannon"; }

    void attack(std::vector<Enemy*>& enemies, std::vector<Projectile*>& projs) override
    {
        if (m_fireCD > 0.f) return;
        // groundOnly=true already skips isFlying() enemies, but DragonEnemy::isFlying()
        // returns false, so we also explicitly skip DragonEnemy via dynamic_cast.
        Enemy* t = nullptr; float bestP = -1.f;
        for (Enemy* e : enemies)
        {
            if (!e || !e->isAlive()) continue;
            if (dynamic_cast<DragonEnemy*>(e)) continue;   // dragons are immune to Cannon
            sf::Vector2f d = e->getPosition() - m_pos;
            if (d.x * d.x + d.y * d.y <= m_range * m_range)
            {
                float p = e->getProgress();
                if (p > bestP) { bestP = p; t = e; }
            }
        }
        if (!t) return;
        m_fireCD = m_cooldown;
        if (g_audio) g_audio->playCannonFire();
        aimAt(t->getPosition());
        projs.push_back(new Projectile(
            m_projTex, PKind::Cannon,
            bulletOrigin(), dirTo(t->getPosition()),
            410.f /* PROJ_SPEED */, m_damage, 520.f,
            0.f, 0.f, false, nullptr, /*noSpin=*/true));
    }
};

class ChainFireTurret : public Tower
{
    sf::Texture& m_projTex;
public:
    ChainFireTurret(sf::Texture& baseTex, sf::Texture& cannonTex,
        sf::Texture& projTex, sf::Vector2f pos)
        : Tower(baseTex, cannonTex, pos,
            TILE_W * 1.15f, TILE_W * 0.90f,
            280.f, 11.7f, 0.13f, 180.f,    // damage reduced 10% (13-11.7)
            sf::Color(80, 80, 20),
            0.60f),
        m_projTex(projTex) {
    }

    int getCost() const override { return TCost::MachineGun; }
    std::string getName() const override { return "Chainfire Turret"; }

    void attack(std::vector<Enemy*>& enemies, std::vector<Projectile*>& projs) override
    {
        if (m_fireCD > 0.f) return;
        // Skip DragonEnemy — bullets can't hit flying dragons
        Enemy* t = nullptr; float bestP = -1.f;
        for (Enemy* e : enemies)
        {
            if (!e || !e->isAlive()) continue;
            if (dynamic_cast<DragonEnemy*>(e)) continue;   // dragons immune to MachineGun
            sf::Vector2f d = e->getPosition() - m_pos;
            if (d.x * d.x + d.y * d.y <= m_range * m_range)
            {
                float p = e->getProgress();
                if (p > bestP) { bestP = p; t = e; }
            }
        }
        if (!t) return;
        m_fireCD = m_cooldown;
        if (g_audio) g_audio->playCannonFire();  // machine-gun fire
        aimAt(t->getPosition());
        // Predict target position slightly so bullets lead the enemy.
        // Use a tiny spread (~1°) to keep rapid fire feeling alive
        // without causing misses at close range.
        sf::Vector2f dir = dirTo(t->getPosition());
        float spread = ((rand() % 5) - 2) * 0.005f;   // ±0.01 rad - ±0.6°
        dir = { dir.x + spread, dir.y + spread * 0.5f };
        float dlen = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        if (dlen > 0.f) dir /= dlen;
        projs.push_back(new Projectile(
            m_projTex, PKind::Bullet,
            bulletOrigin(), dir,
            600.f /* PROJ_SPEED */, m_damage, 320.f,
            0.f, 0.f, false, nullptr, /*noSpin=*/true));
    }
};

class CurseOfLethargy : public Tower
{
    sf::Texture& m_projTex;
    float m_pulseT = 0.f;
public:
    CurseOfLethargy(sf::Texture& baseTex, sf::Texture& cannonTex,
        sf::Texture& projTex, sf::Vector2f pos)
        : Tower(baseTex, cannonTex, pos,
            TILE_W * 1.10f, TILE_W * 0.75f,
            310.f, 0.f, 1.4f, 160.f,
            sf::Color(80, 20, 120),
            0.65f),
        m_projTex(projTex)
    {
        m_spinInPlace = true;
        m_spinSpeed = LETHARGY_ORB_SPIN_DEG;
        // Override default left-end origin - use centre for spin-in-place orb
        sf::Vector2u csz = cannonTex.getSize();
        if (csz.x > 0)
            m_cannonSpr.setOrigin({ csz.x * 0.5f, csz.y * 0.5f });
    }

    int getCost() const override { return TCost::Slow; }
    std::string getName() const override { return "Curse of Lethargy"; }

    void update(float dt) override
    {
        Tower::update(dt);
        m_pulseT += dt;
        uint8_t a = (uint8_t)(18.f + 12.f * std::sin(m_pulseT * 3.f));
        m_rangeRing.setFillColor(sf::Color(90, 0, 190, a));
        m_rangeRing.setOutlineColor(sf::Color(170, 90, 255, 110));
    }

    void attack(std::vector<Enemy*>& enemies, std::vector<Projectile*>& projs) override
    {
        if (m_fireCD > 0.f) return;
        bool hit = false;
        for (Enemy* e : enemies)
            if (e && e->isAlive() && dist(e->getPosition()) <= m_range)
            {
                e->applySlow(0.42f, 2.5f); hit = true;
            }
        if (hit) { m_fireCD = m_cooldown; if (g_audio) g_audio->playLethargicAttack(); }
    }
};

class DeadeyeTower : public Tower
{
    sf::Texture& m_projTex;
public:
    DeadeyeTower(sf::Texture& baseTex, sf::Texture& cannonTex,
        sf::Texture& projTex, sf::Vector2f pos)
        : Tower(baseTex, cannonTex, pos,
            TILE_W * 1.30f, TILE_W * 1.05f,
            700.f, 160.f, 2.9f, 220.f,
            sf::Color(40, 80, 140),
            0.80f, 0.72),
        m_projTex(projTex)
    {
        m_rangeRing.setOutlineColor(sf::Color(100, 180, 255, 65));
    }

    int getCost() const override { return TCost::Sniper; }
    std::string getName() const override { return "Deadeye Tower"; }

    void attack(std::vector<Enemy*>& enemies, std::vector<Projectile*>& projs) override
    {
        if (m_fireCD > 0.f) return;
        Enemy* t = findTarget(enemies, /*groundOnly=*/false);
        if (!t) return;
        m_fireCD = m_cooldown;
        if (g_audio) g_audio->playCannonFire();   // sniper shot
        aimAt(t->getPosition());
        // Use homing so the bolt corrects course and reliably hits moving targets.
        // noSpin=true keeps the directional bolt sprite; homing steers it mid-flight.
        projs.push_back(new Projectile(
            m_projTex, PKind::Sniper,
            bulletOrigin(), dirTo(t->getPosition()),
            1550.f /* PROJ_SPEED */, m_damage, 1400.f,
            0.f, 0.f, /*homing=*/true, t, /*noSpin=*/true));
    }
};

class NecromanticAltar : public Tower
{
    sf::Texture& m_projTex;
public:
    NecromanticAltar(sf::Texture& baseTex, sf::Texture& cannonTex,
        sf::Texture& projTex, sf::Vector2f pos)
        : Tower(baseTex, cannonTex, pos,
            TILE_W * 1.15f, TILE_W * 0.75f,
            450.f, 48.f, 1.1f, 200.f,
            sf::Color(120, 20, 120),
            0.60f),
        m_projTex(projTex)
    {
        m_rangeRing.setOutlineColor(sf::Color(200, 50, 200, 65));
        m_spinInPlace = true;
        m_spinSpeed = NECRO_ORB_SPIN_DEG;
        // Override default left-end origin - use centre for spin-in-place orb
        sf::Vector2u csz = cannonTex.getSize();
        if (csz.x > 0)
            m_cannonSpr.setOrigin({ csz.x * 0.5f, csz.y * 0.5f });
    }

    int getCost() const override { return TCost::Summoner; }
    std::string getName() const override { return "Necromantic Altar"; }

    void attack(std::vector<Enemy*>& enemies, std::vector<Projectile*>& projs) override
    {
        if (m_fireCD > 0.f) return;
        Enemy* t = findTarget(enemies, /*groundOnly=*/false);
        if (!t) return;
        m_fireCD = m_cooldown;
        if (g_audio) g_audio->playNecromanticAttack();   // summoner bolt
        // Do NOT call aimAt() — orb spin must never be overwritten by targeting.
        // Fire a SINGLE homing bolt per cooldown (not two simultaneously).
        // Alternate left/right spread each shot using a toggle.
        m_boltSide = !m_boltSide;
        sf::Vector2f dir = dirTo(t->getPosition());
        float side = m_boltSide ? 0.14f : -0.14f;
        sf::Vector2f d = { dir.x + side, dir.y + side * 0.5f };
        float dlen = std::sqrt(d.x * d.x + d.y * d.y);
        if (dlen > 0.f) d /= dlen;
        projs.push_back(new Projectile(
            m_projTex, PKind::Summon,
            centreOrigin(), d,
            280.f /* PROJ_SPEED */, m_damage, 620.f,
            0.f, 0.f, /*homing=*/true, t));
    }
private:
    bool m_boltSide = false;
};