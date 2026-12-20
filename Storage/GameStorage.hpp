#ifndef GAME_STORAGE_HPP
#define GAME_STORAGE_HPP

#include <string>
#include "Game/CheckersGame.hpp"
#include "Game/GameSettings.hpp"

bool saveGame(const std::string& filename, const CheckersGame& game, const GameSettings& settings);
bool loadGame(const std::string& filename, CheckersGame& game, GameSettings& settings);
bool hasSavedGame(const std::string& filename);

#endif