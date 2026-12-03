#include <iostream>
#include <string>
#include <random>
#include <SFML/Graphics.hpp>

#include "CheckersGame.hpp"
#include "MainMenu.hpp"
#include "ComputerPlayer.hpp"


int main() {
    const float SQUARE_SIZE = 100.0f;
    const float PIECE_RADIUS = 38.0f; 

    CheckersGame game;

    sf::RenderWindow window(sf::VideoMode({1100, 800}), "Checkers Game - New Game", sf::Style::Titlebar | sf::Style::Close);

    window.setFramerateLimit(60);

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

    ComputerPlayer computer;
    sf::Clock computerClock;

    GameMode activeMode = GameMode::HumanVsHuman;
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

    sf::Text restartText(font, "R - Restart\nEsc - Menu", 18);
    restartText.setPosition({825.0f, 710.0f});
    restartText.setFillColor(sf::Color(180, 180, 180));

    while(window.isOpen()) {
        while(const std::optional event = window.pollEvent()) {
            if(event->is<sf::Event::Closed>()) {
                window.close();
                break;
            }

            if(const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if(keyPressed->code == sf::Keyboard::Key::Escape && !inMenu) {
                    inMenu = true;
                    window.setTitle("Checkers Game - New Game");
                } else if(keyPressed->code == sf::Keyboard::Key::R && !inMenu) {
                    if(activeMode == GameMode::HumanVsComputer) {
                        game.reset(humanPlayer);
                    } else {
                        game.reset();
                    }
                
                    computerClock.restart();
                    window.setTitle("Checkers Game");
                }
            }
  
            if(const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                if(mousePressed->button == sf::Mouse::Button::Left) {
                    if(inMenu) {
                        const sf::Vector2f click = window.mapPixelToCoords(mousePressed->position);
                        const MenuAction action = menu.handleClick(click);
                        if(action == MenuAction::Exit) {
                            window.close();
                        } else if(action == MenuAction::Start) {
                            activeMode = menu.getGameMode();

                            if(activeMode == GameMode::HumanVsComputer) {
                                std::uniform_int_distribution<int> colorDistribution(1, 2);

                                humanPlayer = colorDistribution(colorGenerator);
                                computerPlayer = (humanPlayer == 1) ?  2 : 1;

                                game.reset(humanPlayer);
                            } else {
                                game.reset();
                            }

                            computerClock.restart();
                            inMenu = false;
                            window.setTitle("Checkers Game");
                        }
                        continue;
                    }

                    if(activeMode == GameMode::HumanVsComputer && game.getCurrentTurn() == computerPlayer) {
                        continue;
                    }

                    int row = static_cast<int>(mousePressed->position.y / SQUARE_SIZE);
                    int col = static_cast<int>(mousePressed->position.x / SQUARE_SIZE);

                    if(row < 0 || row >= CheckersGame::BOARD_SIZE || col < 0 || col >= CheckersGame::BOARD_SIZE) {
                        continue;
                    }

                    game.handleSquareClick(row, col);

                }
            }
        }
    
        if(!window.isOpen()) {
            break;
        }

        const bool computerTurn = !inMenu && !game.isGameOver() &&
                                  activeMode == GameMode::HumanVsComputer &&
                                  game.getCurrentTurn() == computerPlayer;

        if(computerTurn) {
            if(computerClock.getElapsedTime().asSeconds() >= 0.9f) {
                const auto move = computer.chooseMove(game);

                if(move.has_value()) {
                    game.makeMove(move->from, move->to);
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
            menu.draw(window, mouse);
            window.display();
            continue;
        }

        sf::Color validMoveColor(106, 176, 76);

        Position selected = game.getSelectedPiece();
        std::vector<Position> validMoves;

        if(selected.row != -1) {
            validMoves = game.getValidMoves(selected.row, selected.col);
        }
                

        for(int row = 0; row < CheckersGame::BOARD_SIZE; row++) {
            for(int col = 0; col < CheckersGame::BOARD_SIZE; col++) {
                sf::RectangleShape square({SQUARE_SIZE, SQUARE_SIZE});
                square.setPosition({col * SQUARE_SIZE, row * SQUARE_SIZE});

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

                int pieceValue = game.getPieceAt(row, col);
                if(pieceValue != 0) {
                    sf::CircleShape piece(PIECE_RADIUS);

                    piece.setOrigin({PIECE_RADIUS, PIECE_RADIUS});
                    piece.setPosition({
                        col * SQUARE_SIZE + SQUARE_SIZE / 2.0f,
                        row * SQUARE_SIZE + SQUARE_SIZE / 2.0f
                    });

                    if(pieceValue == 1 || pieceValue == 3) {
                        piece.setFillColor(whitePiece);
                        piece.setOutlineThickness(3.0f);
                        piece.setOutlineColor(sf::Color(180, 180, 180));
                    } else if(pieceValue == 2 || pieceValue == 4) {
                        piece.setFillColor(blackPiece);
                        piece.setOutlineThickness(3.0f);
                        piece.setOutlineColor(sf::Color(15, 15, 15));
                    }

                    Position selectedPiece = game.getSelectedPiece();
                    if(selectedPiece.row == row && selectedPiece.col == col) {
                        piece.setOutlineThickness(5.0f);
                        piece.setOutlineColor(sf::Color::Yellow);
                    }

                    window.draw(piece);

                    if(pieceValue == 3 || pieceValue == 4) {
    
                         sf::CircleShape crown(PIECE_RADIUS / 2.5f);
                         crown.setOrigin({PIECE_RADIUS / 2.5f, PIECE_RADIUS / 2.5f});
                         crown.setPosition({
                             col * SQUARE_SIZE + SQUARE_SIZE / 2.0f,
                             row * SQUARE_SIZE + SQUARE_SIZE / 2.0f
                         });
                        crown.setFillColor(sf::Color::Transparent);
                        crown.setOutlineColor(sf::Color(255, 215, 0));
                        crown.setOutlineThickness(3.0f);
                    
                        window.draw(crown);
                         
                    }
                }
            }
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

        window.draw(infoPanel);
        window.draw(heading);
        window.draw(turnText);
        window.draw(whiteCountText);
        window.draw(blackCountText);
        window.draw(restartText);

        window.display();
    }

    return 0;
}
