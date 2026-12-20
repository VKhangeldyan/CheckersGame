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

enum class BoardTheme {
    Classic,
    Forest,
    Slate
};

struct GameSettings {
    GameMode mode = GameMode::HumanVsHuman;
    Difficulty difficulty = Difficulty::Easy;
    BoardTheme boardTheme = BoardTheme::Classic;

    int humanPlayer = 1;
    int computerPlayer = 2;
};

#endif