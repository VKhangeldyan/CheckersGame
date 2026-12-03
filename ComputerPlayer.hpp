#ifndef COMPUTER_PLAYER_HPP
#define COPMUTER_PLSYER_HPP

#include <optional>
#include <random>

#include "CheckersGame.hpp"

class ComputerPlayer {
   public:
      ComputerPlayer();

      std::optional<Move> chooseMove(const CheckersGame& game);

    private:
       std::mt19937 generator;
};

#endif
