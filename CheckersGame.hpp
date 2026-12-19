#ifndef CHECKERS_GAME_HPP
#define CHECKERS_GAME_HPP

#include <vector>
#include <string>

struct Position {
    int row = -1,
        col = -1; 
};

struct Move {
    Position from;
    Position to;
};

struct MoveResult {
    bool isValid = false;
    bool isJump = false;
    int midRow = -1;
    int midCol = -1;
};

struct MoveRecord {
    int player = 0;
    std::vector<Position> path;
    bool isCapture = false;
};

class CheckersGame {
    public:
       static const int BOARD_SIZE = 8;

       CheckersGame();

       void reset(int bottomPlayer = 0);
       Position getSelectedPiece() const;
       int getPieceAt(int row, int col) const;
       int getWinner() const;
       int getCurrentTurn() const;
       int getPieceCount(int player) const;
       bool isGameOver() const;
       bool isDraw() const;
       bool mandatoryJump() const;
       bool makeMove(Position from, Position to);
       bool handleSquareClick(int row, int col);
       MoveResult checkMove(int startRow, int startCol, int targetRow, int targetCol) const;
       std::vector<Position> getValidMoves(int row, int col) const;
       std::vector<Move> getAllValidMoves() const;
       std::string getSquareName(Position position) const;
       const std::vector<MoveRecord>& getMoveHistory() const;
       std::string getMoveText(size_t index) const;

       struct State {
          int board[BOARD_SIZE][BOARD_SIZE]{};
          bool whiteAtBottom = true;
          int currentTurn = 1;
          Position selectedPiece;
          bool multiJump = false;
          bool gameOver = false;
          int winner = 0;
          int kingEndgameMoves = 0;
          std::vector<MoveRecord> moveHistory;
          std::vector<std::string> positionHistory;
       };

       State getState() const;
       bool setState(const State& state);

    private:
       Position selectedPiece;
       bool whiteAtBottom, multiJump, gameOver;
       int board[BOARD_SIZE][BOARD_SIZE];
       int topPiece;
       int bottomPiece;
       int currentTurn;
       int winner;
       int kingEndgameMoves = 0;

       std::vector<MoveRecord> moveHistory;
       std::vector<std::string> positionHistory;
       std::string getPositionKey() const;
       bool hasRepeatedPosition() const;
        
       void checkWinner();
       bool canJumpFrom(int row, int col) const;
       int getKingEndgameLimit() const;
};

#endif
