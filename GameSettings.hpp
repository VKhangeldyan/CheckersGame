#ifndef GAME_SETTINGS_HPP
#define GAME_SETTINGS_HPP

enum class GameMode {
    HumanVsHuman,
    HumanVsComputer
};

enum class Difficulty {
    Easy,
    Medium,
    Hard
};

struct GameSettings {
    GameMode mode = GameMode::HumanVsHuman;
    Difficulty difficulty = Difficulty::Easy;

    int humanPlayer = 1;
    int computerPlayer = 2;
};

#endif