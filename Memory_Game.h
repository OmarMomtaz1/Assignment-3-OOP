#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ============================================================
// لعبة Memory Tic-Tac-Toe
// قواعدها زي X-O بالظبط (لوح 3x3 ومين يجيب 3 ورا بعض يكسب)،
// بس أي علامة بتتحط بتتخبي من على الشاشة علطول.
// العلامات الحقيقية متخزنة جوه اللوح، والعرض بس هو اللي بيخبيها.
// ============================================================

class MemoryBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK  = ' ';   // الخانة الفاضية
    static constexpr char HIDDEN = '*';   // اللي اللاعيبة بيشوفوه مكان أي علامة اتحطت

public:
    MemoryBoard();

    // الدوال الإجبارية (pure virtual في bgf::Board)
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    // دالة اختيارية: بتخلي RandomPlayer<char> يشتغل لوحده من غير ما نكتب له حاجة
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // الحتة المميزة في اللعبة دي: بتخبي كل العلامات على الشاشة
    std::vector<std::vector<char>> get_display_matrix() const override;
};

class MemoryConsoleUI : public bgf::ConsoleUI<char> {
public:
    MemoryConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;

private:
    // نسخة خاصة باللعبة دي من السؤال عن نوع اللاعب (من غير خيار Smart AI)
    bgf::PlayerType prompt_player_type(const std::string& label);
};
