#pragma once
#include "Constants.h"
#include <vector>
#include <string>

// One group of enemies inside a wave, e.g. "8 basic skeletons"
struct SpawnGroup
{
    int kind;
    int count;
};

// All data needed to run a single wave
struct WaveData
{
    std::vector<SpawnGroup> groups;
    float       spawnDelay;
    std::string name;
};

class WaveManager
{
private:
    std::vector<WaveData> m_waves;
    std::vector<int>      m_queue;      // flat list of enemy kinds to spawn this wave
    int   m_queuePos;
    int   m_waveIdx;
    float m_spawnTimer;
    bool  m_waveActive;
    bool  m_allDone;

    float m_autoStartTimer;
    bool  m_autoStartPending;

public:
    WaveManager()
        : m_queuePos(0), m_waveIdx(-1),
        m_spawnTimer(0.f), m_waveActive(false), m_allDone(false),
        m_autoStartTimer(0.f), m_autoStartPending(false)
    {
        buildWaves();
    }

    int  currentWave()    const { return m_waveIdx + 1; }
    int  totalWaves()     const { return (int)m_waves.size(); }
    bool isActive()       const { return m_waveActive; }
    bool isAllDone()      const { return m_allDone; }
    bool hasNextWave()    const { return m_waveIdx + 1 < (int)m_waves.size(); }
    bool queueExhausted() const { return m_queuePos >= (int)m_queue.size(); }

    // Seconds until the next wave auto-starts
    float autoStartCountdown() const
    {
        if (!m_autoStartPending) return 0.f;
        float remaining = BETWEEN_WAVE_DELAY - m_autoStartTimer;
        return (remaining > 0.f) ? remaining : 0.f;
    }

    bool autoStartPending() const { return m_autoStartPending; }

    std::string waveName() const
    {
        if (m_waveIdx < 0) return "Prepare for invasion!";
        if (m_allDone)     return "All invasions repelled!";
        return m_waves[m_waveIdx].name;
    }

    void startNextWave()
    {
        if (!hasNextWave()) return;
        ++m_waveIdx;

        // Build a flat spawn queue from the wave's groups
        m_queue.clear();
        for (const SpawnGroup& g : m_waves[m_waveIdx].groups)
            for (int i = 0; i < g.count; ++i)
                m_queue.push_back(g.kind);

        m_queuePos = 0;
        m_spawnTimer = 0.f;
        m_waveActive = true;
        m_autoStartPending = false;
        m_autoStartTimer = 0.f;
    }

    // Called every frame. Returns true and sets outKind when it is time to spawn the next enemy
    bool update(float dt, int& outKind)
    {
        if (m_autoStartPending)
        {
            m_autoStartTimer += dt;
            if (m_autoStartTimer >= BETWEEN_WAVE_DELAY)
                startNextWave();
        }

        if (!m_waveActive || queueExhausted()) return false;

        m_spawnTimer += dt;
        if (m_spawnTimer >= m_waves[m_waveIdx].spawnDelay)
        {
            m_spawnTimer = 0.f;
            outKind = m_queue[m_queuePos++];
            return true;
        }
        return false;
    }

    // Call this when the last enemy of a wave is killed
    void notifyCleared()
    {
        m_waveActive = false;
        if (m_waveIdx + 1 >= (int)m_waves.size())
            m_allDone = true;
        else if (hasNextWave())
        {
            m_autoStartPending = true;
            m_autoStartTimer = 0.f;
        }
    }

    // Kicks off the countdown before the very first wave
    void beginFirstWave()
    {
        if (m_waveIdx < 0)
        {
            m_autoStartPending = true;
            m_autoStartTimer = 0.f;
        }
    }

private:
    void buildWaves()
    {
        m_waves.push_back({ {
            {EKind::Basic, 10}
        }, 1.5f, "Invasion I: Skeleton March" });

        m_waves.push_back({ {
            {EKind::Basic, 8},
            {EKind::Fast,  6}
        }, 1.2f, "Invasion II: Wraith Storm" });

        m_waves.push_back({ {
            {EKind::Basic, 7},
            {EKind::Fast,  5},
            {EKind::Tank,  3}
        }, 1.0f, "Invasion III: Iron Tide" });

        m_waves.push_back({ {
            {EKind::Basic,  5},
            {EKind::Fast,   8},
            {EKind::Tank,   5},
            {EKind::Flying, 8},
            {EKind::Custom, 6}
        }, 0.85f, "Invasion IV: Aerial Onslaught" });

        m_waves.push_back({ {
            {EKind::Basic,  12},
            {EKind::Flying, 10},
            {EKind::Tank,    8},
            {EKind::Fast,   11},
            {EKind::Custom,  7},
            {EKind::Boss,    3}
        }, 0.55f, "Invasion V: INFERNAL OVERLORD" });
    }
};
