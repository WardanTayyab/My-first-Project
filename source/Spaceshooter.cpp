#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include <fstream>
#include <vector>

using namespace sf;
using namespace std;

// Data Structures

void saveHighScore(int highScore)
{
    ofstream file("highscore.txt");
    if (file.is_open())
    {
        file << highScore;
        file.close();
    }
}

int loadHighScore()
{
    ifstream file("highscore.txt");
    int hs = 0;
    if (file.is_open())
    {
        file >> hs;
        file.close();
    }
    return hs;
}

struct GameAssets
{
    Texture enemyTex;
    Texture bgTex;
    Texture bulletTex;
    Texture playerTex;
    Font font;

    // Audio
    SoundBuffer gameOverBuffer;
    Sound gameOverSound;
    Music music;

    // Hit Sound Assets
    SoundBuffer hitBuffer;
    Sound hitSound;
};

struct GameState
{
    Sprite background;
    Sprite player;
    vector<Sprite> enemies;
    vector<Sprite> bullets;
    Text hud;
    Text menuText;

    int level;
    int score;
    int lives;
    int highScore;

    float enemySpeed;
    float bulletSpeed;
    float shootDelay;
    float minShootDelay;

    Clock shootClock;
    Clock dtClock;

    bool isRunning;
    bool isGameOver;
    bool showMenu;
    bool showInGameMenu;
};

// Function Prototypes
bool loadAssets(GameAssets& assets);
void initGame(GameState& state, GameAssets& assets, RenderWindow& window);
void resetGameLogic(GameState& state, GameAssets& assets, RenderWindow& window);
void handleInput(RenderWindow& window, GameState& state, GameAssets& assets);
void updateGame(RenderWindow& window, GameState& state, GameAssets& assets);
void renderGame(RenderWindow& window, GameState& state);
void spawnEnemy(GameState& state, const Texture& texture);
void saveGame(const GameState& state);
bool loadGame(GameState& state, GameAssets& assets);

// Main 

int main()
{
    srand(static_cast<unsigned>(time(0)));
    RenderWindow window(VideoMode(1280, 720), "Space Shooter");
    window.setFramerateLimit(60);

    GameAssets assets;
    GameState state;

    if (!loadAssets(assets))
    {
        cerr << "Failed to load one or more assets. Exiting." << endl;
        return -1;
    }

    initGame(state, assets, window);

    while (window.isOpen())
    {
        handleInput(window, state, assets);
        updateGame(window, state, assets);
        renderGame(window, state);
    }

    return 0;
}

// Function Definitions

void saveGame(const GameState& state)
{
    ofstream file("savegame.txt");
    if (file.is_open())
    {
        file << state.score << " " << state.level << " " << state.lives << " " << state.highScore << "\n";
        file << state.enemySpeed << " " << state.bulletSpeed << " " << state.shootDelay << "\n";
        file << state.player.getPosition().x << " " << state.player.getPosition().y << "\n";

        file << state.enemies.size() << "\n";
        for (const auto& e : state.enemies)
            file << e.getPosition().x << " " << e.getPosition().y << "\n";

        file << state.bullets.size() << "\n";
        for (const auto& b : state.bullets)
            file << b.getPosition().x << " " << b.getPosition().y << "\n";

        saveHighScore(state.highScore);

        cout << "GAME SAVED SUCCESSFULLY!" << endl;
        file.close();
    }
    else {
        cout << "Unable to save game!" << endl;
    }
}

bool loadGame(GameState& state, GameAssets& assets)
{
    ifstream file("savegame.txt");
    if (file.is_open())
    {
        if (!(file >> state.score >> state.level >> state.lives >> state.highScore))
            return false;
        if (!(file >> state.enemySpeed >> state.bulletSpeed >> state.shootDelay))
            return false;

        float px, py;
        if (!(file >> px >> py)) return false;
        state.player.setPosition(px, py);

        size_t enemyCount;
        if (!(file >> enemyCount)) return false;

        state.enemies.clear();
        for (size_t i = 0; i < enemyCount; i++)
        {
            float ex, ey;
            if (!(file >> ex >> ey)) return false;

            Sprite e(assets.enemyTex);
            e.setScale(0.2f, 0.2f);
            e.setPosition(ex, ey);
            state.enemies.push_back(e);
        }

        size_t bulletCount;
        if (!(file >> bulletCount)) return false;

        state.bullets.clear();
        for (size_t i = 0; i < bulletCount; i++)
        {
            float bx, by;
            if (!(file >> bx >> by)) return false;

            Sprite b(assets.bulletTex);


            b.setScale(0.07f, 0.07f);
            FloatRect bBounds = b.getLocalBounds();
            b.setOrigin(bBounds.width / 2.0f, bBounds.height / 2.0f);

            b.setPosition(bx, by);
            state.bullets.push_back(b);
        }

        file.close();
        cout << "GAME LOADED SUCCESSFULLY!" << endl;

        int externalHS = loadHighScore();
        if (externalHS > state.highScore)
            state.highScore = externalHS;

        state.isRunning = true;
        state.showMenu = false;
        state.isGameOver = false;
        state.showInGameMenu = false;

        state.dtClock.restart();
        state.shootClock.restart();

        return true;
    }
    else
    {
        cout << "No save file found" << endl;
        return false;
    }
}

bool loadAssets(GameAssets& assets)
{
    bool ok = true;

    if (!assets.enemyTex.loadFromFile("plane.png")) { cerr << "Failed to load plane.png\n"; ok = false; }
    if (!assets.bgTex.loadFromFile("space.png")) { cerr << "Failed to load space.png\n"; ok = false; }
    if (!assets.bulletTex.loadFromFile("bullets.png")) { cerr << "Failed to load bullets.png\n"; ok = false; }
    if (!assets.playerTex.loadFromFile("jahaz.png")) { cerr << "Failed to load jahaz.png\n"; ok = false; }
    if (!assets.font.loadFromFile("arial.ttf")) { cerr << "Failed to load arial.ttf\n"; ok = false; }

    if (!assets.music.openFromFile("background.ogg")) {
        cerr << "Music failed to open\n";
    }
    else {
        assets.music.setLoop(true);
        assets.music.setVolume(50.f);
    }

    if (!assets.gameOverBuffer.loadFromFile("gameover.ogg")) {
        cerr << "Game over sound failed\n";
    }
    else {
        assets.gameOverSound.setBuffer(assets.gameOverBuffer);
        assets.gameOverSound.setVolume(80.f);
    }

    // Load Hit Sound
    if (!assets.hitBuffer.loadFromFile("explosion.wav")) {
        cerr << "Explosion sound failed (explosion.wav). Hit sound disabled.\n";
    }
    else {
        assets.hitSound.setBuffer(assets.hitBuffer);
        assets.hitSound.setVolume(60.f);
    }

    return ok;
}

void initGame(GameState& state, GameAssets& assets, RenderWindow& window)
{
    state.background.setTexture(assets.bgTex);

    FloatRect bgBounds = state.background.getLocalBounds();
    if (bgBounds.width > 0 && bgBounds.height > 0)
    {
        float sx = (float)window.getSize().x / bgBounds.width;
        float sy = (float)window.getSize().y / bgBounds.height;
        state.background.setScale(sx, sy);
    }

    state.player.setTexture(assets.playerTex);
    state.player.setOrigin(
        state.player.getLocalBounds().width / 2,
        state.player.getLocalBounds().height / 2
    );
    state.player.setScale(0.25f, 0.25f);

    state.hud.setFont(assets.font);
    state.hud.setCharacterSize(28);
    state.hud.setFillColor(Color::Green);
    state.hud.setPosition(10, 10);

    state.menuText.setFont(assets.font);
    state.menuText.setCharacterSize(40);
    state.menuText.setFillColor(Color::Yellow);
    state.menuText.setPosition(300, 250);

    state.highScore = loadHighScore();

    state.showMenu = true;
    state.isRunning = false;
    state.isGameOver = false;
    state.showInGameMenu = false;

    state.level = 1;
    state.score = 0;
    state.lives = 3;
    state.enemySpeed = 150.0f;
    state.bulletSpeed = 250.0f;
    state.shootDelay = 0.2f;
    state.minShootDelay = 0.07f;
}

void resetGameLogic(GameState& state, GameAssets& assets, RenderWindow& window)
{
    if (assets.gameOverSound.getStatus() == Sound::Playing)
        assets.gameOverSound.stop();
    if (assets.music.getStatus() != Music::Playing)
        assets.music.play();

    state.level = 1;
    state.score = 0;
    state.lives = 3;
    state.enemySpeed = 150.0f;
    state.bulletSpeed = 250.0f;
    state.shootDelay = 0.2f;
    state.minShootDelay = 0.07f;

    state.enemies.clear();
    state.bullets.clear();

    for (int i = 0; i < 3; i++) spawnEnemy(state, assets.enemyTex);

    state.player.setPosition(window.getSize().x / 2.f, window.getSize().y - 45.f);
    state.isRunning = true;
    state.isGameOver = false;
    state.showMenu = false;
    state.showInGameMenu = false;

    state.dtClock.restart();
    state.shootClock.restart();
}
void spawnEnemy(GameState& state, const Texture& texture)
{
    Sprite d(texture);
    d.setScale(0.2f, 0.2f);

    static vector<float> slots = { 80, 180, 280, 380, 480, 580, 680, 780, 880 };

    int index = rand() % slots.size();
    float x = slots[index];

    float y = -(rand() % 300 + 100);

    d.setPosition(x, y);
    state.enemies.push_back(d);
}


void handleInput(RenderWindow& window, GameState& state, GameAssets& assets)
{
    Event event;
    while (window.pollEvent(event))
    {
        if (event.type == Event::Closed) window.close();

        if (event.type == Event::KeyPressed)
        {
            if (state.showMenu)
            {
                if (event.key.code == Keyboard::S)
                    resetGameLogic(state, assets, window);
                if (event.key.code == Keyboard::E)
                    window.close();
                if (event.key.code == Keyboard::L)
                {
                    if (loadGame(state, assets)) {
                        if (assets.music.getStatus() != Music::Playing)
                            assets.music.play();
                    }
                }
            }
            else if (state.isGameOver)
            {
                if (event.key.code == Keyboard::Y) resetGameLogic(state, assets, window);
                if (event.key.code == Keyboard::N) window.close();
            }
            else if (state.isRunning)
            {
                if (event.key.code == Keyboard::Escape)
                {
                    state.showInGameMenu = true;
                    assets.music.pause();
                }

                if (state.showInGameMenu)
                {
                    if (event.key.code == Keyboard::R) {
                        state.showInGameMenu = false;
                        assets.music.play();
                    }
                    if (event.key.code == Keyboard::Q) {
                        state.isRunning = false;
                        state.showMenu = true;
                        state.showInGameMenu = false;
                        assets.music.stop();
                    }
                    if (event.key.code == Keyboard::N)
                        resetGameLogic(state, assets, window);
                    if (event.key.code == Keyboard::F5)
                        saveGame(state);
                    if (event.key.code == Keyboard::L)
                        if (loadGame(state, assets)) assets.music.play();
                }
            }
        }
    }
}

void updateGame(RenderWindow& window, GameState& state, GameAssets& assets)
{
    if (state.showMenu || state.isGameOver || state.showInGameMenu || !state.isRunning)
        return;

    float dt = state.dtClock.restart().asSeconds();
    float playerSpeed = 300.0f;

    // Movement
    float movex = 0, movey = 0;
    if (Keyboard::isKeyPressed(Keyboard::A) || Keyboard::isKeyPressed(Keyboard::Left)) movex -= 1;
    if (Keyboard::isKeyPressed(Keyboard::D) || Keyboard::isKeyPressed(Keyboard::Right)) movex += 1;
    if (Keyboard::isKeyPressed(Keyboard::S) || Keyboard::isKeyPressed(Keyboard::Down)) movey += 1;
    if (Keyboard::isKeyPressed(Keyboard::W) || Keyboard::isKeyPressed(Keyboard::Up)) movey -= 1;

    state.player.move(movex * playerSpeed * dt, movey * playerSpeed * dt);

    Vector2f pos = state.player.getPosition();
    float hw = state.player.getGlobalBounds().width / 2;
    float hh = state.player.getGlobalBounds().height / 2;

    if (pos.x - hw < 0) pos.x = hw;
    if (pos.x + hw > window.getSize().x) pos.x = window.getSize().x - hw;
    if (pos.y - hh < 0) pos.y = hh;
    if (pos.y + hh > window.getSize().y) pos.y = window.getSize().y - hh;

    state.player.setPosition(pos);

    // Shooting
    if (Keyboard::isKeyPressed(Keyboard::Space)
        && state.shootClock.getElapsedTime().asSeconds() > state.shootDelay)
    {
        Sprite bullet(assets.bulletTex);


        bullet.setScale(0.07f, 0.07f);


        FloatRect bBounds = bullet.getLocalBounds();
        bullet.setOrigin(bBounds.width / 2.0f, bBounds.height / 2.0f);


        bullet.setPosition(state.player.getPosition().x, state.player.getPosition().y - 45);

        state.bullets.push_back(bullet);
        state.shootClock.restart();
    }

    for (size_t i = 0; i < state.bullets.size(); i++)
    {
        state.bullets[i].move(0, -state.bulletSpeed * dt);
        if (state.bullets[i].getPosition().y < -50)
        {
            state.bullets.erase(state.bullets.begin() + i);
            i--;
        }
    }

    // Enemy Movement
    for (auto& e : state.enemies)
    {
        e.move(0, state.enemySpeed * dt);
        if (e.getPosition().y > window.getSize().y + 50)
            e.setPosition(rand() % 800 + 50, -50);
    }

    // Collision: Bullet vs Enemy
    for (size_t i = 0; i < state.bullets.size();)
    {
        bool hit = false;
        for (size_t j = 0; j < state.enemies.size(); j++)
        {
            if (state.bullets[i].getGlobalBounds().intersects(state.enemies[j].getGlobalBounds()))
            {
                state.bullets.erase(state.bullets.begin() + i);
                hit = true;

                if (assets.hitSound.getBuffer() != nullptr) {
                    assets.hitSound.play();
                }

                state.enemies[j].setPosition(rand() % 900 + 50, -50);
                state.score++;

                if (state.score > state.highScore)
                {
                    state.highScore = state.score;
                    saveHighScore(state.highScore);
                }

                // Level Up Logic
                int maxLevel = 13;
                int scorePerLevel = 50;
                int newLevel = min((state.score / scorePerLevel) + 1, maxLevel);

                if (newLevel > state.level)
                {
                    state.level = newLevel;
                    state.enemySpeed += 40;
                    spawnEnemy(state, assets.enemyTex);
                    state.bulletSpeed += 80;
                    state.shootDelay -= 0.02f;
                    if (state.shootDelay < state.minShootDelay)
                        state.shootDelay = state.minShootDelay;
                }
                break;
            }
        }
        if (!hit) i++;
    }

    for (auto& e : state.enemies)
    {
        FloatRect pBounds = state.player.getGlobalBounds();
        FloatRect eBounds = e.getGlobalBounds();

        float r = 0.26f;
        pBounds.left += pBounds.width * r / 2;
        pBounds.width *= (1 - r);
        pBounds.top += pBounds.height * r / 2;
        pBounds.height *= (1 - r);

        eBounds.left += eBounds.width * r / 2;
        eBounds.width *= (1 - r);
        eBounds.top += eBounds.height * r / 2;
        eBounds.height *= (1 - r);

        if (pBounds.intersects(eBounds)) {
            state.lives--;
            e.setPosition(rand() % 900 + 50, -50);
        }
    }

    if (state.lives <= 0)
    {
        if (!state.isGameOver)
        {
            if (assets.music.getStatus() == Music::Playing)
                assets.music.stop();

            if (assets.gameOverSound.getBuffer() != nullptr) {
                assets.gameOverSound.stop();
                assets.gameOverSound.play();
            }
        }

        saveHighScore(state.highScore);
        state.isRunning = false;
        state.isGameOver = true;
    }

    state.hud.setString(
        "Score: " + to_string(state.score) +
        "    Level: " + to_string(state.level) +
        "    Lives: " + to_string(state.lives) +
        "    High Score: " + to_string(state.highScore) +
        "\t \t \t \t \tESC:Pause"
    );
}

void renderGame(RenderWindow& window, GameState& state)
{
    window.clear();
    window.draw(state.background);

    if (state.showMenu)
    {
        // High Score on Main Menu
        state.menuText.setString(
            "High Score: " + to_string(state.highScore) + "\n\n" +
            "S. Start Game\n" +
            "E. Exit\n" +
            "L. Load Game\n\n" +
            "Select an option"
        );
        window.draw(state.menuText);
    }
    else if (state.isGameOver)
    {
        state.menuText.setString(
            "GAME OVER!\nScore: " + to_string(state.score) +
            "\nHigh Score: " + to_string(state.highScore) +
            "\nStart New? (Y/N)"
        );
        window.draw(state.menuText);
    }
    else if (state.showInGameMenu)
    {
        state.menuText.setString(
            "GAME MENU\nR: Resume   Q: Quit\nN: New Game\n\nF5: Save Game\nL: Load Game"
        );
        window.draw(state.menuText);
    }
    else
    {
        window.draw(state.player);

        for (const auto& e : state.enemies)
            window.draw(e);

        for (const auto& b : state.bullets)
            window.draw(b);

        window.draw(state.hud);
    }

    window.display();
}