#ifndef COMPUTER_PLAYER_HPP
#define COMPUTER_PLAYER_HPP

#include <optional>
#include <random>

#include "Game/CheckersGame.hpp"

class ComputerPlayer {
   public:
      ComputerPlayer();

      std::optional<Move> chooseMove(const CheckersGame& game);
      std::optional<Move> chooseMediumMove(const CheckersGame& game);
      std::optional<Move> chooseHardMove(const CheckersGame& game);

    private:
       std::mt19937 generator;
       int evaluateBoard(const CheckersGame& game, int computerPlayer) const;
       int minimax(const CheckersGame& game, int depth, int computerPlayer) const;
       int minimaxAlphaBeta(const CheckersGame& game, int depth, int computerPlayer, int alpha, int beta) const;
};

#endif
