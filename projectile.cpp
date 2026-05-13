#include "Projectile.h"
#include "Enemy.h"
#include "IsoHelper.h"
#include <cmath>

void Projectile::update(float dt, std::vector<Enemy*>& enemies)
{
    if (!m_alive) return;

    // ── Homing steering ──────────────────────────────────────
    if (m_homing && m_target)
    {
        bool found = false;
        for (Enemy* e : enemies)
            if (e == m_target) { found = true; break; }

        if (!found || !m_target->isAlive())
        {
            // Target died mid-flight.  Reset the travel budget so the orb
            // doesn't vanish prematurely — it keeps flying straight toward
            // where the target was until its full range is consumed.
            m_traveled = 0.f;
            m_target = nullptr;
        }
    }

    if (m_homing && m_target)
    {
        sf::Vector2f to = m_target->getPosition() - m_pos;
        float        len = std::sqrt(to.x * to.x + to.y * to.y);
        if (len > 0.f)
        {
            sf::Vector2f desired = to / len;
            m_dir = m_dir * 0.82f + desired * 0.18f;
            float dlen = std::sqrt(m_dir.x * m_dir.x + m_dir.y * m_dir.y);
            if (dlen > 0.f) m_dir /= dlen;
        }
    }

    // ── Move ─────────────────────────────────────────────────
    sf::Vector2f step = m_dir * m_speed * dt;
    m_pos += step;
    m_traveled += std::sqrt(step.x * step.x + step.y * step.y);

    // ── Rotation ─────────────────────────────────────────────
    if (!m_noSpin)
    {
        // ── Projectile spin speed ─────────────────────────────
        // Change 220.f to adjust how fast orb/summon projectiles spin.
        // Search for "/* ORB_SPIN_SPEED */" to find this value.
        m_angle += 220.f * dt;  /* ORB_SPIN_SPEED */
        m_sprite.setRotation(sf::degrees(m_angle));
    }
    else
    {
        float angleDeg = std::atan2(m_dir.y, m_dir.x) * 180.f / 3.14159265f;
        m_sprite.setRotation(sf::degrees(angleDeg + m_baseAngle));
    }

    // ── Hit detection ────────────────────────────────────────
    // Hit radius varies per projectile type:
    //   Sniper bolt travels very fast so needs a larger catch radius
    //   to avoid passing through enemies between frames.
    //   Other types use a standard generous radius.
    // ─────────────────────────────────────────────────────────
    float hitR;
    if (m_kind == PKind::Sniper)
        hitR = TILE_W * 0.55f;   // sniper: large radius, compensates for high speed
    else
        hitR = TILE_W * 0.45f;   // increased from 0.35 — helps catch enemies at close range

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
            m_alive = false;  // projectile consumed on first hit
            return;
        }
    }

    // Expire when max range is reached
    if (m_traveled >= m_range) m_alive = false;
}

void Projectile::render(sf::RenderWindow& win)
{
    if (!m_alive) return;
    m_sprite.setPosition(Iso::worldToScreen(m_pos.x, m_pos.y));
    win.draw(m_sprite);
}