#include <SFML/Graphics.hpp>
#include "CheckersGame.hpp"

int main() {
    const float SQUARE_SIZE = 100.0f;
    const float PIECE_RADIUS = 38.0f; 

    CheckersGame game;

    sf::RenderWindow window(sf::VideoMode({800, 800}), "Checkers Game", sf::Style::Titlebar | sf::Style::Close);

    sf::Color lightColor(240, 217, 181);
    sf::Color darkColor(181, 136, 99);
    sf::Color whitePiece(235, 235, 235);
    sf::Color blackPiece(40, 40, 40);

    while(window.isOpen()) {
        while(const std::optional event = window.pollEvent()) {
            if(event->is<sf::Event::Closed>()) {
                window.close();
            }

            if(const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if(keyPressed->code == sf::Keyboard::Key::R) {
                    game.reset();
                    window.setTitle("Checkers Game");
                }
            }
  
            if(const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                if(mousePressed->button == sf::Mouse::Button::Left) {
                    int row = static_cast<int>(mousePressed->position.y / SQUARE_SIZE);
                    int col = static_cast<int>(mousePressed->position.x / SQUARE_SIZE);

                    game.handleSquareClick(row, col);

                    if(game.isGameOver()) {
                        if(game.getWinner() == 1) {
                            window.setTitle("Checkers Game - White Player Wins! (Press 'R' to Restart)");
                        } else if(game.getWinner() == 2) {
                            window.setTitle("Checkers Game - Black Player Wins! (Press 'R' to Restart)");
                        }
                    }
                }
            }
        }
    
        window.clear();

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

        window.display();
    }

    return 0;
}