#include "Memory_Game.h"
#include <iostream>
#include <limits>

using namespace std;

// ==================== MemoryBoard ====================

// لوح 3 صفوف و3 أعمدة، وكل الخانات بتبدأ فاضية (BLANK)
MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

// بتحط علامة في الخانة. لو الخانة برا اللوح أو مشغولة بترجع false (يعني الحركة مرفوضة)
bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = move.get_symbol();   // بنخزن العلامة الحقيقية (X أو O)
    ++n_moves;
    return true;
}

// بترجع true لو اللاعب عنده 3 علامات بتاعته في صف أو عمود أو قُطر
bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||   // الصف i
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {   // العمود i
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||    // القُطر الرئيسي
           (board[0][2] == s && board[1][1] == s && board[2][0] == s);      // القُطر التاني
}

// تعادل = اللوح اتملى (9 حركات) واللاعب اللي لسه لاعب مكسبش
bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

// بترجع كل الخانات الفاضية (RandomPlayer بيختار منها حركة عشوائية)
vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// اللي اللاعيبة بيشوفوه: نسخة من اللوح بنستبدل فيها أي علامة بـ HIDDEN (النجمة).
// اللوح الحقيقي مبيتعدلش، فـ is_win() لسه بتشتغل على العلامات الحقيقية.
vector<vector<char>> MemoryBoard::get_display_matrix() const {
    vector<vector<char>> shown = board;   // نسخة من اللوح

    for (auto& row : shown) {
        for (char& cell : row) {
            if (cell != BLANK) {
                cell = HIDDEN;
            }
        }
    }
    return shown;
}

// ==================== MemoryConsoleUI ====================

MemoryConsoleUI::MemoryConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// بتسأل عن اسم ونوع كل لاعب وبعدين بتعمل اللاعيبة
array<shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }

        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

// بتقرا الصف والعمود (من 0 لـ 2) من الكيبورد، وبتكرر السؤال لحد ما المدخل يبقى صح
optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 2): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

// بتخفي نسخة الـ ConsoleUI الأصلية وبتعرض Human و Random Computer بس
bgf::PlayerType MemoryConsoleUI::prompt_player_type(const string& label) {
    cout << "Choose " << label << " type:\n"
        << "1. Human\n"
        << "2. Random Computer\n> ";

    int choice = 1;
    while (!(cin >> choice) || choice < 1 || choice > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid choice. Enter 1 or 2: ";
    }
    return choice == 2 ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;
}
