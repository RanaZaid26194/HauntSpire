#include "Projectile.h"
#include "Enemy.h"
#include "IsoHelper.h"
#include <cmath>

void Projectile::update(float dt, std::vector<Enemy*>& enemies)
{
    if (!m_alive) return;

    // If the homing target died mid-flight, stop tracking and reset the
    // distance counter so the projectile flies its full range before expiring
    if (m_homing && m_target)
    {
        bool found = false;
        for (Enemy* e : enemies)
            if (e == m_target) { found = true; break; }

        if (!found || !m_target->isAlive())
        {
            m_traveled = 0.f;
            m_target = nullptr;
        }
    }

    // Gradually steer toward the target each frame
    if (m_homing && m_target)
    {
        sf::Vector2f to = m_target->getPosition() - m_pos;
        float len = std::sqrt(to.x * to.x + to.y * to.y);
        if (len > 0.f)
        {
            sf::Vector2f desired = to / len;
            m_dir = m_dir * 0.82f + desired * 0.18f;
            float dlen = std::sqrt(m_dir.x * m_dir.x + m_dir.y * m_dir.y);
            if (dlen > 0.f) m_dir /= dlen;
        }
    }

    // Move forward and track total distance traveled
    sf::Vector2f step = m_dir * m_speed * dt;
    m_pos += step;
    m_traveled += std::sqrt(step.x * step.x + step.y * step.y);

    // Orbs and summoner bolts spin freely; directional projectiles face their travel direction
    if (!m_noSpin)
    {
        m_angle += 220.f * dt;
        m_sprite.setRotation(sf::degrees(m_angle));
    }
    else
    {
        float angleDeg = std::atan2(m_dir.y, m_dir.x) * 180.f / 3.14159265f;
        m_sprite.setRotation(sf::degrees(angleDeg + m_baseAngle));
    }

    // Sniper bolts move so fast they need a bigger hit radius to avoid passing
    // through enemies between frames
    float hitR;
    if (m_kind == PKind::Sniper)
        hitR = TILE_W * 0.55f;
    else
        hitR = TILE_W * 0.45f;

    for (Enemy* e : enemies)
    {
        if (!e || !e->isAlive()) continue;
        sf::Vector2f diff = e->getPosition() - m_pos;
        float distSq = diff.x * diff.x + diff.y * diff.y;
        if (distSq <= hitR * hitR)
        {
            e->takeDamage(m_damage);
            if (m_slowFactor > 0.f)
                e->applySlow(m_slowFactor, m_slowDuration);
            m_alive = false;
            return;
        }
    }

    if (m_traveled >= m_range) m_alive = false;
}

void Projectile::render(sf::RenderWindow& win)
{
    if (!m_alive) return;
    m_sprite.setPosition(Iso::worldToScreen(m_pos.x, m_pos.y));
    win.draw(m_sprite);
}
