#pragma once
#include "Entity.h"
#include "Constants.h"
#include "IsoHelper.h"
#include "AudioManager.h"
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>

class Tower;

// Which direction the enemy is currently facing on screen.
// This controls which sprite sheet gets shown.
enum class FaceDir { Right, Left, Up, Down };

// Holds up to three walk textures for an enemy.
// Left direction is always the Right sheet flipped horizontally.
// Enemies with only a Right sheet (Tank, Custom) rotate instead of swapping sheets.
struct DirSheet
{
    sf::Texture* right = nullptr;
    sf::Texture* up = nullptr;
    sf::Texture* down = nullptr;
};

class Enemy : public Entity
{
protected:
    DirSheet     m_walkSheets;
    sf::Texture* m_atkTex = nullptr;

    sf::Sprite   m_sprite;
    sf::Vector2f m_pos;

    float m_hp, m_maxHp;
    float m_speed, m_baseSpeed;
    int   m_reward;
    bool  m_alive;
    bool  m_reachedEnd;

    float m_slowTimer;
    float m_slowFactor;

    int   m_frameW, m_frameH;
    int   m_animCol, m_animRow;
    float m_animTimer, m_animSpeed;

    int   m_atkFrameW = 0, m_atkFrameH = 0;

    sf::Texture* m_activeTex = nullptr;
    bool         m_usingAtkTex = false;

    FaceDir m_faceDir = FaceDir::Right;
    FaceDir m_lastLoadedDir = FaceDir::Right;

    // Rotation used for enemies that only have a right-facing sheet (Tank, Custom).
    float m_spriteRotation = 0.f;
    bool  m_usesRotation = false;
    bool  m_atkUsesRotation = false;

    // Fine-tune offsets added on top of the base rotation per direction.
    // Call setRotationOffsets() from a subclass constructor to adjust.
    float m_rotOffRight = 0.f;
    float m_rotOffLeft = 0.f;
    float m_rotOffUp = 0.f;
    float m_rotOffDown = 0.f;
    float m_rotOffAtk = 0.f;

    const std::vector<sf::Vector2f>& m_path;
    int   m_pathIdx;
    float m_drawScale;

    Tower* m_engagedTower = nullptr;
    float  m_attackCooldown = 0.f;
    float  m_attackRate = 1.0f;
    float  m_attackDamage = 8.f;
    bool   m_isAttacking = false;

    const std::vector<Enemy*>* m_allEnemies = nullptr;

    // Pick the best walk texture for a given facing direction.
    sf::Texture* walkTexForDir(FaceDir dir) const
    {
        switch (dir)
        {
        case FaceDir::Right:
            if (m_walkSheets.right) return m_walkSheets.right;
            if (m_walkSheets.up)    return m_walkSheets.up;
            return m_walkSheets.down;

        case FaceDir::Left:
            if (m_walkSheets.up)    return m_walkSheets.up;
            if (m_walkSheets.right) return m_walkSheets.right;
            return m_walkSheets.down;

        case FaceDir::Up:
            if (m_walkSheets.up)    return m_walkSheets.up;
            return m_walkSheets.right ? m_walkSheets.right : m_walkSheets.down;

        case FaceDir::Down:
            if (m_walkSheets.down)  return m_walkSheets.down;
            return m_walkSheets.right ? m_walkSheets.right : m_walkSheets.up;
        }
        return m_walkSheets.right ? m_walkSheets.right
            : m_walkSheets.up ? m_walkSheets.up
            : m_walkSheets.down;
    }

    // Whether the current direction needs a horizontal flip.
    bool needsHFlip() const
    {
        if (m_usesRotation) return false;
        return (m_faceDir == FaceDir::Left);
    }

    // Base rotation angle for a given direction, plus any per-type offset.
    float rotationForDir(FaceDir dir) const
    {
        float base = 0.f, off = 0.f;
        switch (dir)
        {
        case FaceDir::Right: base = 90.f;  off = m_usingAtkTex ? m_rotOffAtk : m_rotOffRight; break;
        case FaceDir::Left:  base = 90.f;  off = m_usingAtkTex ? m_rotOffAtk : m_rotOffLeft;  break;
        case FaceDir::Up:    base = -90.f; off = m_usingAtkTex ? m_rotOffAtk : m_rotOffUp;    break;
        case FaceDir::Down:  base = 90.f;  off = m_usingAtkTex ? m_rotOffAtk : m_rotOffDown;  break;
        }
        return base + off;
    }

    // Apply the correct scale and rotation to the sprite for the current facing direction.
    void applyFacing()
    {
        float sx = m_drawScale;
        float sy = m_drawScale;

        bool useRotation = m_usesRotation || (m_atkUsesRotation && m_usingAtkTex);

        if (useRotation)
        {
            if (m_faceDir == FaceDir::Left)
            {
                m_spriteRotation = rotationForDir(m_faceDir);
                m_sprite.setRotation(sf::degrees(m_spriteRotation));
                m_sprite.setScale({ -sx, sy });
            }
            else
            {
                m_spriteRotation = rotationForDir(m_faceDir);
                m_sprite.setRotation(sf::degrees(m_spriteRotation));
                m_sprite.setScale({ sx, sy });
            }
        }
        else
        {
            if (needsHFlip()) sx = -m_drawScale;
            m_sprite.setScale({ sx, sy });
            m_sprite.setRotation(sf::degrees(0.f));
        }
    }

    // Swap the active texture when the direction or animation mode changes.
    void syncTexture()
    {
        sf::Texture* wantTex = m_usingAtkTex ? m_atkTex : walkTexForDir(m_faceDir);
        if (!wantTex) return;

        bool texChanged = (wantTex != m_activeTex);
        bool dirChanged = (!m_usingAtkTex && m_faceDir != m_lastLoadedDir);

        if (texChanged || dirChanged)
        {
            m_sprite.setTexture(*wantTex, true);
            m_activeTex = wantTex;
            m_lastLoadedDir = m_faceDir;

            sf::Vector2u sz = wantTex->getSize();
            m_frameW = (int)sz.x / SHEET_COLS;
            m_frameH = (int)sz.y / SHEET_ROWS;

            m_sprite.setOrigin({ m_frameW * 0.5f, m_frameH * 0.5f });
            m_animCol = 0;
            m_animRow = 0;
            m_animTimer = 0.f;
            m_sprite.setTextureRect(sf::IntRect({ 0, 0 }, { m_frameW, m_frameH }));
        }
        applyFacing();
    }

    // Direction constants mapping world movement to sprite facing.
    // Change any value here if an enemy shows the wrong animation for a direction.
    static constexpr FaceDir DIR_E = FaceDir::Right;
    static constexpr FaceDir DIR_W = FaceDir::Left;
    static constexpr FaceDir DIR_S = FaceDir::Down;
    static constexpr FaceDir DIR_N = FaceDir::Up;
    static constexpr FaceDir DIR_SE = FaceDir::Down;
    static constexpr FaceDir DIR_NW = FaceDir::Up;
    static constexpr FaceDir DIR_NE = FaceDir::Right;
    static constexpr FaceDir DIR_SW = FaceDir::Left;

    // Convert a world-space movement direction into a FaceDir.
    FaceDir classifyDir(sf::Vector2f worldDir) const
    {
        float wx = worldDir.x;
        float wy = worldDir.y;

        const float DIAG = 0.38f;
        bool goingE = wx > DIAG;
        bool goingW = wx < -DIAG;
        bool goingS = wy > DIAG;
        bool goingN = wy < -DIAG;

        if (goingE && goingS) return DIR_SE;
        if (goingW && goingN) return DIR_NW;
        if (goingE && goingN) return DIR_NE;
        if (goingW && goingS) return DIR_SW;
        if (goingE)           return DIR_E;
        if (goingW)           return DIR_W;
        if (goingS)           return DIR_S;
        if (goingN)           return DIR_N;

        sf::Vector2f sd = Iso::worldDirToScreen(worldDir);
        return (std::abs(sd.x) >= std::abs(sd.y))
            ? (sd.x >= 0.f ? FaceDir::Right : FaceDir::Left)
            : (sd.y >= 0.f ? FaceDir::Down : FaceDir::Up);
    }

public:
    Enemy(DirSheet walkSheets,
        const std::vector<sf::Vector2f>& path,
        float hp, float speed, int reward,
        float scale = 0.18f,
        float animSpeed = 0.10f,
        float atkDmg = 8.f,
        float atkRate = 1.0f,
        sf::Texture* atkTex = nullptr,
        bool  usesRotation = false)
        : m_walkSheets(walkSheets),
        m_atkTex(atkTex),
        m_sprite(walkSheets.right ? *walkSheets.right
            : walkSheets.up ? *walkSheets.up
            : *walkSheets.down),
        m_hp(hp), m_maxHp(hp),
        m_speed(speed), m_baseSpeed(speed),
        m_reward(reward), m_alive(true), m_reachedEnd(false),
        m_slowTimer(0.f), m_slowFactor(1.f),
        m_animCol(0), m_animTimer(0.f), m_animSpeed(animSpeed),
        m_path(path), m_pathIdx(0), m_drawScale(scale),
        m_attackDamage(atkDmg), m_attackRate(atkRate),
        m_attackCooldown(0.f),
        m_usesRotation(usesRotation)
    {
        m_activeTex = walkSheets.right ? walkSheets.right
            : walkSheets.up ? walkSheets.up
            : walkSheets.down;

        sf::Vector2u sz = m_activeTex->getSize();
        m_frameW = (int)sz.x / SHEET_COLS;
        m_frameH = (int)sz.y / SHEET_ROWS;

        if (m_atkTex)
        {
            sf::Vector2u asz = m_atkTex->getSize();
            m_atkFrameW = (int)asz.x / SHEET_COLS;
            m_atkFrameH = (int)asz.y / SHEET_ROWS;
        }

        // Randomise the starting animation frame so batch-spawned enemies don't all sync up.
        m_animCol = rand() % SHEET_COLS;
        m_animRow = rand() % SHEET_ROWS;
        m_animTimer = (rand() % 100) / 100.f * m_animSpeed;

        m_sprite.setOrigin({ m_frameW * 0.5f, m_frameH * 0.5f });
        m_sprite.setScale({ m_drawScale, m_drawScale });
        m_sprite.setTextureRect(sf::IntRect({ m_animCol * m_frameW, m_animRow * m_frameH },
            { m_frameW, m_frameH }));

        if (!path.empty()) m_pos = path[0];
        m_sprite.setPosition(m_pos);

        // Pre-classify the initial facing direction from the first path segment.
        // Also null out m_activeTex so the first frame always calls syncTexture().
        if (path.size() >= 2)
        {
            sf::Vector2f d = path[1] - path[0];
            float len = std::sqrt(d.x * d.x + d.y * d.y);
            if (len > 0.f) m_faceDir = classifyDir(d / len);
        }
        m_lastLoadedDir = m_faceDir;
        m_activeTex = nullptr;
    }

    virtual ~Enemy() = default;
    virtual void move(float dt) = 0;

    // Called when the enemy lands a hit on a tower. Override per type to play the right sound.
    virtual void playAttackSound() {}

    // Adjust the rotation offset for each movement direction (rotation enemies only).
    // Angles are in degrees, positive is clockwise.
    void setRotationOffsets(float right, float left, float up, float down, float atk = 0.f)
    {
        m_rotOffRight = right;
        m_rotOffLeft = left;
        m_rotOffUp = up;
        m_rotOffDown = down;
        m_rotOffAtk = atk;
    }

    sf::Vector2f getPosition() const override { return m_pos; }
    bool         isAlive()     const override { return m_alive; }

    void setEnemyList(const std::vector<Enemy*>* list) { m_allEnemies = list; }
    bool  reachedEnd()  const { return m_reachedEnd; }
    int   getReward()   const { return m_reward; }
    float getHp()       const { return m_hp; }
    float getMaxHp()    const { return m_maxHp; }

    float getProgress() const
    {
        return m_path.empty() ? 0.f
            : (float)m_pathIdx / (float)m_path.size();
    }

    bool operator<(const Enemy& o) const { return getProgress() < o.getProgress(); }

    virtual bool isFlying() const { return false; }

    void takeDamage(float dmg)
    {
        if (!m_alive) return;
        m_hp -= dmg;
        if (m_hp <= 0.f) { m_hp = 0.f; m_alive = false; }
    }

    void applySlow(float factor, float duration)
    {
        if (factor < m_slowFactor || duration > m_slowTimer)
        {
            m_slowFactor = factor;
            m_slowTimer = duration;
            m_speed = m_baseSpeed * m_slowFactor;
        }
    }

    void engageTower(Tower* t) { m_engagedTower = t; m_isAttacking = true; }
    void disengageTower()
    {
        m_engagedTower = nullptr;
        if (m_usingAtkTex)
        {
            m_usingAtkTex = false;
            m_activeTex = nullptr;
            syncTexture();
        }
        m_isAttacking = false;
    }
    bool   isEngaged()       const { return m_engagedTower != nullptr; }
    Tower* getEngagedTower() const { return m_engagedTower; }

    void update(float dt) override
    {
        if (!m_alive) return;

        if (m_slowTimer > 0.f)
        {
            m_slowTimer -= dt;
            if (m_slowTimer <= 0.f)
            {
                m_slowTimer = 0.f;
                m_slowFactor = 1.f;
                m_speed = m_baseSpeed;
            }
        }

        if (m_attackCooldown > 0.f)
            m_attackCooldown -= dt;

        // Flying enemies keep moving and damage towers on the fly.
        // Ground enemies stop and attack when they reach a tower.
        if (m_engagedTower && !isFlying())
            attackTower(dt);
        else
        {
            move(dt);
            if (m_engagedTower && isFlying())
                attackTower(dt);
        }

        tickAnim(dt);
    }

    void render(sf::RenderWindow& win) override
    {
        if (!m_alive) return;

        sf::Vector2f isoPos = Iso::worldToScreen(m_pos.x, m_pos.y);

        float footOffset = m_frameH * m_drawScale * 0.10f;
        sf::CircleShape shadow = Iso::shadowEllipse(
            isoPos + sf::Vector2f{ -3.f, footOffset },
            m_frameW * m_drawScale * 0.28f);
        win.draw(shadow);

        sf::Color tint = sf::Color::White;
        if (m_slowTimer > 0.f) tint = sf::Color(140, 170, 255);
        if (m_isAttacking)     tint = sf::Color(255, 160, 80);
        m_sprite.setColor(tint);

        m_sprite.setPosition(isoPos + sf::Vector2f{ 0.f, -Iso::TH * 0.5f });
        win.draw(m_sprite);

        // HP bar
        const float BAR_W = 42.f, BAR_H = 5.f;
        float ratio = m_hp / m_maxHp;
        float bx = isoPos.x - BAR_W * 0.5f;
        float by = isoPos.y - m_frameH * m_drawScale * 0.5f - Iso::TH * 0.5f - 4.f;

        sf::RectangleShape bg({ BAR_W, BAR_H });
        bg.setFillColor(sf::Color(50, 0, 0, 200));
        bg.setPosition({ bx, by });
        win.draw(bg);

        sf::Color barCol = (ratio > 0.5f) ? sf::Color(40, 210, 40)
            : (ratio > 0.25f) ? sf::Color(210, 170, 0)
            : sf::Color(210, 30, 30);
        sf::RectangleShape fill({ BAR_W * ratio, BAR_H });
        fill.setFillColor(barCol);
        fill.setPosition({ bx, by });
        win.draw(fill);
    }

protected:
    // Move toward the next waypoint at constant speed, updating facing as direction changes.
    void followPath(float dt)
    {
        if (m_pathIdx >= (int)m_path.size())
        {
            m_reachedEnd = true;
            m_alive = false;
            return;
        }

        sf::Vector2f target = m_path[m_pathIdx];
        sf::Vector2f delta = target - m_pos;
        float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);

        if (dist < 4.f) { ++m_pathIdx; return; }

        sf::Vector2f dir = delta / dist;

        // Slow down when another enemy is directly ahead to avoid clumping.
        const float SEP_DIST = TILE_W * 0.7f;
        float speedScale = 1.f;
        if (m_allEnemies)
        {
            float myProg = getProgress();
            for (const Enemy* other : *m_allEnemies)
            {
                if (!other || other == this || !other->isAlive()) continue;
                if (other->getProgress() <= myProg) continue;
                sf::Vector2f od = other->m_pos - m_pos;
                float oDist = std::sqrt(od.x * od.x + od.y * od.y);
                if (oDist > 0.01f && oDist < SEP_DIST)
                {
                    float overlap = 1.f - (oDist / SEP_DIST);
                    float s = 1.f - overlap * 0.9f;
                    if (s < speedScale) speedScale = s;
                }
            }
            if (speedScale < 0.10f) speedScale = 0.10f;
        }

        m_pos += dir * m_speed * speedScale * dt;

        FaceDir newDir = classifyDir(dir);
        if (newDir != m_faceDir)
        {
            m_faceDir = newDir;
            if (!m_usingAtkTex)
                syncTexture();
            else
                applyFacing();
        }
    }

    // Rotate the sprite to face a world-space position without moving.
    void faceToward(sf::Vector2f targetPos)
    {
        sf::Vector2f d = targetPos - m_pos;
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        if (len < 0.01f) return;
        FaceDir newDir = classifyDir(d / len);
        if (newDir != m_faceDir)
        {
            m_faceDir = newDir;
            applyFacing();
        }
    }

    // Advance animation frames and swap between walk and attack sheets as needed.
    void tickAnim(float dt)
    {
        if (m_atkTex)
        {
            bool wantAtk = m_isAttacking;
            if (wantAtk && !m_usingAtkTex)
            {
                m_usingAtkTex = true;
                m_sprite.setTexture(*m_atkTex, true);
                m_activeTex = m_atkTex;
                m_frameW = m_atkFrameW;
                m_frameH = m_atkFrameH;
                m_sprite.setOrigin({ m_frameW * 0.5f, m_frameH * 0.5f });
                m_animCol = 0;
                m_animRow = 0;
                m_animTimer = 0.f;
                m_sprite.setTextureRect(sf::IntRect({ 0, 0 }, { m_frameW, m_frameH }));
                applyFacing();
                return;
            }
            else if (!wantAtk && m_usingAtkTex)
            {
                m_usingAtkTex = false;
                m_activeTex = nullptr;
                syncTexture();
                return;
            }
        }

        if (!m_activeTex) syncTexture();

        m_animTimer += dt;
        if (m_animTimer < m_animSpeed) return;
        m_animTimer = 0.f;

        m_animCol++;
        if (m_animCol >= SHEET_COLS)
        {
            m_animCol = 0;
            m_animRow++;
            if (m_animRow >= SHEET_ROWS) m_animRow = 0;
        }

        m_sprite.setTextureRect(sf::IntRect(
            { m_animCol * m_frameW, m_animRow * m_frameH },
            { m_frameW, m_frameH }));
    }

private:
    void attackTower(float dt);
};

// Skeleton: uses separate up, down and attack sheets.
class BasicEnemy : public Enemy
{
public:
    BasicEnemy(sf::Texture& movDown, sf::Texture& movUp, sf::Texture& atk,
        const std::vector<sf::Vector2f>& path)
        : Enemy({ &movDown, &movUp, &movDown },
            path, 84.f, 110.f, 10,
            0.32f, 0.10f,
            8.f, 1.0f, & atk,
            false)
    {
        m_atkUsesRotation = true;
    }

    void        move(float dt) override { followPath(dt); }
    std::string getName()  const override { return "Skeleton"; }
    void        playAttackSound() override { if (g_audio) g_audio->playNormalAttack(); }
};

// Wraith: single sheet for both walk and attack, h-flipped for left direction.
class FastEnemy : public Enemy
{
public:
    FastEnemy(sf::Texture& sheet, const std::vector<sf::Vector2f>& path)
        : Enemy({ &sheet, nullptr, nullptr },
            path, 38.5f, 230.f, 15,
            0.29f, 0.07f,
            5.f, 1.5f,
            nullptr,
            false) {}

    void        move(float dt) override { followPath(dt); }
    std::string getName()  const override { return "Wraith"; }
};

// Golem: right-facing sheet only, sprite is rotated for all other directions.
// Adjust setRotationOffsets() to fine-tune orientation if the sprite looks off.
class TankEnemy : public Enemy
{
public:
    TankEnemy(sf::Texture& movRight, sf::Texture& atk,
        const std::vector<sf::Vector2f>& path)
        : Enemy({ &movRight, nullptr, nullptr },
            path, 450.f, 56.f, 30,
            0.40f, 0.14f,
            18.f, 0.7f, & atk,
            true)
    {
        setRotationOffsets(0.f, 0.f, 0.f, 0.f);
    }

    void        move(float dt) override { followPath(dt); }
    std::string getName()  const override { return "Golem"; }
    void        playAttackSound() override { if (g_audio) g_audio->playTankAttack(); }
};

// Dragon: uses separate glide sheets for each direction plus a right-facing attack sheet.
// Flies directly to the exit point rather than following waypoints.
class DragonEnemy : public Enemy
{
    sf::Vector2f m_exitPt;
public:
    DragonEnemy(sf::Texture& glideRight, sf::Texture& glideUp, sf::Texture& glideDown,
        sf::Texture& atkRight,
        const std::vector<sf::Vector2f>& path,
        sf::Vector2f exitPt)
        : Enemy({ &glideRight, &glideUp, &glideDown },
            path, 237.5f, 160.f, 40,
            0.38f, 0.09f,
            20.f, 0.8f, & atkRight,
            false),
        m_exitPt(exitPt)
    {
        m_atkUsesRotation = true;
    }

    bool        isFlying()  const override { return false; }
    std::string getName()   const override { return "Dragon"; }
    void        playAttackSound() override { if (g_audio) g_audio->playDragonAttack(); }

    void move(float dt) override
    {
        sf::Vector2f delta = m_exitPt - m_pos;
        float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);

        if (dist < 8.f)
        {
            m_reachedEnd = true;
            m_alive = false;
            return;
        }

        sf::Vector2f dir = delta / dist;
        m_pos += dir * m_speed * dt;

        FaceDir newDir = classifyDir(dir);
        if (newDir != m_faceDir)
        {
            m_faceDir = newDir;
            if (!m_usingAtkTex)
                syncTexture();
            else
                applyFacing();
        }
    }
};

// InfernalOverlord: uses separate up, down and attack sheets.
// On death, splits into smaller enemies (handled by Game).
class BossEnemy : public Enemy
{
private:
    bool m_hasSplit = false;
public:
    BossEnemy(sf::Texture& movUp, sf::Texture& movDown, sf::Texture& atkRight,
        const std::vector<sf::Vector2f>& path)
        : Enemy({ &movDown, &movUp, &movDown },
            path, 800.f, 44.f, 60,
            0.47f, 0.15f,
            30.f, 0.5f, & atkRight,
            false)
    {
        m_atkUsesRotation = true;
    }

    bool         shouldSplit() const { return !m_alive && !m_hasSplit && !m_reachedEnd; }
    void         markSplit() { m_hasSplit = true; }
    sf::Vector2f splitPos()    const { return m_pos; }

    void        move(float dt) override { followPath(dt); }
    std::string getName()  const override { return "InfernalOverlord"; }
    void        playAttackSound() override { if (g_audio) g_audio->playBossSound(); }
};

// PlagueSpecter: right-facing sheet only, rotated for all directions.
// Immune to slow effects and regenerates HP over time.
// Adjust setRotationOffsets() to fine-tune orientation if the sprite looks off.
class CustomEnemy : public Enemy
{
private:
    float m_regenRate;
public:
    CustomEnemy(sf::Texture& movRight, sf::Texture& atk,
        const std::vector<sf::Vector2f>& path)
        : Enemy({ &movRight, nullptr, nullptr },
            path, 126.f, 140.f, 25,
            0.32f, 0.09f,
            7.f, 1.0f, & atk,
            true),
        m_regenRate(4.f)
    {
        setRotationOffsets(0.f, 0.f, 0.f, 0.f);
    }

    void applySlow(float, float) {}

    void move(float dt) override
    {
        followPath(dt);
        float newHp = m_hp + m_regenRate * dt;
        m_hp = (newHp < m_maxHp) ? newHp : m_maxHp;
    }

    std::string getName() const override { return "PlagueSpecter"; }
    void        playAttackSound() override { if (g_audio) g_audio->playNormalAttack(); }
};
