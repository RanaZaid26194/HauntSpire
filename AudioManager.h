#pragma once
#include <SFML/Audio.hpp>
#include <string>
#include <iostream>

// ============================================================
//  AudioManager  -  Central audio system for all music & SFX.
//
//  BGM  (sf::Music, streamed)  : logo, loading, main_menu, map1/2/3
//  SFX  (sf::SoundBuffer)      : click, click_soft,
//                                normal_attack, dragon_attack,
//                                boss_sound, cannon_fire,
//                                lethargic_attack, necromantic_attack,
//                                tank_attack
//
//  Usage:
//    1. Call loadAll() once at startup.
//    2. Set the global  g_audio = &m_audio  in Game's constructor.
//    3. Call play*() helpers anywhere via g_audio->.
// ============================================================

class AudioManager
{
    // -- BGM (streamed, only one plays at a time) --------------
    sf::Music m_bgm;
    int       m_currentBGM = -1;   // prevents re-opening same track

    // -- SFX buffers -------------------------------------------
    sf::SoundBuffer m_bufClick;
    sf::SoundBuffer m_bufClickSoft;
    sf::SoundBuffer m_bufNormalAttack;
    sf::SoundBuffer m_bufDragonAttack;
    sf::SoundBuffer m_bufBossSound;
    sf::SoundBuffer m_bufCannonFire;
    sf::SoundBuffer m_bufLethargicAttack;
    sf::SoundBuffer m_bufNecromanticAttack;
    sf::SoundBuffer m_bufTankAttack;

    // -- SFX sound instances -----------------------------------
    sf::Sound* m_sndClick = nullptr;
    sf::Sound* m_sndClickSoft = nullptr;
    sf::Sound* m_sndNormalAttack = nullptr;
    sf::Sound* m_sndDragonAttack = nullptr;
    sf::Sound* m_sndBossSound = nullptr;
    sf::Sound* m_sndCannonFire = nullptr;   // Cannon / Necromantic tower shot
    sf::Sound* m_sndLethargicAttack = nullptr;   // Lethargy (Slow) tower shot
    sf::Sound* m_sndNecromanticAttack = nullptr;   // Summoner tower shot
    sf::Sound* m_sndTankAttack = nullptr;   // Tank enemy attack

    // -- Volume settings ---------------------------------------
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
    // -- Startup -----------------------------------------------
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

    // -- BGM helpers -------------------------------------------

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
        int tag = 10 + mapIdx; // tags 10,11,12 for maps 1,2,3
        playBGM(tag, "assets/audio/map" + std::to_string(mapIdx + 1) + ".mp3");
    }
    void stopBGM() { m_bgm.stop();  m_currentBGM = -1; }
    void pauseBGM() { m_bgm.pause(); }
    void resumeBGM() { m_bgm.play(); }

    // -- SFX helpers -------------------------------------------

    void playClick() { m_sndClick->play(); }
    void playClickSoft() { m_sndClickSoft->play(); }

    // Movement ambient — kept as no-ops since movement.mp3 was removed.
    // Game.h calls these; removing them causes compile errors.
    void startMovement() {}
    void stopMovement() {}

    // -- Enemy attack SFX --------------------------------------
    // Called via virtual playAttackSound() in Enemy subclasses.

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

    // -- Tower attack SFX --------------------------------------
    // Wire these up in Tower.h attack() per tower type.

    void playCannonFire()        // Cannon / Necromantic Altar tower
    {
        if (m_sndCannonFire->getStatus() != sf::Sound::Status::Playing)
            m_sndCannonFire->play();
    }
    void playLethargicAttack()   // Curse of Lethargy (Slow) tower
    {
        if (m_sndLethargicAttack->getStatus() != sf::Sound::Status::Playing)
            m_sndLethargicAttack->play();
    }
    void playNecromanticAttack() // Summoner tower
    {
        if (m_sndNecromanticAttack->getStatus() != sf::Sound::Status::Playing)
            m_sndNecromanticAttack->play();
    }

    // -- Volume control ----------------------------------------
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
    // -- Volume levels — tweak multipliers here to balance the mix -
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

// -- Global pointer --------------------------------------------
// Set once in Game's constructor: g_audio = &m_audio;
// Accessed in Enemy.h and Tower.h for attack SFX.
inline AudioManager* g_audio = nullptr;