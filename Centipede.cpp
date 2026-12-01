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

void CreateCentipede(vector<RectangleShape>& centipede) {
    for (int i = 0; i < 12; i++) {
        RectangleShape segment(Vector2f(20, 20));
        segment.setPosition(220 - (i * 20), 20);

        if (i == 0) {
            segment.setFillColor(Color::Yellow); // Head
        } else {
            segment.setFillColor(Color::Green); // Body
        }

        centipede.push_back(segment);
    }
}

void MoveCentipede(vector<RectangleShape>& centipede, int elapsedMS,
    int& direction, int& centipedeMS) {

    centipedeMS += elapsedMS;

    if (centipedeMS >= 120) {
        centipedeMS -= 120;

        // Each segment follows the segment in front
        for (int i = (int)centipede.size() - 1; i > 0; i--) {
            centipede[i].setPosition(centipede[i - 1].getPosition());
        }

        // Move the head
        Vector2f headPos = centipede[0].getPosition();
        headPos.x += direction * 20;

        // Turn and descend at the screen edges
        if (headPos.x < 0 || headPos.x > 780) {
            headPos.x -= direction * 20;
            headPos.y += 20;
            direction *= -1;
        }

        // Temporary bottom boundary
        if (headPos.y > 580) {
            headPos.y = 480;
        }

        centipede[0].setPosition(headPos);
    }
}

int main()
{
    RenderWindow window(VideoMode(800, 600), "Centipede");
    World world(Vector2f(0, 0));

    // Create the player
    RectangleShape player(Vector2f(20, 20));
    player.setFillColor(Color::Green);
    player.setPosition(390, 550);

    // Create the bullet
    PhysicsRectangle bullet;
    bullet.setSize(Vector2f(4, 12));
    bullet.setFillColor(Color::White);

    bool drawingBullet(false);
    bool spacePressed(false);

    // Create the top boundary
    PhysicsRectangle top;
    top.setSize(Vector2f(800, 10));
    top.setCenter(Vector2f(400, 5));
    top.setStatic(true);
    world.AddPhysicsBody(top);


    // Create random mushrooms
    srand(time(0));

    PhysicsShapeList<PhysicsRectangle> mushrooms;
    int mushroomHits[40] = {};
    bool usedPositions[21][40] = {};

    for (int i = 0; i < 40; i++) {

        // Choose a random position
        int row = rand() % 21;
        int column = rand() % 40;

        // Prevent mushrooms from overlapping
        while (usedPositions[row][column]) {
            row = rand() % 21;
            column = rand() % 40;
        }

        usedPositions[row][column] = true;

        // Create the mushroom
        PhysicsRectangle& mushroom = mushrooms.Create();
        mushroom.setSize(Vector2f(20, 20));
        mushroom.setCenter(Vector2f(column * 20 + 10, row * 20 + 50));
        mushroom.setFillColor(Color::Magenta);
        mushroom.setStatic(true);
        world.AddPhysicsBody(mushroom);

        // Mushroom collision
        mushroom.onCollision =
            [&world, &bullet, &mushroom, &mushrooms, &drawingBullet, &mushroomHits, i]
            (PhysicsBodyCollisionResult result) {

            if (result.object2 == bullet && drawingBullet) {
                drawingBullet = false;
                world.RemovePhysicsBody(bullet);

                mushroomHits[i]++;

                // Destroy the mushroom after four hits
                if (mushroomHits[i] >= 4) {
                    world.RemovePhysicsBody(mushroom);
                    mushrooms.QueueRemove(mushroom);
                }
            }
        };
    }


    // Remove the bullet when it reaches the top
    top.onCollision = [&drawingBullet, &world, &bullet]
    (PhysicsBodyCollisionResult result) {
        if (result.object2 == bullet && drawingBullet) {
            drawingBullet = false;
            world.RemovePhysicsBody(bullet);
        }
    };

    // Create the centipede
    vector<RectangleShape> centipede;
    CreateCentipede(centipede);

    int centipedeDirection = 1;
    int centipedeMS = 0;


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
            world.UpdatePhysics(deltaMS);
            mushrooms.DoRemovals();
            MovePlayer(player, deltaMS);
            MoveCentipede(centipede, deltaMS, centipedeDirection, centipedeMS);

            // Fire a bullet when Space is pressed
            if (Keyboard::isKeyPressed(Keyboard::Space) && !drawingBullet && !spacePressed) {
                drawingBullet = true;

                bullet.setCenter(Vector2f(
                    player.getPosition().x + 10,
                    player.getPosition().y - 6
                ));

                bullet.setVelocity(Vector2f(0, -0.6f));
                world.AddPhysicsBody(bullet);
            }

            // Prevent holding Space from shooting repeatedly
            spacePressed = Keyboard::isKeyPressed(Keyboard::Space);
        }


        // Draw Everything
        window.clear(Color::Black);
        window.draw(player);
        if (drawingBullet) {
            window.draw(bullet);
        }
        // Draw all remaining mushrooms
        for (PhysicsShape& mushroom : mushrooms) {
            window.draw((PhysicsRectangle&)mushroom);
        }
        // Draw the centipede
        for (RectangleShape& segment : centipede) {
            window.draw(segment);
        }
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
