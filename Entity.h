#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <iostream>

// Abstract base class for everything that lives in the game world.
// Both Enemy and Tower inherit from this so we can keep them in shared lists.
class Entity
{
public:
    virtual ~Entity() = default;

    virtual void         update(float dt) = 0;
    virtual void         render(sf::RenderWindow& win) = 0;
    virtual sf::Vector2f getPosition() const = 0;
    virtual bool         isAlive()     const = 0;
    virtual std::string  getName()     const = 0;

    // Stream operator so you can print any entity with std::cout << *e
    friend std::ostream& operator<<(std::ostream& os, const Entity& e)
    {
        os << "[" << e.getName()
            << " @(" << (int)e.getPosition().x
            << "," << (int)e.getPosition().y << ")]";
        return os;
    }
};
