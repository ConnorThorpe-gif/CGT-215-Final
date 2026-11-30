// Centipede.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFPhysics.h>
#include <vector>
#include <SFML/Audio.hpp>

using namespace std;
using namespace sf;
using namespace sfp;

const float KB_SPEED = 0.2f;

void MovePlayer(RectangleShape& player, int elapsedMS) {
    Vector2f pos = player.getPosition();

    // Move the player left and right
    if (Keyboard::isKeyPressed(Keyboard::Left)) {
        pos.x -= KB_SPEED * elapsedMS;
    }

    if (Keyboard::isKeyPressed(Keyboard::Right)) {
        pos.x += KB_SPEED * elapsedMS;
    }

    // Move the player up and down
    if (Keyboard::isKeyPressed(Keyboard::Up)) {
        pos.y -= KB_SPEED * elapsedMS;
    }

    if (Keyboard::isKeyPressed(Keyboard::Down)) {
        pos.y += KB_SPEED * elapsedMS;
    }

    // Keep the player inside the window
    if (pos.x < 0) {
        pos.x = 0;
    }
    if (pos.x > 780) {
        pos.x = 780;
    }
    if (pos.y < 480) { // Restrict the player to the lower fifth of the screen
        pos.y = 480;
    }

    if (pos.y > 580) {
        pos.y = 580;
    }

    player.setPosition(pos);
}

int main()
{
    RenderWindow window(VideoMode(800, 600), "Centipede");

    // Create the player
    RectangleShape player(Vector2f(20, 20));
    player.setFillColor(Color::Green);
    player.setPosition(390, 550);

    Clock clock;
    Time lastTime = clock.getElapsedTime();

    while (window.isOpen()) {
        Event event;
        while (window.pollEvent(event)) {
            if (event.type == Event::Closed) {
                window.close();
            }
        }

        // Calculate time since last frame
        Time currentTime = clock.getElapsedTime();
        int deltaMS = (currentTime - lastTime).asMilliseconds();

        if (deltaMS > 0) {
            lastTime = currentTime;
            MovePlayer(player, deltaMS);
        }



        window.clear(Color::Black);
        window.draw(player);
        window.display();
    }

    return 0;
}

// Run program: Ctrl + F5 or Debug > Start Without Debugging menu
// Debug program: F5 or Debug > Start Debugging menu

// Tips for Getting Started: 
//   1. Use the Solution Explorer window to add/manage files
//   2. Use the Team Explorer window to connect to source control
//   3. Use the Output window to see build output and other messages
//   4. Use the Error List window to view errors
//   5. Go to Project > Add New Item to create new code files, or Project > Add Existing Item to add existing code files to the project
//   6. In the future, to open this project again, go to File > Open > Project and select the .sln file
