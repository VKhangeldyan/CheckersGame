#include <cmath>

#include "UI/MainMenu.hpp"
#include "UI/BoardTheme.hpp"

namespace {
const sf::Color background(35, 39, 47);
const sf::Color beige(240, 217, 181);
const sf::Color brown(181, 136, 99);
const sf::Color muted(170, 175, 185);

const sf::FloatRect humanButton({40.f, 260.f}, {420.f, 60.f});
const sf::FloatRect computerButton({40.f, 338.f}, {420.f, 60.f});
const sf::FloatRect easyButton({40.f, 465.f}, {130.f, 54.f});
const sf::FloatRect mediumButton({185.f, 465.f}, {130.f, 54.f});
const sf::FloatRect hardButton({330.f, 465.f}, {130.f, 54.f});
const sf::FloatRect startButton({40.f, 595.f}, {420.f, 60.f});
const sf::FloatRect continueButton({40.f, 670.f}, {420.f, 50.f});
const sf::FloatRect rulesButton({40.f, 735.f}, {200.f, 44.f});
const sf::FloatRect exitButton({260.f, 735.f}, {200.f, 44.f});
const sf::FloatRect classicButton({550.f, 670.f}, {150.f, 42.f});
const sf::FloatRect forestButton({725.f, 670.f}, {150.f, 42.f});
const sf::FloatRect slateButton({900.f, 670.f}, {150.f, 42.f});
const sf::FloatRect soundButton({1038.f, 24.f}, {44.f, 44.f});

void drawRoundedRectangle(
    sf::RenderWindow& window,
    const sf::FloatRect& bounds,
    float radius,
    sf::Color fill,
    sf::Color outline,
    float outlineThickness = 0.f
) {
    constexpr int segments = 12;
    constexpr float pi = 3.14159265358979323846f;

    const float width = bounds.size.x;
    const float height = bounds.size.y;

    const sf::Vector2f centers[] = {
        {width - radius, radius},
        {width - radius, height - radius},
        {radius, height - radius},
        {radius, radius}
    };

    sf::ConvexShape shape;
    shape.setPointCount(4 * (segments + 1));

    for(int corner = 0; corner < 4; ++corner) {
        for(int step = 0; step <= segments; ++step) {
            const float degrees = -90.f + corner * 90.f + step * 90.f / segments;
            const float angle = degrees * pi / 180.f;

            shape.setPoint(
                corner * (segments + 1) + step,
                {
                    centers[corner].x + std::cos(angle) * radius,
                    centers[corner].y + std::sin(angle) * radius
                }
            );
        }
    }

    shape.setPosition(bounds.position);
    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(outlineThickness);

    window.draw(shape);
}
}

MainMenu::MainMenu(const sf::Font& font)
    : font(font) {
}

GameMode MainMenu::getGameMode() const {
    return gameMode;
}

Difficulty MainMenu::getDifficulty() const {
    return difficulty;
}

BoardTheme MainMenu::getBoardTheme() const {
    return boardTheme;
}

void MainMenu::setBoardTheme(BoardTheme theme) {
    boardTheme = theme;
}

bool MainMenu::canStart() const {
    return true;
}

void MainMenu::setContinueAvailable(bool available) {
    continueAvailable = available;
}

MenuAction MainMenu::handleClick(sf::Vector2f position) {
    if(soundButton.contains(position)) {
        return MenuAction::ToggleSound;
    } else if(classicButton.contains(position)) {
        boardTheme = BoardTheme::Classic;
    } else if(forestButton.contains(position)) {
        boardTheme = BoardTheme::Forest;
    } else if(slateButton.contains(position)) {
        boardTheme = BoardTheme::Slate;
    } else if(humanButton.contains(position)) {
        gameMode = GameMode::HumanVsHuman;
    } else if(computerButton.contains(position)) {
        gameMode = GameMode::HumanVsComputer;
    } else if(gameMode == GameMode::HumanVsComputer) {
        if(easyButton.contains(position)) {
            difficulty = Difficulty::Easy;
        } else if(mediumButton.contains(position)) {
            difficulty = Difficulty::Medium;
        } else if(hardButton.contains(position)) {
            difficulty = Difficulty::Hard;
        }
    }

    if(startButton.contains(position) && canStart()) {
        return MenuAction::Start;
    }

    if(continueAvailable && continueButton.contains(position)) {
        return MenuAction::Continue;
    }

    if(rulesButton.contains(position)) {
        return MenuAction::Rules;
    }

    if(exitButton.contains(position)) {
        return MenuAction::Exit;
    }

    return MenuAction::None;
}

void MainMenu::drawCenteredText(
    sf::RenderWindow& window,
    const char* text,
    unsigned int size,
    sf::Vector2f center,
    sf::Color color,
    bool bold
) const {
    sf::Text label(font, text, size);

    if(bold) {
        label.setStyle(sf::Text::Bold);
        label.setOutlineColor(color);
        label.setOutlineThickness(0.25f);
    }

    const sf::FloatRect bounds = label.getLocalBounds();

    label.setOrigin({
        bounds.position.x + bounds.size.x / 2.f,
        bounds.position.y + bounds.size.y / 2.f
    });

    label.setPosition(center);
    label.setFillColor(color);

    window.draw(label);
}

void MainMenu::drawButton(
    sf::RenderWindow& window,
    const sf::FloatRect& bounds,
    const char* label,
    bool selected,
    bool enabled,
    sf::Vector2f mousePosition
) const {
    const bool hovered = enabled && bounds.contains(mousePosition);
    const bool filled = selected || hovered;

    const sf::Color fill = !enabled ? sf::Color(224, 206, 179) : (filled ? background : beige);
    const sf::Color outline = enabled ? background : sf::Color(173, 154, 128);

    drawRoundedRectangle(window, bounds, 12.f, fill, outline, 2.f);

    const sf::Color textColor = !enabled ? sf::Color(145, 133, 117) : (filled ? beige : background);
    const unsigned int size = bounds.size.x < 150.f ? 21u : 26u;

    drawCenteredText(
        window,
        label,
        size,
        {
            bounds.position.x + bounds.size.x / 2.f,
            bounds.position.y + bounds.size.y / 2.f
        },
        textColor,
        true
    );
}

void MainMenu::draw(sf::RenderWindow& window, sf::Vector2f mousePosition, bool soundsEnabled) const {
    const BoardColors colors = getBoardColors(boardTheme);
    sf::RectangleShape backdrop({1100.f, 800.f});
    backdrop.setFillColor(background);
    window.draw(backdrop);

    sf::RectangleShape sidebar({500.f, 800.f});
    sidebar.setFillColor(beige);
    window.draw(sidebar);

    drawCenteredText(window, "CHECKERS", 60, {250.f, 115.f}, background, true);
    drawCenteredText(window, "New Game", 29, {250.f, 184.f}, background, true);

    sf::RectangleShape accent({66.f, 3.f});
    accent.setFillColor(brown);

    accent.setPosition({40.f, 183.f});
    window.draw(accent);

    accent.setPosition({394.f, 183.f});
    window.draw(accent);

    drawButton(window, humanButton, "Human vs Human", gameMode == GameMode::HumanVsHuman, true, mousePosition);
    drawButton( window, computerButton, "Human vs Computer", gameMode == GameMode::HumanVsComputer, true, mousePosition);

    const bool computer = gameMode == GameMode::HumanVsComputer;

    drawCenteredText(window, "DIFFICULTY", 24, {250.f, 434.f}, background, true);

    drawButton(window, easyButton, "Easy", computer && difficulty == Difficulty::Easy, computer, mousePosition);
    drawButton(window, mediumButton, "Medium", computer && difficulty == Difficulty::Medium, computer, mousePosition);
    drawButton(window, hardButton, "Hard", computer && difficulty == Difficulty::Hard, computer, mousePosition);

    drawCenteredText(
        window,
        computer ? "Your color will be chosen randomly" :
                   "Two players on this computer",
        17,
        {250.f, 557.f},
        sf::Color(98, 83, 67)
    );

    drawButton(window, startButton, "START GAME", true, canStart(), mousePosition);
    drawButton(window, continueButton, "CONTINUE GAME", false, continueAvailable, mousePosition);
    drawButton(window, rulesButton, "RULES", false, true, mousePosition);
    drawButton(window, exitButton, "EXIT", false, true, mousePosition);

    constexpr float boardX = 550.f;
    constexpr float boardY = 125.f;
    constexpr float squareSize = 62.5f;
    constexpr float boardSize = 8.f * squareSize;

    sf::RectangleShape border({boardSize + 12.f, boardSize + 12.f});

    border.setPosition({boardX - 6.f, boardY - 6.f});

    border.setFillColor(colors.frame);
    border.setOutlineColor(colors.outerFrame);
    border.setOutlineThickness(2.f);
    window.draw(border);

    for(int row = 0; row < 8; ++row) {
        for(int col = 0; col < 8; ++col) {
            sf::RectangleShape square({squareSize, squareSize});

            square.setPosition({
                boardX + col * squareSize,
                boardY + row * squareSize
            });

            square.setFillColor(
                (row + col) % 2 == 0 ? colors.lightSquare : colors.darkSquare
            );

            window.draw(square);
        }
    }

    const int pieces[][3] = {
        {0, 5, 2},
        {2, 1, 2},
        {3, 6, 2},
        {4, 3, 1},
        {5, 0, 1},
        {6, 5, 1}
    };

    for(const auto& position : pieces) {
        constexpr float radius = 22.f;

        sf::CircleShape piece(radius, 64);
        piece.setOrigin({radius, radius});

        piece.setPosition({
            boardX + (position[1] + 0.5f) * squareSize,
            boardY + (position[0] + 0.5f) * squareSize
        });

        const bool white = position[2] == 1;

        piece.setFillColor(white ? sf::Color(235, 235, 235) : sf::Color(36, 36, 36));
        piece.setOutlineThickness(2.f);
        piece.setOutlineColor(white ? sf::Color(170, 170, 170) : sf::Color(12, 12, 12));

        window.draw(piece);
    }

    drawCenteredText(window, "BOARD THEME", 19, {800.f, 647.f}, beige, true);
    
    auto drawThemeButton = [&](const sf::FloatRect& bounds, const char* name, BoardTheme theme) {
        const bool selected = boardTheme == theme;
        const bool hovered = bounds.contains(mousePosition);

        const sf::Color fill = selected ? sf::Color(59, 55, 49) : (hovered ? sf::Color(49, 54, 63) : background);
        const sf::Color outline = selected ? beige : sf::Color(95, 101, 112);

        drawRoundedRectangle(window, bounds, 10.f, fill, outline, selected ? 3.f : 1.f);
        drawCenteredText(window, name, 21,
                          {
                            bounds.position.x + bounds.size.x / 2.f,
                            bounds.position.y + bounds.size.y / 2.f
                          },
                          beige, true );
    };

    drawThemeButton(classicButton, "Classic", BoardTheme::Classic);
    drawThemeButton(forestButton, "Forest", BoardTheme::Forest);
    drawThemeButton(slateButton, "Slate", BoardTheme::Slate);
    drawCenteredText(window, "C++ / SFML", 16, {800.f, 742.f}, muted);


    const bool soundHovered = soundButton.contains(mousePosition);

    drawRoundedRectangle(window, soundButton, 10.f, soundHovered ? sf::Color(52, 57, 67) : background, sf::Color(100, 106, 118), 1.f);

    const sf::Vector2f center = {
        soundButton.position.x + soundButton.size.x / 2.f,
        soundButton.position.y + soundButton.size.y / 2.f
    };

    const sf::Color iconColor = soundsEnabled ? beige : muted;

    sf::RectangleShape speakerBody({6.f, 8.f});
    speakerBody.setPosition({center.x - 12.f, center.y - 4.f});
    speakerBody.setFillColor(iconColor);
    window.draw(speakerBody);

    sf::ConvexShape speaker;
    speaker.setPointCount(4);
    speaker.setPoint(0, {-7.f, -4.f});
    speaker.setPoint(1, {1.f, -11.f});
    speaker.setPoint(2, {1.f, 11.f});
    speaker.setPoint(3, {-7.f, 4.f});
    speaker.setPosition(center);
    speaker.setFillColor(iconColor);
    window.draw(speaker);

    if(soundsEnabled) {
        for(int wave = 0; wave < 2; wave++) {
            const float radius = 8.f + wave * 5.f;

            sf::VertexArray arc(sf::PrimitiveType::LineStrip, 21);

            for(int i = 0; i <= 20; i++) {
                const float angle = -0.8f + i * 1.6f / 20.f;

                arc[i].position = {
                    center.x + 1.f + std::cos(angle) * radius,
                    center.y + std::sin(angle) * radius
                };

                arc[i].color = iconColor;
            }

            window.draw(arc);
        }
    } else {
        sf::RectangleShape slash({2.f, 32.f});
        slash.setOrigin({1.f, 16.f});
        slash.setPosition(center);
        slash.setRotation(sf::degrees(-40.f));
        slash.setFillColor(sf::Color(210, 145, 130));
        window.draw(slash);
    }
}
