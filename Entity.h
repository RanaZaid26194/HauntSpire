#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <iostream>

// ============================================================
//  Entity  –  Abstract base for every interactive object.
//  Both Enemy and Tower derive from this, so we can hold
//  mixed lists of either through a base-class pointer.
// ============================================================
class Entity
{
public:
    virtual ~Entity() = default;

    // The four contracts every Entity must honour:
    virtual void         update(float dt)              = 0;
    virtual void         render(sf::RenderWindow& win) = 0;
    virtual sf::Vector2f getPosition() const           = 0;
    virtual bool         isAlive()     const           = 0;
    virtual std::string  getName()     const           = 0;

    // OOP requirement – stream-insertion operator lets you do:
    //   std::cout << *myEnemy;
    friend std::ostream& operator<<(std::ostream& os, const Entity& e)
    {
        os << "[" << e.getName()
           << " @(" << (int)e.getPosition().x
           << "," << (int)e.getPosition().y << ")]";
        return os;
    }
};
