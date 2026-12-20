#ifndef BOARD_THEME_HPP
#define BOARD_THEME_HPP

#include <SFML/Graphics/Color.hpp>

#include "Game/GameSettings.hpp"


struct BoardColors {
    sf::Color lightSquare;
    sf::Color darkSquare;
    sf::Color frame;
    sf::Color outerFrame;
    sf::Color frameOutline;
    sf::Color coordinates;
};

inline BoardColors getBoardColors(BoardTheme theme) {
    switch(theme) {
        case BoardTheme::Forest: 
            return {
                sf::Color(232, 229, 211),
                sf::Color(100, 131, 106),
                sf::Color(38, 61, 50),
                sf::Color(100, 125, 96),
                sf::Color(76, 102, 80),
                sf::Color(240, 239, 220)
            };

        case BoardTheme::Slate:
            return {
                sf::Color(222, 227, 232),
                sf::Color(119, 138, 157),
                sf::Color(41, 55, 69),
                sf::Color(110, 133, 151),
                sf::Color(80, 102, 121),
                sf::Color(235, 240, 245)
            };

        default:
            return {
                sf::Color(235, 210, 173),
                sf::Color(163, 119, 83),
                sf::Color(73, 45, 29),
                sf::Color(124, 84, 57),
                sf::Color(100, 65, 42),
                sf::Color(247, 235, 215)
            };
    }
}

#endif
