#pragma once
#include "Constants.h"
#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>

class Enemy;

// Each PNG asset faces a particular direction, so we store a base angle per
// type to correct the sprite before applying the travel direction rotation:
//   cannon_ball  : faces left in the PNG, base = 180
//   bullet       : faces left in the PNG, base = 180
//   sniper_bolt  : faces right, base = 0
//   orbs/summon  : symmetric, base = 0 (they spin freely anyway)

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
    bool         m_noSpin;     // true means rotate to face travel direction; false means free spin
    int          m_kind;
    Enemy* m_target;
    float        m_angle;      // accumulated spin angle, used when noSpin is false
    float        m_scale;
    float        m_baseAngle;  // corrects for PNG asset orientation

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
        // Visual scale per projectile type; increase to make sprites larger on screen
        if (m_kind == PKind::Cannon) m_scale = 0.07f;
        else if (m_kind == PKind::Bullet) m_scale = 0.05f;
        else if (m_kind == PKind::Sniper) m_scale = 0.07f;
        else                              m_scale = 0.015f;  // slow orb and summoner bolt

        if (m_kind == PKind::Cannon) m_baseAngle = 180.f;
        else if (m_kind == PKind::Bullet) m_baseAngle = 180.f;
        else                              m_baseAngle = 0.f;

        sf::Vector2u sz = tex.getSize();
        m_sprite.setOrigin({ sz.x * 0.5f, sz.y * 0.5f });
        m_sprite.setScale({ m_scale, m_scale });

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
