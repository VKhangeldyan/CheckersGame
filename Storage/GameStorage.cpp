#include <fstream>
#include <filesystem>
#include <system_error>

#include "Storage/GameStorage.hpp"


bool saveGame(const std::string& filename, const CheckersGame& game, const GameSettings& settings) {
    const std::string temporaryFilename = filename + ".tmp";
    std::ofstream file(temporaryFilename);

    if(!file.is_open()) {
        return false;
    }

    const CheckersGame::State state = game.getState();

    file << "Checkers_Save 5\n";

    file << static_cast<int>(settings.mode) << ' ' << static_cast<int>(settings.difficulty) << '\n';
    file << settings.humanPlayer << ' ' << settings.computerPlayer << '\n';
    file << state.whiteAtBottom << ' ' << state.currentTurn << '\n';
    file << state.selectedPiece.row << ' ' << state.selectedPiece.col << ' ' << state.multiJump << '\n';
    file << state.gameOver << ' ' << state.winner << '\n';

    for(int row = 0; row < CheckersGame::BOARD_SIZE; row++) {
        for(int col = 0; col < CheckersGame::BOARD_SIZE; col++) {
            file << state.board[row][col] << ' ';
        }

        file << '\n';
    }

    file << state.moveHistory.size() << '\n';

    for(const MoveRecord& record : state.moveHistory) {
        file << record.player << ' ' << record.isCapture << ' ' << record.path.size();

    for(const Position& position : record.path) {
        file << ' ' << position.row << ' ' << position.col;
    }

    file << '\n';
    }

    file << static_cast<int>(settings.boardTheme) << '\n';
    file << state.positionHistory.size() << '\n';

    for(const std::string& position : state.positionHistory) {
        file << position << '\n';
    }

    file << state.kingEndgameMoves << '\n';

    file.close();

    if(file.fail()) {
        std::error_code cleanupError;
        std::filesystem::remove(temporaryFilename, cleanupError);
        return false;
    }

    std::error_code error;
    std::filesystem::rename(temporaryFilename, filename, error);

    if(error) {
        std::error_code cleanupError;
        std::filesystem::remove(temporaryFilename, cleanupError);
        return false;
    }

    return true;
}

bool loadGame(const std::string& filename, CheckersGame& game, GameSettings& settings) {
    std::ifstream file(filename);

    if(!file.is_open()) {
        return false;
    }

    std::string header;
    int version = 0;

    if(!(file >> header >> version)) {
        return false;
    }

    if(header != "Checkers_Save" || version < 1 || version > 5) {
        return false;
    }

    int mode = 0;
    int difficulty = 0;

    GameSettings loadedSettings;
    CheckersGame::State state;

    if(!(file >> mode >> difficulty
                >> loadedSettings.humanPlayer
                >> loadedSettings.computerPlayer
                >> state.whiteAtBottom
                >> state.currentTurn
                >> state.selectedPiece.row
                >> state.selectedPiece.col
                >> state.multiJump
                >> state.gameOver
                >> state.winner)) {

                    return false;
                }
        
    if(mode < 0 || mode > 1 || difficulty < 0 || difficulty > 2) {
         return false;
    }

    if(loadedSettings.humanPlayer != 1 && loadedSettings.humanPlayer != 2) {
        return false;
    }

    if(loadedSettings.computerPlayer != 3 - loadedSettings.humanPlayer) {
        return false;
    }

    loadedSettings.mode = static_cast<GameMode>(mode);
    loadedSettings.difficulty = static_cast<Difficulty>(difficulty);

    if(loadedSettings.mode == GameMode::HumanVsComputer &&
        state.whiteAtBottom != (loadedSettings.humanPlayer == 1)) {
            return false;
        }

    for(int row = 0; row < CheckersGame::BOARD_SIZE; row++) {
        for(int col = 0; col < CheckersGame::BOARD_SIZE; col++) {
            if(!(file >> state.board[row][col])) {
                return false;
            }
        }
    }

    if(version >= 2) {
        int historySize = 0;

        if(!(file >> historySize) || historySize < 0 || historySize > 100000) {
            return false;
        }

        for(int i = 0; i < historySize; i++) {
            MoveRecord record;
            int pathSize = 0;

            if(!(file >> record.player >> record.isCapture >> pathSize)) {
                return false;
            }

            if(record.player != 1 && record.player != 2) {
                return false;
            }

            if(pathSize < 2 || pathSize > 13) {
                return false;
            }

            for(int j = 0; j < pathSize; j++) {
                Position position;

                if(!(file >> position.row >> position.col)) {
                    return false;
                }

                if(position.row < 0 || position.row >= CheckersGame::BOARD_SIZE ||
                   position.col < 0 || position.col >= CheckersGame::BOARD_SIZE) {
                      return false;
                   }

                   record.path.push_back(position);
            }

            state.moveHistory.push_back(record);
        }
    }

    if(version >= 3) {
        int theme = 0;

        if(!(file >> theme) || theme < 0 || theme > 2) {
            return false;
        }

        loadedSettings.boardTheme = static_cast<BoardTheme>(theme);
    }

    if(version >= 4) {
        int positionCount = 0;

        if(!(file >> positionCount) || positionCount < 0 || positionCount > 100001) {
            return false;
        }

        for(int i = 0; i < positionCount; i++) {
            std::string position;

            if(!(file >> position)) {
                return false;
            }

            state.positionHistory.push_back(position);
        }
    }

    if(version >= 5) {
        if(!(file >> state.kingEndgameMoves)) {
            return false;
        }
    }

    file >> std::ws;

    if(!file.eof()) {
        return false;
    }

    if(!game.setState(state)) {
        return false;
    }

    settings = loadedSettings;
    return true;
}

bool hasSavedGame(const std::string& filename) {
    std::ifstream file(filename);

    return file.is_open();
}