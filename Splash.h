#pragma once
#include "Constants.h"
#include <ctime>
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

// Shows the logo fading out over ~3.6 seconds before the game starts.
// Returns as soon as the fade finishes or the window is closed.
inline void fadingWindow(sf::RenderWindow& window)
{
    srand((unsigned)time(0));
    window.setFramerateLimit(60);

    sf::Texture logoTex;
    logoTex.loadFromFile("assets/sprites/elements/logo.png");

    sf::Sprite logo(logoTex);
    logo.setScale({ 0.6f, 0.6f });

    sf::FloatRect bounds = logo.getLocalBounds();
    logo.setOrigin({ bounds.size.x / 2.f, bounds.size.y / 2.f });
    logo.setPosition({ WINW / 2.f, WINH / 2.f });

    sf::Music logoMusic;
    bool hasAudio = logoMusic.openFromFile("assets/audio/logo.mp3");
    if (hasAudio)
    {
        logoMusic.setLooping(false);
        logoMusic.setVolume(55.f);
        logoMusic.play();
    }

    float brightness = 255.f;
    float fadeDuration = 3.6f;
    float fadeSpeed = 255.f / fadeDuration;

    sf::Clock timer;
    sf::Clock deltaTimer;

    while (window.isOpen())
    {
        float dt = deltaTimer.restart().asSeconds();

        if (timer.getElapsedTime().asSeconds() > fadeDuration)
        {
            logoMusic.stop();
            return;
        }

        while (const auto ev = window.pollEvent())
            if (ev->is<sf::Event::Closed>())
                window.close();

        if (brightness > 0.f)
        {
            brightness -= fadeSpeed * dt;
            if (brightness < 0.f) brightness = 0.f;
        }

        logo.setColor(sf::Color(255, 255, 255, (unsigned int)brightness));
        window.clear(sf::Color::Black);
        window.draw(logo);
        window.display();
    }
}
