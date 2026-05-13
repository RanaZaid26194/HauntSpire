#pragma once
#include <SFML/Audio.hpp>
#include <string>
#include <iostream>

// Central audio system for all music and sound effects.
//
// BGM (sf::Music, streamed): logo, loading, main_menu, map1/2/3
// SFX (sf::SoundBuffer):     click, click_soft, normal_attack,
//                            dragon_attack, boss_sound, cannon_fire,
//                            lethargic_attack, necromantic_attack, tank_attack
//
// Usage: call loadAll() once at startup, then set g_audio = &m_audio
// so enemy and tower code can trigger sounds without holding a reference.

class AudioManager
{
    sf::Music m_bgm;
    int       m_currentBGM = -1;   // tracks which track is open to avoid reopening it

    sf::SoundBuffer m_bufClick;
    sf::SoundBuffer m_bufClickSoft;
    sf::SoundBuffer m_bufNormalAttack;
    sf::SoundBuffer m_bufDragonAttack;
    sf::SoundBuffer m_bufBossSound;
    sf::SoundBuffer m_bufCannonFire;
    sf::SoundBuffer m_bufLethargicAttack;
    sf::SoundBuffer m_bufNecromanticAttack;
    sf::SoundBuffer m_bufTankAttack;

    sf::Sound* m_sndClick = nullptr;
    sf::Sound* m_sndClickSoft = nullptr;
    sf::Sound* m_sndNormalAttack = nullptr;
    sf::Sound* m_sndDragonAttack = nullptr;
    sf::Sound* m_sndBossSound = nullptr;
    sf::Sound* m_sndCannonFire = nullptr;
    sf::Sound* m_sndLethargicAttack = nullptr;
    sf::Sound* m_sndNecromanticAttack = nullptr;
    sf::Sound* m_sndTankAttack = nullptr;

    float m_bgmVol = 45.f;
    float m_sfxVol = 80.f;
    bool  m_muted = false;

    bool loadBuf(sf::SoundBuffer& buf, const std::string& path)
    {
        if (!buf.loadFromFile(path))
        {
            std::cout << "[AudioManager] Missing SFX: " << path << "\n";
            return false;
        }
        return true;
    }

public:
    bool loadAll()
    {
        bool ok = true;

        ok &= loadBuf(m_bufClick, "assets/audio/click.mp3");
        ok &= loadBuf(m_bufClickSoft, "assets/audio/click_soft.mp3");
        ok &= loadBuf(m_bufNormalAttack, "assets/audio/normal_attack.mp3");
        ok &= loadBuf(m_bufDragonAttack, "assets/audio/dragon_attack.mp3");
        ok &= loadBuf(m_bufBossSound, "assets/audio/boss_sound.mp3");
        ok &= loadBuf(m_bufCannonFire, "assets/audio/cannon_fire.mp3");
        ok &= loadBuf(m_bufLethargicAttack, "assets/audio/lethargic_attack.mp3");
        ok &= loadBuf(m_bufNecromanticAttack, "assets/audio/necromantic_attack.mp3");
        ok &= loadBuf(m_bufTankAttack, "assets/audio/tank_attack.mp3");

        m_sndClick = new sf::Sound(m_bufClick);
        m_sndClickSoft = new sf::Sound(m_bufClickSoft);
        m_sndNormalAttack = new sf::Sound(m_bufNormalAttack);
        m_sndDragonAttack = new sf::Sound(m_bufDragonAttack);
        m_sndBossSound = new sf::Sound(m_bufBossSound);
        m_sndCannonFire = new sf::Sound(m_bufCannonFire);
        m_sndLethargicAttack = new sf::Sound(m_bufLethargicAttack);
        m_sndNecromanticAttack = new sf::Sound(m_bufNecromanticAttack);
        m_sndTankAttack = new sf::Sound(m_bufTankAttack);

        applyVolumes();
        return ok;
    }

    // BGM control

    void playBGM(int tag, const std::string& path, bool loop = true)
    {
        if (m_currentBGM == tag) return;
        m_currentBGM = tag;
        m_bgm.stop();
        if (!m_bgm.openFromFile(path))
        {
            std::cout << "[AudioManager] Missing BGM: " << path << "\n";
            m_currentBGM = -1;
            return;
        }
        m_bgm.setLooping(loop);
        m_bgm.setVolume(m_bgmVol);
        m_bgm.play();
    }

    void playLogoBGM() { playBGM(0, "assets/audio/logo.mp3", false); }
    void playLoadingBGM() { playBGM(1, "assets/audio/loading.mp3", false); }
    void playMenuBGM() { playBGM(2, "assets/audio/main_menu.mp3", true); }
    void playMapBGM(int mapIdx) // mapIdx is 0-based
    {
        playBGM(10 + mapIdx, "assets/audio/map" + std::to_string(mapIdx + 1) + ".mp3");
    }

    void stopBGM() { m_bgm.stop();   m_currentBGM = -1; }
    void pauseBGM() { m_bgm.pause(); }
    void resumeBGM() { m_bgm.play(); }

    // UI sounds
    void playClick() { m_sndClick->play(); }
    void playClickSoft() { m_sndClickSoft->play(); }

    // These are called by Game.h; kept as no-ops because movement.mp3 was removed
    void startMovement() {}
    void stopMovement() {}

    // Enemy attack sounds, called from each enemy subclass
    void playNormalAttack()
    {
        if (m_sndNormalAttack->getStatus() != sf::Sound::Status::Playing)
            m_sndNormalAttack->play();
    }
    void playDragonAttack()
    {
        if (m_sndDragonAttack->getStatus() != sf::Sound::Status::Playing)
            m_sndDragonAttack->play();
    }
    void playBossSound()
    {
        if (m_sndBossSound->getStatus() != sf::Sound::Status::Playing)
            m_sndBossSound->play();
    }
    void playTankAttack()
    {
        if (m_sndTankAttack->getStatus() != sf::Sound::Status::Playing)
            m_sndTankAttack->play();
    }

    // Tower attack sounds, called from Tower.h per tower type
    void playCannonFire()
    {
        if (m_sndCannonFire->getStatus() != sf::Sound::Status::Playing)
            m_sndCannonFire->play();
    }
    void playLethargicAttack()
    {
        if (m_sndLethargicAttack->getStatus() != sf::Sound::Status::Playing)
            m_sndLethargicAttack->play();
    }
    void playNecromanticAttack()
    {
        if (m_sndNecromanticAttack->getStatus() != sf::Sound::Status::Playing)
            m_sndNecromanticAttack->play();
    }

    // Volume control
    void setBGMVolume(float v) { m_bgmVol = v; if (!m_muted) m_bgm.setVolume(v); }
    void setSFXVolume(float v) { m_sfxVol = v; if (!m_muted) applyVolumes(); }

    bool isMuted() const { return m_muted; }

    void toggleMute()
    {
        m_muted = !m_muted;
        m_bgm.setVolume(m_muted ? 0.f : m_bgmVol);
        if (m_muted)
        {
            if (m_sndClick)             m_sndClick->setVolume(0.f);
            if (m_sndClickSoft)         m_sndClickSoft->setVolume(0.f);
            if (m_sndNormalAttack)      m_sndNormalAttack->setVolume(0.f);
            if (m_sndDragonAttack)      m_sndDragonAttack->setVolume(0.f);
            if (m_sndBossSound)         m_sndBossSound->setVolume(0.f);
            if (m_sndCannonFire)        m_sndCannonFire->setVolume(0.f);
            if (m_sndLethargicAttack)   m_sndLethargicAttack->setVolume(0.f);
            if (m_sndNecromanticAttack) m_sndNecromanticAttack->setVolume(0.f);
            if (m_sndTankAttack)        m_sndTankAttack->setVolume(0.f);
        }
        else
        {
            applyVolumes();
        }
    }

    ~AudioManager()
    {
        delete m_sndClick;
        delete m_sndClickSoft;
        delete m_sndNormalAttack;
        delete m_sndDragonAttack;
        delete m_sndBossSound;
        delete m_sndCannonFire;
        delete m_sndLethargicAttack;
        delete m_sndNecromanticAttack;
        delete m_sndTankAttack;
    }

private:
    void applyVolumes()
    {
        m_sndClick->setVolume(m_sfxVol);
        m_sndClickSoft->setVolume(m_sfxVol * 0.70f);
        m_sndNormalAttack->setVolume(m_sfxVol);
        m_sndDragonAttack->setVolume(m_sfxVol);
        m_sndBossSound->setVolume(m_sfxVol * 0.85f);
        m_sndCannonFire->setVolume(m_sfxVol * 0.90f);
        m_sndLethargicAttack->setVolume(m_sfxVol * 0.80f);
        m_sndNecromanticAttack->setVolume(m_sfxVol * 0.80f);
        m_sndTankAttack->setVolume(m_sfxVol * 0.90f);
    }
};

// Global pointer set once in Game's constructor: g_audio = &m_audio
// Enemy and Tower code use this to trigger sounds without holding a direct reference
inline AudioManager* g_audio = nullptr;
