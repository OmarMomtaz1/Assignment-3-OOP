#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    char get_cell(int r, int c) const { return board[r][c]; }
};

class FourInARowAIPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 5;

    char opponent_symbol() const;
    int score_window(char a, char b, char c, char d) const;
    int evaluate(const FourInARowBoard& sim_board) const;
    int minimax(FourInARowBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    FourInARowAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInARowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};