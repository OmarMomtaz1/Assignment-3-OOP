#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ============================================================
// لعبة Numerical Tic-Tac-Toe
// لوح 3x3. اللاعب الأول بيستخدم الأرقام الفردي (1 3 5 7 9)
// واللاعب التاني بيستخدم الزوجي (2 4 6 8). كل رقم يتستخدم مرة واحدة.
// اللي يكمل صف أو عمود أو قُطر مجموعه 15 يكسب.
//
// بنخزن الأرقام كـ char ('1' لحد '9') عشان نستخدم ConsoleUI<char> الجاهز
// ونطبع اللوح من غير أي كود زيادة.
// ============================================================

class NumericalBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';   // الخانة الفاضية
    bool used[10] = {};                  // used[n] = true لو الرقم n اتحط قبل كده

    int cell_value(int r, int c) const;  // قيمة الخانة كرقم (0 لو فاضية)

public:
    NumericalBoard();

    // الدوال الإجبارية
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    // بتخلي RandomPlayer يشتغل لوحده
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<char> {
public:
    NumericalConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;

private:
    // نسخة خاصة باللعبة دي من السؤال عن نوع اللاعب (من غير خيار Smart AI)
    bgf::PlayerType prompt_player_type(const std::string& label);
};
