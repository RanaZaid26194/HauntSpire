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

// How fast the Necromantic Altar's orb spins (degrees per second)
static constexpr float NECRO_ORB_SPIN_DEG = 120.f;

// How fast the Curse of Lethargy's orb spins (degrees per second)
static constexpr float LETHARGY_ORB_SPIN_DEG = 90.f;

// How far along the barrel projectiles actually spawn (0.6 = 60% of the way)
// Keeping this below 1.0 prevents close enemies from being skipped entirely
static constexpr float CANNON_OFFSET = 0.6f;


class Tower : public Entity
{
protected:
    sf::Texture& m_baseTex;
    sf::Texture& m_cannonTex;
    sf::Sprite   m_baseSpr;
    sf::Sprite   m_cannonSpr;

    sf::Vector2f m_pos;
    float        m_range;
    float        m_damage;
    float        m_cooldown;
    float        m_fireCD;
    bool         m_alive;

    float        m_health;
    float        m_maxHealth;
    float        m_lifetime;

    float m_weaponYFactor = 0.16f;

    int m_gridRow = -1;
    int m_gridCol = -1;

    // Cannon rotation state.
    // Orb-style towers (Necro, Lethargy) set m_spinInPlace=true and rotate continuously.
    // Directional towers (Hellfire, ChainFire, Deadeye) rotate only when they aim at a target.
    float m_cannonAngle = -45.f;
    float m_spinSpeed = 90.f;
    bool  m_hasTarget = false;
    bool  m_spinInPlace = false;

    sf::Color       m_placeholderCol = sf::Color(180, 80, 20);

    // Range indicator drawn as an iso-squished ellipse so it fits the tile grid properly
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
        // Scale the base sprite so its width matches baseScreenW, pivot near the bottom
        sf::Vector2u bsz = baseTex.getSize();
        if (bsz.x > 0)
        {
            float sc = baseScreenW / (float)bsz.x;
            m_baseSpr.setScale({ sc, sc });
            m_baseSpr.setOrigin({ bsz.x * 0.5f, bsz.y * baseOriginYFactor });
        }

        // Scale the weapon sprite to cannonScreenW.
        // Directional cannons pivot at the left end of the barrel so rotating it
        // keeps one end fixed at the tower while the tip sweeps toward enemies.
        // Spin-in-place orbs override this origin in their own constructors.
        sf::Vector2u csz = cannonTex.getSize();
        if (csz.x > 0)
        {
            float sc = cannonScreenW / (float)csz.x;
            m_cannonSpr.setScale({ sc, sc });
            m_cannonSpr.setOrigin({ csz.x * 0.0f, csz.y * 0.5f });
        }

        // Build the range ring as an isometric ellipse.
        // One world-space radius R maps to different screen radii horizontally vs vertically
        // because the iso projection squishes the vertical axis.
        float isoRX = m_range * (Iso::TW * 0.5f) / TILE_W;
        float isoRY = isoRX * (Iso::TH / Iso::TW);
        m_rangeRing.setRadius(isoRX);
        m_rangeRing.setOrigin({ isoRX, isoRX });
        m_rangeRing.setScale({ 1.f, isoRY / isoRX });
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

        // Orb weapons spin continuously regardless of whether the tower is firing
        if (m_spinInPlace)
            m_cannonAngle += m_spinSpeed * dt;

        m_hasTarget = false;
    }

    void render(sf::RenderWindow& win) override
    {
        if (!m_alive) return;

        sf::Vector2f isoPos = Iso::worldToScreen(m_pos.x, m_pos.y);

        m_rangeRing.setPosition(isoPos);
        win.draw(m_rangeRing);

        auto shadow = Iso::shadowEllipse(isoPos, 16.f);
        win.draw(shadow);

        sf::Vector2u bsz2 = m_baseTex.getSize();
        sf::Vector2u csz2 = m_cannonTex.getSize();

        float baseScreenH = (bsz2.y > 0)
            ? bsz2.y * std::abs(m_baseSpr.getScale().y)
            : Iso::TH * 1.2f;

        // Base sprite: flash red when health drops below 30%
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
            // Fallback diamond shape when the texture is missing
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

        float weaponY = isoPos.y - baseScreenH * m_weaponYFactor;

        if (csz2.x > 0 && csz2.y > 0)
        {
            if (m_spinInPlace)
            {
                // Simulate a disc rotating in 3D by scaling X by |cos(angle)|.
                // This makes the orb look like it is actually spinning in space
                // rather than flipping like a coin would in flat 2D rotation.
                float rad = m_cannonAngle * 3.14159265f / 180.f;
                float scBase = m_cannonSpr.getScale().y;
                float scX = scBase * std::abs(std::cos(rad));
                if (scX < scBase * 0.05f) scX = scBase * 0.05f;
                m_cannonSpr.setScale({ scX, scBase });
                m_cannonSpr.setRotation(sf::degrees(0.f));
                m_cannonSpr.setPosition({ isoPos.x, weaponY });
            }
            else
            {
                // Directional cannon: just rotate the sprite to face the target
                m_cannonSpr.setRotation(sf::degrees(m_cannonAngle));
                m_cannonSpr.setPosition({ isoPos.x, weaponY });
            }

            win.draw(m_cannonSpr);
        }
        else
        {
            // Fallback barrel rectangle when the cannon texture is missing
            sf::RectangleShape barrel({ TILE_W * 0.6f, 5.f });
            barrel.setOrigin({ TILE_W * 0.08f, 2.5f });
            barrel.setFillColor(sf::Color(120, 120, 120));
            barrel.setRotation(sf::degrees(m_cannonAngle));
            barrel.setPosition({ isoPos.x, weaponY });
            win.draw(barrel);
        }

        // Health bar
        const float BW = 38.f, BH = 4.f;
        float ratio = m_health / m_maxHealth;
        float bx = isoPos.x - BW * 0.5f;
        float by = isoPos.y + 16.5f;
        sf::RectangleShape bg({ BW, BH });
        bg.setFillColor(sf::Color(60, 0, 0, 200));
        bg.setPosition({ bx, by });
        win.draw(bg);
        sf::RectangleShape fill({ BW * ratio, BH });
        fill.setFillColor(sf::Color(60, 160, 255));
        fill.setPosition({ bx, by });
        win.draw(fill);

        // Lifetime bar (shows how much time this tower has left before it crumbles)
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
    // Point the cannon toward a world-space position.
    // Not called for spin-in-place towers since their angle must never be overwritten.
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

    // World-space position of the projectile spawn point (tip of the barrel).
    // Clamped to 60% of the barrel length so close enemies are never skipped.
    sf::Vector2f bulletOrigin() const
    {
        sf::Vector2f isoPos = Iso::worldToScreen(m_pos.x, m_pos.y);
        sf::Vector2u csz = m_cannonTex.getSize();
        float cannonScale = (csz.x > 0) ? m_cannonSpr.getScale().x : 0.f;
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

        // Convert the screen-space tip back to world space
        float relX = (tipScreen.x - Iso::OX) / (Iso::TW * 0.5f);
        float relY = (tipScreen.y - Iso::OY) / (Iso::TH * 0.5f);
        float cf = (relX + relY) * 0.5f;
        float rf = (relY - relX) * 0.5f;
        return { cf * TILE_W, rf * TILE_H };
    }

    // Orb towers fire from the exact world-space centre of the tower
    sf::Vector2f centreOrigin() const { return m_pos; }

    // Returns the enemy that has traveled furthest along the path and is within range.
    // Pass groundOnly=true to skip flying enemies.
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
        sf::Vector2f d = p - m_pos;
        return std::sqrt(d.x * d.x + d.y * d.y);
    }

    sf::Vector2f dirTo(sf::Vector2f p) const
    {
        sf::Vector2f d = p - m_pos;
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        return len < 0.001f ? sf::Vector2f{ 1.f, 0.f } : d / len;
    }
};


// Defined here rather than in Enemy.h because Tower must be fully declared first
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
        playAttackSound();
    }
    m_isAttacking = true;
}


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
        m_projTex(projTex) {}

    int getCost() const override { return TCost::Cannon; }
    std::string getName() const override { return "Hellfire Cannon"; }

    void attack(std::vector<Enemy*>& enemies, std::vector<Projectile*>& projs) override
    {
        if (m_fireCD > 0.f) return;

        // Dragons fly above the ground so cannon balls miss them
        Enemy* t = nullptr; float bestP = -1.f;
        for (Enemy* e : enemies)
        {
            if (!e || !e->isAlive()) continue;
            if (dynamic_cast<DragonEnemy*>(e)) continue;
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
            410.f, m_damage, 520.f,
            0.f, 0.f, false, nullptr, true));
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
            280.f, 11.7f, 0.13f, 180.f,
            sf::Color(80, 80, 20),
            0.60f),
        m_projTex(projTex) {}

    int getCost() const override { return TCost::MachineGun; }
    std::string getName() const override { return "Chainfire Turret"; }

    void attack(std::vector<Enemy*>& enemies, std::vector<Projectile*>& projs) override
    {
        if (m_fireCD > 0.f) return;

        // Dragons fly too high for bullets to reach
        Enemy* t = nullptr; float bestP = -1.f;
        for (Enemy* e : enemies)
        {
            if (!e || !e->isAlive()) continue;
            if (dynamic_cast<DragonEnemy*>(e)) continue;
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

        // Tiny random spread keeps rapid fire feeling alive without causing misses
        sf::Vector2f dir = dirTo(t->getPosition());
        float spread = ((rand() % 5) - 2) * 0.005f;
        dir = { dir.x + spread, dir.y + spread * 0.5f };
        float dlen = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        if (dlen > 0.f) dir /= dlen;
        projs.push_back(new Projectile(
            m_projTex, PKind::Bullet,
            bulletOrigin(), dir,
            600.f, m_damage, 320.f,
            0.f, 0.f, false, nullptr, true));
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
        // Orb rotates around its own centre, not a barrel edge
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
        // Range ring gently pulses purple to hint at the slow aura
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
                e->applySlow(0.42f, 2.5f);
                hit = true;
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
            0.80f, 0.72f),
        m_projTex(projTex)
    {
        m_rangeRing.setOutlineColor(sf::Color(100, 180, 255, 65));
    }

    int getCost() const override { return TCost::Sniper; }
    std::string getName() const override { return "Deadeye Tower"; }

    void attack(std::vector<Enemy*>& enemies, std::vector<Projectile*>& projs) override
    {
        if (m_fireCD > 0.f) return;
        Enemy* t = findTarget(enemies, false);
        if (!t) return;
        m_fireCD = m_cooldown;
        if (g_audio) g_audio->playCannonFire();
        aimAt(t->getPosition());
        // Homing keeps the bolt on-target even as the enemy moves mid-flight
        projs.push_back(new Projectile(
            m_projTex, PKind::Sniper,
            bulletOrigin(), dirTo(t->getPosition()),
            1550.f, m_damage, 1400.f,
            0.f, 0.f, true, t, true));
    }
};


class NecromanticAltar : public Tower
{
    sf::Texture& m_projTex;
    bool m_boltSide = false;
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
        // Orb rotates around its own centre, not a barrel edge
        sf::Vector2u csz = cannonTex.getSize();
        if (csz.x > 0)
            m_cannonSpr.setOrigin({ csz.x * 0.5f, csz.y * 0.5f });
    }

    int getCost() const override { return TCost::Summoner; }
    std::string getName() const override { return "Necromantic Altar"; }

    void attack(std::vector<Enemy*>& enemies, std::vector<Projectile*>& projs) override
    {
        if (m_fireCD > 0.f) return;
        Enemy* t = findTarget(enemies, false);
        if (!t) return;
        m_fireCD = m_cooldown;
        if (g_audio) g_audio->playNecromanticAttack();

        // Alternate left and right offsets each shot for a twin-bolt feel
        m_boltSide = !m_boltSide;
        sf::Vector2f dir = dirTo(t->getPosition());
        float side = m_boltSide ? 0.14f : -0.14f;
        sf::Vector2f d = { dir.x + side, dir.y + side * 0.5f };
        float dlen = std::sqrt(d.x * d.x + d.y * d.y);
        if (dlen > 0.f) d /= dlen;
        projs.push_back(new Projectile(
            m_projTex, PKind::Summon,
            centreOrigin(), d,
            280.f, m_damage, 620.f,
            0.f, 0.f, true, t));
    }
};
