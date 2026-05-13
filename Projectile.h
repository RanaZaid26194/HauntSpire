#pragma once
#include "Constants.h"
#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>

class Enemy;

// ============================================================
//  Projectile  –  Fired by towers.
//
//  Each projectile kind has a "base angle" offset that corrects
//  for the direction the asset faces in the PNG:
//    Cannon (skull)   : faces LEFT  in PNG → base = 180°
//    Bullet           : faces LEFT  in PNG → base = 180°
//    Sniper (bolt)    : faces RIGHT in PNG → base =   0°
//    Slow   (orb)     : symmetric          → base =   0°  (spins)
//    Summon           : symmetric          → base =   0°  (spins)
// ============================================================
class Projectile
{
private:
    sf::Texture& m_tex;
    sf::Sprite   m_sprite;

    sf::Vector2f m_pos;
    sf::Vector2f m_dir;
    float        m_speed;
    float        m_damage;
    float        m_slowFactor;
    float        m_slowDuration;
    float        m_range;
    float        m_traveled;
    bool         m_alive;
    bool         m_homing;
    bool         m_noSpin;   // true = lock to travel direction; false = free spin
    int          m_kind;
    Enemy* m_target;
    float        m_angle;       // spin accumulator (noSpin==false only)
    float        m_scale;
    float        m_baseAngle;   // PNG orientation correction (degrees)

public:
    Projectile(sf::Texture& tex, int kind,
        sf::Vector2f pos, sf::Vector2f dir,
        float speed, float damage, float range,
        float slowFactor = 0.f,
        float slowDuration = 0.f,
        bool  homing = false,
        Enemy* target = nullptr,
        bool  noSpin = false)
        : m_tex(tex), m_sprite(tex),
        m_pos(pos), m_dir(dir),
        m_speed(speed), m_damage(damage),
        m_slowFactor(slowFactor), m_slowDuration(slowDuration),
        m_range(range), m_traveled(0.f),
        m_alive(true), m_homing(homing), m_noSpin(noSpin),
        m_kind(kind), m_target(target), m_angle(0.f)
    {
        // ── Scale per projectile type ──────────────────────────
        // Adjust these values to resize bullets in-game.
        // Larger number = bigger sprite on screen.
        if (m_kind == PKind::Cannon) m_scale = 0.07f;   // skull fireball
        else if (m_kind == PKind::Bullet) m_scale = 0.05f;   // machine-gun bullet
        else if (m_kind == PKind::Sniper) m_scale = 0.07f;   // sniper bolt
        //else if (m_kind == PKind::Slow)   m_scale = .07f;    // poison orb
        else                              m_scale = 0.015f;   // summoner bolt //poison orb

        // ── PNG orientation correction ─────────────────────────
        // The base angle rotates the sprite so its nose aligns with 0° (right).
        // cannon_ball.png  : skull faces LEFT  → add 180° so right = forward
        // machine-gun bullet: faces LEFT        → add 180°
        // sniper_bolt.png  : bolt  faces RIGHT  → add 0° (already aligned)
        // slow/summon orbs : symmetric, spin freely → 0°
        if (m_kind == PKind::Cannon) m_baseAngle = 180.f;
        else if (m_kind == PKind::Bullet) m_baseAngle = 180.f;
        else                              m_baseAngle = 0.f;

        sf::Vector2u sz = tex.getSize();
        m_sprite.setOrigin({ sz.x * 0.5f, sz.y * 0.5f });
        m_sprite.setScale({ m_scale, m_scale });

        // Point the sprite at its travel direction right away
        if (m_noSpin)
        {
            float angleDeg = std::atan2(m_dir.y, m_dir.x) * 180.f / 3.14159265f;
            m_sprite.setRotation(sf::degrees(angleDeg + m_baseAngle));
        }

        m_sprite.setPosition(m_pos);
    }

    float        getDamage()       const { return m_damage; }
    float        getSlowFactor()   const { return m_slowFactor; }
    float        getSlowDuration() const { return m_slowDuration; }
    bool         isAlive()         const { return m_alive; }
    bool         isSlowing()       const { return m_slowFactor > 0.f; }
    sf::Vector2f getPosition()     const { return m_pos; }
    void         kill() { m_alive = false; }

    void update(float dt, std::vector<Enemy*>& enemies);
    void render(sf::RenderWindow& win);

    friend class Game;
};