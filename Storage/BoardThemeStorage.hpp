#ifndef BOARD_THEME_STORAGE_HPP
#define BOARD_THEME_STORAGE_HPP

#include <fstream>
#include <string>

#include "Game/GameSettings.hpp"

inline bool saveBoardTheme(const std::string& filename, BoardTheme theme) {
    std::ofstream file(filename);

    if(!file.is_open()) {
        return false;
    }

    file << static_cast<int>(theme) << '\n';
    file.close();

    return !file.fail();
}

inline BoardTheme loadBoardTheme(const std::string& filename) {
    std::ifstream file(filename);
    int value = 0;

    if(!(file >> value) || value < 0 || value > 2) {
        return BoardTheme::Classic;
    }

    file >> std::ws;

    if(!file.eof()) {
        return BoardTheme::Classic;
    }

    return static_cast<BoardTheme>(value);
}

#endif
