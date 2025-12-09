#include "../include/Game.h"
#include <iostream>

Game::Game() 
    : window(sf::VideoMode(800, 600), "Donkey Kong")
    , score(0)
    , lives(3)
    , level(1)
    , gameOver(false)
    , gameState(GameState::MENU)
    , barrelSpawnTime(3.0f)
    , SCALE(30.0f)
{
    window.setFramerateLimit(60);
    
    // Create Box2D world with gravity
    b2WorldDef worldDef = b2DefaultWorldDef();
    worldDef.gravity = {0.0f, 9.8f};
    worldId = b2CreateWorld(&worldDef);
    
    // Initialize audio manager
    audioManager = AudioManager::getInstance();
    
    // Create menu
    menu = std::make_unique<Menu>();
    
    // Load assets
    loadAssets();
    
    setupWorld();
}

Game::~Game() {
    b2DestroyWorld(worldId);
}

void Game::run() {
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        
        processEvents();
        
        if (!gameOver) {
            update(dt);
        }
        
        render();
    }
}

void Game::processEvents() {
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window.close();
        }
        
        if (gameState == GameState::MENU) {
            handleMenuInput(event);
        }
        else if (gameState == GameState::PLAYING) {
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Escape) {
                    pauseGame();
                }
            }
        }
        else if (gameState == GameState::PAUSED) {
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Escape) {
                    resumeGame();
                }
                if (event.key.code == sf::Keyboard::M) {
                    gameState = GameState::MENU;
                    audioManager->stopMusic();
                }
            }
        }
        else if (gameState == GameState::GAME_OVER) {
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::R) {
                    startGame();
                }
                if (event.key.code == sf::Keyboard::M) {
                    gameState = GameState::MENU;
                }
            }
        }
    }
}

void Game::update(float dt) {
    if (gameState == GameState::MENU) {
        menu->update();
        return;
    }
    
    if (gameState != GameState::PLAYING) {
        return;
    }
    
    // Update physics
    b2World_Step(worldId, dt, 4);
    
    // Handle player input
    player->handleInput(dt);
    player->update(dt);
    
    // Update Donkey Kong
    if (donkeyKong) {
        donkeyKong->update(dt);
        
        // Spawn barrels from DK
        if (donkeyKong->shouldThrowBarrel()) {
            spawnBarrel();
            donkeyKong->resetThrowTimer();
            audioManager->playSound("barrel_roll");
        }
    }
    
    // Update Princess
    if (princess) {
        princess->update(dt);
        
        // Check if player reached princess (win condition)
        sf::FloatRect playerBounds = player->getBounds();
        if (playerBounds.intersects(princess->getBounds())) {
            winLevel();
        }
    }
    
    // Update barrels
    for (auto it = barrels.begin(); it != barrels.end();) {
        (*it)->update(dt);
        
        // Remove barrels that fall off screen
        b2Vec2 pos = b2Body_GetPosition((*it)->getBodyId());
        if (pos.y * SCALE > 650) {
            it = barrels.erase(it);
        } else {
            ++it;
        }
    }
    
    checkCollisions();
    
    // Update UI
    scoreText.setString("Score: " + std::to_string(score));
    livesText.setString("Lives: " + std::to_string(lives));
    levelText.setString("Level: " + std::to_string(level));
}

void Game::render() {
    window.clear(sf::Color::Black);
    
    if (gameState == GameState::MENU) {
        menu->render(window);
        window.display();
        return;
    }
    
    // Draw background
    if (backgroundTexture.getSize().x > 0) {
        window.draw(backgroundSprite);
    }
    
    // Render platforms
    for (auto& platform : platforms) {
        platform->render(window);
    }
    
    // Render ladders
    for (auto& ladder : ladders) {
        ladder->render(window);
    }
    
    // Render Donkey Kong
    if (donkeyKong) {
        donkeyKong->render(window);
    }
    
    // Render Princess
    if (princess) {
        princess->render(window);
    }
    
    // Render barrels
    for (auto& barrel : barrels) {
        barrel->render(window);
    }
    
    // Render player
    if (player) {
        player->render(window);
    }
    
    // Render UI
    if (font.getInfo().family != "") {
        window.draw(scoreText);
        window.draw(livesText);
        window.draw(levelText);
    }
    
    // Render game state overlays
    if (gameState == GameState::PAUSED) {
        sf::RectangleShape overlay(sf::Vector2f(800, 600));
        overlay.setFillColor(sf::Color(0, 0, 0, 150));
        window.draw(overlay);
        
        if (font.getInfo().family != "") {
            sf::Text pauseText;
            pauseText.setFont(font);
            pauseText.setString("PAUSADO\n\nESC - Continuar\nM - Menu");
            pauseText.setCharacterSize(48);
            pauseText.setFillColor(sf::Color::White);
            pauseText.setPosition(250, 200);
            window.draw(pauseText);
        }
    }
    else if (gameState == GameState::GAME_OVER) {
        sf::RectangleShape overlay(sf::Vector2f(800, 600));
        overlay.setFillColor(sf::Color(0, 0, 0, 200));
        window.draw(overlay);
        
        if (font.getInfo().family != "") {
            sf::Text gameOverText;
            gameOverText.setFont(font);
            gameOverText.setString("GAME OVER!\n\nR - Reintentar\nM - Menu");
            gameOverText.setCharacterSize(48);
            gameOverText.setFillColor(sf::Color::Red);
            gameOverText.setPosition(200, 200);
            window.draw(gameOverText);
        }
    }
    
    window.display();
}

void Game::setupWorld() {
    // Create player at starting position
    player = std::make_unique<Player>(worldId, 100.0f, 500.0f, SCALE);
    
    // Clear existing platforms and ladders
    platforms.clear();
    ladders.clear();
    
    // Create platforms (Donkey Kong style levels)
    // Ground is solid, all others are one-way (can pass through from below)
    platforms.push_back(std::make_unique<Platform>(worldId, 400, 550, 800, 20, SCALE, false)); // Ground (solid)
    platforms.push_back(std::make_unique<Platform>(worldId, 400, 450, 600, 20, SCALE, true)); // Level 1 (one-way)
    platforms.push_back(std::make_unique<Platform>(worldId, 400, 350, 650, 20, SCALE, true)); // Level 2 (one-way)
    platforms.push_back(std::make_unique<Platform>(worldId, 400, 250, 600, 20, SCALE, true)); // Level 3 (one-way)
    platforms.push_back(std::make_unique<Platform>(worldId, 400, 150, 500, 20, SCALE, true)); // Level 4 (one-way)
    platforms.push_back(std::make_unique<Platform>(worldId, 400, 50, 300, 20, SCALE, true));  // Top level (one-way)
    
    // Create ladders that actually connect platforms
    ladders.push_back(std::make_unique<Ladder>(150, 470, 30, 80, SCALE));  // Ground to Level 1
    ladders.push_back(std::make_unique<Ladder>(650, 370, 30, 80, SCALE));  // Level 1 to Level 2
    ladders.push_back(std::make_unique<Ladder>(200, 270, 30, 80, SCALE));  // Level 2 to Level 3
    ladders.push_back(std::make_unique<Ladder>(600, 170, 30, 80, SCALE));  // Level 3 to Level 4
    ladders.push_back(std::make_unique<Ladder>(350, 70, 30, 80, SCALE));   // Level 4 to Top
    
    // Create Donkey Kong at the top
    donkeyKong = std::make_unique<DonkeyKong>(100.0f, 30.0f, SCALE);
    
    // Create Princess at the top
    princess = std::make_unique<Princess>(500.0f, 30.0f, SCALE);
}

void Game::spawnBarrel() {
    // Spawn barrel from Donkey Kong's position
    if (donkeyKong) {
        sf::Vector2f dkPos = donkeyKong->getPosition();
        barrels.push_back(std::make_unique<Barrel>(worldId, dkPos.x + 30, dkPos.y, SCALE));
    }
}

void Game::checkCollisions() {
    // Check player-ladder collision
    player->setOnLadder(false);
    sf::FloatRect playerBounds = player->getBounds();
    
    for (auto& ladder : ladders) {
        if (playerBounds.intersects(ladder->getBounds())) {
            player->setOnLadder(true);
            break;
        }
    }
    
    // Handle one-way platform collisions
    b2Vec2 playerPos = b2Body_GetPosition(player->getBodyId());
    b2Vec2 playerVel = b2Body_GetLinearVelocity(player->getBodyId());
    float playerBottom = (playerPos.y * SCALE) + 15.0f; // Bottom of player (height/2)
    
    for (auto& platform : platforms) {
        if (platform->isOneWayPlatform()) {
            float platformTop = platform->getTop();
            sf::FloatRect platBounds = platform->getBounds();
            
            // Check if player is landing on platform from above
            if (playerVel.y >= 0 && // Moving down or stationary
                playerBottom >= platformTop - 5 && playerBottom <= platformTop + 10 && // Near platform top
                playerBounds.left + playerBounds.width > platBounds.left &&
                playerBounds.left < platBounds.left + platBounds.width) {
                
                // Stop the player on the platform
                b2Vec2 newPos = playerPos;
                newPos.y = (platformTop - 15.0f) / SCALE;
                b2Body_SetTransform(player->getBodyId(), newPos, b2Body_GetRotation(player->getBodyId()));
                
                b2Vec2 newVel = playerVel;
                newVel.y = 0;
                b2Body_SetLinearVelocity(player->getBodyId(), newVel);
                player->setOnGround(true);
            }
        }
    }
    
    // Check player-barrel collision
    for (auto& barrel : barrels) {
        if (playerBounds.intersects(barrel->getBounds())) {
            gameOverScreen();
            return;
        }
    }
    
    // Check if player falls off
    if (playerPos.y * SCALE > 600) {
        gameOverScreen();
    }
}

void Game::updateScore(int points) {
    score += points;
}

void Game::loadAssets() {
    // Try to load background
    if (backgroundTexture.loadFromFile("assets/textures/background.png")) {
        backgroundSprite.setTexture(backgroundTexture);
        // Auto-escalar al tamaño de la ventana (800x600)
        float scaleX = 800.0f / backgroundTexture.getSize().x;
        float scaleY = 600.0f / backgroundTexture.getSize().y;
        backgroundSprite.setScale(scaleX, scaleY);
        std::cout << "Background texture loaded: " << backgroundTexture.getSize().x << "x" << backgroundTexture.getSize().y 
                  << " scaled to: 800x600" << std::endl;
    }
    
    // Load sounds
    audioManager->loadSound("jump", "assets/sounds/jump.wav");
    audioManager->loadSound("barrel_roll", "assets/sounds/barrel_roll.wav");
    audioManager->loadSound("game_over", "assets/sounds/game_over.wav");
    audioManager->loadSound("win", "assets/sounds/win.wav");
    audioManager->loadSound("menu_select", "assets/sounds/menu_select.wav");
    
    // Load music
    audioManager->loadMusic("assets/music/game_music.ogg");
    
    // Load font
    if (!font.loadFromFile("assets/fonts/arial.ttf")) {
        std::cerr << "Warning: Could not load font" << std::endl;
    }
    
    // Setup UI text
    scoreText.setFont(font);
    scoreText.setCharacterSize(24);
    scoreText.setFillColor(sf::Color::White);
    scoreText.setPosition(10, 10);
    
    livesText.setFont(font);
    livesText.setCharacterSize(24);
    livesText.setFillColor(sf::Color::Red);
    livesText.setPosition(10, 40);
    
    levelText.setFont(font);
    levelText.setCharacterSize(24);
    levelText.setFillColor(sf::Color::Yellow);
    levelText.setPosition(10, 70);
}

void Game::startGame() {
    gameState = GameState::PLAYING;
    score = 0;
    lives = 3;
    level = 1;
    gameOver = false;
    barrels.clear();
    resetLevel();
    audioManager->playMusic(true);
}

void Game::pauseGame() {
    gameState = GameState::PAUSED;
    audioManager->pauseMusic();
}

void Game::resumeGame() {
    gameState = GameState::PLAYING;
    audioManager->resumeMusic();
}

void Game::resetLevel() {
    barrels.clear();
    setupWorld();
}

void Game::gameOverScreen() {
    gameState = GameState::GAME_OVER;
    audioManager->stopMusic();
    audioManager->playSound("game_over");
    
    if (lives > 0) {
        lives--;
        if (lives > 0) {
            // Restart level after a delay
            resetLevel();
            gameState = GameState::PLAYING;
        }
    }
}

void Game::winLevel() {
    gameState = GameState::WIN;
    audioManager->playSound("win");
    level++;
    score += 1000;
    
    // After celebration, start next level
    resetLevel();
    gameState = GameState::PLAYING;
}

void Game::handleMenuInput(sf::Event& event) {
    menu->handleInput(event);
    
    if (menu->getState() == MenuState::PLAYING) {
        startGame();
    }
    
    // Update audio volumes from menu
    audioManager->setMusicVolume(menu->getMusicVolume());
    audioManager->setSoundVolume(menu->getSoundVolume());
}
