#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <cstddef>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// ============================================================
// لعبة Infinity Tic-Tac-Toe
// لوح 3x3 وقواعد الفوز زي X-O (3 ورا بعض).
// بس لما يبقى على اللوح 6 علامات، أقدم علامة بتختفي قبل ما العلامة
// الجديدة تتحط، فكل لاعب عنده 3 علامات على الأكتر.
// عشان كده اللعبة عمرها ما بتتعادل، بتخلص بس لما حد يكسب.
// ============================================================

class InfinityBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';                  // الخانة الفاضية
    static constexpr std::size_t MAX_MARKS = 6;         // أقصى عدد علامات على اللوح

    // خانات العلامات الموجودة حاليًا بترتيب وقت وضعها (الأقدم في الأول)
    std::deque<std::pair<int, int>> order;

public:
    InfinityBoard();

    // الدوال الإجبارية
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    // بتخلي RandomPlayer يشتغل لوحده
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;

private:
    // نسخة خاصة باللعبة دي من السؤال عن نوع اللاعب (من غير خيار Smart AI)
    bgf::PlayerType prompt_player_type(const std::string& label);
};
