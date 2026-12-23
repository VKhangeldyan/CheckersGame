#include <algorithm>

#include "Computer/ComputerPlayer.hpp"

ComputerPlayer::ComputerPlayer() : generator(std::random_device{}()) {}

std::optional<Move> ComputerPlayer::chooseMove(const CheckersGame& game) {
    const auto moves = game.getAllValidMoves();

    if(moves.empty()) {
        return std::nullopt;
    }

    std::uniform_int_distribution<size_t> distribution(0, moves.size() - 1);
    const size_t index = distribution(generator);

    return moves[index];
}

int ComputerPlayer::evaluateBoard(const CheckersGame& game, int computerPlayer) const {
    if(game.isGameOver()) {
        if(game.isDraw()) {
            return 0;
        }
        
        return game.getWinner() == computerPlayer ? 100000 : -100000;
    }

    int score = 0;

    for(int row = 0; row < CheckersGame::BOARD_SIZE; row++) {
        for(int col = 0; col < CheckersGame::BOARD_SIZE; col++) {
            const int piece = game.getPieceAt(row, col);

            if(piece == 0) {
                continue;
            }

            const bool king = (piece == 3 || piece == 4);
            const int value = king ? 300 : 100;

            const bool ownPiece = piece == computerPlayer || piece == computerPlayer + 2;

            if(ownPiece) {
                score += value;
            } else {
                score -= value;
            }
        }
    }

    return score;
}

int ComputerPlayer::minimax(const CheckersGame& game, int depth, int computerPlayer) const {
    if(depth == 0 || game.isGameOver()) {
        return evaluateBoard(game, computerPlayer);
    }

    const auto moves = game.getAllValidMoves();

    if(moves.empty()) {
        return evaluateBoard(game, computerPlayer);
    }

    const bool maximizing = game.getCurrentTurn() == computerPlayer;
    int bestScore = maximizing ? -100000 : 100000;

    for(const Move& move : moves) {
        CheckersGame nextGame = game;

        nextGame.makeMove(move.from, move.to);

        const bool turnChanged = nextGame.getCurrentTurn() != game.getCurrentTurn();
        const int nextDepth = depth - (turnChanged ? 1 : 0);
        const int score = minimax(nextGame, nextDepth, computerPlayer);

        if(maximizing) {
            bestScore = std::max(bestScore, score);
        } else {
            bestScore = std::min(bestScore, score);
        }
    }

    return bestScore;
}

std::optional<Move> ComputerPlayer::chooseMediumMove(const CheckersGame& game) {
    const auto moves = game.getAllValidMoves();

    if(moves.empty()) {
        return std::nullopt;
    }

    const int computerPlayer = game.getCurrentTurn();
    constexpr int searchDepth = 3;

    int bestScore = -100000;
    std::vector<Move> bestMoves;

    for(const Move& move : moves) {
        CheckersGame nextGame = game;

        nextGame.makeMove(move.from, move.to);

        const bool turnChanged = nextGame.getCurrentTurn() != game.getCurrentTurn();
        const int remainingDepth = searchDepth - (turnChanged ? 1 : 0);
        const int score = minimax(nextGame, remainingDepth, computerPlayer);

        if(score > bestScore) {
            bestScore = score;
            bestMoves.clear();
            bestMoves.push_back(move);
        } else if(score == bestScore) {
            bestMoves.push_back(move);
        }
    }

    std::uniform_int_distribution<size_t> dis(0, bestMoves.size() - 1);

    return bestMoves[dis(generator)];
}

int ComputerPlayer::minimaxAlphaBeta(const CheckersGame& game, int depth, int computerPlayer, int alpha, int beta) const {
      if(depth == 0 || game.isGameOver()) {
        return evaluateBoard(game, computerPlayer);
      }

      const auto moves = game.getAllValidMoves();

      if(moves.empty()) {
        return evaluateBoard(game, computerPlayer);
      }

      const bool maximizing = game.getCurrentTurn() == computerPlayer;
      int bestScore = maximizing ? -100000 : 100000;

      for(const Move& move : moves) {
        CheckersGame nextGame = game;

        nextGame.makeMove(move.from, move.to);

        const bool turnChanged = nextGame.getCurrentTurn() != game.getCurrentTurn();
        const int nextDepth = depth - (turnChanged ? 1 : 0);

        const int score = minimaxAlphaBeta(nextGame, nextDepth, computerPlayer, alpha, beta);

        if(maximizing) {
            bestScore = std::max(bestScore, score);
            alpha = std::max(alpha, bestScore);
        } else {
            bestScore = std::min(bestScore, score);
            beta = std::min(beta, bestScore);
        }

        if(alpha >= beta) {
            break;
        }
      }

      return bestScore;
}

std::optional<Move> ComputerPlayer::chooseHardMove(const CheckersGame& game) {
    const auto moves = game.getAllValidMoves();

    if(moves.empty()) {
        return std::nullopt;
    }

    const int computerPlayer = game.getCurrentTurn();
    const int depth = 5;
    int bestScore = -100000;

    std::vector<Move> bestMoves;

    for(const Move& move : moves) {
        CheckersGame nextGame = game;
        nextGame.makeMove(move.from, move.to);

        int nextDepth = depth;

        if(nextGame.getCurrentTurn() != game.getCurrentTurn()) {
            nextDepth--;
        }

        const int score = minimaxAlphaBeta(nextGame, nextDepth, computerPlayer, -100000, 100000);

        if(score > bestScore) {
            bestScore = score;
            bestMoves.clear();
            bestMoves.push_back(move);

        } else if(score == bestScore) {
            bestMoves.push_back(move);
        }
    }

    std::uniform_int_distribution<size_t> dis(0, bestMoves.size() - 1);

    return bestMoves[dis(generator)];
}