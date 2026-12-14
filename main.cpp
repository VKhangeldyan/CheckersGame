#include <iostream>
#include <string>
#include <random>
#include <algorithm>
#include <optional>
#include <SFML/Graphics.hpp>

#include "CheckersGame.hpp"
#include "MainMenu.hpp"
#include "ComputerPlayer.hpp"
#include "GameSettings.hpp"
#include "GameStorage.hpp"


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

                      sf::CircleShape piece(radius, 64);
                      piece.setOrigin({radius, radius});
                      piece.setPosition(center);

                      piece.setFillColor(white ? sf::Color(235, 235, 235) : sf::Color(40, 40, 40));
                      piece.setOutlineThickness(selected ? 5.f : 3.f);

                      if(selected) {
                        piece.setOutlineColor(sf::Color::Yellow);
                      } else {
                        piece.setOutlineColor(white ? sf::Color(180, 180, 180) : sf::Color(15, 15, 15));
                      }

                      window.draw(piece);

                      if(king) {
                        const float crownRadius = radius / 2.5f;

                        sf::CircleShape crown(crownRadius, 64);
                        crown.setOrigin({crownRadius, crownRadius});
                        crown.setPosition(center);
                        crown.setFillColor(sf::Color::Transparent);
                        crown.setOutlineColor(sf::Color(255, 215, 0));
                        crown.setOutlineThickness(3.f);

                        window.draw(crown);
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
        "White always moves first. Each player starts with 12 pieces.\n"
        "\n"
        "A regular piece moves one square diagonally forward.\n"
        "It captures forward or backward by jumping over an enemy piece.\n"
        "The landing square must be empty.\n"
        "\n"
        "Capturing is mandatory. If another capture is available after a jump,\n"
        "you must continue with the same piece.\n"
        "\n"
        "A piece becomes a king when it reaches the opposite end of the board.\n"
        "A king can move any number of empty squares diagonally,\n"
        "both forward and backward.\n"
        "In one jump, a king can capture one enemy piece and land beyond it.\n"
        "\n"
        "You win if your opponent has no pieces or no legal moves left.\n",
         20
    );

    text.setPosition({70.f, 120.f});
    text.setLineSpacing(1.3f);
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

void drawConfirmation(
    sf::RenderWindow& window,
    const sf::Font& font,
    PendingAction action,
    const sf::FloatRect& yesBounds,
    const sf::FloatRect& noBounds,
    sf::Vector2f mousePosition
) {
    sf::RectangleShape overlay({1100.f, 800.f});
    overlay.setFillColor(sf::Color(0, 0, 0, 170));
    window.draw(overlay);

    sf::RectangleShape panel({600.f, 300.f});
    panel.setPosition({250.f, 250.f});
    panel.setFillColor(sf::Color(35, 39, 47));
    panel.setOutlineColor(sf::Color(240, 217, 181));
    panel.setOutlineThickness(2.f);
    window.draw(panel);

    const char* question = action == PendingAction::Restart ? "Restart the game?" : "Return to menu?";

    sf::Text title(font, question, 28);
    title.setPosition({290.f, 285.f});
    title.setStyle(sf::Text::Bold);
    title.setFillColor(sf::Color(240, 217, 181));
    window.draw(title);

    sf::Text warning(font, "Unsaved progress will be lost!", 22);
    warning.setPosition({290.f, 350.f});
    warning.setFillColor(sf::Color(235, 235, 235));
    window.draw(warning);

    auto drawChoice = [&](const sf::FloatRect& bounds, const char* text) {
        const bool hovered = bounds.contains(mousePosition);

        sf::RectangleShape button(bounds.size);
        button.setPosition(bounds.position);
        button.setFillColor(hovered ? sf::Color(255, 232, 196) : sf::Color(240, 217, 181)); 

        sf::Text label(font, text, 22);
        label.setStyle(sf::Text::Bold);
        label.setFillColor(sf::Color(35, 39, 47));

        const sf::FloatRect textBounds = label.getLocalBounds();

        label.setOrigin({
            textBounds.position.x + textBounds.size.x / 2.f,
            textBounds.position.y + textBounds.size.y / 2.f
        });

        label.setPosition({
            bounds.position.x + bounds.size.x / 2.f,
            bounds.position.y + bounds.size.y / 2.f
        });

        window.draw(button);
        window.draw(label);
    };

    drawChoice(yesBounds, "YES");
    drawChoice(noBounds, "NO");
}

void drawBoardCoordinates(
    sf::RenderWindow& window,
    const sf::Font& font,
    const CheckersGame& game,
    float squareSize,
    float boardOffset
) {
     auto drawLabel = [&](const std::string& value, sf::Vector2f center) {
        sf::Text label(font, value, 16);
        label.setFillColor(sf::Color(240, 217, 181));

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


int main() {
    const float SQUARE_SIZE = 94.0f;
    const float PIECE_RADIUS = 35.0f;
    const float BOARD_OFFSET = 24.f; 

    CheckersGame game;
    MoveAnimation animation;

    sf::RenderWindow window(sf::VideoMode({1100, 800}), "Checkers Game - New Game", sf::Style::Titlebar | sf::Style::Close);

    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);

    sf::Color lightColor(240, 217, 181);
    sf::Color darkColor(181, 136, 99);
    sf::Color whitePiece(235, 235, 235);
    sf::Color blackPiece(40, 40, 40);

    sf::Font font;

    if(!font.openFromFile("assets/fonts/DejaVuSans.ttf")) {
        std::cerr << "Failed to open assets/fonts/DejaVuSans.ttf. Run from the project folder.\n";
        return 1;
    }

    MainMenu menu(font);
    bool inMenu = true;
    bool showingRules = false;
    PendingAction pendingAction = PendingAction::None;

    const sf::FloatRect backBounds({70.f, 700.f}, {220.f, 50.f});
    const sf::FloatRect yesBounds({330.f, 440.f}, {180.f, 50.f});
    const sf::FloatRect noBounds({590.f, 440.f}, {180.f, 50.f});

    ComputerPlayer computer;
    sf::Clock computerClock;

    GameMode activeMode = GameMode::HumanVsHuman;
    Difficulty activeDifficulty = Difficulty::Easy;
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

    sf::Text restartText(font, "R - Restart\nEsc - Menu\nS - Save\nL - Load", 18);
    restartText.setPosition({825.0f, 660.0f});
    restartText.setFillColor(sf::Color(180, 180, 180));

    sf::Text playerInfoText(font, "", 20);
    playerInfoText.setPosition({825.f, 340.f});
    playerInfoText.setFillColor(sf::Color(240, 217, 181));
    playerInfoText.setLineSpacing(1.4f);

    sf::Text saveStatusText(font, "", 22);
    saveStatusText.setPosition({825.f, 610.f});
    sf::Clock saveStatusClock;

    auto loadSaveGame = [&]() {
        GameSettings settings;

        const bool loaded = loadGame("saveGame.txt", game, settings);

        if(loaded) {
            activeMode = settings.mode;
            activeDifficulty = settings.difficulty;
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
            } else {
                game.reset();
            }
            window.setTitle("Checkers Game");

        } else if(action == PendingAction::ReturnToMenu) {
            showingRules = false;
            inMenu = true;

            menu.setContinueAvailable(hasSavedGame("saveGame.txt"));
            window.setTitle("Checkers Game - New Game");
        }
    };

    sf::RectangleShape boardBackground({800.f, 800.f});
    boardBackground.setFillColor(sf::Color(52, 46, 40));

    sf::RectangleShape boardDivider({2.f, 800.f});
    boardDivider.setPosition({798.f, 0.f});
    boardDivider.setFillColor(sf::Color(181, 136, 99));

    while(window.isOpen()) {
        while(const std::optional event = window.pollEvent()) {
            if(event->is<sf::Event::Closed>()) {
                window.close();
                break;
            }

            if(const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if(pendingAction != PendingAction::None) {
                    if(keyPressed->code == sf::Keyboard::Key::Escape) {
                        finishConfirmation(false);
                    }
                    continue;
                }

                if(keyPressed->code == sf::Keyboard::Key::S) {
                    if(!inMenu && !animation.active) {
                        GameSettings settings;

                        settings.mode = activeMode;
                        settings.difficulty = activeDifficulty;
                        settings.humanPlayer = humanPlayer;
                        settings.computerPlayer = computerPlayer;

                        const bool saved = saveGame("saveGame.txt", game, settings);

                        if(saved) {
                            saveStatusText.setString("Game saved");
                            saveStatusText.setFillColor(sf::Color::Green);
                        } else {
                            saveStatusText.setString("Could not save");
                            saveStatusText.setFillColor(sf::Color::Red);
                        }

                        saveStatusClock.restart();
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
                } else if(keyPressed->code == sf::Keyboard::Key::R && !inMenu) {
                    pendingAction = PendingAction::Restart;
                }
            }
  
            if(const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                if(mousePressed->button == sf::Mouse::Button::Left) {
                    if(pendingAction != PendingAction::None) {
                        const sf::Vector2f click = window.mapPixelToCoords(mousePressed->position);

                        if(yesBounds.contains(click)) {
                            finishConfirmation(true);
                        } else if(noBounds.contains(click)) {
                            finishConfirmation(false);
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
                        
                        const MenuAction action = menu.handleClick(click);
                        if(action == MenuAction::Exit) {
                            window.close();
                        } else if(action == MenuAction::Continue) {
                            loadSaveGame();  
                        } else if(action == MenuAction::Rules) {
                            showingRules = true;
                            window.setTitle("Checkers Game - Rules");
                        } else if(action == MenuAction::Start) {
                            activeMode = menu.getGameMode();
                            activeDifficulty = menu.getDifficulty();

                            if(activeMode == GameMode::HumanVsComputer) {
                                std::uniform_int_distribution<int> colorDistribution(1, 2);

                                humanPlayer = colorDistribution(colorGenerator);
                                computerPlayer = (humanPlayer == 1) ?  2 : 1;

                                game.reset(humanPlayer);
                            } else {
                                game.reset();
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
            if(game.getWinner() == 1) {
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
                menu.draw(window, mouse);
            }

            saveStatusText.setPosition({550.f, 760.f});

            if(saveStatusClock.getElapsedTime().asSeconds() < 3.f) {
                window.draw(saveStatusText);
            }
            
            window.display();
            continue;
        }

        window.draw(boardBackground);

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
                    square.setFillColor(darkColor);
                } else {
                    square.setFillColor(lightColor);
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

        drawBoardCoordinates(window, font, game, SQUARE_SIZE, BOARD_OFFSET);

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
            if(game.getWinner() == 1) {
                turnText.setString("White wins!");
            } else {
                turnText.setString("Black wins!");
            }
            turnText.setFillColor(sf::Color(255, 215, 0));
        } else {
            if(game.getCurrentTurn() == 1) {
                turnText.setString("Turn: White");
            } else {
                turnText.setString("Turn: Black");
            }
            turnText.setFillColor(sf::Color::White);
        }

        whiteCountText.setString("White pieces: " + std::to_string(game.getPieceCount(1)));
        blackCountText.setString("Black pieces: " + std::to_string(game.getPieceCount(2)));

        if(activeMode == GameMode::HumanVsComputer) {
            std::string level;

            if(activeDifficulty == Difficulty::Easy) {
                level = "Easy";
            } else if(activeDifficulty == Difficulty::Medium) {
                level = "Medium";
            } else {
                level = "Hard";
            }

            std::string info = "You: ";
            info += humanPlayer == 1 ? "White" : "Black";

            info += "\nComputer: ";
            info += computerPlayer == 1 ? "White" : "Black";

            info += "\nDifficulty: ";
            info += level;

            playerInfoText.setString(info);
        } else {
            playerInfoText.setString("Human vs Human");
        }

        window.draw(infoPanel);
        window.draw(boardDivider);
        window.draw(heading);
        window.draw(turnText);
        window.draw(whiteCountText);
        window.draw(blackCountText);
        window.draw(playerInfoText);
        window.draw(restartText);

        saveStatusText.setPosition({825.f, 610.f});

        if(saveStatusClock.getElapsedTime().asSeconds() < 3.f) {
            window.draw(saveStatusText);
        }

        if(pendingAction != PendingAction::None) {
            const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            drawConfirmation(window, font, pendingAction, yesBounds, noBounds, mouse);
        }

        window.display();
    }

    return 0;
}
