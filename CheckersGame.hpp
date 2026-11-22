#ifndef CHECKERS_GAME_HPP
#define CHECKERS_GAME_HPP

#include <vector>

struct Position {
    int row = -1,
        col = -1; 

    bool isEqual(Position p1, Position p2) {
       return p1.row == p2.row && p1.col == p2.col;
    }
};

struct MoveResult {
    bool isValid = false;
    bool isJump = false;
    int midRow = -1;
    int midCol = -1;
};

class CheckersGame {
    public:
       static const int BOARD_SIZE = 8;

       CheckersGame();

       void reset();
       const Position getSelectedPiece();
       const int getPieceAt(int row, int col);
       const int getWinner();
       const int getCurrentTurn();
       const bool isGameOver();
       const bool mandatoryJump();
       bool handleSquareClick(int row, int col);
       const MoveResult checkMove(int startRow, int startCol, int targetRow, int targetCol);
       const std::vector<Position> getValidMoves(int row, int col);

    private:
       Position selectedPiece;
       bool whiteAtBottom, multiJump, gameOver;
       int board[BOARD_SIZE][BOARD_SIZE];
       int topPiece;
       int bottomPiece;
       int currentTurn;
       int winner;
        
        void checkWinner();
        const bool canJumpFrom(int row, int col);
};
#endif