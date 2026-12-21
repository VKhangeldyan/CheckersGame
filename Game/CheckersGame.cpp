 #include <random>
 #include <cmath>

#include "Game/CheckersGame.hpp"

CheckersGame::CheckersGame() {
    reset();
}

void CheckersGame::reset(int bottomPlayer) {
    if(bottomPlayer == 1 || bottomPlayer == 2) {
        whiteAtBottom = (bottomPlayer == 1);
    } else {
        std::random_device rand;
        std::mt19937 generator(rand());
        std::uniform_int_distribution<> distribution(0, 1);

        whiteAtBottom = (distribution(generator) == 0);
    }

    topPiece = whiteAtBottom ? 2 : 1;
    bottomPiece = whiteAtBottom ? 1 : 2;
    selectedPiece = {-1, -1};
    multiJump = false;
    gameOver = false;
    winner = 0;
    kingEndgameMoves = 0;
    currentTurn = 1;

    int initialBoard[BOARD_SIZE][BOARD_SIZE] = {
        {0, topPiece, 0, topPiece, 0, topPiece, 0, topPiece},
        {topPiece, 0, topPiece, 0, topPiece, 0, topPiece, 0},
        {0, topPiece, 0, topPiece, 0, topPiece, 0, topPiece},
        {0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0},
        {bottomPiece, 0, bottomPiece, 0, bottomPiece, 0, bottomPiece, 0},
        {0, bottomPiece, 0, bottomPiece, 0, bottomPiece, 0, bottomPiece},
        {bottomPiece, 0, bottomPiece, 0, bottomPiece, 0, bottomPiece, 0}
    };

    for(int row = 0; row < BOARD_SIZE; row++) {
        for(int col = 0; col < BOARD_SIZE; col++) {
            board[row][col] = initialBoard[row][col];
        }
    }

    moveHistory.clear();
    positionHistory.clear();
    positionHistory.push_back(getPositionKey());
}

MoveResult CheckersGame::checkMove(int startRow, int startCol, int targetRow, int targetCol) const {
    MoveResult result;

    if(gameOver) {
        return result;
    }

    if(multiJump && (startRow != selectedPiece.row || startCol != selectedPiece.col)) {
        return result;
    }

    if(startRow < 0 || startRow >= BOARD_SIZE || startCol < 0 || startCol >= BOARD_SIZE) {
        return result;
    }

     if(targetRow < 0 || targetRow >= BOARD_SIZE || targetCol < 0 || targetCol >= BOARD_SIZE) {
        return result;
    }

    if(board[targetRow][targetCol] != 0) {
        return result;
    }

    int movingPiece = board[startRow][startCol];
    if(movingPiece == 0) {
        return result;
    }

    if(movingPiece != currentTurn && movingPiece != currentTurn + 2) {
        return result;
    }

    bool isKing = (movingPiece == 3 || movingPiece == 4);
    int deltaRow = std::abs(targetRow - startRow);
    int deltaCol = std::abs(targetCol - startCol);

    if(isKing && deltaRow == deltaCol) {
        int stepRow = (targetRow > startRow) ? 1 : -1;
        int stepCol = (targetCol > startCol) ? 1 : -1;

        int currentRow = startRow + stepRow;
        int currentCol = startCol + stepCol;
        int piecesInPath = 0;
        bool pathBlocked = false;

        while(currentRow != targetRow && currentCol != targetCol) {
            if(board[currentRow][currentCol] != 0) {
                piecesInPath++;
                bool isEnemy = (board[currentRow][currentCol] != currentTurn &&
                                board[currentRow][currentCol] != currentTurn + 2);

                if(!isEnemy || piecesInPath > 1) {
                    pathBlocked = true;
                    break;
                }
                result.midRow = currentRow;
                result.midCol = currentCol;
            }
                currentRow += stepRow;
                currentCol += stepCol;
        }

        if(!pathBlocked) {
            if(piecesInPath == 0 && !multiJump) {
                result.isValid = true;
            } else if(piecesInPath == 1) {
                result.isValid = true;
                result.isJump = true;
            }
        }
        } else if(!isKing) {
            if(!multiJump && (deltaRow == 1 && deltaCol == 1)) {
                if(movingPiece == topPiece && (targetRow - startRow == 1)) {
                   result.isValid = true;
                } else if(movingPiece == bottomPiece && (startRow - targetRow == 1)) {
                   result.isValid = true;
                }
            } else if(deltaRow == 2 && deltaCol == 2) {
                int midRow = (startRow + targetRow) / 2;
                int midCol = (startCol + targetCol) / 2;
                int midPiece = board[midRow][midCol];
                bool isEnemy = (midPiece != 0) && (midPiece != currentTurn && midPiece != currentTurn + 2);

                if(isEnemy) {
                        result.isValid = true;
                        result.isJump = true;
                        result.midRow = midRow;
                        result.midCol = midCol;
                }
            }
        }

    if(result.isValid && !result.isJump && mandatoryJump()) {
        result.isValid = false;
    }
    
    return result;
}

bool CheckersGame::makeMove(Position from, Position to) {
    if(gameOver) {
        return false;
    }

    if(multiJump && (from.row != selectedPiece.row || from.col != selectedPiece.col)) {
        return false;
    }

    const MoveResult move = checkMove(from.row, from.col, to.row, to.col);

    if(!move.isValid) {
        return false;
    }

    const int previousEndgameLimit = getKingEndgameLimit();

    if(move.isJump) {
        kingEndgameMoves = 0;
    }

    if(!multiJump || moveHistory.empty()) {
        MoveRecord record;

        record.player = currentTurn;
        record.path.push_back(from);
        record.path.push_back(to);
        record.isCapture = move.isJump;

        moveHistory.push_back(record);

    } else {
        moveHistory.back().path.push_back(to);
    }

    const int movingPiece = board[from.row][from.col];
    const bool isKing = (movingPiece == 3 || movingPiece == 4);

    board[to.row][to.col] = movingPiece;
    board[from.row][from.col] = 0;

    if(move.isJump) {
        board[move.midRow][move.midCol] = 0;
    }

    if(!isKing) {
        if((movingPiece == topPiece && to.row == BOARD_SIZE - 1) || (movingPiece == bottomPiece && to.row == 0)) {
            board[to.row][to.col] = movingPiece + 2;
        }
    }

    if(move.isJump && canJumpFrom(to.row, to.col)) {
        multiJump = true;
        selectedPiece = to;
    } else {
        multiJump = false;
        selectedPiece = {-1, -1};
        currentTurn = (currentTurn == 1) ? 2 : 1;
    }

    if(!multiJump) {
        const int currentEndgameLimit = getKingEndgameLimit();

        if(!move.isJump && previousEndgameLimit > 0 && currentEndgameLimit == previousEndgameLimit) {
            kingEndgameMoves++;
        } else {
            kingEndgameMoves = 0;
        }

        positionHistory.push_back(getPositionKey());
    }
    
    checkWinner();
    return true;
}

bool CheckersGame::handleSquareClick(int row, int col) {
    if(gameOver || row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        return false;
    }

    if(!multiJump && (board[row][col] == currentTurn || board[row][col] == currentTurn + 2)) {
        selectedPiece = {row, col};
        return true;
    }

    if(selectedPiece.row != -1 && board[row][col] == 0) {
        return makeMove(selectedPiece, {row, col});
    }
    
    return false;
}

std::vector<Position> CheckersGame::getValidMoves(int row, int col) const {
    std::vector<Position> moves;
    if(row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        return moves;
    }

    int piece = board[row][col];
    if(piece == 0) {
        return moves;
    }

    bool ownPiece = (piece == currentTurn || piece == currentTurn + 2);
    if(!ownPiece) {
        return moves;
    }

    for(int i = 0; i < BOARD_SIZE; i++) {
        for(int j = 0; j < BOARD_SIZE; j++) {
            if(checkMove(row, col, i, j).isValid) {
                moves.push_back({i, j});
            }
        }
    }
    return moves;
}

std::vector<Move> CheckersGame::getAllValidMoves() const {
    std::vector<Move> moves;

    if(gameOver) {
        return moves;
    }

    for(int row = 0; row < BOARD_SIZE; row++) {
        for(int col = 0; col < BOARD_SIZE; col++) {
            if(multiJump && (row != selectedPiece.row || col != selectedPiece.col)) {
                continue;
            }

            const auto destinations = getValidMoves(row, col);

            for(const Position& target : destinations) {
                moves.push_back({{row, col}, target});
            }
        }
    }
    return moves;
}

bool CheckersGame::canJumpFrom(int row, int col) const {
     int piece = board[row][col];
     if(piece == 0) {
        return false;
     }

     bool isKing = (piece == 3) || (piece == 4);

     if(isKing) {
        int deltaRows[] = {-1, -1, 1, 1};
        int deltaCols[] = {-1, 1, -1, 1};

        for(int i = 0; i < 4; i++) {
            int currentRow = row + deltaRows[i];
            int currentCol = col + deltaCols[i];
            bool foundEnemy = false;

            while(currentRow >= 0 && currentRow < BOARD_SIZE && currentCol >= 0 && currentCol < BOARD_SIZE) {
                int currentPiece = board[currentRow][currentCol];

                if(currentPiece != 0) {
                    bool isEnemy = (currentPiece != currentTurn && currentPiece != currentTurn + 2);
                    if(isEnemy && !foundEnemy) {
                        foundEnemy = true;
                    } else {
                        break;
                    }
                } else if(foundEnemy) {
                    return true;
                }

                currentRow += deltaRows[i];
                currentCol += deltaCols[i];
            }
        }
        return false;
     }

     int deltaRows[] = {-2, -2, 2, 2};
     int deltaCols[] = {-2, 2, -2, 2};

    for(int i = 0; i < 4; i++) {
        int targetRow = row + deltaRows[i];
        int targetCol = col + deltaCols[i];
        int midRow = row + deltaRows[i] / 2;
        int midCol = col + deltaCols[i] / 2;

        if(targetRow >= 0 && targetRow < BOARD_SIZE && targetCol >= 0 && targetCol < BOARD_SIZE) {
            if(board[targetRow][targetCol] == 0) {
                int midPiece = board[midRow][midCol];
                bool isEnemy = (midPiece != 0) && (midPiece != currentTurn && midPiece != currentTurn + 2);

                if(isEnemy) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool CheckersGame::mandatoryJump() const {
    for(int row = 0; row < BOARD_SIZE; row++) {
        for(int col = 0; col < BOARD_SIZE; col++) {
            if(board[row][col] == currentTurn || board[row][col] == currentTurn + 2) {
                if(canJumpFrom(row, col)) {
                    return true;
                }
            }
        }
    }
    return false;
}

void CheckersGame::checkWinner() {
    int countWhite = 0, countBlack = 0;

    for(int row = 0; row < BOARD_SIZE; row++) {
        for(int col = 0; col < BOARD_SIZE; col++) {
            if(board[row][col] == 1 || board[row][col] == 3) {
                countWhite++;
            } else if(board[row][col] == 2 || board[row][col] == 4) {
                countBlack++;
            }
        }
    }
    if(countWhite == 0) {
        gameOver = true;
        winner = 2;
        return;
    } else if(countBlack == 0) {
        gameOver = true;
        winner = 1;
        return;
    }

    if(multiJump) {
        return;
    }

    for(int row = 0; row < BOARD_SIZE; row++) {
        for(int col = 0; col < BOARD_SIZE; col++) {
            if(board[row][col] == currentTurn || board[row][col] == currentTurn + 2) {
                if(!getValidMoves(row, col).empty()) {
                    const int endgameLimit = getKingEndgameLimit();
                    const bool kingMoveLimitReached = endgameLimit > 0 && kingEndgameMoves >= endgameLimit;

                    if(hasRepeatedPosition() || kingMoveLimitReached) {
                        gameOver = true;
                        winner = 0;
                    }

                    return;
                }
            }
        }
    }
    gameOver = true;
    winner = (currentTurn == 1) ? 2 : 1;
}

int CheckersGame::getPieceAt(int row, int col) const {
    if(row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        return 0;
    }
    return board[row][col];
}

int CheckersGame::getPieceCount(int player) const {
    if(player != 1 && player != 2) {
        return 0;
    }

    int count = 0;

    for(int row = 0; row < BOARD_SIZE; row++) {
        for(int col = 0; col < BOARD_SIZE; col++) {
            if(board[row][col] == player || board[row][col] == player + 2) {
                count++;
            }
        }
    }
    return count;
}

Position CheckersGame::getSelectedPiece() const {
        return selectedPiece;
}

int CheckersGame::getCurrentTurn() const {
    return currentTurn;
}

bool CheckersGame::isGameOver() const {
    return gameOver;
}

bool CheckersGame::isDraw() const {
    return gameOver && (winner == 0);
}

int CheckersGame::getWinner() const {
    return winner;
}

CheckersGame::State CheckersGame::getState() const {
    State state;

    for(int row = 0; row < BOARD_SIZE; row++) {
        for(int col = 0; col < BOARD_SIZE; col++) {
            state.board[row][col] = board[row][col];
        }
    }

    state.whiteAtBottom = whiteAtBottom;
    state.currentTurn = currentTurn;
    state.selectedPiece = selectedPiece;
    state.multiJump = multiJump;
    state.gameOver = gameOver;
    state.winner = winner;
    state.moveHistory = moveHistory;
    state.positionHistory = positionHistory;
    state.kingEndgameMoves = kingEndgameMoves;

    return state;
}

bool CheckersGame::setState(const State& state) {
    if(state.currentTurn != 1 && state.currentTurn != 2) {
        return false;
    }

    if(state.winner < 0 || state.winner > 2) {
        return false;
    }

    CheckersGame loaded = *this;

    int whiteCount = 0;
    int blackCount = 0;

    for(int row = 0; row < BOARD_SIZE; row++) {
        for(int col = 0; col < BOARD_SIZE; col++) {
            const int piece = state.board[row][col];

            if(piece < 0 || piece > 4) {
                return false;
            }

            if(piece != 0 && (row + col) % 2 == 0) {
                return false;
            }

            if(piece == 1 || piece == 3) {
                whiteCount++;
            } else if(piece == 2 || piece == 4) {
                blackCount++;
            }

            loaded.board[row][col] = piece;
        }
    }

    if(whiteCount > 12 || blackCount > 12 || whiteCount + blackCount == 0) {
        return false;
    }

    loaded.whiteAtBottom = state.whiteAtBottom;
    loaded.topPiece = state.whiteAtBottom ? 2 : 1;
    loaded.bottomPiece = state.whiteAtBottom ? 1 : 2;
    loaded.currentTurn = state.currentTurn;
    loaded.selectedPiece = state.selectedPiece;
    loaded.multiJump = state.multiJump;
    loaded.positionHistory = state.positionHistory;

    const int endgameLimit = loaded.getKingEndgameLimit();

    if(state.kingEndgameMoves < 0 || state.kingEndgameMoves > endgameLimit) {
        return false;
    }

    loaded.kingEndgameMoves = state.kingEndgameMoves;

    if(loaded.multiJump && loaded.kingEndgameMoves != 0) {
        return false;
    }

    const Position selected = state.selectedPiece;
    const bool noSelection = selected.row == -1 && selected.col == -1;

    if(!noSelection) {
        if(selected.row < 0 || selected.row >= BOARD_SIZE || selected.col < 0 || selected.col >= BOARD_SIZE) {
            return false;
        }

        const int piece = loaded.board[selected.row][selected.col];

        if(piece != state.currentTurn && piece != state.currentTurn + 2) {
            return false;
        }
    }

        if(state.multiJump) {
            if(state.gameOver || noSelection) {
                return false;
            }

            if(!loaded.canJumpFrom(selected.row, selected.col)) {
                return false;
            }
        }

        const size_t squareCount = BOARD_SIZE * BOARD_SIZE;

        for(const std::string& position : loaded.positionHistory) {
            if(position.size() != squareCount + 2) {
                return false;
            }

            for(size_t i = 0; i < squareCount; i++) {
                if(position[i] < '0' || position[i] > '4') {
                    return false;
                }
            }

            if(position[squareCount] != '1' && position[squareCount] != '2') {
                return false;
            }

            const char orientation = loaded.whiteAtBottom ? '1' : '0';

            if(position[squareCount + 1] != orientation) {
                return false;
            }
        }

        if(loaded.positionHistory.empty()) {
            if(!loaded.multiJump) {
                loaded.positionHistory.push_back(loaded.getPositionKey());
            }
        } else if(!loaded.multiJump && loaded.positionHistory.back() != loaded.getPositionKey()) {
                return false;
        }


        loaded.gameOver = false;
        loaded.winner = 0;
        loaded.checkWinner();

        if(loaded.gameOver != state.gameOver || loaded.winner != state.winner) {
            return false;
        }

        if(state.moveHistory.size() > 100000) {
            return false;
        }

        for(const MoveRecord& record : state.moveHistory) {
            if(record.player != 1 && record.player != 2) {
                return false;
            }

            if(record.path.size() < 2 || record.path.size() > 13) {
                return false;
            }

            for(const Position& position : record.path) {
                if(position.row < 0 || position.row >= BOARD_SIZE || position.col < 0 || position.col >= BOARD_SIZE) {
                    return false;
                }
            }
        }

        loaded.moveHistory = state.moveHistory;
        *this = loaded;
        return true;
}

std::string CheckersGame::getSquareName(Position position) const {
    if(position.row < 0 || position.row >= BOARD_SIZE ||
       position.col < 0 || position.col >= BOARD_SIZE) {
           return "";
       }

       int column;
       int rank;

       if(whiteAtBottom) {
           column = position.col;
           rank = BOARD_SIZE - position.row;
       } else {
           column = BOARD_SIZE - 1 - position.col;
           rank = position.row + 1;
       }

       std::string name;
       name += static_cast<char>('a' + column);
       name += std::to_string(rank);

       return name;
    }

const std::vector<MoveRecord>& CheckersGame::getMoveHistory() const {
    return moveHistory;
}

std::string CheckersGame::getMoveText(size_t index) const {
    if(index >= moveHistory.size()) {
        return "";
    }

    const MoveRecord& record = moveHistory[index];

    std::string text = record.player == 1 ? "White: " : "Black: ";
    const char separator = record.isCapture ? ':' : '-';

    for(size_t i = 0; i < record.path.size(); i++) {
        if(i != 0) {
            text += separator;
        }

        text += getSquareName(record.path[i]);
    }

    return text;
}

std::string CheckersGame::getPositionKey() const {
    std::string key;

    key.reserve(BOARD_SIZE * BOARD_SIZE + 2);

    for(int row = 0; row < BOARD_SIZE; row++) {
        for(int col = 0; col < BOARD_SIZE; col++) {
            key += static_cast<char>('0' + board[row][col]);
        }
    }

    key += static_cast<char>('0' + currentTurn);
    key += whiteAtBottom ? '1' : '0';

    return key;
}

bool CheckersGame::hasRepeatedPosition() const {
    if(multiJump) {
        return false;
    }

    const std::string currentPosition = getPositionKey();
    int count = 0;

    for(const std::string& position : positionHistory) {
        if(position == currentPosition) {
            count++;

            if(count >= 4) {
                return true;
            }
        }
    }

    return false;
}

int CheckersGame::getKingEndgameLimit() const {
    int whiteKings = 0;
    int blackKings = 0;

    for(int row = 0; row < BOARD_SIZE; row++) {
        for(int col = 0; col < BOARD_SIZE; col++) {
            const int piece = board[row][col];

            if(piece == 3) {
                whiteKings++;
            } else if(piece == 4) {
                blackKings++;
            } else if(piece != 0) {
                return 0;
            }
        }
    }

    if(whiteKings == 0 || blackKings == 0) {
        return 0;
    }

    if(whiteKings == 1 && blackKings == 1) {
        return 14;
    }

    return 30;
}
