#define _CRT_SECURE_NO_WARNINGS
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <deque>
#include <random>
#include <string>
#include <iostream>
#include <algorithm>
#include <cmath>

enum class GameState { MainMenu, DifficultyMenu, HowToPlayMenu, Aiming, Playing, Paused, GameOver, Victory };
enum class BuffType { None, Penetrate, Split, ShieldBar, Heal, Damage };
enum class BrickType { Normal, Red, Blue, Purple, Green, Black };

struct Ball {
    sf::CircleShape shape; sf::Vector2f velocity;
    bool isPenetrating = false, isMain = true;
    int hitCounter = 0, bounceCount = 0;
};
struct Brick {
    sf::RectangleShape shape; BrickType type = BrickType::Normal;
    bool isDestroyed = false; int health = 1;
};
struct Paddle { sf::RectangleShape shape; float speed = 400.f; };
struct Boss {
    sf::RectangleShape shape; sf::Vector2f velocity;
    int health = 20, maxHealth = 20; bool canAttack = false;
    sf::Clock moveTimer, hurtClock, boostTimer;
    float moveInterval = 1.2f, hurtCooldown = 0.25f, boostDuration = 5.f, baseSpeed = 150.f;
    bool isSpawned = false, speedBoostActive = false;
};
struct BuffBall { sf::CircleShape shape; BuffType type; };
struct ShieldOffset { sf::Vector2f offset; Brick brick; };
struct ActiveBuff { BuffType type; sf::Clock timer; float duration; };
struct Particle { sf::CircleShape shape; sf::Vector2f velocity; float lifetime, maxLifetime; };

class Game {
private:
    sf::RenderWindow window;
    GameState state = GameState::MainMenu;
    const float LOGIC_WIDTH = 800.f, LOGIC_HEIGHT = 600.f;
    sf::View gameView;

    std::vector<sf::RectangleShape> menuButtons;
    std::vector<sf::Text> menuTexts;
    sf::Font font;

    std::vector<Ball> balls;
    std::vector<Brick> bricks;
    std::vector<BuffBall> buffBalls;
    Paddle paddle;
    Boss boss;
    std::vector<ShieldOffset> bossShields;

    sf::RectangleShape shieldBar;
    bool hasShieldBar = false;

    std::vector<ActiveBuff> activeBuffs;
    const float buffDuration = 5.f;

    std::vector<Particle> particles;

    int combo = 0, lives = 20, maxLives = 20, difficulty = 0;
    int totalBricks = 0, destroyedBricks = 0, lastTriggerHealthPercent = 100;

    std::deque<sf::Vector2f> ballTrail;
    std::mt19937 rng{ std::random_device{}() };

    sf::Color bgTopColor = sf::Color(20, 20, 60);
    const sf::Color bgBottomColor = sf::Color::Black;

    sf::RectangleShape comboOverlay;
    sf::Color currentOverlayColor = sf::Color::Transparent;

    bool isDragging = false;
    sf::Vector2f dragStart, dragCurrent;
    sf::VertexArray aimLine;
    float maxDragLength = 150.f, minLaunchSpeed = 200.f, maxLaunchSpeed = 600.f;
    float maxBallSpeed = 700.f, speedIncreaseFactor = 1.02f;

    sf::Texture bgTexture;
    sf::Texture bgTexture2;
    sf::Texture paddleTexture, ballTexture, bossTexture;
    sf::Texture brickTextures[6];
    sf::Texture bossShieldTexture;
    sf::Texture buffTextures[5];

    sf::Vector2f bossBaseScale{ 1.f, 1.f };
    sf::Vector2f shieldBaseScale{ 1.f, 1.f };

    sf::Music bgMusic;
    sf::SoundBuffer sbHitPaddle, sbHitBrick, sbHitShield, sbHitBoss;
    sf::SoundBuffer sbPickupBuff, sbPickupDamage, sbMenuClick;
    sf::Sound sndHitPaddle, sndHitBrick, sndHitShield, sndHitBoss;
    sf::Sound sndPickupBuff, sndPickupDamage, sndMenuClick;

    bool bossTransition = false;
    float bossTransTimer = 0.f;
    int bossTransPhase = 0;
    float bg2Alpha = 0.f;
    sf::RectangleShape blackOverlay;
    sf::Text transitionText;
    sf::Vector2f bossSpawnPosition;

    void initMainMenu();
    void initDifficultyMenu();
    void initHowToPlayMenu();
    void initGame();
    void generateBricks();
    void handleMenuInput(const sf::Event& e);
    void handleAimingInput(const sf::Event& e);
    void handleGameInput(const sf::Event& e);
    void handlePausedInput(const sf::Event& e);
    void handleGameOverInput(const sf::Event& e);
    void handleVictoryInput(const sf::Event& e);
    void updateMenu(float dt);
    void updateAiming(float dt);
    void updateGame(float dt);
    void updateBossTransition(float dt);
    void renderMenu();
    void renderAiming();
    void renderGame();
    void checkCollisions();
    void applyBuff(BuffType type);
    void updateBackgroundColor();
    void updateComboOverlay();
    void resetBallForAiming();
    void setBallVelocityFromDrag();
    void removeExpiredBalls();
    void drawBackground();
    void updateViewport();
    void updateBossMovement(float dt);
    void spawnBossShields();
    void tryTriggerBossPhase();
    void dropBuffFromPosition(sf::Vector2f pos, BuffType forcedType = BuffType::None);
    void dropTwoRandomBuffs(sf::Vector2f pos);
    void updateShieldsPosition();
    void spawnBossAtPosition(sf::Vector2f pos);
    void enforceMinBallSpeed();
    void resolveBossCollision(Ball& ball);
    void clearBulletsAndExtraBalls();
    void updateActiveBuffs();
    bool hasPenetrateBuff() const;
    void clearAllBuffs();
    void spawnBrickHitParticles(sf::Vector2f pos, sf::Color color);
    void loadTextures();
    void loadSounds();
    void movePaddle(float dt);
    void buildArrowVerts();

public:
    Game();
    void run();
};

Game::Game() {
    window.create(sf::VideoMode(LOGIC_WIDTH, LOGIC_HEIGHT), "Brick Breaker - Boss Edition",
        sf::Style::Titlebar | sf::Style::Close | sf::Style::Resize);
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    gameView.reset(sf::FloatRect(0, 0, LOGIC_WIDTH, LOGIC_HEIGHT));
    updateViewport();

    if (!font.loadFromFile("C:/Windows/Fonts/msyh.ttc")) {
        if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
            std::cerr << "Warning: Could not load any font.\n";
        }
    }

    loadTextures();
    loadSounds();
    comboOverlay.setSize(sf::Vector2f(LOGIC_WIDTH, LOGIC_HEIGHT));
    comboOverlay.setPosition(0, 0);
    comboOverlay.setFillColor(sf::Color::Transparent);

    blackOverlay.setSize(sf::Vector2f(LOGIC_WIDTH, LOGIC_HEIGHT));
    blackOverlay.setPosition(0, 0);
    blackOverlay.setFillColor(sf::Color(0, 0, 0, 0));

    transitionText.setFont(font);
    transitionText.setString(L"你惊动了观察者，可疑眼球要来了");
    transitionText.setCharacterSize(32);
    transitionText.setFillColor(sf::Color(255, 255, 255, 0));
    sf::FloatRect textRect = transitionText.getLocalBounds();
    transitionText.setOrigin(textRect.width / 2.f, textRect.height / 2.f);
    transitionText.setPosition(LOGIC_WIDTH / 2.f, LOGIC_HEIGHT / 2.f - 50);

    bgMusic.setLoop(true);
    bgMusic.setVolume(50);
    initMainMenu();
}

void Game::updateViewport() {
    float w = (float)window.getSize().x, h = (float)window.getSize().y;
    float targetAspect = LOGIC_WIDTH / LOGIC_HEIGHT, windowAspect = w / h;
    sf::FloatRect viewport;
    if (windowAspect > targetAspect) {
        float vw = targetAspect / windowAspect;
        viewport.left = (1.f - vw) / 2.f; viewport.width = vw;
        viewport.top = 0.f; viewport.height = 1.f;
    }
    else {
        float vh = windowAspect / targetAspect;
        viewport.top = (1.f - vh) / 2.f; viewport.height = vh;
        viewport.left = 0.f; viewport.width = 1.f;
    }
    gameView.setViewport(viewport);
    window.setView(gameView);
}

void Game::loadTextures() {
    bgTexture.loadFromFile("assets/background.png");
    bgTexture2.loadFromFile("assets/background2.png");
    paddleTexture.loadFromFile("assets/paddle.png");
    ballTexture.loadFromFile("assets/ball.png");
    bossTexture.loadFromFile("assets/boss.png");
    bossShieldTexture.loadFromFile("assets/purple_eye.png");

    const std::string brickPaths[] = {
        "assets/brick_normal.png", "assets/brick_red.png", "assets/brick_blue.png",
        "assets/brick_purple.png", "assets/brick_green.png", "assets/brick_black.png"
    };
    for (int i = 0; i < 6; ++i) brickTextures[i].loadFromFile(brickPaths[i]);

    const std::string buffPaths[] = {
        "assets/penetrate.png", "assets/split.png", "assets/shield.png",
        "assets/heal.png", "assets/damage.png"
    };
    for (int i = 0; i < 5; ++i) buffTextures[i].loadFromFile(buffPaths[i]);
}

void Game::loadSounds() {
    if (!bgMusic.openFromFile("assets/sounds/bgm.ogg"))
        std::cerr << "Warning: Could not load bgm.ogg\n";
    sbHitPaddle.loadFromFile("assets/sounds/hit_paddle.wav");
    sbHitBrick.loadFromFile("assets/sounds/hit_brick.wav");
    sbHitShield.loadFromFile("assets/sounds/hit_shield.wav");
    sbHitBoss.loadFromFile("assets/sounds/hit_boss.wav");
    sbPickupBuff.loadFromFile("assets/sounds/pickup_buff.wav");
    sbPickupDamage.loadFromFile("assets/sounds/pickup_damage.wav");
    sbMenuClick.loadFromFile("assets/sounds/menu_click.wav");

    sndHitPaddle.setBuffer(sbHitPaddle);
    sndHitBrick.setBuffer(sbHitBrick);
    sndHitShield.setBuffer(sbHitShield);
    sndHitBoss.setBuffer(sbHitBoss);
    sndPickupBuff.setBuffer(sbPickupBuff);
    sndPickupDamage.setBuffer(sbPickupDamage);
    sndMenuClick.setBuffer(sbMenuClick);
}

void Game::initMainMenu() {
    menuButtons.clear(); menuTexts.clear();
    sf::Vector2f btnSize(300, 60); float yOff = 150.f;
    auto make = [&](const std::string& t, sf::Color c, float y) {
        sf::RectangleShape b(btnSize); b.setPosition((LOGIC_WIDTH - btnSize.x) / 2, y); b.setFillColor(c);
        menuButtons.push_back(b);
        sf::Text txt(t, font, 28); txt.setFillColor(sf::Color::White); txt.setPosition(b.getPosition().x + 80, y + 12);
        menuTexts.push_back(txt);
        };
    make("Difficulty", sf::Color(100, 100, 255), yOff); yOff += 80;
    make("How to Play", sf::Color(100, 255, 100), yOff); yOff += 80;
    make("Exit", sf::Color(255, 100, 100), yOff);
}
void Game::initDifficultyMenu() {
    menuButtons.clear(); menuTexts.clear();
    sf::Vector2f btnSize(300, 60); float yOff = 130.f;
    auto make = [&](const std::string& t, sf::Color c, float y) {
        sf::RectangleShape b(btnSize); b.setPosition((LOGIC_WIDTH - btnSize.x) / 2, y); b.setFillColor(c);
        menuButtons.push_back(b);
        sf::Text txt(t, font, 28); txt.setFillColor(sf::Color::White); txt.setPosition(b.getPosition().x + 70, y + 12);
        menuTexts.push_back(txt);
        };
    make("Normal", sf::Color(100, 200, 100), yOff); yOff += 80;
    make("Hard", sf::Color(200, 150, 50), yOff); yOff += 80;
    make("Insane", sf::Color(200, 50, 50), yOff); yOff += 80;
    make("Back to Main Menu", sf::Color(100, 100, 200), yOff);
}
void Game::initHowToPlayMenu() {
    menuButtons.clear(); menuTexts.clear();
    sf::RectangleShape back(sf::Vector2f(200, 50)); back.setPosition((LOGIC_WIDTH - 200) / 2, LOGIC_HEIGHT - 80);
    back.setFillColor(sf::Color(100, 100, 200)); menuButtons.push_back(back);
    sf::Text t("Back", font, 24); t.setFillColor(sf::Color::White); t.setPosition(back.getPosition().x + 70, back.getPosition().y + 10);
    menuTexts.push_back(t);
}

void Game::initGame() {
    balls.clear(); bricks.clear(); buffBalls.clear(); bossShields.clear(); particles.clear();
    hasShieldBar = false; combo = 0; destroyedBricks = 0;
    ballTrail.clear(); isDragging = false; clearAllBuffs();
    bossTransition = false; bossTransTimer = 0.f; bossTransPhase = 0;
    bg2Alpha = 0.f;
    blackOverlay.setFillColor(sf::Color(0, 0, 0, 0));
    transitionText.setFillColor(sf::Color(255, 255, 255, 0));

    if (difficulty == 0) { lives = 20; maxLives = 20; boss.maxHealth = 20; boss.baseSpeed = 150.f; }
    else if (difficulty == 1) { lives = 10; maxLives = 10; boss.maxHealth = 30; boss.baseSpeed = 200.f; }
    else { lives = 5; maxLives = 5; boss.maxHealth = 40; boss.baseSpeed = 250.f; }
    boss.health = boss.maxHealth; boss.hurtClock.restart(); boss.speedBoostActive = false; boss.boostTimer.restart();

    paddle.shape.setSize(sf::Vector2f(100, 20));
    paddle.shape.setPosition((LOGIC_WIDTH - 100) / 2, LOGIC_HEIGHT - 40);
    paddle.shape.setFillColor(sf::Color::White);
    if (paddleTexture.getSize().x > 0) paddle.shape.setTexture(&paddleTexture);

    Ball b; b.shape.setRadius(8); b.shape.setFillColor(sf::Color::White);
    b.isMain = true; b.hitCounter = 0; b.bounceCount = 0;
    if (ballTexture.getSize().x > 0) b.shape.setTexture(&ballTexture);
    balls.push_back(b);
    resetBallForAiming();
    state = GameState::Aiming;

    boss.shape.setSize(sf::Vector2f(120, 120)); boss.shape.setFillColor(sf::Color::Transparent);
    boss.canAttack = false; boss.isSpawned = false; boss.velocity = sf::Vector2f(0, 0);
    boss.moveTimer.restart(); lastTriggerHealthPercent = 100;
    generateBricks();
    comboOverlay.setFillColor(sf::Color::Transparent);
}

void Game::generateBricks() {
    int total = 0, black = 0, green = 0, red = 0, blue = 0, purple = 0;
    if (difficulty == 0) total = 50;
    else if (difficulty == 1) { total = 100; black = 15; green = 10; red = 5; blue = 5; purple = 5; }
    else { total = 150; black = 30; green = 20; red = 10; blue = 10; purple = 10; }
    totalBricks = total; bricks.reserve(total);

    std::vector<int> indices(total);
    for (int i = 0; i < total; ++i) indices[i] = i;
    std::shuffle(indices.begin(), indices.end(), rng);
    std::vector<BrickType> types(total, BrickType::Normal);
    int idx = 0;
    for (int i = 0; i < red; ++i) types[indices[idx++]] = BrickType::Red;
    for (int i = 0; i < blue; ++i) types[indices[idx++]] = BrickType::Blue;
    for (int i = 0; i < purple; ++i) types[indices[idx++]] = BrickType::Purple;
    for (int i = 0; i < green; ++i) types[indices[idx++]] = BrickType::Green;
    for (int i = 0; i < black; ++i) types[indices[idx++]] = BrickType::Black;

    const float bw = 50.f, bh = 20.f, mg = 5.f;
    int cols = static_cast<int>((LOGIC_WIDTH - mg) / (bw + mg));
    for (int i = 0; i < total; ++i) {
        int row = i / cols, col = i % cols;
        Brick b;
        b.shape.setSize(sf::Vector2f(bw, bh));
        b.shape.setPosition(mg + col * (bw + mg), 150 + row * (bh + mg));
        b.type = types[i];
        switch (b.type) {
        case BrickType::Red: b.shape.setFillColor(sf::Color::Red); break;
        case BrickType::Blue: b.shape.setFillColor(sf::Color::Blue); break;
        case BrickType::Purple: b.shape.setFillColor(sf::Color::Magenta); break;
        case BrickType::Green: b.shape.setFillColor(sf::Color::Green); break;
        case BrickType::Black: b.shape.setFillColor(sf::Color::Black); break;
        default: b.shape.setFillColor(sf::Color::White);
        }
        if (brickTextures[static_cast<int>(b.type)].getSize().x > 0)
            b.shape.setTexture(&brickTextures[static_cast<int>(b.type)]);
        b.health = (b.type == BrickType::Red || b.type == BrickType::Blue ||
            b.type == BrickType::Purple || b.type == BrickType::Green) ? 2 : 1;
        bricks.push_back(b);
    }
}

void Game::drawBackground() {
    if ((boss.canAttack || boss.isSpawned) && bgTexture2.getSize().x > 0) {
        sf::Sprite s(bgTexture2);
        s.setScale(LOGIC_WIDTH / bgTexture2.getSize().x, LOGIC_HEIGHT / bgTexture2.getSize().y);
        if (bg2Alpha < 255) s.setColor(sf::Color(255, 255, 255, (sf::Uint8)bg2Alpha));
        window.draw(s);
    }
    else if (bgTexture.getSize().x > 0) {
        sf::Sprite s(bgTexture);
        s.setScale(LOGIC_WIDTH / bgTexture.getSize().x, LOGIC_HEIGHT / bgTexture.getSize().y);
        window.draw(s);
    }
    else {
        sf::VertexArray g(sf::TrianglesStrip, 4);
        g[0].position = sf::Vector2f(0, 0); g[0].color = bgTopColor;
        g[1].position = sf::Vector2f(LOGIC_WIDTH, 0); g[1].color = bgTopColor;
        g[2].position = sf::Vector2f(0, LOGIC_HEIGHT); g[2].color = bgBottomColor;
        g[3].position = sf::Vector2f(LOGIC_WIDTH, LOGIC_HEIGHT); g[3].color = bgBottomColor;
        window.draw(g);
    }
}

void Game::updateBossTransition(float dt) {
    bossTransTimer += dt;
    switch (bossTransPhase) {
    case 0:
    {
        float alpha = std::min(bossTransTimer / 0.8f, 1.f) * 200.f;
        blackOverlay.setFillColor(sf::Color(0, 0, 0, (sf::Uint8)alpha));
        transitionText.setFillColor(sf::Color(255, 255, 255, (sf::Uint8)alpha));
        if (bossTransTimer >= 0.8f) { bossTransPhase = 1; bossTransTimer = 0.f; }
    }
    break;
    case 1:
        if (bossTransTimer >= 2.0f) { bossTransPhase = 2; bossTransTimer = 0.f; }
        break;
    case 2:
    {
        float alpha = 200.f * (1.f - bossTransTimer / 1.0f);
        if (alpha < 0) alpha = 0;
        blackOverlay.setFillColor(sf::Color(0, 0, 0, (sf::Uint8)alpha));
        transitionText.setFillColor(sf::Color(255, 255, 255, (sf::Uint8)alpha));
        bg2Alpha = std::min(bossTransTimer / 1.0f * 255.f, 255.f);
        if (bossTransTimer >= 1.0f) { bossTransPhase = 3; bossTransTimer = 0.f; }
    }
    break;
    case 3:
        spawnBossAtPosition(bossSpawnPosition);
        bossTransition = false;
        bg2Alpha = 255.f;
        break;
    }
}

void Game::checkCollisions() {
    for (auto& ball : balls) {
        if (ball.shape.getGlobalBounds().intersects(paddle.shape.getGlobalBounds())) {
            sndHitPaddle.play();
            float pc = paddle.shape.getPosition().x + paddle.shape.getSize().x / 2;
            float bc = ball.shape.getPosition().x + ball.shape.getRadius();
            float off = (bc - pc) / (paddle.shape.getSize().x / 2);
            ball.velocity.x = 300 * off; ball.velocity.y = -std::abs(ball.velocity.y); ball.bounceCount++;
            float sp = std::sqrt(ball.velocity.x * ball.velocity.x + ball.velocity.y * ball.velocity.y);
            sp = std::min(maxBallSpeed, sp * speedIncreaseFactor);
            float len = std::sqrt(ball.velocity.x * ball.velocity.x + ball.velocity.y * ball.velocity.y);
            if (len > 0) ball.velocity = ball.velocity / len * sp;
        }
    }
    if (hasShieldBar) {
        for (auto& ball : balls) {
            if (ball.shape.getGlobalBounds().intersects(shieldBar.getGlobalBounds())) {
                ball.velocity.y = -std::abs(ball.velocity.y); ball.bounceCount++;
                float sp = std::sqrt(ball.velocity.x * ball.velocity.x + ball.velocity.y * ball.velocity.y);
                sp = std::min(maxBallSpeed, sp * speedIncreaseFactor);
                float len = std::sqrt(ball.velocity.x * ball.velocity.x + ball.velocity.y * ball.velocity.y);
                if (len > 0) ball.velocity = ball.velocity / len * sp;
            }
        }
    }
    for (auto& ball : balls) {
        for (auto& brick : bricks) {
            if (brick.isDestroyed) continue;
            if (ball.shape.getGlobalBounds().intersects(brick.shape.getGlobalBounds())) {
                sndHitBrick.play();
                if (ball.isPenetrating) {
                    brick.isDestroyed = true; destroyedBricks++; combo++;
                    spawnBrickHitParticles(brick.shape.getPosition() + brick.shape.getSize() / 2.f, brick.shape.getFillColor());
                    if (brick.type != BrickType::Normal) {
                        BuffType bt; sf::Color c;
                        switch (brick.type) {
                        case BrickType::Red: bt = BuffType::Penetrate; c = sf::Color::Red; break;
                        case BrickType::Blue: bt = BuffType::Split; c = sf::Color::Blue; break;
                        case BrickType::Purple: bt = BuffType::ShieldBar; c = sf::Color::Magenta; break;
                        case BrickType::Green: bt = BuffType::Heal; c = sf::Color::Green; break;
                        case BrickType::Black: bt = BuffType::Damage; c = sf::Color::Black; break;
                        default: bt = BuffType::None; c = sf::Color::White;
                        }
                        if (bt != BuffType::None) {
                            BuffBall bb; bb.shape.setRadius(6); bb.shape.setPosition(brick.shape.getPosition() + brick.shape.getSize() / 2.f);
                            bb.type = bt; bb.shape.setFillColor(c);
                            int tIdx = static_cast<int>(bt) - 1;
                            if (tIdx >= 0 && tIdx < 5 && buffTextures[tIdx].getSize().x>0) bb.shape.setTexture(&buffTextures[tIdx]);
                            buffBalls.push_back(bb);
                        }
                    }
                    if (destroyedBricks == totalBricks && !boss.isSpawned && !bossTransition) {
                        bossSpawnPosition = brick.shape.getPosition() + brick.shape.getSize() / 2.f;
                        bossTransition = true; bossTransTimer = 0.f; bossTransPhase = 0;
                        blackOverlay.setFillColor(sf::Color(0, 0, 0, 0));
                        transitionText.setFillColor(sf::Color(255, 255, 255, 0));
                    }
                    break;
                }
                brick.health--;
                if (brick.health > 0) {
                    spawnBrickHitParticles(brick.shape.getPosition() + brick.shape.getSize() / 2.f, brick.shape.getFillColor());
                    sf::Color col = brick.shape.getFillColor(); col.a = 150; brick.shape.setFillColor(col);
                    if (!ball.isMain) ball.hitCounter--;
                    ball.velocity.y *= -1;
                    break;
                }
                else {
                    brick.isDestroyed = true; destroyedBricks++; combo++;
                    spawnBrickHitParticles(brick.shape.getPosition() + brick.shape.getSize() / 2.f, brick.shape.getFillColor());
                    if (!ball.isMain) ball.hitCounter--;
                    ball.velocity.y *= -1;
                    if (brick.type != BrickType::Normal) {
                        BuffType bt; sf::Color c;
                        switch (brick.type) {
                        case BrickType::Red: bt = BuffType::Penetrate; c = sf::Color::Red; break;
                        case BrickType::Blue: bt = BuffType::Split; c = sf::Color::Blue; break;
                        case BrickType::Purple: bt = BuffType::ShieldBar; c = sf::Color::Magenta; break;
                        case BrickType::Green: bt = BuffType::Heal; c = sf::Color::Green; break;
                        case BrickType::Black: bt = BuffType::Damage; c = sf::Color::Black; break;
                        default: bt = BuffType::None; c = sf::Color::White;
                        }
                        if (bt != BuffType::None) {
                            BuffBall bb; bb.shape.setRadius(6); bb.shape.setPosition(brick.shape.getPosition() + brick.shape.getSize() / 2.f);
                            bb.type = bt; bb.shape.setFillColor(c);
                            int tIdx = static_cast<int>(bt) - 1;
                            if (tIdx >= 0 && tIdx < 5 && buffTextures[tIdx].getSize().x>0) bb.shape.setTexture(&buffTextures[tIdx]);
                            buffBalls.push_back(bb);
                        }
                    }
                    if (destroyedBricks == totalBricks && !boss.isSpawned && !bossTransition) {
                        bossSpawnPosition = brick.shape.getPosition() + brick.shape.getSize() / 2.f;
                        bossTransition = true; bossTransTimer = 0.f; bossTransPhase = 0;
                        blackOverlay.setFillColor(sf::Color(0, 0, 0, 0));
                        transitionText.setFillColor(sf::Color(255, 255, 255, 0));
                    }
                    break;
                }
            }
        }
    }
    for (auto& ball : balls) {
        for (auto it = bossShields.begin(); it != bossShields.end(); ) {
            if (it->brick.isDestroyed) { ++it; continue; }
            if (ball.shape.getGlobalBounds().intersects(it->brick.shape.getGlobalBounds())) {
                sndHitShield.play();
                it->brick.isDestroyed = true; combo++;
                dropBuffFromPosition(it->brick.shape.getPosition() + it->brick.shape.getSize() / 2.f, BuffType::Damage);
                if (!ball.isPenetrating) { if (!ball.isMain) ball.hitCounter--; ball.velocity.y *= -1; }
                it = bossShields.erase(it); break;
            }
            else ++it;
        }
    }
    for (auto& ball : balls) {
        if (boss.canAttack && bossShields.empty() && ball.shape.getGlobalBounds().intersects(boss.shape.getGlobalBounds())) {
            sndHitBoss.play();
            if (boss.hurtClock.getElapsedTime().asSeconds() > boss.hurtCooldown) {
                boss.health--; combo += 5; boss.hurtClock.restart();
                dropTwoRandomBuffs(boss.shape.getPosition() + boss.shape.getSize() / 2.f);
                tryTriggerBossPhase();
                if (boss.health <= 0) state = GameState::Victory;
            }
            resolveBossCollision(ball); break;
        }
    }
    for (auto it = buffBalls.begin(); it != buffBalls.end(); ) {
        if (it->shape.getGlobalBounds().intersects(paddle.shape.getGlobalBounds())) {
            applyBuff(it->type);
            it = buffBalls.erase(it);
        }
        else ++it;
    }
}

void Game::applyBuff(BuffType type) {
    if (type == BuffType::Damage) sndPickupDamage.play();
    else if (type != BuffType::None) sndPickupBuff.play();

    switch (type) {
    case BuffType::Penetrate: {
        bool found = false;
        for (auto& b : activeBuffs) if (b.type == BuffType::Penetrate) { b.timer.restart(); found = true; break; }
        if (!found) activeBuffs.push_back({ BuffType::Penetrate, sf::Clock(), buffDuration });
        for (auto& b : balls) { b.isPenetrating = true; b.shape.setFillColor(sf::Color::Red); }
        paddle.shape.setFillColor(sf::Color::Red);
        break;
    }
    case BuffType::ShieldBar: {
        bool found = false;
        for (auto& b : activeBuffs) if (b.type == BuffType::ShieldBar) { b.timer.restart(); found = true; break; }
        if (!found) activeBuffs.push_back({ BuffType::ShieldBar, sf::Clock(), buffDuration });
        hasShieldBar = true;
        shieldBar.setSize(sf::Vector2f(LOGIC_WIDTH, 20));
        shieldBar.setFillColor(sf::Color(200, 100, 255, 180)); shieldBar.setOutlineColor(sf::Color::Magenta);
        shieldBar.setOutlineThickness(2); shieldBar.setPosition(0, LOGIC_HEIGHT - 20);
        paddle.shape.setFillColor(sf::Color::Magenta);
        break;
    }
    case BuffType::Split: {
        bool pen = hasPenetrateBuff();
        for (auto& b : balls) { b.isMain = false; b.hitCounter = 2; b.shape.setFillColor(sf::Color::Cyan); }
        if (!balls.empty()) {
            Ball& ref = balls[0];
            for (int i = 0; i < 2; ++i) {
                Ball d; d.shape = ref.shape; d.shape.setFillColor(sf::Color::Cyan);
                float ang = (rng() % 60 - 30) * 3.14159f / 180.f;
                float c = std::cos(ang), s = std::sin(ang);
                d.velocity = sf::Vector2f(ref.velocity.x * c - ref.velocity.y * s, ref.velocity.x * s + ref.velocity.y * c);
                d.isPenetrating = pen; d.isMain = false; d.hitCounter = 2; d.bounceCount = ref.bounceCount;
                if (pen) d.shape.setFillColor(sf::Color::Red);
                if (ballTexture.getSize().x > 0) d.shape.setTexture(&ballTexture);
                balls.push_back(d);
            }
        }
        paddle.shape.setFillColor(pen ? sf::Color::Red : sf::Color::Blue);
        break;
    }
    case BuffType::Heal: if (lives < maxLives) lives++; paddle.shape.setFillColor(sf::Color::White); break;
    case BuffType::Damage: lives--; paddle.shape.setFillColor(sf::Color::White); if (lives <= 0) state = GameState::GameOver; break;
    default: break;
    }
}

void Game::updateBackgroundColor() {
    sf::Color target;
    switch ((combo / 10) % 7) {
    case 0: target = sf::Color(255, 50, 50); break;
    case 1: target = sf::Color(255, 165, 50); break;
    case 2: target = sf::Color(255, 255, 50); break;
    case 3: target = sf::Color(50, 255, 50); break;
    case 4: target = sf::Color(50, 255, 255); break;
    case 5: target = sf::Color(50, 50, 255); break;
    case 6: target = sf::Color(128, 50, 255); break;
    default: target = sf::Color(20, 20, 60);
    }
    bgTopColor.r = static_cast<sf::Uint8>(bgTopColor.r + (target.r - bgTopColor.r) * 0.02f);
    bgTopColor.g = static_cast<sf::Uint8>(bgTopColor.g + (target.g - bgTopColor.g) * 0.02f);
    bgTopColor.b = static_cast<sf::Uint8>(bgTopColor.b + (target.b - bgTopColor.b) * 0.02f);
}

void Game::updateComboOverlay() {
    float targetAlpha = std::min(combo * 5.0f, 100.0f);
    int r = 255;
    int g = std::max(0, 200 - combo);
    int b = std::max(0, 50 - combo / 2);
    sf::Color target(r, g, b, static_cast<sf::Uint8>(targetAlpha));
    currentOverlayColor.r = static_cast<sf::Uint8>(currentOverlayColor.r + (target.r - currentOverlayColor.r) * 0.05f);
    currentOverlayColor.g = static_cast<sf::Uint8>(currentOverlayColor.g + (target.g - currentOverlayColor.g) * 0.05f);
    currentOverlayColor.b = static_cast<sf::Uint8>(currentOverlayColor.b + (target.b - currentOverlayColor.b) * 0.05f);
    currentOverlayColor.a = static_cast<sf::Uint8>(currentOverlayColor.a + (target.a - currentOverlayColor.a) * 0.05f);
    comboOverlay.setFillColor(currentOverlayColor);
}

void Game::resetBallForAiming() {
    balls.clear();
    Ball m; m.shape.setRadius(8); m.shape.setFillColor(sf::Color::White);
    m.isMain = true; m.hitCounter = 0; m.bounceCount = 0;
    if (ballTexture.getSize().x > 0) m.shape.setTexture(&ballTexture);
    m.shape.setPosition(paddle.shape.getPosition().x + paddle.shape.getSize().x / 2 - m.shape.getRadius(),
        paddle.shape.getPosition().y - m.shape.getRadius() * 2);
    m.velocity = sf::Vector2f(0, 0);
    balls.push_back(m);
    ballTrail.clear();
    for (int i = 0; i < 10; ++i) ballTrail.push_back(m.shape.getPosition());
    isDragging = false; aimLine.clear();
}

void Game::setBallVelocityFromDrag() {
    if (balls.empty() || !balls[0].isMain) return;
    sf::Vector2f d = dragCurrent - dragStart;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 5.f) return;
    if (len > maxDragLength) { d = d / len * maxDragLength; len = maxDragLength; }
    float speed = minLaunchSpeed + (len / maxDragLength) * (maxLaunchSpeed - minLaunchSpeed);
    sf::Vector2f dir = d / len;
    if (dir.y > 0) dir.y = -dir.y;
    balls[0].velocity = dir * speed;
    balls[0].bounceCount = 0;
}

void Game::removeExpiredBalls() {
    balls.erase(std::remove_if(balls.begin(), balls.end(), [](const Ball& b) { return !b.isMain && b.hitCounter <= 0; }), balls.end());
    if (balls.size() == 1 && !balls[0].isMain) {
        Ball& only = balls[0]; only.isMain = true; only.hitCounter = 0;
        only.isPenetrating = hasPenetrateBuff();
        only.shape.setFillColor(only.isPenetrating ? sf::Color::Red : sf::Color::White);
    }
}

void Game::updateBossMovement(float dt) {
    if (!boss.canAttack) return;
    if (boss.speedBoostActive && boss.boostTimer.getElapsedTime().asSeconds() > boss.boostDuration) {
        boss.speedBoostActive = false;
        float sp = std::sqrt(boss.velocity.x * boss.velocity.x + boss.velocity.y * boss.velocity.y);
        if (sp > 0) boss.velocity = boss.velocity / sp * boss.baseSpeed;
        else boss.velocity.x = boss.baseSpeed;
    }
    boss.shape.move(boss.velocity * dt);
    float y = boss.shape.getPosition().y;
    if (y < 50) { boss.shape.setPosition(boss.shape.getPosition().x, 50); boss.velocity.y *= -1; }
    else if (y > 400) { boss.shape.setPosition(boss.shape.getPosition().x, 400); boss.velocity.y *= -1; }
    if (boss.shape.getPosition().x < 0 || boss.shape.getPosition().x + boss.shape.getSize().x > LOGIC_WIDTH) {
        boss.velocity.x *= -1;
        boss.shape.setPosition(std::max(0.f, boss.shape.getPosition().x), boss.shape.getPosition().y);
        boss.shape.setPosition(std::min(LOGIC_WIDTH - boss.shape.getSize().x, boss.shape.getPosition().x), boss.shape.getPosition().y);
    }
    updateShieldsPosition();
}

void Game::spawnBossShields() {
    bossShields.clear();
    const int n = 8; const float r = 90.f, s = 25.f;
    for (int i = 0; i < n; ++i) {
        float ang = i * 2 * 3.14159f / n;
        sf::Vector2f off(std::cos(ang) * r, std::sin(ang) * r);
        Brick sh; sh.shape.setSize(sf::Vector2f(s, s)); sh.type = BrickType::Black;
        sh.shape.setFillColor(sf::Color::Transparent);
        sh.isDestroyed = false;
        bossShields.push_back({ off, sh });
    }
    updateShieldsPosition();
}

void Game::tryTriggerBossPhase() {
    if (!boss.canAttack) return;
    int perc = (boss.health * 100) / boss.maxHealth;
    if (lastTriggerHealthPercent - perc >= 20) {
        clearAllBuffs(); clearBulletsAndExtraBalls();
        boss.speedBoostActive = true; boss.boostTimer.restart();
        float sp = std::sqrt(boss.velocity.x * boss.velocity.x + boss.velocity.y * boss.velocity.y);
        if (sp > 0) boss.velocity = boss.velocity / sp * (sp * 2);
        else boss.velocity.x = boss.baseSpeed * 2;
        bossShields.clear();
        float nx = std::uniform_real_distribution<float>(0, LOGIC_WIDTH - boss.shape.getSize().x)(rng);
        boss.shape.setPosition(nx, 80);
        spawnBossShields();
        lastTriggerHealthPercent = (perc / 20) * 20;
        if (lastTriggerHealthPercent < 20) lastTriggerHealthPercent = 0;
    }
}

void Game::dropBuffFromPosition(sf::Vector2f pos, BuffType forcedType) {
    BuffType bt; sf::Color c;
    if (forcedType != BuffType::None) {
        bt = forcedType;
        switch (bt) {
        case BuffType::Penetrate: c = sf::Color::Red; break;
        case BuffType::Split: c = sf::Color::Blue; break;
        case BuffType::ShieldBar: c = sf::Color::Magenta; break;
        case BuffType::Heal: c = sf::Color::Green; break;
        case BuffType::Damage: c = sf::Color::Black; break;
        default: c = sf::Color::White;
        }
    }
    else {
        int r = std::uniform_int_distribution<int>(0, 4)(rng);
        switch (r) {
        case 0: bt = BuffType::Penetrate; c = sf::Color::Red; break;
        case 1: bt = BuffType::Split; c = sf::Color::Blue; break;
        case 2: bt = BuffType::ShieldBar; c = sf::Color::Magenta; break;
        case 3: bt = BuffType::Heal; c = sf::Color::Green; break;
        default: bt = BuffType::Damage; c = sf::Color::Black; break;
        }
    }
    BuffBall bb; bb.shape.setRadius(6); bb.shape.setPosition(pos); bb.type = bt; bb.shape.setFillColor(c);
    int tIdx = static_cast<int>(bt) - 1;
    if (tIdx >= 0 && tIdx < 5 && buffTextures[tIdx].getSize().x>0) bb.shape.setTexture(&buffTextures[tIdx]);
    buffBalls.push_back(bb);
}

void Game::dropTwoRandomBuffs(sf::Vector2f pos) {
    std::vector<BuffType> goods = { BuffType::Penetrate, BuffType::Split, BuffType::ShieldBar, BuffType::Heal };
    std::uniform_int_distribution<int> dist(0, goods.size() - 1);
    for (int i = 0; i < 2; ++i) dropBuffFromPosition(pos, goods[dist(rng)]);
}

void Game::updateShieldsPosition() {
    sf::Vector2f bc = boss.shape.getPosition() + boss.shape.getSize() / 2.f;
    for (auto& sd : bossShields)
        sd.brick.shape.setPosition(bc + sd.offset - sd.brick.shape.getSize() / 2.f);
}

void Game::spawnBossAtPosition(sf::Vector2f pos) {
    boss.shape.setPosition(pos.x - boss.shape.getSize().x / 2, pos.y - boss.shape.getSize().y / 2);
    boss.shape.setFillColor(sf::Color::Transparent);
    if (bossTexture.getSize().x > 0) {
        bossBaseScale.x = boss.shape.getSize().x / bossTexture.getSize().x;
        bossBaseScale.y = boss.shape.getSize().y / bossTexture.getSize().y;
    }
    if (bossShieldTexture.getSize().x > 0) {
        shieldBaseScale.x = 25.f / bossShieldTexture.getSize().x;
        shieldBaseScale.y = 25.f / bossShieldTexture.getSize().y;
    }
    boss.canAttack = true; boss.isSpawned = true;
    boss.velocity = sf::Vector2f(boss.baseSpeed, 0);
    boss.moveTimer.restart(); boss.hurtClock.restart();
    boss.speedBoostActive = false; lastTriggerHealthPercent = 100;
    spawnBossShields();
}

void Game::enforceMinBallSpeed() {
    const float min = 200.f;
    for (auto& b : balls) {
        float sp = std::sqrt(b.velocity.x * b.velocity.x + b.velocity.y * b.velocity.y);
        if (sp < min && sp > 0.01f) b.velocity = b.velocity / sp * min;
    }
}

void Game::resolveBossCollision(Ball& ball) {
    sf::FloatRect bb = ball.shape.getGlobalBounds(), br = boss.shape.getGlobalBounds();
    sf::Vector2f bc(bb.left + bb.width / 2, bb.top + bb.height / 2);
    sf::Vector2f bsc(br.left + br.width / 2, br.top + br.height / 2);
    sf::Vector2f d = bc - bsc;
    float ox = (bb.width / 2 + br.width / 2) - std::abs(d.x);
    float oy = (bb.height / 2 + br.height / 2) - std::abs(d.y);
    if (ox > 0 && oy > 0) {
        if (ox < oy) {
            float sign = (d.x > 0) ? 1.f : -1.f;
            ball.shape.setPosition(br.left + (sign > 0 ? br.width : 0) + sign * (bb.width / 2 + 1), ball.shape.getPosition().y);
            ball.velocity.x *= -1;
        }
        else {
            float sign = (d.y > 0) ? 1.f : -1.f;
            ball.shape.setPosition(ball.shape.getPosition().x, br.top + (sign > 0 ? br.height : 0) + sign * (bb.height / 2 + 1));
            ball.velocity.y *= -1;
        }
        ball.shape.setPosition(std::max(0.f, ball.shape.getPosition().x), ball.shape.getPosition().y);
        ball.shape.setPosition(std::min(LOGIC_WIDTH - bb.width, ball.shape.getPosition().x), ball.shape.getPosition().y);
        ball.shape.setPosition(ball.shape.getPosition().x, std::max(0.f, ball.shape.getPosition().y));
        ball.shape.setPosition(ball.shape.getPosition().x, std::min(LOGIC_HEIGHT - bb.height, ball.shape.getPosition().y));
    }
}

void Game::clearBulletsAndExtraBalls() {
    buffBalls.clear();
    balls.erase(std::remove_if(balls.begin(), balls.end(), [](const Ball& b) { return !b.isMain; }), balls.end());
    if (balls.empty()) {
        Ball m; m.shape.setRadius(8); m.shape.setFillColor(sf::Color::White);
        m.isMain = true; m.hitCounter = 0; m.bounceCount = 0;
        if (ballTexture.getSize().x > 0) m.shape.setTexture(&ballTexture);
        m.shape.setPosition(paddle.shape.getPosition().x + paddle.shape.getSize().x / 2 - m.shape.getRadius(),
            paddle.shape.getPosition().y - m.shape.getRadius() * 2);
        m.velocity = sf::Vector2f(0, 0); balls.push_back(m);
    }
    resetBallForAiming(); state = GameState::Aiming;
}

void Game::updateActiveBuffs() {
    for (auto it = activeBuffs.begin(); it != activeBuffs.end(); ) {
        if (it->timer.getElapsedTime().asSeconds() >= it->duration) {
            if (it->type == BuffType::Penetrate) {
                for (auto& b : balls) { b.isPenetrating = false; b.shape.setFillColor(sf::Color::White); }
            }
            else if (it->type == BuffType::ShieldBar) { hasShieldBar = false; paddle.shape.setFillColor(sf::Color::White); }
            it = activeBuffs.erase(it);
        }
        else ++it;
    }
}

bool Game::hasPenetrateBuff() const {
    for (auto& b : activeBuffs) if (b.type == BuffType::Penetrate && b.timer.getElapsedTime().asSeconds() < b.duration) return true;
    return false;
}

void Game::clearAllBuffs() {
    activeBuffs.clear();
    for (auto& b : balls) { b.isPenetrating = false; b.shape.setFillColor(sf::Color::White); }
    hasShieldBar = false; paddle.shape.setFillColor(sf::Color::White);
}

void Game::spawnBrickHitParticles(sf::Vector2f pos, sf::Color color) {
    for (int i = 0; i < 10; ++i) {
        Particle p;
        float r = std::uniform_real_distribution<float>(2.f, 6.f)(rng);
        p.shape.setRadius(r); p.shape.setFillColor(color);
        p.shape.setPosition(pos + sf::Vector2f(std::uniform_real_distribution<float>(-10, 10)(rng),
            std::uniform_real_distribution<float>(-10, 10)(rng)));
        float ang = std::uniform_real_distribution<float>(0, 2 * 3.14159f)(rng);
        float sp = std::uniform_real_distribution<float>(80.f, 200.f)(rng);
        p.velocity = sf::Vector2f(std::cos(ang) * sp, std::sin(ang) * sp);
        p.maxLifetime = std::uniform_real_distribution<float>(0.5f, 1.2f)(rng);
        p.lifetime = p.maxLifetime;
        particles.push_back(p);
    }
}

void Game::movePaddle(float dt) {
    bool left = sf::Keyboard::isKeyPressed(sf::Keyboard::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::A);
    bool right = sf::Keyboard::isKeyPressed(sf::Keyboard::Right) || sf::Keyboard::isKeyPressed(sf::Keyboard::D);
    if (left) paddle.shape.move(-paddle.speed * dt, 0);
    if (right) paddle.shape.move(paddle.speed * dt, 0);
    sf::Vector2f p = paddle.shape.getPosition();
    if (p.x < 0) p.x = 0;
    if (p.x > LOGIC_WIDTH - paddle.shape.getSize().x) p.x = LOGIC_WIDTH - paddle.shape.getSize().x;
    paddle.shape.setPosition(p);
}

void Game::buildArrowVerts() {
    aimLine.clear();
    sf::Vector2f delta = dragCurrent - dragStart;
    float len = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    if (len < 1.f) return;
    sf::Vector2f dir = delta / len;
    sf::Vector2f perp(-dir.y, dir.x);
    const float shaftWidth = 6.f;
    const float arrowLen = 24.f;
    const float arrowWidth = 12.f;
    sf::Vector2f p1 = dragStart + perp * (shaftWidth / 2.f);
    sf::Vector2f p2 = dragStart - perp * (shaftWidth / 2.f);
    sf::Vector2f p3 = dragCurrent - dir * arrowLen + perp * (shaftWidth / 2.f);
    sf::Vector2f p4 = dragCurrent - dir * arrowLen - perp * (shaftWidth / 2.f);
    aimLine.setPrimitiveType(sf::Triangles);
    aimLine.append(sf::Vertex(p1, sf::Color::Yellow));
    aimLine.append(sf::Vertex(p2, sf::Color::Yellow));
    aimLine.append(sf::Vertex(p3, sf::Color::Yellow));
    aimLine.append(sf::Vertex(p2, sf::Color::Yellow));
    aimLine.append(sf::Vertex(p4, sf::Color::Yellow));
    aimLine.append(sf::Vertex(p3, sf::Color::Yellow));
    sf::Vector2f tip = dragCurrent;
    sf::Vector2f b1 = dragCurrent - dir * arrowLen + perp * (arrowWidth / 2.f);
    sf::Vector2f b2 = dragCurrent - dir * arrowLen - perp * (arrowWidth / 2.f);
    aimLine.append(sf::Vertex(tip, sf::Color(255, 255, 100)));
    aimLine.append(sf::Vertex(b1, sf::Color(255, 255, 100)));
    aimLine.append(sf::Vertex(b2, sf::Color(255, 255, 100)));
}

void Game::handleGameInput(const sf::Event& e) { if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) state = GameState::Paused; }
void Game::handleAimingInput(const sf::Event& e) {
    if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) { state = GameState::Paused; return; }
    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2f m = window.mapPixelToCoords(sf::Mouse::getPosition(window), gameView);
        if (balls.empty()) return;
        if (balls[0].shape.getGlobalBounds().contains(m)) {
            isDragging = true;
            dragStart = balls[0].shape.getPosition() + sf::Vector2f(balls[0].shape.getRadius(), balls[0].shape.getRadius());
            dragCurrent = dragStart; aimLine.clear();
        }
    }
    else if (e.type == sf::Event::MouseButtonReleased && e.mouseButton.button == sf::Mouse::Left && isDragging) {
        isDragging = false; setBallVelocityFromDrag(); state = GameState::Playing;
        if (bgMusic.getStatus() != sf::Music::Playing) bgMusic.play();
    }
    else if (e.type == sf::Event::MouseMoved && isDragging) {
        dragCurrent = window.mapPixelToCoords(sf::Mouse::getPosition(window), gameView);
        sf::Vector2f delta = dragCurrent - dragStart;
        float length = std::sqrt(delta.x * delta.x + delta.y * delta.y);
        if (length > 0.01f) {
            if (length > maxDragLength) { delta = delta / length * maxDragLength; dragCurrent = dragStart + delta; }
        }
        buildArrowVerts();
    }
}
void Game::handlePausedInput(const sf::Event& e) {
    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2f m = window.mapPixelToCoords(sf::Mouse::getPosition(window), gameView);
        float cx = LOGIC_WIDTH / 2, sy = LOGIC_HEIGHT / 2 - 80;
        if (sf::FloatRect(cx - 100, sy, 200, 50).contains(m)) { state = GameState::Playing; sndMenuClick.play(); }
        else if (sf::FloatRect(cx - 100, sy + 70, 200, 50).contains(m)) { initGame(); sndMenuClick.play(); }
        else if (sf::FloatRect(cx - 100, sy + 140, 200, 50).contains(m)) { initMainMenu(); state = GameState::MainMenu; sndMenuClick.play(); }
    }
    if (e.type == sf::Event::KeyPressed) {
        if (e.key.code == sf::Keyboard::R) initGame();
        else if (e.key.code == sf::Keyboard::M) { initMainMenu(); state = GameState::MainMenu; }
        else if (e.key.code == sf::Keyboard::Escape) state = GameState::Playing;
    }
}
void Game::handleGameOverInput(const sf::Event& e) {
    if ((e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left &&
        sf::FloatRect(LOGIC_WIDTH / 2 - 100, 350, 200, 60).contains(window.mapPixelToCoords(sf::Mouse::getPosition(window), gameView))) ||
        (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::R)) initGame();
}
void Game::handleVictoryInput(const sf::Event& e) {
    if ((e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left &&
        sf::FloatRect(LOGIC_WIDTH / 2 - 100, 400, 200, 50).contains(window.mapPixelToCoords(sf::Mouse::getPosition(window), gameView))) ||
        (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::M)) {
        initMainMenu(); state = GameState::MainMenu;
    }
}
void Game::handleMenuInput(const sf::Event& e) {
    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2f m = window.mapPixelToCoords(sf::Mouse::getPosition(window), gameView);
        for (size_t i = 0; i < menuButtons.size(); ++i) {
            if (menuButtons[i].getGlobalBounds().contains(m)) {
                sndMenuClick.play();
                if (state == GameState::MainMenu) {
                    if (i == 0) { state = GameState::DifficultyMenu; initDifficultyMenu(); }
                    else if (i == 1) { state = GameState::HowToPlayMenu; initHowToPlayMenu(); }
                    else if (i == 2) window.close();
                }
                else if (state == GameState::DifficultyMenu) {
                    if (i == 0) { difficulty = 0; initGame(); }
                    else if (i == 1) { difficulty = 1; initGame(); }
                    else if (i == 2) { difficulty = 2; initGame(); }
                    else if (i == 3) { state = GameState::MainMenu; initMainMenu(); }
                }
                else if (state == GameState::HowToPlayMenu) {
                    if (i == 0) { state = GameState::MainMenu; initMainMenu(); }
                }
                break;
            }
        }
    }
}

void Game::updateMenu(float dt) {
    sf::Vector2f m = window.mapPixelToCoords(sf::Mouse::getPosition(window), gameView);
    for (auto& btn : menuButtons) {
        if (btn.getGlobalBounds().contains(m)) { btn.setOutlineThickness(2); btn.setOutlineColor(sf::Color::Yellow); }
        else btn.setOutlineThickness(0);
    }
}

void Game::updateAiming(float dt) {
    movePaddle(dt);
    if (balls.empty() || !balls[0].isMain) { resetBallForAiming(); return; }
    float nx = paddle.shape.getPosition().x + paddle.shape.getSize().x / 2 - balls[0].shape.getRadius();
    balls[0].shape.setPosition(nx, paddle.shape.getPosition().y - balls[0].shape.getRadius() * 2);
    ballTrail.push_front(balls[0].shape.getPosition());
    if (ballTrail.size() > 10) ballTrail.pop_back();
    if (isDragging) {
        dragStart = balls[0].shape.getPosition() + sf::Vector2f(balls[0].shape.getRadius(), balls[0].shape.getRadius());
        sf::Vector2f d = dragCurrent - dragStart;
        if (std::sqrt(d.x * d.x + d.y * d.y) > maxDragLength) {
            d = d / std::sqrt(d.x * d.x + d.y * d.y) * maxDragLength;
            dragCurrent = dragStart + d;
        }
    }
    if (boss.isSpawned && boss.canAttack) updateBossMovement(dt);
}

void Game::updateGame(float dt) {
    if (bossTransition) {
        updateBossTransition(dt);
        return;
    }
    movePaddle(dt);
    for (auto& ball : balls) {
        ballTrail.push_front(ball.shape.getPosition());
        if (ballTrail.size() > 10) ballTrail.pop_back();
        ball.shape.move(ball.velocity * dt);
        if (ball.shape.getPosition().x < 0 || ball.shape.getPosition().x > LOGIC_WIDTH - ball.shape.getRadius() * 2) {
            ball.velocity.x *= -1;
            if (std::abs(ball.velocity.y) < 80.f) ball.velocity.y = (ball.velocity.y >= 0 ? 80.f : -80.f);
        }
        if (ball.shape.getPosition().y < 0) ball.velocity.y *= -1;
        if (ball.shape.getPosition().y > LOGIC_HEIGHT) {
            if (hasShieldBar) {
                ball.velocity.y = -std::abs(ball.velocity.y); ball.bounceCount++;
                float sp = std::sqrt(ball.velocity.x * ball.velocity.x + ball.velocity.y * ball.velocity.y);
                sp = std::min(maxBallSpeed, sp * speedIncreaseFactor);
                float len = std::sqrt(ball.velocity.x * ball.velocity.x + ball.velocity.y * ball.velocity.y);
                if (len > 0) ball.velocity = ball.velocity / len * sp;
            }
            else {
                if (!ball.isMain) ball.hitCounter = 0;
                else {
                    if (lives > 0) { lives--; combo = 0; if (lives <= 0) { state = GameState::GameOver; return; } resetBallForAiming(); state = GameState::Aiming; return; }
                    else { state = GameState::GameOver; return; }
                }
            }
        }
    }
    removeExpiredBalls();
    if (balls.empty() && lives > 0) { resetBallForAiming(); state = GameState::Aiming; return; }
    enforceMinBallSpeed();
    for (auto& bb : buffBalls) bb.shape.move(0, (bb.type == BuffType::Damage ? 560.f : 150.f) * dt);
    buffBalls.erase(std::remove_if(buffBalls.begin(), buffBalls.end(), [&](const BuffBall& bb) { return bb.shape.getPosition().y > LOGIC_HEIGHT; }), buffBalls.end());
    updateActiveBuffs();
    for (auto it = particles.begin(); it != particles.end(); ) {
        it->lifetime -= dt;
        if (it->lifetime <= 0) it = particles.erase(it);
        else {
            it->shape.move(it->velocity * dt);
            float ratio = it->lifetime / it->maxLifetime;
            it->shape.setScale(ratio, ratio);
            sf::Color col = it->shape.getFillColor(); col.a = static_cast<sf::Uint8>(255 * ratio);
            it->shape.setFillColor(col); ++it;
        }
    }
    checkCollisions();
    updateBossMovement(dt);
    updateBackgroundColor();
    updateComboOverlay();
}

void Game::renderMenu() {
    drawBackground();
    for (auto& btn : menuButtons) window.draw(btn);
    for (auto& txt : menuTexts) window.draw(txt);
    if (state == GameState::MainMenu) {
        sf::Text t("Brick Breaker", font, 48); t.setFillColor(sf::Color::White);
        t.setPosition(LOGIC_WIDTH / 2 - t.getLocalBounds().width / 2, 50); window.draw(t);
    }
    else if (state == GameState::DifficultyMenu) {
        sf::Text t("Select Difficulty", font, 36); t.setFillColor(sf::Color::White);
        t.setPosition(LOGIC_WIDTH / 2 - t.getLocalBounds().width / 2, 50); window.draw(t);
    }
    else if (state == GameState::HowToPlayMenu) {
        sf::Text t("How to Play:\n  - LEFT/RIGHT or A/D to move paddle.\n  - Break all bricks to unleash the Boss.\n  - Collect colored orbs for effects.\n  - RED: Pierce, BLUE: Split, PURPLE: Shield, GREEN: +1 life, BLACK: -1 life.\n  - Colorful bricks need TWO hits.\n  - Combo changes background color.\n  - Press ESC to pause.\n  - Drag from ball to launch.", font, 18);
        t.setFillColor(sf::Color::White); t.setPosition(40, 100); window.draw(t);
    }
}
void Game::renderAiming() { renderGame(); if (isDragging && aimLine.getVertexCount() > 0) window.draw(aimLine); }
void Game::renderGame() {
    drawBackground();
    window.draw(comboOverlay);
    for (size_t i = 0; i < ballTrail.size(); ++i) {
        sf::CircleShape trail(8 - i * 0.6f); trail.setPosition(ballTrail[i]);
        trail.setFillColor(sf::Color(255, 255, 255, 255 - i * 25)); window.draw(trail);
    }
    for (auto& b : bricks) if (!b.isDestroyed) window.draw(b.shape);
    if (bossShieldTexture.getSize().x > 0) {
        for (auto& sd : bossShields) {
            if (sd.brick.isDestroyed) continue;
            sf::Sprite shieldSprite(bossShieldTexture);
            shieldSprite.setOrigin(bossShieldTexture.getSize().x / 2.f, bossShieldTexture.getSize().y / 2.f);
            sf::Vector2f center = sd.brick.shape.getPosition() + sd.brick.shape.getSize() / 2.f;
            shieldSprite.setPosition(center);
            float scaleX = shieldBaseScale.x, scaleY = shieldBaseScale.y;
            if (boss.velocity.x > 0.f) scaleX = -shieldBaseScale.x;
            shieldSprite.setScale(scaleX, scaleY);
            window.draw(shieldSprite);
        }
    }
    else {
        for (auto& sd : bossShields) if (!sd.brick.isDestroyed) {
            sd.brick.shape.setFillColor(sf::Color::Black);
            window.draw(sd.brick.shape);
        }
    }
    if (boss.canAttack || boss.isSpawned) {
        if (bossTexture.getSize().x > 0) {
            sf::Sprite bossSprite(bossTexture);
            bossSprite.setOrigin(bossTexture.getSize().x / 2.f, bossTexture.getSize().y / 2.f);
            sf::Vector2f center = boss.shape.getPosition() + boss.shape.getSize() / 2.f;
            bossSprite.setPosition(center);
            float scaleX = bossBaseScale.x, scaleY = bossBaseScale.y;
            if (boss.velocity.x > 0.f) scaleX = -bossBaseScale.x;
            bossSprite.setScale(scaleX, scaleY);
            window.draw(bossSprite);
        }
        else {
            boss.shape.setFillColor(sf::Color(255, 100, 100));
            window.draw(boss.shape);
        }
    }
    for (auto& bb : buffBalls) window.draw(bb.shape);
    for (auto& ball : balls) window.draw(ball.shape);
    window.draw(paddle.shape);
    if (hasShieldBar) window.draw(shieldBar);
    for (auto& p : particles) window.draw(p.shape);
    if (bossTransition) {
        window.draw(blackOverlay);
        window.draw(transitionText);
    }
    if (boss.canAttack) {
        sf::Text hp("Boss HP: " + std::to_string(boss.health) + "/" + std::to_string(boss.maxHealth), font, 24);
        hp.setFillColor(sf::Color::Yellow); hp.setPosition(LOGIC_WIDTH - 200, 50); window.draw(hp);
    }
    sf::Text comboText("Combo: " + std::to_string(combo), font, 24); comboText.setFillColor(sf::Color::White);
    comboText.setPosition(LOGIC_WIDTH - 150, 10); window.draw(comboText);
    sf::Text livesText("Lives: " + std::to_string(lives), font, 24); livesText.setFillColor(sf::Color::White);
    livesText.setPosition(10, 10); window.draw(livesText);
    int yOff = 35;
    for (auto& buff : activeBuffs) {
        float rem = buff.duration - buff.timer.getElapsedTime().asSeconds();
        if (rem < 0) continue;
        std::string name; sf::Color c = sf::Color::Cyan;
        if (buff.type == BuffType::Penetrate) { name = "Penetrate"; c = sf::Color::Red; }
        else if (buff.type == BuffType::ShieldBar) { name = "Shield"; c = sf::Color::Magenta; }
        else continue;
        char buf[64]; snprintf(buf, sizeof(buf), "%s %.1fs", name.c_str(), rem);
        sf::Text t(buf, font, 20); t.setFillColor(c); t.setPosition(10, yOff); window.draw(t); yOff += 25;
    }
    if (state == GameState::Paused) {
        sf::RectangleShape overlay(sf::Vector2f(LOGIC_WIDTH, LOGIC_HEIGHT)); overlay.setFillColor(sf::Color(0, 0, 0, 180)); window.draw(overlay);
        float cx = LOGIC_WIDTH / 2, sy = LOGIC_HEIGHT / 2 - 80;
        auto drawBtn = [&](float y, const std::string& text, sf::Color fill) {
            sf::RectangleShape btn(sf::Vector2f(200, 50)); btn.setPosition(cx - 100, y);
            btn.setFillColor(fill); btn.setOutlineThickness(3); btn.setOutlineColor(sf::Color::Yellow);
            window.draw(btn);
            sf::Text t(text, font, 28); t.setFillColor(sf::Color::White); t.setPosition(cx - 50, y + 8);
            window.draw(t);
            };
        drawBtn(sy, "Resume", sf::Color(70, 70, 150));
        drawBtn(sy + 70, "Restart", sf::Color(150, 70, 70));
        drawBtn(sy + 140, "Main Menu", sf::Color(70, 150, 70));
    }
    if (state == GameState::GameOver) {
        sf::Text txt("GAME OVER", font, 48); txt.setFillColor(sf::Color::Red);
        txt.setPosition(LOGIC_WIDTH / 2 - txt.getLocalBounds().width / 2, LOGIC_HEIGHT / 2 - 100); window.draw(txt);
        sf::RectangleShape btn(sf::Vector2f(200, 60)); btn.setPosition(LOGIC_WIDTH / 2 - 100, 350);
        btn.setFillColor(sf::Color(100, 100, 200)); btn.setOutlineThickness(2); btn.setOutlineColor(sf::Color::Yellow);
        window.draw(btn);
        sf::Text t("Try Again", font, 28); t.setFillColor(sf::Color::White); t.setPosition(LOGIC_WIDTH / 2 - 60, 365); window.draw(t);
    }
    if (state == GameState::Victory) {
        sf::Text txt("VICTORY! Boss Defeated", font, 36); txt.setFillColor(sf::Color::Green);
        txt.setPosition(LOGIC_WIDTH / 2 - txt.getLocalBounds().width / 2, LOGIC_HEIGHT / 2 - 100); window.draw(txt);
        sf::RectangleShape btn(sf::Vector2f(200, 50)); btn.setPosition(LOGIC_WIDTH / 2 - 100, 400);
        btn.setFillColor(sf::Color(100, 100, 200)); btn.setOutlineThickness(2); btn.setOutlineColor(sf::Color::Yellow);
        window.draw(btn);
        sf::Text t("Main Menu", font, 28); t.setFillColor(sf::Color::White); t.setPosition(LOGIC_WIDTH / 2 - 70, 408); window.draw(t);
    }
}

void Game::run() {
    sf::Clock clock;
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds(); if (dt > 0.033f) dt = 0.033f;
        sf::Event e;
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Closed) window.close();
            if (e.type == sf::Event::Resized) updateViewport();
            switch (state) {
            case GameState::MainMenu: case GameState::DifficultyMenu: case GameState::HowToPlayMenu: handleMenuInput(e); break;
            case GameState::Aiming: handleAimingInput(e); break;
            case GameState::Playing: handleGameInput(e); break;
            case GameState::Paused: handlePausedInput(e); break;
            case GameState::GameOver: handleGameOverInput(e); break;
            case GameState::Victory: handleVictoryInput(e); break;
            }
        }
        if (state == GameState::MainMenu || state == GameState::DifficultyMenu || state == GameState::HowToPlayMenu) {
            updateMenu(dt); window.clear(); renderMenu();
        }
        else if (state == GameState::Aiming) { updateAiming(dt); window.clear(); renderAiming(); }
        else if (state == GameState::Playing) {
            updateGame(dt); window.clear(); renderGame();
            if (bgMusic.getStatus() != sf::Music::Playing && !bossTransition) bgMusic.play();
        }
        else { window.clear(); renderGame(); }
        window.display();
    }
}

int main() {
    Game game;
    game.run();
    return 0;
}