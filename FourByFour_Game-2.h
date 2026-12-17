#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// لعبة 4x4 Tic-Tac-Toe: كل لاعب عنده 4 قطع بيحركها خطوة واحدة (أفقي أو رأسي) لخانة فاضية.
// أول واحد يرتب 3 قطع في صف أو عمود أو قُطر يكسب.

class FourByFourBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// لاعب ذكي: Minimax مع Alpha-Beta وعمق محدود (اللوح كبير) وتقييم للوح لما العمق يخلص
class FourByFourMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 4;
    static constexpr int WIN_SCORE = 1000;

    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& sim_board) const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    FourByFourMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
