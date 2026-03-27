#include <SFML/Graphics.hpp>
#include <vector>
#include <ctime>
#include <optional>
#include <string>
#include <algorithm> // Thư viện cho hàm std::max

class Bullet {
public:
    sf::CircleShape shape;
    float speed = -12.f;
    Bullet(sf::Vector2f pos) {
        shape.setRadius(5.f);
        shape.setFillColor(sf::Color::Yellow);
        shape.setPosition(pos);
    }
    void update() { shape.move({0.f, speed}); }
};

class Asteroid {
public:
    sf::CircleShape shape;
    float speed;
    Asteroid(float s) : speed(s) {
        shape.setRadius(20.f);
        shape.setFillColor(sf::Color::Red);
        shape.setPosition({static_cast<float>(rand() % 760), -50.f});
    }
    void update() { shape.move({0.f, speed}); }
};

int main() {
    srand(static_cast<unsigned>(time(NULL)));
    sf::RenderWindow window(sf::VideoMode({800, 600}), "Space Shooter - 5 Lives & 5 Levels");
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.openFromFile("arial.ttf")) return -1;

    sf::Text uiText(font);
    uiText.setCharacterSize(22);
    uiText.setFillColor(sf::Color::White);
    uiText.setPosition({10.f, 10.f});

    // --- Biến điều khiển Game ---
    int score = 0;
    int currentLevel = 1;
    int lives = 5; // Bắt đầu với 5 mạng
    float baseAsteroidSpeed = 3.f;
    bool gameOver = false;
    bool gameVictory = false;

    // Cơ chế bất tử tạm thời sau khi va chạm
    sf::Clock invincibilityClock;
    bool isInvincible = false;

    int levelThresholds[] = { 100, 200, 300, 400, 500 };

    sf::RectangleShape player(sf::Vector2f(50.f, 50.f));
    player.setFillColor(sf::Color::Cyan);
    player.setPosition({375.f, 500.f});

    std::vector<Bullet> bullets;
    std::vector<Asteroid> asteroids;

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
            
            if (!gameOver && !gameVictory) {
                if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                    if (keyPressed->code == sf::Keyboard::Key::Space) {
                        bullets.push_back(Bullet(player.getPosition() + sf::Vector2f(20.f, -10.f)));
                    }
                }
            }
        }

        if (!gameOver && !gameVictory) {
            // 1. Di chuyển Tàu
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) && player.getPosition().x > 0)
                player.move({-8.f, 0.f});
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) && player.getPosition().x < 750)
                player.move({8.f, 0.f});

            // 2. Sinh thiên thạch
            if (rand() % (std::max(10, 50 - (currentLevel * 7))) == 0) {
                asteroids.push_back(Asteroid(baseAsteroidSpeed + (currentLevel * 0.8f)));
            }

            // 3. Xử lý Đạn và Tấn công
            for (int i = 0; i < bullets.size(); i++) {
                bullets[i].update();
                if (bullets[i].shape.getPosition().y < -10) {
                    bullets.erase(bullets.begin() + i); i--; continue;
                }
                for (int j = 0; j < asteroids.size(); j++) {
                    if (bullets[i].shape.getGlobalBounds().findIntersection(asteroids[j].shape.getGlobalBounds())) {
                        bullets.erase(bullets.begin() + i);
                        asteroids.erase(asteroids.begin() + j);
                        score += 10;
                        i--; break;
                    }
                }
            }

            // 4. Kiểm tra Qua màn
            if (currentLevel <= 5 && score >= levelThresholds[currentLevel - 1]) {
                if (currentLevel == 5) gameVictory = true;
                else { currentLevel++; asteroids.clear(); }
            }

            // 5. Kiểm tra Va chạm với Player (Mất mạng)
            if (isInvincible && invincibilityClock.getElapsedTime().asSeconds() > 2.0f) {
                isInvincible = false;
                player.setFillColor(sf::Color::Cyan); // Hết bất tử, hiện màu bình thường
            }

            for (int i = 0; i < asteroids.size(); i++) {
                asteroids[i].update();
                
                // Nếu tàu không bất tử và chạm thiên thạch
                if (!isInvincible && asteroids[i].shape.getGlobalBounds().findIntersection(player.getGlobalBounds())) {
                    lives--; 
                    asteroids.erase(asteroids.begin() + i);
                    i--;
                    if (lives <= 0) {
                        gameOver = true;
                    } else {
                        isInvincible = true;
                        invincibilityClock.restart();
                        player.setFillColor(sf::Color(0, 255, 255, 100)); // Làm mờ tàu khi bất tử
                    }
                } else if (asteroids[i].shape.getPosition().y > 600) {
                    asteroids.erase(asteroids.begin() + i); i--;
                }
            }
        }

        // --- RENDER ---
        window.clear(sf::Color(10, 10, 25));

        if (!gameOver && !gameVictory) {
            window.draw(player);
            for (auto& b : bullets) window.draw(b.shape);
            for (auto& a : asteroids) window.draw(a.shape);
            
            // Hiển thị HUD
            std::string hpStr = "";
            for(int i=0; i<lives; i++) hpStr += " I "; // Vẽ vạch biểu thị mạng
            
            uiText.setString("Score: " + std::to_string(score) + " / " + std::to_string(levelThresholds[currentLevel-1]) +
                             "\nLevel: " + std::to_string(currentLevel) + 
                             "\nLives: " + hpStr);
            window.draw(uiText);
        } 
        else {
            sf::Text endText(font);
            endText.setCharacterSize(40);
            if (gameOver) {
                endText.setString("GAME OVER!\nScore: " + std::to_string(score) + "\nPress Esc to Exit");
                endText.setFillColor(sf::Color::Red);
            } else {
                endText.setString("MISSION ACCOMPLISHED!\nTotal Score: " + std::to_string(score) + "\nPress Esc to Exit");
                endText.setFillColor(sf::Color::Green);
            }
            endText.setPosition({180.f, 200.f});
            window.draw(endText);
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape)) window.close();
        }

        window.display();
    }
    return 0;
}