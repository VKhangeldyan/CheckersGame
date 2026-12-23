#include <iostream>
#include <string>
#include <random>
#include <algorithm>
#include <optional>
#include <cmath>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include "Game/CheckersGame.hpp"
#include "UI/MainMenu.hpp"
#include "Computer/ComputerPlayer.hpp"
#include "Game/GameSettings.hpp"
#include "Storage/GameStorage.hpp"
#include "UI/BoardTheme.hpp"
#include "Storage/BoardThemeStorage.hpp"


enum class PendingAction {
    None,
    Restart,
    ReturnToMenu
};

struct MoveAnimation {
    bool active = false;

    sf::Vector2f startPosition;
    sf::Vector2f endPosition;
    sf::Clock clock;

    Position destination;
    Position capturedPosition;
    int capturedPiece = 0;
    int pieceValue = 0;
    float duration = 0.2f;
};

void startMoveAnimation(MoveAnimation& animation, Position from, Position to, int pieceValue,
                        float squareSize, Position capturedPosition, int capturedPiece, float boardOffset) {

                            animation.startPosition = {
                                    boardOffset + (from.col + 0.5f) * squareSize,
                                    boardOffset + (from.row + 0.5f) * squareSize
                            };

                            animation.endPosition = {
                                   boardOffset + (to.col + 0.5f) * squareSize,
                                   boardOffset + (to.row + 0.5f) * squareSize
                            };

                            animation.destination = to;
                            animation.pieceValue = pieceValue;

                            animation.capturedPosition = capturedPosition;
                            animation.capturedPiece = capturedPiece;

                            animation.clock.restart();
                            animation.active = true;
                         }


void drawPiece(sf::RenderWindow& window, int pieceValue, sf::Vector2f center,
                float radius, bool selected = false) {

                      const bool white = (pieceValue == 1 || pieceValue == 3);
                      const bool king = (pieceValue == 3 || pieceValue == 4);

                      sf::CircleShape shadow(radius + 1.f, 64);
                      shadow.setOrigin({radius + 1.f, radius + 1.f});
                      shadow.setPosition({center.x + 1.f, center.y + 3.f});
                      shadow.setFillColor(sf::Color(0, 0, 0, 65));

                      window.draw(shadow);

                      sf::CircleShape piece(radius, 64);
                      piece.setOrigin({radius, radius});
                      piece.setPosition(center);

                      piece.setFillColor(white ? sf::Color(155, 155, 150) : sf::Color(10, 10, 10));
                      piece.setOutlineThickness(selected ? 4.f : 1.f);
                      piece.setOutlineColor(selected ? sf::Color(240, 196, 70) : sf::Color(55, 45, 35));

                      window.draw(piece);

                      const float rimRadius = radius - 1.5f;

                      sf::CircleShape rim(rimRadius, 64);
                      rim.setOrigin({rimRadius, rimRadius});
                      rim.setPosition({center.x, center.y - 1.f});
                      rim.setFillColor(white ? sf::Color(252, 250, 243) : sf::Color(72, 72, 70));

                      window.draw(rim);

                      const float faceRadius = radius - 3.f;

                      sf::CircleShape face(faceRadius, 64);
                      face.setOrigin({faceRadius, faceRadius});
                      face.setPosition(center);
                      face.setFillColor(white ? sf::Color(239, 238, 232) : sf::Color(32, 33, 32));

                      window.draw(face);

                      if(king) {
                        const sf::Color gold(235, 185, 55);

                        auto drawPeak = [&](sf::Vector2f left, sf::Vector2f tip, sf::Vector2f right) {
                            sf::ConvexShape peak;
                            peak.setPointCount(3);
                            peak.setPoint(0, left);
                            peak.setPoint(1, tip);
                            peak.setPoint(2, right);

                            peak.setScale({radius, radius});
                            peak.setPosition(center);
                            peak.setFillColor(gold);

                            window.draw(peak);
                        };

                        drawPeak({-0.44f, 0.18f}, {-0.55f, -0.35f}, {-0.10f, 0.18f});
                        drawPeak({-0.30f, 0.18f}, { 0.00f, -0.50f}, { 0.30f, 0.18f});
                        drawPeak({ 0.10f, 0.18f}, { 0.55f, -0.35f}, { 0.44f, 0.18f});

                        sf::ConvexShape body;
                        body.setPointCount(4);
                        body.setPoint(0, {-0.46f, 0.05f});
                        body.setPoint(1, {0.46f, 0.05f});
                        body.setPoint(2, {0.46f, 0.28f});
                        body.setPoint(3, {-0.40f, 0.28f});

                        body.setScale({radius, radius});
                        body.setPosition(center);
                        body.setFillColor(gold);

                        window.draw(body);

                        sf::RectangleShape base({radius * 0.84f, radius * 0.12f});
                        base.setPosition({center.x - radius * 0.42f, center.y + radius * 0.28f});
                        base.setFillColor(sf::Color(165, 112, 30));
                        
                        window.draw(base);
                      }
                } 
                
sf::Vector2f getAnimationPosition(const MoveAnimation& animation) {
    const float progress = std::clamp(animation.clock.getElapsedTime().asSeconds() / animation.duration, 0.f, 1.f);

    return {
        animation.startPosition.x + (animation.endPosition.x - animation.startPosition.x) * progress,
        animation.startPosition.y + (animation.endPosition.y - animation.startPosition.y) * progress
    };
}

void drawRules(sf::RenderWindow& window, const sf::Font& font, const sf::FloatRect& backBounds, sf::Vector2f mousePosition) {
    sf::Text title(font, "GAME RULES", 36);
    title.setPosition({70.f, 45.f});
    title.setStyle(sf::Text::Bold);
    title.setFillColor(sf::Color(240, 217, 181));

    sf::Text text(font,
    "White moves first. Each player starts with 12 pieces.\n"
    "\n"
    "A regular piece moves one square diagonally forward.\n"
    "Regular pieces capture diagonally forward or backward into an empty square.\n"
    "Capturing is mandatory. If another capture is available,\n"
    "continue capturing with the same piece.\n"
    "\n"
    "A piece becomes a king when it reaches the opposite end of the board.\n"
    "Kings move any number of empty squares diagonally in either direction.\n"
    "Each jump captures one enemy piece and lands on an empty square beyond it.\n"
    "\n"
    "You win when your opponent has no pieces or no legal moves left.\n"
    "\n"
    "DRAW CONDITIONS USED IN THIS GAME\n"
    "A draw occurs on the fourth appearance of the same board position,\n"
    "with the same piece types and the same player to move.\n"
    "\n"
    "One king each: a draw after 7 moves per player without a capture.\n"
    "Other king-only positions: 15 moves per player without a capture.\n"
    "Counting starts after the king-only position is reached.\n"
    "A capture resets the counter. These limits do not apply while men remain.\n"
    "A winning move takes priority over the move-limit draw.\n",
    19);

    text.setPosition({70.f, 120.f});
    text.setLineSpacing(1.1f);
    text.setFillColor(sf::Color(235, 235, 235));

    const bool hovered = backBounds.contains(mousePosition);

    sf::RectangleShape backButton(backBounds.size);
    backButton.setPosition(backBounds.position);

    backButton.setFillColor(hovered ? sf::Color(255, 232, 196) : sf::Color(240, 217, 181));

    sf::Text backText(font, "BACK", 22);
    backText.setStyle(sf::Text::Bold);
    backText.setFillColor(sf::Color(35, 39, 47));

    const sf::FloatRect textBounds = backText.getLocalBounds();

    backText.setOrigin({
        textBounds.position.x + textBounds.size.x / 2.f,
        textBounds.position.y + textBounds.size.y / 2.f
    });

    backText.setPosition({
        backBounds.position.x + backBounds.size.x / 2.f,
        backBounds.position.y + backBounds.size.y / 2.f
    });

    window.draw(title);
    window.draw(text);
    window.draw(backButton);
    window.draw(backText);
}

void drawBoardCoordinates(
    sf::RenderWindow& window,
    const sf::Font& font,
    const CheckersGame& game,
    float squareSize,
    float boardOffset,
    sf::Color coordinateColor
) {
     auto drawLabel = [&](const std::string& value, sf::Vector2f center) {
        sf::Text label(font, value, 22);
        label.setStyle(sf::Text::Bold);
        label.setFillColor(coordinateColor);

        const sf::FloatRect bounds = label.getLocalBounds();

        label.setOrigin({
            bounds.position.x + bounds.size.x / 2.f,
            bounds.position.y + bounds.size.y / 2.f
        });

        label.setPosition(center);
        window.draw(label);
     };

     const float nearEdge = boardOffset / 2.f;
     const float farEdge = boardOffset + CheckersGame::BOARD_SIZE * squareSize + boardOffset / 2.f;

     for(int i = 0; i < CheckersGame::BOARD_SIZE; i++) {
        const float center = boardOffset + (i + 0.5f) * squareSize;
        const std::string column = game.getSquareName({0, i}).substr(0, 1);
        const std::string rank = game.getSquareName({i, 0}).substr(1);

        drawLabel(column, {center, nearEdge});
        drawLabel(column, {center, farEdge});

        drawLabel(rank, {nearEdge, center});
        drawLabel(rank, {farEdge, center});
     }
}

void drawPanelCard(sf::RenderWindow& window, sf::Vector2f position, sf::Vector2f size,
                   sf::Color fillColor = sf::Color(43, 47, 56), sf::Color outlineColor = sf::Color(72, 77, 87)) {
    constexpr float radius = 10.f;
    constexpr int segments = 8;
    constexpr float pi = 3.14159265358979323846f;

    const sf::Vector2f centers[] = {
        {size.x - radius, radius},
        {size.x - radius, size.y - radius},
        {radius, size.y - radius},
        {radius, radius}
    };

    sf::ConvexShape card;
    card.setPointCount(4 * (segments + 1));

    for(int corner = 0; corner < 4; corner++) {
        for(int step = 0; step <= segments; step++) {
            const float angle = (-90.f + corner * 90.f + step * 90.f / segments) * pi / 180.f;

            card.setPoint(corner * (segments + 1) + step,
                          {
                            centers[corner].x + std::cos(angle) * radius,
                            centers[corner].y + std::sin(angle) * radius
                          });
        }
    }

    card.setPosition(position);
    card.setFillColor(fillColor);
    card.setOutlineColor(outlineColor);
    card.setOutlineThickness(1.f);

    window.draw(card);
}

void drawKeyHint(
    sf::RenderWindow& window,
    const sf::Font& font,
    const std::string& key,
    const std::string& description,
    sf::Vector2f position
) {
    const sf::Vector2f keySize = {38.f, 28.f};

    drawPanelCard(window, position, keySize);

    sf::Text keyText(font, key, 14);
    keyText.setStyle(sf::Text::Bold);
    keyText.setFillColor(sf::Color(240, 217, 181));

    const sf::FloatRect bounds = keyText.getLocalBounds();

    keyText.setOrigin({
        bounds.position.x + bounds.size.x / 2.f,
        bounds.position.y + bounds.size.y / 2.f
    });

    keyText.setPosition({
        position.x + keySize.x / 2.f,
        position.y + keySize.y / 2.f
    });

    sf::Text descriptionText(font, description, 15);
    descriptionText.setFillColor(sf::Color(215, 218, 225));
    descriptionText.setPosition({
        position.x + keySize.x + 8.f,
        position.y + 4.f
    });

    window.draw(keyText);
    window.draw(descriptionText);
}

void drawMoveHistory(sf::RenderWindow& window, const sf::Font& font, const std::vector<std::string>& lines, size_t scrollOffset) {
    if(lines.empty()) {
        sf::Text emptyText(font, "No moves yet.", 16);
        emptyText.setPosition({834.f, 324.f});
        emptyText.setFillColor(sf::Color(170, 175, 185));

        window.draw(emptyText);
        return;
    }

    const size_t maxScroll = lines.size() > 10 ? lines.size() - 10 : 0;

    if(scrollOffset > maxScroll) {
        scrollOffset = maxScroll;
    }

    const size_t end = lines.size() - scrollOffset;
    const size_t first = end > 10 ? end - 10 : 0;

    for(size_t i = first; i < end; i++) {
        const float y = 320.f + static_cast<float>(i - first) * 28.f;
        const bool latest = i == lines.size() - 1;

        sf::RectangleShape row({252.f, 27.f});
        row.setPosition({824.f, y});

        if(latest) {
            row.setFillColor(sf::Color(76, 69, 58));
        } else {
            row.setFillColor((i - first) % 2 == 0 ? sf::Color(43, 47, 56) : sf::Color(51, 55, 64));
        }

        window.draw(row);

        if(latest) {
            sf::RectangleShape accent({3.f, 27.f});
            accent.setPosition({824.f, y});
            accent.setFillColor(sf::Color(240, 217, 181));

            window.draw(accent);
        }

        sf::Text text(font, lines[i], 16);
        text.setPosition({834.f, y + 3.f});
        text.setStyle(sf::Text::Bold);
        text.setFillColor(sf::Color(235, 235, 235));

        window.draw(text);
    }

    if(lines.size() > 10) {
        const float trackX = 1080.f;
        const float trackY = 320.f;
        const float trackHeight = 280.f;
        const float trackWidth = 4.f;

        sf::RectangleShape track({trackWidth, trackHeight});
        track.setPosition({trackX, trackY});
        track.setFillColor(sf::Color(65, 69, 78));

        window.draw(track);

        float thumbHeight = trackHeight * 10.f / static_cast<float>(lines.size());

        if(thumbHeight > 80.f) {
            thumbHeight = 80.f;
        } else if(thumbHeight < 24.f) {
            thumbHeight = 24.f;
        }

        const float progress = static_cast<float>(first) / static_cast<float>(lines.size() - 10);
        const float thumbY = trackY + progress * (trackHeight - thumbHeight);

        sf::RectangleShape thumb({trackWidth, thumbHeight});
        thumb.setPosition({trackX, thumbY});
        thumb.setFillColor(sf::Color(190, 193, 200));

        window.draw(thumb);
    }
}

void drawConfirmation(
    sf::RenderWindow& window,
    const sf::Font& font,
    PendingAction action,
    const sf::FloatRect& yesBounds,
    const sf::FloatRect& noBounds,
    const sf::FloatRect& cancelBounds,
    sf::Vector2f mousePosition,
    bool showSaveOptions = false
) {
    sf::RectangleShape overlay({1100.f, 800.f});
    overlay.setFillColor(sf::Color(0, 0, 0, 180));
    window.draw(overlay);

    drawPanelCard(window, {250.f, 280.f}, {600.f, 270.f}, sf::Color(35, 39, 47), sf::Color(100, 91, 76));

    const bool restart = action == PendingAction::Restart;
    const char* message = showSaveOptions ? "Save your game before returning to the menu" :
                                            (restart ? "Restart the current game?" : "Return to the main menu?");

    sf::Text description(font, message, 20);
    description.setStyle(sf::Text::Bold);
    description.setFillColor(sf::Color(240, 217, 181));

    const sf::FloatRect messageBounds = description.getLocalBounds();

    description.setOrigin({
        messageBounds.position.x + messageBounds.size.x / 2.f,
        messageBounds.position.y + messageBounds.size.y / 2.f
    });
    description.setPosition({550.f, 345.f});
    window.draw(description);

    auto drawChoice = [&](const sf::FloatRect& bounds, const char* text, bool primary) {
        const bool hovered = bounds.contains(mousePosition);
        const sf::Color fill = primary ? (hovered ? sf::Color(255, 232, 196) : sf::Color(240, 217, 181)) :
                                         (hovered ? sf::Color(60, 65, 76) : sf::Color(43, 47, 56));

        drawPanelCard(window, bounds.position, bounds.size, fill, sf::Color(100, 96, 88));

        sf::Text label(font, text, 18);
        label.setStyle(sf::Text::Bold);
        label.setFillColor(primary ? sf::Color(35, 39, 47) : sf::Color(235, 235, 235));

        const sf::FloatRect textBounds = label.getLocalBounds();

        label.setOrigin({
            textBounds.position.x + textBounds.size.x / 2.f,
            textBounds.position.y + textBounds.size.y / 2.f
        });

        label.setPosition({
            bounds.position.x + bounds.size.x / 2.f,
            bounds.position.y + bounds.size.y / 2.f
        });

        window.draw(label);
    };

    if(showSaveOptions) {
        drawChoice(yesBounds, "Save & Menu", true);
        drawChoice(noBounds, "Don't Save", false);
        drawChoice(cancelBounds, "Cancel", false);
    } else {
        drawChoice(yesBounds, restart ? "Restart" : "Leave", true);
        drawChoice(noBounds, "Cancel", false);
    }
}


int main() {
    const float SQUARE_SIZE = 88.0f;
    const float PIECE_RADIUS = 33.0f;
    const float BOARD_OFFSET = 48.f; 

    size_t historyScroll = 0;

    CheckersGame game;
    MoveAnimation animation;

    sf::RenderWindow window(sf::VideoMode({1100, 800}), "Checkers Game - New Game", sf::Style::Titlebar | sf::Style::Close);

    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);

    sf::SoundBuffer moveBuffer;
    const bool moveSoundLoaded = moveBuffer.loadFromFile("assets/sounds/move.wav");
    if(!moveSoundLoaded) {
        std::cerr << "Could not load move sound\n";
    }
    sf::Sound moveSound(moveBuffer);
    moveSound.setVolume(60.f);


    sf::SoundBuffer captureBuffer;
    const bool captureSoundLoaded = captureBuffer.loadFromFile("assets/sounds/capture.wav");
    if(!captureSoundLoaded) {
        std::cerr << "Could not load capture sound\n";
    }
    sf::Sound captureSound(captureBuffer);
    captureSound.setVolume(60.f);


    sf::SoundBuffer promotionBuffer;
    const bool promotionSoundLoaded = promotionBuffer.loadFromFile("assets/sounds/promotion.wav");
    if(!promotionSoundLoaded) {
        std::cerr << "Could not load promotion sound\n";
    }
    sf::Sound promotionSound(promotionBuffer);
    promotionSound.setVolume(60.f);


    sf::SoundBuffer winBuffer;
    const bool winSoundLoaded = winBuffer.loadFromFile("assets/sounds/win.wav");
    if(!winSoundLoaded) {
        std::cerr << "Could not load win sound\n";
    }
    sf::Sound winSound(winBuffer);
    winSound.setVolume(60.f);

    sf::SoundBuffer drawBuffer;
    const bool drawSoundLoaded = drawBuffer.loadFromFile("assets/sounds/draw.wav");
    if(!drawSoundLoaded) {
        std::cerr << "Could not load draw sound\n";
    }
    sf::Sound drawSound(drawBuffer);
    drawSound.setVolume(60.f);

    bool soundsEnabled = true;

    sf::Color whitePiece(235, 235, 235);
    sf::Color blackPiece(40, 40, 40);

    sf::Font font;

    if(!font.openFromFile("assets/fonts/DejaVuSans.ttf")) {
        std::cerr << "Failed to open assets/fonts/DejaVuSans.ttf. Run from the project folder.\n";
        return 1;
    }

    MainMenu menu(font);
    menu.setBoardTheme(loadBoardTheme("boardTheme.txt"));

    bool inMenu = true;
    bool showingRules = false;
    bool hasUnsavedChanges = false;

    PendingAction pendingAction = PendingAction::None;

    const sf::FloatRect backBounds({70.f, 700.f}, {220.f, 50.f});
    const sf::FloatRect yesBounds({285.f, 425.f}, {250.f, 48.f});
    const sf::FloatRect noBounds({565.f, 425.f}, {250.f, 48.f});
    const sf::FloatRect cancelBounds({460.f, 490.f}, {180.f, 40.f});

    ComputerPlayer computer;
    sf::Clock computerClock;

    GameMode activeMode = GameMode::HumanVsHuman;
    Difficulty activeDifficulty = Difficulty::Easy;
    BoardTheme activeBoardTheme = menu.getBoardTheme();

    int humanPlayer = 1;
    int computerPlayer = 2;

    std::mt19937 colorGenerator(std::random_device{}());

    sf::RectangleShape infoPanel({300.0f, 800.0f});
    infoPanel.setPosition({800.0f, 0.0f});
    infoPanel.setFillColor(sf::Color(35, 39, 47));

    sf::Text heading(font, "CHECKERS", 30);
    heading.setPosition({825.0f, 30.0f});
    heading.setFillColor(sf::Color(240, 217, 181));

    sf::Text turnText(font, "", 24);
    turnText.setPosition({825.0f, 110.0f});

    sf::Text whiteCountText(font, "", 24);
    whiteCountText.setPosition({825.0f, 200.0f});

    sf::Text blackCountText(font, "", 24);
    blackCountText.setPosition({825.0f, 250.0f});

    sf::Text playerInfoText(font, "", 20);
    playerInfoText.setPosition({825.f, 340.f});
    playerInfoText.setFillColor(sf::Color(240, 217, 181));
    playerInfoText.setLineSpacing(1.4f);

    sf::Text saveStatusText(font, "", 22);
    saveStatusText.setPosition({825.f, 610.f});
    sf::Clock saveStatusClock;

    auto saveCurrentGame = [&]() -> bool {
        GameSettings settings;

        settings.mode = activeMode;
        settings.difficulty = activeDifficulty;
        settings.boardTheme = activeBoardTheme;
        settings.humanPlayer = humanPlayer;
        settings.computerPlayer = computerPlayer;

        const bool saved = saveGame("saveGame.txt", game, settings);

        if(saved) {
            hasUnsavedChanges = false;

            saveStatusText.setString("Game saved");
            saveStatusText.setFillColor(sf::Color::Green);
        } else {
            saveStatusText.setString("Could not save");
            saveStatusText.setFillColor(sf::Color::Red);
        }

        saveStatusClock.restart();

        return saved;
    };

    auto loadSaveGame = [&]() {
        GameSettings settings;

        const bool loaded = loadGame("saveGame.txt", game, settings);

        if(loaded) {
            hasUnsavedChanges = false;
            historyScroll = 0;

            activeMode = settings.mode;
            activeDifficulty = settings.difficulty;
            activeBoardTheme = settings.boardTheme;
            humanPlayer = settings.humanPlayer;
            computerPlayer = settings.computerPlayer;

            animation.active = false;
            showingRules = false;
            inMenu = false;

            computerClock.restart();
            window.setTitle("Checkers Game");

            saveStatusText.setString("Game loaded");
            saveStatusText.setFillColor(sf::Color::Green);
        } else {
            saveStatusText.setString("Could not load");
            saveStatusText.setFillColor(sf::Color::Red);
        }

        saveStatusClock.restart();
    };

    menu.setContinueAvailable(hasSavedGame("saveGame.txt"));


    auto finishConfirmation = [&](bool confirmed) {
        const PendingAction action = pendingAction;

        pendingAction = PendingAction::None;
        computerClock.restart();

        if(!confirmed) {
            return;
        }

        animation.active = false;

        if(action == PendingAction::Restart) {
            if(activeMode == GameMode::HumanVsComputer) {
                std::uniform_int_distribution<int> dis(1, 2);

                humanPlayer = dis(colorGenerator);
                computerPlayer = (humanPlayer == 1) ? 2 : 1;

                game.reset(humanPlayer);
                hasUnsavedChanges = true;
            } else {
                game.reset();
                hasUnsavedChanges = true;
            }
            window.setTitle("Checkers Game");

        } else if(action == PendingAction::ReturnToMenu) {
            showingRules = false;
            inMenu = true;

            menu.setContinueAvailable(hasSavedGame("saveGame.txt"));
            saveStatusText.setString("");
            window.setTitle("Checkers Game - New Game");
        }
    };

    sf::RectangleShape boardBackground({800.f, 800.f});
    boardBackground.setFillColor(sf::Color(124, 84, 57));

    sf::RectangleShape boardDivider({2.f, 800.f});
    boardDivider.setPosition({798.f, 0.f});
    boardDivider.setFillColor(sf::Color(181, 136, 99));

    sf::Text historyTitle(font, "MOVE HISTORY", 18);
    historyTitle.setPosition({825.f, 445.f});
    historyTitle.setStyle(sf::Text::Bold);
    historyTitle.setFillColor(sf::Color(240, 217, 181));

    heading.setCharacterSize(30);
    heading.setStyle(sf::Text::Bold);

    const sf::FloatRect headingBounds = heading.getLocalBounds();
    heading.setPosition({950.f - headingBounds.position.x - headingBounds.size.x / 2.f, 12.f});

    turnText.setPosition({828.f, 82.f});
    turnText.setCharacterSize(22);
    turnText.setStyle(sf::Text::Bold);

    whiteCountText.setPosition({828.f, 150.f});
    whiteCountText.setCharacterSize(18);

    blackCountText.setPosition({968.f, 150.f});
    blackCountText.setCharacterSize(18);

    playerInfoText.setPosition({828.f, 204.f});
    playerInfoText.setCharacterSize(15);
    playerInfoText.setLineSpacing(1.05f);

    sf::Text difficultyText(font, "", 14);
    difficultyText.setStyle(sf::Text::Bold);
    difficultyText.setFillColor(sf::Color(240, 217, 181));

    playerInfoText.setPosition({828.f, 207.f});
    playerInfoText.setCharacterSize(17);
    playerInfoText.setStyle(sf::Text::Bold);
    playerInfoText.setLineSpacing(1.2f);
    playerInfoText.setFillColor(sf::Color(235, 235, 235));

    historyTitle.setPosition({828.f, 286.f});
    historyTitle.setCharacterSize(18);

    sf::Text turnLabel(font, "TURN", 11);
    turnLabel.setPosition({828.f, 68.f});
    turnLabel.setStyle(sf::Text::Bold);
    turnLabel.setFillColor(sf::Color(240, 217, 181));

    sf::Text piecesLabel(font, "PIECES", 11);
    piecesLabel.setStyle(sf::Text::Bold); 

    const sf::FloatRect piecesBounds = piecesLabel.getLocalBounds();
    piecesLabel.setPosition({950.f - piecesBounds.position.x - piecesBounds.size.x / 2.f, 154.f});
    piecesLabel.setFillColor(sf::Color(240, 217, 181));

    sf::CircleShape turnIndicator(11.f, 40);
    turnIndicator.setOrigin({11.f, 11.f});
    turnIndicator.setPosition({840.f, 105.f});
    turnIndicator.setOutlineThickness(1.5f);
    turnIndicator.setOutlineColor(sf::Color(170, 170, 170));

    sf::CircleShape whiteIndicator(11.f, 40);
    whiteIndicator.setOrigin({11.f, 11.f});
    whiteIndicator.setPosition({840.f, 163.f});
    whiteIndicator.setFillColor(sf::Color(235, 235, 235));
    whiteIndicator.setOutlineThickness(1.5f);
    whiteIndicator.setOutlineColor(sf::Color(170, 170, 170));

    sf::CircleShape blackIndicator(11.f, 40);
    blackIndicator.setOrigin({11.f, 11.f});
    blackIndicator.setPosition({1002.f, 163.f});
    blackIndicator.setFillColor(sf::Color(25, 25, 25));
    blackIndicator.setOutlineThickness(1.5f);
    blackIndicator.setOutlineColor(sf::Color(150, 150, 150));

    turnText.setPosition({864.f, 89.f});
    turnText.setCharacterSize(20);

    whiteCountText.setPosition({860.f, 148.f});
    whiteCountText.setCharacterSize(22);
    whiteCountText.setStyle(sf::Text::Bold);

    blackCountText.setPosition({1023.f, 148.f});
    blackCountText.setCharacterSize(22);
    blackCountText.setStyle(sf::Text::Bold);


    while(window.isOpen()) {
        while(const std::optional event = window.pollEvent()) {
            if(event->is<sf::Event::Closed>()) {
                window.close();
                break;
            }

            if(const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
                if(!inMenu && !showingRules && pendingAction == PendingAction::None &&
                    wheel->wheel == sf::Mouse::Wheel::Vertical) {
                        
                        const sf::Vector2f mouse = window.mapPixelToCoords(wheel->position);
                        const sf::FloatRect historyBounds({812.f, 276.f}, {276.f, 344.f});

                        if(historyBounds.contains(mouse)) {
                            if(wheel->delta > 0.f) {
                                ++historyScroll;
                            } else if(wheel->delta < 0.f && historyScroll > 0) {
                                --historyScroll;
                            }
                        }
                    }
            }

            if(const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if(pendingAction != PendingAction::None) {
                    if(keyPressed->code == sf::Keyboard::Key::Escape) {
                        finishConfirmation(false);
                    }
                    continue;
                }

                if(keyPressed->code == sf::Keyboard::Key::M) {
                    if(!inMenu && !showingRules && pendingAction == PendingAction::None) {
                        soundsEnabled = !soundsEnabled;

                        sf::Listener::setGlobalVolume(soundsEnabled ? 100.f : 0.f);
                        saveStatusText.setString(soundsEnabled ? "Sound on" : "Sound off");
                        saveStatusText.setFillColor(soundsEnabled ? sf::Color(135, 215, 140) : sf::Color(185, 190, 200));

                        saveStatusClock.restart();
                    }

                    continue;
                }

                if(keyPressed->code == sf::Keyboard::Key::S) {
                    if(!inMenu && !animation.active) {
                        saveCurrentGame();
                    }

                    continue;
                }

                if(keyPressed->code == sf::Keyboard::Key::L) {
                    if(!animation.active) {
                       loadSaveGame();
                    }

                    continue;
                }

                if(keyPressed->code == sf::Keyboard::Key::Escape && showingRules) {
                    showingRules = false;
                    window.setTitle("Checkers Game - New Game");
                } else if(keyPressed->code == sf::Keyboard::Key::Escape && !inMenu) {
                    pendingAction = PendingAction::ReturnToMenu;

                    if(!hasUnsavedChanges) {
                        finishConfirmation(true);
                    }

                } else if(keyPressed->code == sf::Keyboard::Key::R && !inMenu) {
                    pendingAction = PendingAction::Restart;
                }
            }
  
            if(const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                if(mousePressed->button == sf::Mouse::Button::Left) {
                    if(pendingAction != PendingAction::None) {
                        const sf::Vector2f click = window.mapPixelToCoords(mousePressed->position);
                        const bool showSaveOptions = pendingAction == PendingAction::ReturnToMenu && hasUnsavedChanges;

                        if(showSaveOptions) {
                            if(yesBounds.contains(click)) {
                                const bool saved = saveCurrentGame();
                                finishConfirmation(saved);
                            } else if(noBounds.contains(click)) {
                                finishConfirmation(true);
                            } else if(cancelBounds.contains(click)) {
                                finishConfirmation(false);
                            }
                        } else {
                            if(yesBounds.contains(click)) {
                                finishConfirmation(true);
                            } else if(noBounds.contains(click)) {
                                finishConfirmation(false);
                            }
                        }

                        continue;
                    }

                    if(inMenu) {
                        const sf::Vector2f click = window.mapPixelToCoords(mousePressed->position);

                        if(showingRules) {
                            if(backBounds.contains(click)) {
                                showingRules = false;
                                window.setTitle("Checkers Game - New Game");
                            }
                            continue;
                        }
                        
                        const BoardTheme previousTheme = menu.getBoardTheme();
                        const MenuAction action = menu.handleClick(click);

                        if(menu.getBoardTheme() != previousTheme) {
                            if(!saveBoardTheme("boardTheme.txt", menu.getBoardTheme())) {
                                std::cerr << "Could not save board theme\n";
                            }
                        }

                        if(action == MenuAction::ToggleSound) {
                            soundsEnabled = !soundsEnabled;
                            sf::Listener::setGlobalVolume(soundsEnabled ? 100.f : 0.f);
                        } else if(action == MenuAction::Exit) {
                            window.close();
                        } else if(action == MenuAction::Continue) {
                            loadSaveGame();  
                        } else if(action == MenuAction::Rules) {
                            showingRules = true;
                            window.setTitle("Checkers Game - Rules");
                        } else if(action == MenuAction::Start) {
                            activeMode = menu.getGameMode();
                            activeDifficulty = menu.getDifficulty();
                            activeBoardTheme = menu.getBoardTheme();

                            if(activeMode == GameMode::HumanVsComputer) {
                                std::uniform_int_distribution<int> colorDistribution(1, 2);

                                humanPlayer = colorDistribution(colorGenerator);
                                computerPlayer = (humanPlayer == 1) ?  2 : 1;

                                game.reset(humanPlayer);
                                hasUnsavedChanges = true;
                            } else {
                                game.reset();
                                hasUnsavedChanges = true;
                            }

                            animation.active = false;
                            computerClock.restart();
                            inMenu = false;
                            window.setTitle("Checkers Game");
                        }
                        continue;
                    }

                    if(animation.active) {
                        continue;
                    }

                    if(activeMode == GameMode::HumanVsComputer && game.getCurrentTurn() == computerPlayer) {
                        continue;
                    }

                    const sf::Vector2f boardClick = window.mapPixelToCoords(mousePressed->position);
                    const float boardLenght = CheckersGame::BOARD_SIZE * SQUARE_SIZE;

                    if(boardClick.x < BOARD_OFFSET || boardClick.y < BOARD_OFFSET ||
                       boardClick.x >= BOARD_OFFSET + boardLenght || boardClick.y >= BOARD_OFFSET + boardLenght) {
                            continue;
                       }

                    int row = static_cast<int>((boardClick.y - BOARD_OFFSET) / SQUARE_SIZE);
                    int col = static_cast<int>((boardClick.x - BOARD_OFFSET) / SQUARE_SIZE);

                    if(row < 0 || row >= CheckersGame::BOARD_SIZE || col < 0 || col >= CheckersGame::BOARD_SIZE) {
                        continue;
                    }

                    const Position from = game.getSelectedPiece();
                    const int movingPiece = game.getPieceAt(from.row, from.col);
                    const bool emptyTarget = game.getPieceAt(row, col) == 0;

                    Position capturedPosition;
                    int capturedPiece = 0;

                    const MoveResult result = game.checkMove(from.row, from.col, row, col);

                    if(result.isValid && result.isJump) {
                        capturedPosition = {result.midRow, result.midCol};

                        capturedPiece = game.getPieceAt(capturedPosition.row, capturedPosition.col);
                    }

                    const bool accepted = game.handleSquareClick(row, col);

                    if(accepted && emptyTarget && from.row != -1) {
                        hasUnsavedChanges = true;

                        startMoveAnimation(animation, from, {row, col}, movingPiece, 
                                           SQUARE_SIZE, capturedPosition, capturedPiece, BOARD_OFFSET);
                    }

                }
            }
        }
    
        if(!window.isOpen()) {
            break;
        }

        if(animation.active && animation.clock.getElapsedTime().asSeconds() >= animation.duration) {
            animation.active = false;

            const int finalPiece = game.getPieceAt(animation.destination.row, animation.destination.col);
            const bool becameKing = (animation.pieceValue == 1 || animation.pieceValue == 2) &&
                                     finalPiece == animation.pieceValue + 2;

           if(game.isGameOver()) {
                if(game.isDraw()) {
                    if(drawSoundLoaded) {
                        drawSound.play();
                    }
                } else if(winSoundLoaded) {
                    winSound.play();
                }
            } else if(becameKing && promotionSoundLoaded) {
                promotionSound.play();
            } else if(animation.capturedPiece != 0) {
                if(captureSoundLoaded) {
                    captureSound.play();
                }
            } else if(moveSoundLoaded) {
                moveSound.play();
            }
        }

        const bool computerTurn = !inMenu && pendingAction == PendingAction::None && 
                                  !animation.active && !game.isGameOver() &&
                                  activeMode == GameMode::HumanVsComputer &&
                                  game.getCurrentTurn() == computerPlayer;


        if(computerTurn) {
            if(computerClock.getElapsedTime().asSeconds() >= 0.9f) {
                std::optional<Move> move;

                if(activeDifficulty == Difficulty::Easy) {
                    move = computer.chooseMove(game);
                } else if(activeDifficulty == Difficulty::Medium) {
                    move = computer.chooseMediumMove(game);
                } else if(activeDifficulty == Difficulty::Hard) {
                    move = computer.chooseHardMove(game);
                }

                if(move.has_value()) {
                    const int movingPiece = game.getPieceAt(move->from.row, move->from.col);

                    Position capturedPosition;
                    int capturedPiece = 0;

                    const MoveResult result = game.checkMove(move->from.row,
                                                             move->from.col,
                                                             move->to.row,
                                                             move->to.col);

                    if(result.isValid && result.isJump) {
                        capturedPosition = {result.midRow, result.midCol};
                        capturedPiece = game.getPieceAt(capturedPosition.row, capturedPosition.col);
                    }
                
                    if(game.makeMove(move->from, move->to)) {
                        hasUnsavedChanges = true;

                        startMoveAnimation(animation, move->from, move->to, movingPiece, 
                                           SQUARE_SIZE, capturedPosition, capturedPiece, BOARD_OFFSET);
                    }
                }
                computerClock.restart();
            }
        } else {
            computerClock.restart();
        }

        if(!inMenu && game.isGameOver()) {
            if(game.isDraw()) {
                window.setTitle("Checkers Game - Draw! (Press 'R' to Restart)");
            } else if(game.getWinner() == 1) {
                window.setTitle("Checkers Game - White Player Wins! (Press 'R' to Restart)");
            } else if(game.getWinner() == 2) {
                window.setTitle("Checkers Game - Black Player Wins! (Press 'R' to Restart)");
            }
        }

        window.clear(sf::Color(35, 39, 47));

        if(inMenu) {
            const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));

            if(showingRules) {
                drawRules(window, font, backBounds, mouse);
            } else {
                menu.draw(window, mouse, soundsEnabled);
            }

            saveStatusText.setPosition({550.f, 760.f});

            if(saveStatusClock.getElapsedTime().asSeconds() < 3.f) {
                window.draw(saveStatusText);
            }
            
            window.display();
            continue;
        }

        const BoardColors colors = getBoardColors(activeBoardTheme);
        boardBackground.setFillColor(colors.outerFrame);
        boardDivider.setFillColor(colors.frameOutline);

        window.draw(boardBackground);
        drawPanelCard(window, {8.f, 8.f}, {784.f, 784.f}, colors.frame, colors.frameOutline);

        sf::Color validMoveColor(106, 176, 76);

        Position selected = game.getSelectedPiece();
        std::vector<Position> validMoves;

        if(selected.row != -1) {
            validMoves = game.getValidMoves(selected.row, selected.col);
        }
                

        for(int row = 0; row < CheckersGame::BOARD_SIZE; row++) {
            for(int col = 0; col < CheckersGame::BOARD_SIZE; col++) {
                sf::RectangleShape square({SQUARE_SIZE, SQUARE_SIZE});
                square.setPosition({BOARD_OFFSET + col * SQUARE_SIZE, BOARD_OFFSET + row * SQUARE_SIZE});

                if((row + col) % 2 != 0) {
                    square.setFillColor(colors.darkSquare);
                } else {
                    square.setFillColor(colors.lightSquare);
                }

                for(const auto& move : validMoves) {
                    if(move.row == row && move.col == col) {
                        square.setFillColor(validMoveColor);
                        break;
                    }
                }

                window.draw(square);

                const int pieceValue = game.getPieceAt(row, col);
                const bool animatedDestination = animation.active && row == animation.destination.row
                                                                  && col == animation.destination.col; 
                if(pieceValue != 0 && !animatedDestination) {
                    const sf::Vector2f center = {BOARD_OFFSET + (col + 0.5f) * SQUARE_SIZE, BOARD_OFFSET + (row + 0.5f) * SQUARE_SIZE};

                    const bool isSelected = selected.row == row && selected.col == col &&
                                            (activeMode == GameMode::HumanVsHuman || game.getCurrentTurn() == humanPlayer);

                    drawPiece(window, pieceValue, center, PIECE_RADIUS, isSelected);
                }
            }
        }

        drawBoardCoordinates(window, font, game, SQUARE_SIZE, BOARD_OFFSET, colors.coordinates);

        if(animation.active) {
            if(animation.capturedPiece != 0) {
                const sf::Vector2f capturedCenter = {
                    BOARD_OFFSET + (animation.capturedPosition.col + 0.5f) * SQUARE_SIZE,
                    BOARD_OFFSET + (animation.capturedPosition.row + 0.5f) * SQUARE_SIZE
                };

                drawPiece(window, animation.capturedPiece, capturedCenter, PIECE_RADIUS);
            }

            const bool highlightMovingPiece = activeMode == GameMode::HumanVsHuman ||
                                              animation.pieceValue == humanPlayer ||
                                              animation.pieceValue == humanPlayer + 2;

            drawPiece(window, animation.pieceValue, getAnimationPosition(animation), PIECE_RADIUS, highlightMovingPiece);
        }

        if(game.isGameOver()) {
            if(game.isDraw()) {
                turnText.setString("Draw");
            } else if(game.getWinner() == 1) {
                turnText.setString("White wins!");
            } else {
                turnText.setString("Black wins!");
            }

            turnText.setFillColor(sf::Color(240, 217, 181));

        } else {
            if(game.getCurrentTurn() == 1) {
                turnText.setString("White to move");
            } else {
                turnText.setString("Black to move");
            }

            turnText.setFillColor(sf::Color::White);
        }

        turnLabel.setString(game.isGameOver() ? "RESULT" : "TURN");
        const int indicatedPlayer = game.isGameOver() ? game.getWinner() : game.getCurrentTurn();
        
        if(game.isDraw()) {
            turnIndicator.setFillColor(sf::Color(150, 155, 165));
        } else {
            turnIndicator.setFillColor(indicatedPlayer == 1 ? sf::Color(235, 235, 235) : sf::Color(25, 25, 25));
        }

        whiteCountText.setString(std::to_string(game.getPieceCount(1)));
        blackCountText.setString(std::to_string(game.getPieceCount(2)));

        const sf::FloatRect countBounds = blackCountText.getLocalBounds();
        const float countLeft = 1071.f - countBounds.size.x;

        blackCountText.setPosition({countLeft - countBounds.position.x, 148.f});
        blackIndicator.setPosition({countLeft - 21.f, 163.f});

        if(activeMode == GameMode::HumanVsComputer) {
            if(activeDifficulty == Difficulty::Easy) {
                difficultyText.setString("Easy");
            } else if(activeDifficulty == Difficulty::Medium) {
                difficultyText.setString("Medium");
            } else {
                difficultyText.setString("Hard");
            }

            const sf::FloatRect bounds = difficultyText.getLocalBounds();

            difficultyText.setOrigin({
                bounds.position.x + bounds.size.x / 2.f,
                bounds.position.y + bounds.size.y / 2.f
            });

            difficultyText.setPosition({1034.f, 219.f});

            std::string info = "You: ";
            info += humanPlayer == 1 ? "White" : "Black";

            info += "\nComputer: ";
            info += computerPlayer == 1 ? "White" : "Black";

            playerInfoText.setString(info);

        } else {
            playerInfoText.setString("Human vs Human\nLocal game");
            difficultyText.setString("");
        }

        const auto& history = game.getMoveHistory();

        std::vector<std::string> lines;
        sf::Text measure(font, "", 16);
        measure.setStyle(sf::Text::Bold);

        for(size_t i = 0; i < history.size(); i++) {
            const std::string entry = std::to_string(i + 1) + ". " + game.getMoveText(i);

            std::string line;

            for(char ch : entry) {
                measure.setString(line + ch);

                if(measure.getLocalBounds().size.x > 232.f && !line.empty()) {
                    lines.push_back(line);
                    line = " ";
                }

                line += ch;
            }

            lines.push_back(line);
        }

        const size_t maxHistoryScroll = lines.size() > 10 ? lines.size() - 10 : 0;

        if(historyScroll > maxHistoryScroll) {
            historyScroll = maxHistoryScroll;
        }

        window.draw(infoPanel);
        drawPanelCard(window, {812.f, 62.f}, {276.f, 66.f});
        drawPanelCard(window, {812.f, 138.f}, {276.f, 50.f});
        drawPanelCard(window, {812.f, 198.f}, {276.f, 68.f});
        drawPanelCard(window, {812.f, 276.f}, {276.f, 344.f});
        drawPanelCard(window, {812.f, 630.f}, {276.f, 38.f});
        drawPanelCard(window, {812.f, 678.f}, {276.f, 110.f});

        if(activeMode == GameMode::HumanVsComputer) {
            drawPanelCard(window, {992.f, 205.f}, {84.f, 28.f});
            window.draw(difficultyText);
        }

        window.draw(turnLabel);
        window.draw(turnIndicator);
        window.draw(piecesLabel);
        window.draw(whiteIndicator);
        window.draw(blackIndicator);
        window.draw(historyTitle);
        drawMoveHistory(window, font, lines, historyScroll);
        window.draw(boardDivider);
        window.draw(heading);
        window.draw(turnText);
        window.draw(whiteCountText);
        window.draw(blackCountText);
        window.draw(playerInfoText);
        drawKeyHint(window, font, "R", "Restart", {826.f, 690.f});
        drawKeyHint(window, font, "S", "Save",    {958.f, 690.f});
        drawKeyHint(window, font, "Esc", "Menu",  {826.f, 722.f});
        drawKeyHint(window, font, "L", "Load",    {958.f, 722.f});
        drawKeyHint(window, font, "M", soundsEnabled ? "Sound: On" : "Sound: Off", {826.f, 754.f});

        saveStatusText.setPosition({828.f, 634.f});

        if(saveStatusClock.getElapsedTime().asSeconds() < 3.f) {
            window.draw(saveStatusText);
        }

        if(pendingAction != PendingAction::None) {
            const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            drawConfirmation(window, font, pendingAction, yesBounds, noBounds, cancelBounds, mouse,
                              pendingAction == PendingAction::ReturnToMenu && hasUnsavedChanges);
        }

        window.display();
    }

    return 0;
}
