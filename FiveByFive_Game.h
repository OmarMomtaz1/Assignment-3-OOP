#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// The 5x5 board and all rules specific to this game.
class FiveByFiveBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    int count_sequences(char symbol) const;

public:
    FiveByFiveBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_sequence_count(char symbol) const;
};

// A heuristic AI that looks ahead at the opponent's possible reply.
class FiveByFiveAI : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& board) const;
    int minimax(bgf::Board<char>& board, int depth, bool maximizing,
                int alpha, int beta) const;

public:
    FiveByFiveAI(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// Console input/output for this game.
class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
public:
    FiveByFiveConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player) override;
};
