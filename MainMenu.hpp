#ifndef MAIN_MENU_HPP
#define MAIN_MENU_HPP

#include <SFML/Graphics.hpp>

enum class GameMode { HumanVsHuman, HumanVsComputer };
enum class Difficulty { Easy, Medium, Hard };
enum class MenuAction { None, Start, Rules, Exit };

class MainMenu {
public:
    explicit MainMenu(const sf::Font& font);

    MenuAction handleClick(sf::Vector2f position);
    void draw(sf::RenderWindow& window, sf::Vector2f mousePosition) const;

    GameMode getGameMode() const;
    Difficulty getDifficulty() const;

private:
    const sf::Font& font;
    GameMode gameMode = GameMode::HumanVsHuman;
    Difficulty difficulty = Difficulty::Easy;

    bool canStart() const;
    void drawButton(sf::RenderWindow& window, const sf::FloatRect& bounds,
                    const char* label, bool selected, bool enabled,
                    sf::Vector2f mousePosition) const;
    void drawCenteredText(sf::RenderWindow& window, const char* text,
                          unsigned int size, sf::Vector2f center,
                          sf::Color color, bool bold = false) const;
};

#endif
