// Centipede.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFPhysics.h>
#include <vector>
#include <SFML/Audio.hpp>
#include <cstdlib> // Random number generation
#include <ctime>   // Random seed


using namespace std;
using namespace sf;
using namespace sfp;

const float KB_SPEED = 0.4f;
const int GRID_SIZE = 20;
const int GRID_TOP = 40;
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;

// Get the top-left position of a grid cell
Vector2f GridPosition(int column, int row) {
    return Vector2f(
        column * GRID_SIZE,
        GRID_TOP + row * GRID_SIZE
    );
}

// Get the center of a grid cell
Vector2f GridCenter(int column, int row) {
    Vector2f pos = GridPosition(column, row);

    return Vector2f(
        pos.x + GRID_SIZE / 2,
        pos.y + GRID_SIZE / 2
    );
}

// loading functions
void LoadTex(Texture& tex, string filename) {
    if (!tex.loadFromFile(filename)) {
        cout << "Could not load " << filename << endl;
    }
}
void LoadSound(SoundBuffer& buffer, Sound& sound, string filename) {
    if (!buffer.loadFromFile(filename)) {
        cout << "Could not load " << filename << endl;
        return;
    }

    sound.setBuffer(buffer);
    sound.setVolume(50);
}

// Functions
bool MoveHitsMushroom(const FloatRect& oldBounds,
    const FloatRect& newBounds,
    const vector<PhysicsRectangle*>& mushroomObjects) {
    // Check every mushroom
    for (PhysicsRectangle* mushroom : mushroomObjects) {

        if (mushroom == nullptr) {
            continue;
        }

        FloatRect newOverlap;

        if (newBounds.intersects(mushroom->getGlobalBounds(), newOverlap)) {

            // Check whether the player was already overlapping
            FloatRect oldOverlap;
            float oldArea = 0.0f;

            if (oldBounds.intersects(mushroom->getGlobalBounds(), oldOverlap)) {
                oldArea = oldOverlap.width * oldOverlap.height;
            }

            float newArea = newOverlap.width * newOverlap.height;

            // Block movement that pushes farther into a mushroom
            if (newArea > oldArea + 0.01f) {
                return true;
            }
        }
    }
    return false;
}

void MovePlayer(PhysicsSprite& player, int elapsedMS,
    const vector<PhysicsRectangle*>& mushroomObjects) {

    Vector2f oldPos = player.sf::Sprite::getPosition();
    Vector2f pos = oldPos;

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
    if (pos.y < 480) {
        pos.y = 480;
    }
    if (pos.y > 580) {
        pos.y = 580;
    }

    // Check horizontal movement separately
    FloatRect oldBounds = player.getGlobalBounds();
    FloatRect newBounds = oldBounds;

    newBounds.left += pos.x - oldPos.x;

    if (!MoveHitsMushroom(oldBounds, newBounds, mushroomObjects)) {
        player.sf::Sprite::setPosition(pos.x, oldPos.y);
    }

    // Check vertical movement separately
    Vector2f currentPos = player.sf::Sprite::getPosition();

    oldBounds = player.getGlobalBounds();
    newBounds = oldBounds;

    newBounds.top += pos.y - currentPos.y;

    if (!MoveHitsMushroom(oldBounds, newBounds, mushroomObjects)) {
        player.sf::Sprite::setPosition(currentPos.x, pos.y);
    }
}

struct CentipedeGroup {
    vector<RectangleShape> segments;
    int direction = 1;
    int moveMS = 0;
};

void CreateCentipede(vector<RectangleShape>& centipede) {
    for (int i = 0; i < 12; i++) {
        RectangleShape segment(Vector2f(GRID_SIZE, GRID_SIZE));

        // Place each segment on the grid
        segment.setPosition(GridPosition(11 - i, 0));

        if (i == 0) {
            segment.setFillColor(Color::Yellow); // Head
        }
        else {
            segment.setFillColor(Color::Green); // Body
        }

        centipede.push_back(segment);
    }
}

void MoveCentipede(vector<RectangleShape>& centipede, int elapsedMS,
    int& direction, int& centipedeMS,
    PhysicsShapeList<PhysicsRectangle>& mushrooms,
    const vector<CentipedeGroup>& allCentipedes,
    int currentGroup) {

    // Stop moving if all segments are destroyed
    if (centipede.empty()) {
        return;
    }

    centipedeMS += elapsedMS;

    // Individual heads move a little under twice as fast
    int moveDelay = 90;

    if (centipede.size() == 1) {
        moveDelay = 50;
    }

    if (centipedeMS >= moveDelay) {
        centipedeMS -= moveDelay;

        // Find the next position for the head
        Vector2f headPos = centipede[0].getPosition();
        Vector2f nextPos = headPos;
        nextPos.x += direction * GRID_SIZE;

        bool turn = false;

        // Check the screen edges
        if (nextPos.x < 0 || nextPos.x > WINDOW_WIDTH - GRID_SIZE) {
            turn = true;
        }

        // Check for mushrooms in the next grid cell
        if (!turn) {
            int column = (int)nextPos.x / GRID_SIZE;
            int row = ((int)nextPos.y - GRID_TOP) / GRID_SIZE;

            Vector2f nextCell = GridCenter(column, row);

            for (PhysicsShape& shape : mushrooms) {
                PhysicsRectangle& mushroom = (PhysicsRectangle&)shape;

                if (mushroom.getCenter() == nextCell) {
                    turn = true;
                    break;
                }
            }
        }
        // Check for collisions with other centipede groups
        if (!turn) {
            for (int g = 0; g < (int)allCentipedes.size(); g++) {

                // Ignore our own centipede
                if (g == currentGroup) {
                    continue;
                }

                // Check every segment of the other centipede
                for (const RectangleShape& otherSegment : allCentipedes[g].segments) {

                    if (otherSegment.getPosition() == nextPos) {
                        turn = true;
                        break;
                    }
                }

                if (turn) {
                    break;
                }
            }
        }
        // Turn and descend when blocked
        if (turn) {
            nextPos.x = headPos.x;
            nextPos.y += GRID_SIZE;
            direction *= -1;
        }

        // Temporary bottom boundary
        if (nextPos.y > WINDOW_HEIGHT - GRID_SIZE) {
            nextPos.y = 480;
        }

        // Each segment follows the one in front
        for (int i = (int)centipede.size() - 1; i > 0; i--) {
            centipede[i].setPosition(centipede[i - 1].getPosition());
        }

        centipede[0].setPosition(nextPos);
    }
}


void SpawnMushroom(Vector2f position,
    PhysicsShapeList<PhysicsRectangle>& mushrooms,
    World& world, PhysicsRectangle& bullet,
    bool& drawingBullet, vector<int>& mushroomHits,
    vector<PhysicsRectangle*>& mushroomObjects, Sound& explosionSound) {

    Vector2f mushroomCenter = position + Vector2f(10, 10);
    // Check if a mushroom already exists here
    for (PhysicsShape& shape : mushrooms) {
        PhysicsRectangle& existing = (PhysicsRectangle&)shape;

        if (existing.getCenter() == mushroomCenter) {
            return;
        }
    }

    // Add a health value for the new mushroom
    int index = (int)mushroomHits.size();
    mushroomHits.push_back(0);
    mushroomObjects.push_back(nullptr);

    // Create the mushroom
    PhysicsRectangle& mushroom = mushrooms.Create();
    mushroomObjects[index] = &mushroom;

    mushroom.setSize(Vector2f(GRID_SIZE, GRID_SIZE));
    mushroom.setCenter(mushroomCenter);
    mushroom.setFillColor(Color::Magenta);
    mushroom.setStatic(true);
    world.AddPhysicsBody(mushroom);

    PhysicsRectangle* mushroomPtr = &mushroom;

    // Mushroom collision
    mushroom.onCollision =
        [&world, &bullet, mushroomPtr, &mushrooms,
        &drawingBullet, &mushroomHits, &mushroomObjects, &explosionSound, index]
        (PhysicsBodyCollisionResult result) {

        if (result.object2 == bullet && drawingBullet) {
            drawingBullet = false;
            world.RemovePhysicsBody(bullet);

            mushroomHits[index]++;

            // Destroy the mushroom after four hits
            if (mushroomHits[index] >= 4) {
                explosionSound.play();
                mushroomObjects[index] = nullptr;
                world.RemovePhysicsBody(*mushroomPtr);
                mushrooms.QueueRemove(*mushroomPtr);
            }
        }
    };
}

void CheckFreezeBulletHits(const vector<CentipedeGroup>& centipedes,
    PhysicsRectangle& bullet, bool& drawingBullet,
    bool& freezeBulletActive, int& freezeMS, World& world) {

    // Only check bullets that have the freezing effect
    if (!drawingBullet || !freezeBulletActive) {
        return;
    }

    // Check every centipede group
    for (const CentipedeGroup& group : centipedes) {
        for (const RectangleShape& segment : group.segments) {

            if (bullet.getGlobalBounds().intersects(
                segment.getGlobalBounds())) {

                // Remove the freezing bullet
                drawingBullet = false;
                freezeBulletActive = false;
                world.RemovePhysicsBody(bullet);

                // Freeze all centipedes for three seconds
                freezeMS = 3000;

                return;
            }
        }
    }
}

void CheckCentipedeHits(vector<CentipedeGroup>& centipedes,
    PhysicsRectangle& bullet, bool& drawingBullet, World& world,
    PhysicsShapeList<PhysicsRectangle>& mushrooms,
    vector<int>& mushroomHits, int& score,
    vector<PhysicsRectangle*>& mushroomObjects, Sound& explosionSound) {

    if (!drawingBullet) {
        return;
    }

    for (int g = 0; g < (int)centipedes.size(); g++) {
        vector<RectangleShape>& segments = centipedes[g].segments;

        for (int i = 0; i < (int)segments.size(); i++) {

            // Check if the bullet hits a segment
            if (bullet.getGlobalBounds().intersects(
                segments[i].getGlobalBounds())) {
                explosionSound.play();
                drawingBullet = false;
                world.RemovePhysicsBody(bullet);

                // Award points for destroying a segment
                if (i == 0) {
                    score += 100; // Head
                }
                else {
                    score += 10; // Body
                }

                // Spawn a mushroom where the segment was destroyed
                SpawnMushroom(segments[i].getPosition(), mushrooms, world,
                    bullet, drawingBullet, mushroomHits, mushroomObjects, explosionSound);

                // Create a new group from the segments behind the hit
                CentipedeGroup newGroup;
                newGroup.direction = centipedes[g].direction;
                newGroup.moveMS = centipedes[g].moveMS;

                for (int j = i + 1; j < (int)segments.size(); j++) {
                    newGroup.segments.push_back(segments[j]);
                }

                // Remove the hit segment and everything behind it
                // from the original group
                segments.erase(segments.begin() + i, segments.end());

                // Give the new group its own head
                if (!newGroup.segments.empty()) {
                    newGroup.segments[0].setFillColor(Color::Yellow);
                }

                // Remove the original group if no segments remain
                if (segments.empty()) {
                    centipedes.erase(centipedes.begin() + g);
                }

                // Add the new group if it contains any segments
                if (!newGroup.segments.empty()) {
                    centipedes.push_back(newGroup);
                }

                return;
            }
        }
    }
}

void CheckPlayerHits(PhysicsSprite& player,
    const vector<CentipedeGroup>& centipedes,
    const Sprite& spider, bool spiderActive,
    int& lives, int& invincibleMS, int elapsedMS,
    Sound& playerHitSound) {

    // Count down temporary invincibility
    if (invincibleMS > 0) {
        invincibleMS -= elapsedMS;

        if (invincibleMS <= 0) {
            invincibleMS = 0;
        }
        return;
    }

    // Check collision with every centipede segment
    for (const CentipedeGroup& group : centipedes) {
        for (const RectangleShape& segment : group.segments) {

            if (player.getGlobalBounds().intersects(
                segment.getGlobalBounds())) {

                lives--;
                // Play damage sound
                playerHitSound.play();
                // Give 3 seconds of protection
                invincibleMS = 3000;
                return;
            }
        }
    }

    // Check collision with the spider
    if (spiderActive && player.getGlobalBounds().intersects(
        spider.getGlobalBounds())) {

        lives--;
        playerHitSound.play();
        invincibleMS = 3000;
        return;
    }
}

void MoveSpider(Sprite& spider, int elapsedMS,
    bool& spiderActive, int& respawnMS, int& changeMS,
    int& directionX, int& directionY,
    bool& verticalOnly, int score) {

    // Wait before spawning a spider
    if (!spiderActive) {
        respawnMS -= elapsedMS;

        if (respawnMS <= 0) {
            spiderActive = true;
            changeMS = 0;
            verticalOnly = false;

            // Choose a random side and vertical direction
            directionX = (rand() % 2 == 0) ? 1 : -1;
            directionY = (rand() % 2 == 0) ? 1 : -1;

            float spawnY = 400.0f + (rand() % 160);

            if (directionX == 1) {
                spider.setPosition(-GRID_SIZE, spawnY);
            }
            else {
                spider.setPosition(WINDOW_WIDTH, spawnY);
            }
        }

        return;
    }

    // Randomly change movement every 800 milliseconds
    changeMS += elapsedMS;

    if (changeMS >= 800) {
        changeMS -= 800;

        if (rand() % 2 == 0) {
            verticalOnly = (rand() % 2 == 0);
            directionY = (rand() % 2 == 0) ? 1 : -1;
        }
    }

    // Increase speed after 5000 points
    float speed = 0.25f;

    if (score >= 5000) {
        speed = 0.40f;
    }

    Vector2f pos = spider.getPosition();

    // Move diagonally or vertically
    if (!verticalOnly) {
        pos.x += directionX * speed * elapsedMS;
    }

    pos.y += directionY * speed * elapsedMS;

    // Bounce at the vertical boundaries
    if (pos.y <= 360) {
        pos.y = 360;
        directionY = 1;
    }

    if (pos.y >= 576) {
        pos.y = 576;
        directionY = -1;
    }

    spider.setPosition(pos);

    // Leave the screen and wait to respawn
    if (pos.x <= -GRID_SIZE || pos.x >= WINDOW_WIDTH) {
        spiderActive = false;
        respawnMS = 2100;
    }
}

void CheckSpiderMushrooms(const Sprite& spider, bool spiderActive,
    PhysicsShapeList<PhysicsRectangle>& mushrooms,
    vector<PhysicsRectangle*>& mushroomObjects,
    World& world, Sound& explosionSound) {

    // Only check collisions while the spider is active
    if (!spiderActive) {
        return;
    }

    // Check every mushroom
    for (int i = 0; i < (int)mushroomObjects.size(); i++) {

        PhysicsRectangle* mushroom = mushroomObjects[i];

        // Skip mushrooms that have already been destroyed
        if (mushroom == nullptr) {
            continue;
        }

        // Destroy mushrooms touched by the spider
        if (spider.getGlobalBounds().intersects(
            mushroom->getGlobalBounds())) {

            explosionSound.play();
            world.RemovePhysicsBody(*mushroom);
            mushrooms.QueueRemove(*mushroom);
            mushroomObjects[i] = nullptr;
        }
    }
}

void CheckSpiderHits(Sprite& spider,
    PhysicsSprite& player, PhysicsRectangle& bullet,
    bool& drawingBullet, World& world,
    bool& spiderActive, int& respawnMS, int& score, Sound& explosionSound) {

    if (!spiderActive || !drawingBullet) {
        return;
    }

    // Check if the bullet hits the spider
    if (bullet.getGlobalBounds().intersects(
        spider.getGlobalBounds())) {
        explosionSound.play();
        drawingBullet = false;
        world.RemovePhysicsBody(bullet);

        // Calculate the distance between the spider and player
        float distance = spider.getPosition().y - player.sf::Sprite::getPosition().y;

        if (distance < 0) {
            distance = -distance;
        }

        // Award points based on distance
        if (distance < 60) {
            score += 900;
        }
        else if (distance < 120) {
            score += 600;
        }
        else {
            score += 300;
        }

        // Remove the spider and start respawn timer
        spiderActive = false;
        respawnMS = 2100;
    }
}

Vector2f GetTextSize(Text text) {
    FloatRect bounds = text.getGlobalBounds();
    return Vector2f(bounds.width, bounds.height);
}



// ----------------------------------- Main ---------------------------------------

int main()
{
    RenderWindow window(VideoMode(800, 600), "Centipede");
    World world(Vector2f(0, 0));

    // Load sound effects
    SoundBuffer shootBuffer;
    Sound shootSound;

    LoadSound(shootBuffer, shootSound, "sounds/shoot.wav");

    SoundBuffer playerHitBuffer;
    Sound playerHitSound;
    LoadSound(playerHitBuffer, playerHitSound, "sounds/player_hit.wav");
    SoundBuffer explosionBuffer;
    Sound explosionSound;
    LoadSound(explosionBuffer, explosionSound, "sounds/explosion.wav");
    SoundBuffer winBuffer;
    Sound winSound;
    LoadSound(winBuffer, winSound, "sounds/win.wav");
    SoundBuffer loseBuffer;
    Sound loseSound;
    LoadSound(loseBuffer, loseSound, "sounds/lose.wav");

    // Load the font
    Font fnt;
    if (!fnt.loadFromFile("arial.ttf")) {
        cout << "Could not load font." << endl;
        return 1;
    }

    // Create the player
    PhysicsSprite player;
    Texture playerTex;
    Texture playerIceTex;
    Texture playerHurtTex;

    LoadTex(playerTex, "images/player.png");
    LoadTex(playerIceTex, "images/player_ice.png");
    LoadTex(playerHurtTex, "images/player_hurt.png");

    // Keep the pixel art sharp
    playerTex.setSmooth(false);
    playerIceTex.setSmooth(false);
    playerHurtTex.setSmooth(false);

    player.setTexture(playerTex);
    player.setScale(3.0f, 3.0f);
    player.sf::Sprite::setPosition(390, 550);
    player.setColor(Color::White);

    // Create the bullet
    PhysicsRectangle bullet;
    bullet.setSize(Vector2f(4, 12));
    bullet.setFillColor(Color::Red);

    bool drawingBullet(false);
    bool spacePressed(false);
    int score = 0;
    int lives = 3;
    int invincibleMS = 0; // How long the player is invincible after getting hit

    // Track whether the player has completed the wave
    bool waveComplete = false;

    // Freezing Bullet
    bool freezeReady = false;
    bool freezeBulletActive = false;
    int freezeMS = 0;
    
    // Create the top boundary
    PhysicsRectangle top;
    top.setSize(Vector2f(800, 10));
    top.setCenter(Vector2f(400, 5));
    top.setStatic(true);
    world.AddPhysicsBody(top);


    // Load mushroom sprites
    Texture mushroomTex[4];
    Texture iceShroomTex[4];

    string mushroomFiles[4] = {
        "images/mushroom.png",
        "images/mushroom1.png",
        "images/mushroom2.png",
        "images/mushroom3.png"
    };

    string iceShroomFiles[4] = {
        "images/iceshroom.png",
        "images/iceshroom1.png",
        "images/iceshroom2.png",
        "images/iceshroom3.png"
    };

    for (int i = 0; i < 4; i++) {
        LoadTex(mushroomTex[i], mushroomFiles[i]);
        LoadTex(iceShroomTex[i], iceShroomFiles[i]);

        mushroomTex[i].setSmooth(false);
        iceShroomTex[i].setSmooth(false);
    }

    // Create random mushrooms
    srand(time(0));
    // Choose one random mushroom to contain a freezing bullet
    int freezeMushroomIndex = rand() % 40;

    PhysicsShapeList<PhysicsRectangle> mushrooms;
    vector<int> mushroomHits(40, 0);
    vector<PhysicsRectangle*> mushroomObjects(40, nullptr);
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
        mushroomObjects[i] = &mushroom;
        mushroom.setSize(Vector2f(20, 20));
        mushroom.setCenter(GridCenter(column, row));
        // Make one randomly selected mushroom blue
        bool specialMushroom = (i == freezeMushroomIndex);
        if (specialMushroom) {
            mushroom.setFillColor(Color::Blue);
        }
        else {
            mushroom.setFillColor(Color::Magenta);
        }
        mushroom.setStatic(true);
        world.AddPhysicsBody(mushroom);

        // Mushroom collision
        mushroom.onCollision =
            [&world, &bullet, &mushroom, &mushrooms, &drawingBullet,
            &mushroomHits, &mushroomObjects, &score, &freezeReady, &explosionSound, i, specialMushroom]
            (PhysicsBodyCollisionResult result) {

            if (result.object2 == bullet && drawingBullet) {
                drawingBullet = false;
                world.RemovePhysicsBody(bullet);

                mushroomHits[i]++;

                // Destroy the mushroom after four hits
                if (mushroomHits[i] >= 4) {
                    explosionSound.play();
                    score += 1; // Increase the score
                    // Load a Freezing Bullet if this was the blue mushroom
                    if (specialMushroom) {
                        freezeReady = true;
                    }
                    mushroomObjects[i] = nullptr;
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



    // Load centipede sprites
    Texture headTex;
    Texture bodyTex;
    Texture headFrozenTex;
    Texture bodyFrozenTex;

    LoadTex(headTex, "images/head.png");
    LoadTex(bodyTex, "images/body.png");
    LoadTex(headFrozenTex, "images/head_frozen.png");
    LoadTex(bodyFrozenTex, "images/body_frozen.png");

    headTex.setSmooth(false);
    bodyTex.setSmooth(false);
    headFrozenTex.setSmooth(false);
    bodyFrozenTex.setSmooth(false);

    // Create the centipede
    vector<CentipedeGroup> centipedes;

    CentipedeGroup firstGroup;
    CreateCentipede(firstGroup.segments);
    centipedes.push_back(firstGroup);

    // Create the spider
    Sprite spider;
    Texture spiderTex;

    LoadTex(spiderTex, "images/spider.png");
    spiderTex.setSmooth(false);

    spider.setTexture(spiderTex);
    spider.setScale(3.0f, 3.0f);
    spider.setPosition(-GRID_SIZE, 500);

    bool spiderActive = false;
    int spiderRespawnMS = 1600;
    int spiderChangeMS = 0;

    int spiderDirectionX = 1;
    int spiderDirectionY = 1;
    bool spiderVerticalOnly = false;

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

        if (deltaMS > 0 && lives > 0 && !waveComplete) { // Update if the player is alive and wave isn't complete
            lastTime = currentTime;

            // Remember if a bullet was active before processing collisions
            bool bulletWasActiveAtStart = drawingBullet;

            world.UpdatePhysics(deltaMS);
            mushrooms.DoRemovals();

            // Freeze the player during the solid-red damage animation
            if (invincibleMS <= 1500) {
                MovePlayer(player, deltaMS, mushroomObjects);
            }

            // Move the spider
            MoveSpider(spider, deltaMS, spiderActive,
                spiderRespawnMS, spiderChangeMS,
                spiderDirectionX, spiderDirectionY,
                spiderVerticalOnly, score);
            // Let the spider "eat" mushrooms it touches
            CheckSpiderMushrooms(spider, spiderActive,
                mushrooms, mushroomObjects, world, explosionSound);

            // Count down the freezing effect
            if (freezeMS > 0) {
                freezeMS -= deltaMS;

                if (freezeMS < 0) {
                    freezeMS = 0;
                }
            }

            // Move centipedes only when they are not frozen
            if (freezeMS == 0) {
                for (int g = 0; g < (int)centipedes.size(); g++) {

                    CentipedeGroup& group = centipedes[g];

                    MoveCentipede(group.segments, deltaMS,
                        group.direction, group.moveMS,
                        mushrooms, centipedes, g);
                }
            }
            // Check for a freezing bullet before normal bullet hits
            CheckFreezeBulletHits(centipedes, bullet, drawingBullet,
                freezeBulletActive, freezeMS, world);

            // Check for bullet hits
            CheckCentipedeHits(centipedes, bullet, drawingBullet, world,
                mushrooms, mushroomHits, score, mushroomObjects, explosionSound);

            // Check whether the spider was shot
            CheckSpiderHits(spider, player, bullet, drawingBullet,
                world, spiderActive, spiderRespawnMS, score, explosionSound);

            // Check whether the player takes damage
            CheckPlayerHits(player, centipedes, spider, spiderActive,
                lives, invincibleMS, deltaMS, playerHitSound);

            // Play losing sound when the player runs out of lives
            if (lives <= 0) {
                loseSound.play();
            }

            // Only allow shooting after the solid-red damage animation
            if (lives > 0 && invincibleMS <= 1500 &&
                Keyboard::isKeyPressed(Keyboard::Space) &&
                !drawingBullet && !bulletWasActiveAtStart) {

                drawingBullet = true;

                // Use the freezing bullet if one is loaded
                freezeBulletActive = freezeReady;
                freezeReady = false;

                // Change bullet color based on its type
                if (freezeBulletActive) {
                    bullet.setFillColor(Color::Blue);
                }
                else {
                    bullet.setFillColor(Color::Red);
                }

                bullet.setCenter(Vector2f(
                    player.sf::Sprite::getPosition().x + 10,
                    player.sf::Sprite::getPosition().y - 6
                ));

                bullet.setVelocity(Vector2f(0, -1.25f));
                world.AddPhysicsBody(bullet);
                shootSound.play();
            }


            // Update player sprite based on its current state
            if (invincibleMS > 0) {

                // Calculate how long ago the player was hit
                int timeSinceHit = 3000 - invincibleMS;

                // Stay red initially, then flash every 100 milliseconds
                bool showRed = timeSinceHit < 1500 ||
                    ((timeSinceHit - 1500) / 100) % 2 == 1;

                if (showRed) {
                    player.setTexture(playerHurtTex);
                    player.setColor(Color::Red);
                }
                else {
                    player.setTexture(playerTex);
                    player.setColor(Color::White);
                }
            }
            else {
                // Return to normal after invincibility expires
                player.setColor(Color::White);

                if (freezeReady) {
                    player.setTexture(playerIceTex);
                }
                else {
                    player.setTexture(playerTex);
                }
            }

            // Complete the wave when all centipede segments are gone
            if (centipedes.empty() && lives > 0) {
                waveComplete = true;
                winSound.play();
            }
        }


        // Draw Everything
        window.clear(Color::Black);

        // Display the wave complete screen
        if (waveComplete) {

            Text waveText;
            waveText.setFont(fnt);
            waveText.setString("WAVE COMPLETE!");
            waveText.setCharacterSize(40);
            waveText.setFillColor(Color::Green);

            Vector2f waveSize = GetTextSize(waveText);
            waveText.setPosition(
                400 - waveSize.x / 2,
                230
            );
            window.draw(waveText);

            // Display final score
            Text finalScore;
            finalScore.setFont(fnt);
            finalScore.setString("FINAL SCORE: " + to_string(score));
            finalScore.setCharacterSize(25);

            Vector2f scoreSize = GetTextSize(finalScore);
            finalScore.setPosition(
                400 - scoreSize.x / 2,
                300
            );
            window.draw(finalScore);

        } else {
            window.draw(player);
            if (drawingBullet) {
                window.draw(bullet);
            }
            // Draw all remaining mushrooms
            for (int i = 0; i < (int)mushroomObjects.size(); i++) {

                // Skip destroyed mushrooms
                if (mushroomObjects[i] == nullptr) {
                    continue;
                }

                Sprite mushroomSprite;

                // Get the number of hits this mushroom has taken
                int damage = mushroomHits[i];

                // Choose normal or ice mushroom texture
                if (i == freezeMushroomIndex) {
                    mushroomSprite.setTexture(iceShroomTex[damage]);
                }
                else {
                    mushroomSprite.setTexture(mushroomTex[damage]);
                }

                // Scale the 8x8 sprite to 24x24
                mushroomSprite.setOrigin(4.0f, 4.0f);
                mushroomSprite.setScale(3.0f, 3.0f);

                // Position it over the existing physics rectangle
                mushroomSprite.setPosition(
                    mushroomObjects[i]->getCenter()
                );

                window.draw(mushroomSprite);
            }
            // Draw all centipede groups
            for (CentipedeGroup& group : centipedes) {
                for (int i = 0; i < (int)group.segments.size(); i++) {

                    RectangleShape& segment = group.segments[i];

                    Sprite segmentSprite;

                    // Select the correct sprite
                    if (freezeMS > 0) {
                        if (i == 0) {
                            segmentSprite.setTexture(headFrozenTex);
                        }
                        else {
                            segmentSprite.setTexture(bodyFrozenTex);
                        }
                    }
                    else {
                        if (i == 0) {
                            segmentSprite.setTexture(headTex);
                        }
                        else {
                            segmentSprite.setTexture(bodyTex);
                        }
                    }

                    segmentSprite.setOrigin(3.5f, 4.0f);
                    segmentSprite.setScale(3.0f, 3.0f);

                    // Center sprite on the existing segment
                    Vector2f pos = segment.getPosition();
                    segmentSprite.setPosition(pos.x + 10, pos.y + 10);

                    // Default to the group's horizontal direction
                    Vector2f direction(group.direction * 20.0f, 0);

                    // Determine direction from neighboring segments
                    if (i + 1 < (int)group.segments.size()) {
                        direction = pos - group.segments[i + 1].getPosition();
                    }
                    else if (i > 0) {
                        direction = group.segments[i - 1].getPosition() - pos;
                    }

                    // Original sprite faces left
                    if (direction.y == GRID_SIZE) {
                        segmentSprite.setRotation(-90.0f);
                    }
                    else if (direction.y == -GRID_SIZE) {
                        segmentSprite.setRotation(90.0f);
                    }
                    else if (direction.x > 0) {
                        segmentSprite.setScale(-3.0f, 3.0f);
                    }
                    window.draw(segmentSprite);
                }
            }
            // Draw the spider
            if (spiderActive) {
                window.draw(spider);
            }
            // Draw the score
            Text scoreText;
            scoreText.setString("SCORE: " + to_string(score));
            scoreText.setFont(fnt);
            scoreText.setPosition(Vector2f(
                790 - GetTextSize(scoreText).x, 5
            ));
            window.draw(scoreText);

            // Draw the remaining lives
            Text livesText;
            livesText.setString("LIVES: " + to_string(lives));
            livesText.setFont(fnt);
            livesText.setPosition(Vector2f(10, 5));
            window.draw(livesText);
            window.draw(livesText);

            // Display game over
            if (lives <= 0) {
                Text gameOverText;
                gameOverText.setString("GAME OVER");
                gameOverText.setFont(fnt);

                Vector2f sz = GetTextSize(gameOverText);
                gameOverText.setPosition(
                    400 - (sz.x / 2),
                    300 - (sz.y / 2)
                );

                window.draw(gameOverText);
            }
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
