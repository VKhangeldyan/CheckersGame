#include "ComputerPlayer.hpp"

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