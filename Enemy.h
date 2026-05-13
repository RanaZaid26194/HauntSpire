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

// ============================================================
//  Facing direction used for texture / transform selection.
//
//  Isometric mapping (world - screen):
//    World +X (east)  - screen right+down  - FaceDir::Right
//    World -X (west)  - screen left+up     - FaceDir::Left
//    World +Y (south) - screen left+down   - FaceDir::Down
//    World -Y (north) - screen right+up    - FaceDir::Up
// ============================================================
enum class FaceDir { Right, Left, Up, Down };

// ============================================================
//  DirSheet - up to 3 walk textures (right / up / down).
//  Left is always the horizontal mirror of Right.
//  For enemies that have ONLY Right (e.g. Tank, Custom),
//  up/down movement is handled by rotating the sprite.
// ============================================================
struct DirSheet
{
    sf::Texture* right = nullptr;
    sf::Texture* up = nullptr;
    sf::Texture* down = nullptr;
};

// ============================================================
//  Enemy  -  base class
// ============================================================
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

    // Extra sprite rotation (degrees) for enemies that lack up/down sheets
    // and must rotate their right-facing sprite instead (e.g. Tank, Custom).
    float m_spriteRotation = 0.f;
    bool  m_usesRotation = false;   // true = this enemy type uses rotation for ALL directions
    bool  m_atkUsesRotation = false; // true = rotate the attack sprite toward the target tower
    // (used for enemies with only a right-facing attack sheet)

// -- Per-type rotation fine-tuning -------------------------
// These offsets are ADDED on top of the base direction rotation.
// Positive = clockwise. Set in subclass constructor via setRotationOffsets().
// Walk offsets: applied when moving. Attack offset: applied when attacking.
    float m_rotOffRight = 0.f;   // extra degrees when facing Right (walk)
    float m_rotOffLeft = 0.f;   // extra degrees when facing Left  (walk)
    float m_rotOffUp = 0.f;   // extra degrees when facing Up    (walk)
    float m_rotOffDown = 0.f;   // extra degrees when facing Down  (walk)
    float m_rotOffAtk = 0.f;   // extra degrees for attack sheet (all dirs)

    const std::vector<sf::Vector2f>& m_path;
    int   m_pathIdx;
    float m_drawScale;

    Tower* m_engagedTower = nullptr;
    float  m_attackCooldown = 0.f;
    float  m_attackRate = 1.0f;
    float  m_attackDamage = 8.f;
    bool   m_isAttacking = false;

    const std::vector<Enemy*>* m_allEnemies = nullptr;

    // -- Helpers ----------------------------------------------

    // Best walk texture for a facing direction.
    //
    // Iso screen-space semantics (with 2:1 diamond ratio):
    //   Right = moving screen-right+down (toward camera) - pair with "down" sheet
    //   Left  = moving screen-left+up   (away from camera) - pair with "up" sheet
    //   Up    = moving diagonally screen-up-right (NW in world)
    //   Down  = moving diagonally screen-down-left (SE in world)
    //
    // When only up/down sheets exist (right=nullptr):
    //   Right uses the DOWN sheet  (character faces camera — matches "toward viewer" art)
    //   Left  uses the UP   sheet  (character faces away — matches "away from viewer" art)
    sf::Texture* walkTexForDir(FaceDir dir) const
    {
        switch (dir)
        {
        case FaceDir::Right:
            if (m_walkSheets.right) return m_walkSheets.right;
            if (m_walkSheets.up)    return m_walkSheets.up;     // toward-camera fallback
            return m_walkSheets.down;

        case FaceDir::Left:
            // Prefer dedicated up sheet (back-facing, h-flipped = walking away left)
            // Fall back to right sheet h-flipped only if up is unavailable (e.g. FastEnemy)
            if (m_walkSheets.up)    return m_walkSheets.up;    // back-facing, will be h-flipped
            if (m_walkSheets.right) return m_walkSheets.right; // h-flipped fallback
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

    // Does this direction need a horizontal flip?
    // Always flip for Left — whether showing the dedicated right sheet OR a up/down fallback.
    // For usesRotation enemies, flipping is handled in applyFacing() via scale, not here.
    bool needsHFlip() const
    {
        if (m_usesRotation) return false;
        return (m_faceDir == FaceDir::Left);
    }

    // Rotation angle for usesRotation enemies (base + per-type offset).
    // Base: Right=0, Left=0 (h-flip via negative X scale), Up=-90, Down=+90.
    // The per-direction offsets (m_rotOff*) are added on top.
    float rotationForDir(FaceDir dir) const
    {
        float base = 0.f, off = 0.f;
        switch (dir)
        {
        case FaceDir::Right: base = 90.f;   off = m_usingAtkTex ? m_rotOffAtk : m_rotOffRight; break;
        case FaceDir::Left:  base = 90.f;   off = m_usingAtkTex ? m_rotOffAtk : m_rotOffLeft;  break;  // h-flip applied via negative X scale in applyFacing
        case FaceDir::Up:    base = -90.f;  off = m_usingAtkTex ? m_rotOffAtk : m_rotOffUp;    break;
        case FaceDir::Down:  base = 90.f;   off = m_usingAtkTex ? m_rotOffAtk : m_rotOffDown;  break;
        }
        return base + off;
    }

    // Apply scale + rotation/flip to the sprite based on current facing.
    void applyFacing()
    {
        float sx = m_drawScale;
        float sy = m_drawScale;

        // Determine whether to use pure rotation for this facing update.
        // m_usesRotation  - always rotate (Tank, Custom).
        // m_atkUsesRotation - rotate ONLY while showing the attack texture
        //                     (Dragon, Basic, Boss — single right-facing atkTex).
        bool useRotation = m_usesRotation || (m_atkUsesRotation && m_usingAtkTex);

        if (useRotation)
        {
            // For Left-facing, use a horizontal flip (negative X scale) at 0° rotation.
            // Using 180° rotation instead would flip BOTH axes (upside-down), which is wrong.
            // All other directions use positive scale + the appropriate rotation angle.
            if (m_faceDir == FaceDir::Left)
            {
                m_spriteRotation = rotationForDir(m_faceDir);   // 0° + any user offset
                m_sprite.setRotation(sf::degrees(m_spriteRotation));
                m_sprite.setScale({ -sx, sy });  // h-flip only, no vertical flip
            }
            else
            {
                m_spriteRotation = rotationForDir(m_faceDir);
                m_sprite.setRotation(sf::degrees(m_spriteRotation));
                m_sprite.setScale({ sx, sy });   // always positive for Right / Up / Down
            }
        }
        else
        {
            // Sheet-based enemies (Skeleton, Dragon, Boss) during walk:
            // flip horizontally for Left direction; no rotation.
            if (needsHFlip()) sx = -m_drawScale;
            m_sprite.setScale({ sx, sy });
            m_sprite.setRotation(sf::degrees(0.f));
        }
    }

    // Switch the bound texture when direction or mode changes.
    void syncTexture()
    {
        sf::Texture* wantTex = m_usingAtkTex ? m_atkTex
            : walkTexForDir(m_faceDir);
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

    // -- classifyDir — tunable direction table ----------------
    //
    // This is the ONLY place that maps movement direction - sprite sheet.
    // If a direction shows the wrong animation, change its DIR_x constant.
    //
    // How the 8 directions look on screen in a 2:1 iso grid:
    //   E  (+col)      - screen right+down
    //   W  (-col)      - screen left+up
    //   S  (+row)      - screen left+down
    //   N  (-row)      - screen right+up
    //   SE (+col +row) - screen bottom-left diagonal
    //   NW (-col -row) - screen top-right diagonal
    //   NE (+col -row) - screen right diagonal
    //   SW (-col +row) - screen left diagonal
    //
    // FaceDir and which sheet each uses:
    //   Right - DirSheet.right (or .down fallback for Skeleton/Boss)  — no flip
    //   Left  - DirSheet.right h-flipped (or .up fallback)            — always flipped
    //   Up    - DirSheet.up
    //   Down  - DirSheet.down
    //
    // -- TUNE THESE TO FIX WRONG ANIMATIONS ------------------
    // Change any FaceDir value below and recompile — nothing else to touch.
    static constexpr FaceDir DIR_E = FaceDir::Right;  // east  (+col)  - screen right+down
    static constexpr FaceDir DIR_W = FaceDir::Left;   // west  (-col)  - screen left+up
    static constexpr FaceDir DIR_S = FaceDir::Down;   // south (+row)  - screen left+down
    static constexpr FaceDir DIR_N = FaceDir::Up;     // north (-row)  - screen right+up
    static constexpr FaceDir DIR_SE = FaceDir::Down;   // southeast diagonal
    static constexpr FaceDir DIR_NW = FaceDir::Up;     // northwest diagonal
    static constexpr FaceDir DIR_NE = FaceDir::Right;  // northeast diagonal
    static constexpr FaceDir DIR_SW = FaceDir::Left;   // southwest diagonal

    FaceDir classifyDir(sf::Vector2f worldDir) const
    {
        float wx = worldDir.x;   // positive = east (+col)
        float wy = worldDir.y;   // positive = south (+row)

        // Use a threshold to distinguish cardinal from diagonal movement.
        // 0.38 - sin(22.5°): both components above this = diagonal octant.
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

        // Fallback for zero-length or exactly-threshold directions
        sf::Vector2f sd = Iso::worldDirToScreen(worldDir);
        return (std::abs(sd.x) >= std::abs(sd.y))
            ? (sd.x >= 0.f ? FaceDir::Right : FaceDir::Left)
            : (sd.y >= 0.f ? FaceDir::Down : FaceDir::Up);
    }

public:
    // usesRotation = true for enemies with only a right-facing sheet
    //                that need sprite rotation for up/down movement.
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

        // Random animation phase so batch-spawned enemies don't sync up
        m_animCol = rand() % SHEET_COLS;
        m_animRow = rand() % SHEET_ROWS;
        m_animTimer = (rand() % 100) / 100.f * m_animSpeed;

        m_sprite.setOrigin({ m_frameW * 0.5f, m_frameH * 0.5f });
        m_sprite.setScale({ m_drawScale, m_drawScale });
        m_sprite.setTextureRect(sf::IntRect({ m_animCol * m_frameW, m_animRow * m_frameH },
            { m_frameW, m_frameH }));

        if (!path.empty()) m_pos = path[0];
        m_sprite.setPosition(m_pos);

        // Pre-classify the initial facing direction from the first path segment,
        // then null out m_activeTex so tickAnim() forces a syncTexture() on the
        // very first frame.  Without this, enemies that travel in a straight line
        // never trigger syncTexture() (it only fires on direction change), so they
        // show whatever arbitrary texture the constructor happened to pick.
        if (path.size() >= 2)
        {
            sf::Vector2f d = path[1] - path[0];
            float len = std::sqrt(d.x * d.x + d.y * d.y);
            if (len > 0.f) m_faceDir = classifyDir(d / len);
        }
        m_lastLoadedDir = m_faceDir;   // suppress spurious dirChanged trigger
        m_activeTex = nullptr;          // force syncTexture() on first tickAnim()
    }

    virtual ~Enemy() = default;
    virtual void move(float dt) = 0;

    // -- Audio hook - overridden per enemy type -----------------
    // Called inside attackTower() the moment a hit lands.
    virtual void playAttackSound() {}

    // -- Rotation fine-tuning (usesRotation enemies only) ------
    // Call from a subclass constructor AFTER the base Enemy() ctor runs.
    // Angles in degrees, positive = clockwise.
    //   right  - offset when moving/facing right
    //   left   - offset when moving/facing left (walk; attack never flips)
    //   up     - offset on top of the base -90° up rotation
    //   down   - offset on top of the base +90° down rotation
    //   atk    - offset applied to ALL directions during attack animation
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
    bool         reachedEnd()  const { return m_reachedEnd; }
    int          getReward()   const { return m_reward; }
    float        getHp()       const { return m_hp; }
    float        getMaxHp()    const { return m_maxHp; }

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
            m_activeTex = nullptr;   // force syncTexture to reload correct walk sheet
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

        // Flying enemies always move — they attack towers while in flight.
        // Ground enemies stop to attack when engaged with a tower.
        if (m_engagedTower && !isFlying())
            attackTower(dt);
        else
        {
            move(dt);
            // If flying and engaged, still deal damage on cooldown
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
        if (m_slowTimer > 0.f)  tint = sf::Color(140, 170, 255);
        if (m_isAttacking)      tint = sf::Color(255, 160, 80);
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
    // -- followPath -- constant speed, updates directional sprite --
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

        // Separation steering — only slows, never changes direction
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
                float        oDist = std::sqrt(od.x * od.x + od.y * od.y);
                if (oDist > 0.01f && oDist < SEP_DIST)
                {
                    float overlap = 1.f - (oDist / SEP_DIST);
                    float s = 1.f - overlap * 0.9f;
                    if (s < speedScale) speedScale = s;
                }
            }
            if (speedScale < 0.10f) speedScale = 0.10f;
        }

        // Always move at m_speed — direction never affects scalar speed
        m_pos += dir * m_speed * speedScale * dt;

        // Update facing + sprite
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

    void tickAnim(float dt)
    {
        // -- Handle attack/walk sheet swap ---------------------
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

        // -- Advance animation frame ---------------------------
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

// --------------------------------------------------------------
//  Concrete enemy types
//
//  HOW TO TUNE SPRITE ORIENTATION (degrees, positive = clockwise):
//
//  For NON-rotation enemies (BasicEnemy, FastEnemy, DragonEnemy, BossEnemy):
//    These use separate up/down/right sprite sheets, so per-direction rotation
//    is not applicable — the correct sheet is simply selected and optionally
//    h-flipped.  No degree tweaking is available for these types.
//
//  For ROTATION enemies (TankEnemy, CustomEnemy):
//    setRotationOffsets(right, left, up, down) adds extra degrees ON TOP of:
//      Right -   0°  base
//      Left  -   0°  base  (sprite is also h-flipped during walk)
//      Up    - -90°  base
//      Down  - +90°  base
//    Example: setRotationOffsets(0, 0, 10, -5)
//      Up becomes -90+10 = -80°, Down becomes +90-5 = +85°
// --------------------------------------------------------------

// BasicEnemy ("Skeleton")
//   Sheets: normal_movement_down, normal_movement_up, normal_attack
//   Uses separate sheets per direction — no degree tweaking available.
class BasicEnemy : public Enemy
{
public:
    BasicEnemy(sf::Texture& movDown, sf::Texture& movUp, sf::Texture& atk,
        const std::vector<sf::Vector2f>& path)
        : Enemy({ &movDown, &movUp, &movDown },  // right=front, up=back(Left uses h-flip), down=front
            path, 84.f, 110.f, 10,    // HP +5% (80-84)
            0.32f, 0.10f,
            8.f, 1.0f, & atk,
            /*usesRotation=*/false)
    {
        m_atkUsesRotation = true; // attack sheet is right-facing only — rotate toward target
    }

    void        move(float dt) override { followPath(dt); }
    std::string getName()  const override { return "Skeleton"; }
    void        playAttackSound() override { if (g_audio) g_audio->playNormalAttack(); }
};

// FastEnemy ("Wraith")
//   Sheet: fast_attack only (single sheet, right-facing, h-flipped for left)
//   Uses separate sheets per direction — no degree tweaking available.
class FastEnemy : public Enemy
{
public:
    FastEnemy(sf::Texture& sheet, const std::vector<sf::Vector2f>& path)
        : Enemy({ &sheet, nullptr, nullptr },
            path, 38.5f, 230.f, 15,   // HP +10% (35-38.5)
            0.29f, 0.07f,
            5.f, 1.5f,
            /*atkTex=*/nullptr,
            /*usesRotation=*/false) {}

    void        move(float dt) override { followPath(dt); }
    std::string getName()  const override { return "Wraith"; }
};

// TankEnemy ("Golem")
//   Sheets: tank_movement_right, tank_attack
//   Only has a right-facing sheet — sprite is ROTATED for all directions.
//
//  -----------------------------------------------------------
//  -  TANK ORIENTATION TWEAKS  (degrees, + = clockwise)     -
//  -  Base angles: Right=0°  Left=0°(+flip)  Up=-90°  Down=+90° -
//  -                                                         -
//  -  setRotationOffsets( right,  left,   up,  down )        -
//  -                       0.f,   0.f,   0.f,  0.f           - - edit these four values
//  -----------------------------------------------------------
class TankEnemy : public Enemy
{
public:
    TankEnemy(sf::Texture& movRight, sf::Texture& atk,
        const std::vector<sf::Vector2f>& path)
        : Enemy({ &movRight, nullptr, nullptr },
            path, 450.f, 56.f, 30,
            0.40f, 0.14f,
            18.f, 0.7f, & atk,
            /*usesRotation=*/true)
    {
        // -- TANK: edit the four numbers below to tweak orientation --
        setRotationOffsets(
            /*right=*/  0.f,   // added to base  0° (facing right)
            /*left=*/   0.f,   // added to base  0° (facing left, also h-flipped)
            /*up=*/     0.f,   // added to base -90° (facing up)
            /*down=*/   0.f    // added to base +90° (facing down)
        );
    }

    void        move(float dt) override { followPath(dt); }
    std::string getName()  const override { return "Golem"; }
    void        playAttackSound() override { if (g_audio) g_audio->playTankAttack(); }
};

// DragonEnemy
//   Sheets: fly_glide_right, fly_glide_up, fly_glide_down, fly_attack_right
//   Uses separate sheets per direction — no degree tweaking available.
class DragonEnemy : public Enemy
{
    sf::Vector2f m_exitPt;
public:
    DragonEnemy(sf::Texture& glideRight, sf::Texture& glideUp, sf::Texture& glideDown,
        sf::Texture& atkRight,
        const std::vector<sf::Vector2f>& path,
        sf::Vector2f exitPt)
        : Enemy({ &glideRight, &glideUp, &glideDown },
            path, 237.5f, 160.f, 40,  // HP -5% (250-237.5)
            0.38f, 0.09f,
            20.f, 0.8f, & atkRight,
            /*usesRotation=*/false),
        m_exitPt(exitPt)
    {
        m_atkUsesRotation = true; // attack sheet is right-facing only — rotate toward target
    }

    bool isFlying()       const override { return false; }
    std::string getName() const override { return "Dragon"; }
    void playAttackSound() override { if (g_audio) g_audio->playDragonAttack(); }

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

// BossEnemy ("InfernalOverlord")
//   Sheets: boss_movement_up, boss_movement_down, boss_attack_right
//   Uses separate sheets per direction — no degree tweaking available.
class BossEnemy : public Enemy
{
private:
    bool m_hasSplit = false;
public:
    BossEnemy(sf::Texture& movUp, sf::Texture& movDown, sf::Texture& atkRight,
        const std::vector<sf::Vector2f>& path)
        : Enemy({ &movDown, &movUp, &movDown },  // right=front, up=back(Left uses h-flip), down=front
            path, 800.f, 44.f, 60,
            0.47f, 0.15f,
            30.f, 0.5f, & atkRight,
            /*usesRotation=*/false)
    {
        m_atkUsesRotation = true; // attack sheet is right-facing only — rotate toward target
    }

    bool shouldSplit()      const { return !m_alive && !m_hasSplit && !m_reachedEnd; }
    void markSplit() { m_hasSplit = true; }
    sf::Vector2f splitPos() const { return m_pos; }

    void        move(float dt) override { followPath(dt); }
    std::string getName()  const override { return "InfernalOverlord"; }
    void        playAttackSound() override { if (g_audio) g_audio->playBossSound(); }
};

// CustomEnemy ("PlagueSpecter")
//   Sheets: custom_movement (right-facing), custom_attack
//   Only has a right-facing sheet — sprite is ROTATED for all directions.
//
//  -----------------------------------------------------------
//  -  CUSTOM ORIENTATION TWEAKS  (degrees, + = clockwise)   -
//  -  Base angles: Right=0°  Left=0°(+flip)  Up=-90°  Down=+90° -
//  -                                                         -
//  -  setRotationOffsets( right,  left,   up,  down )        -
//  -                       0.f,   0.f,   0.f,  0.f           - - edit these four values
//  -----------------------------------------------------------
class CustomEnemy : public Enemy
{
private:
    float m_regenRate;
public:
    CustomEnemy(sf::Texture& movRight, sf::Texture& atk,
        const std::vector<sf::Vector2f>& path)
        : Enemy({ &movRight, nullptr, nullptr },
            path, 126.f, 140.f, 25,   // HP +5% (120-126)
            0.32f, 0.09f,
            7.f, 1.0f, & atk,
            /*usesRotation=*/true),
        m_regenRate(4.f)
    {
        // -- CUSTOM: edit the four numbers below to tweak orientation --
        setRotationOffsets(
            /*right=*/  0.f,   // added to base  0° (facing right)
            /*left=*/   0.f,   // added to base  0° (facing left, also h-flipped)
            /*up=*/     0.f,   // added to base -90° (facing up)
            /*down=*/   0.f    // added to base +90° (facing down)
        );
    }

    void applySlow(float, float) {}   // immune to slow

    void move(float dt) override
    {
        followPath(dt);
        float newHp = m_hp + m_regenRate * dt;
        m_hp = (newHp < m_maxHp) ? newHp : m_maxHp;
    }

    std::string getName() const override { return "PlagueSpecter"; }
    void        playAttackSound() override { if (g_audio) g_audio->playNormalAttack(); }
};