#include "Numerical_Game.h"
#include <iostream>
#include <limits>

using namespace std;

// بترجع true لو التلات أرقام كلهم موجودين (أكبر من 0) ومجموعهم 15
static bool sums_to_15(int a, int b, int c) {
    return a > 0 && b > 0 && c > 0 && a + b + c == 15;
}

// ==================== NumericalBoard ====================

// لوح 3x3 وكل الخانات فاضية
NumericalBoard::NumericalBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

// قيمة الخانة كرقم: '5' بترجع 5، والخانة الفاضية بترجع 0
int NumericalBoard::cell_value(int r, int c) const {
    return board[r][c] == BLANK ? 0 : board[r][c] - '0';
}

// بتحط رقم في خانة. بترفض الحركة (false) لو:
// الخانة برا اللوح أو مشغولة، أو الرقم مش من 1 لـ 9، أو اتستخدم قبل كده،
// أو الرقم مش من نوع اللاعب اللي دوره (فردي للأول وزوجي للتاني)
bool NumericalBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int number = move.get_symbol() - '0';

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (number < 1 || number > 9 || used[number]) {
        return false;
    }

    // اللاعب الأول بيلعب لما عدد الحركات زوجي، فدوره بالأرقام الفردي
    bool odd_turn = (n_moves % 2 == 0);
    if ((number % 2 == 1) != odd_turn) {
        return false;
    }

    board[x][y] = move.get_symbol();
    used[number] = true;
    ++n_moves;
    return true;
}

// الفوز: أي صف أو عمود أو قُطر كامل مجموعه 15.
// الـ engine بيناديها بعد حركة اللاعب مباشرة، فالخط اللي مجموعه 15 هو اللي كمله هو.
bool NumericalBoard::is_win(const bgf::Player<char>&) const {
    for (int i = 0; i < 3; ++i) {
        if (sums_to_15(cell_value(i, 0), cell_value(i, 1), cell_value(i, 2)) ||   // الصف i
            sums_to_15(cell_value(0, i), cell_value(1, i), cell_value(2, i))) {   // العمود i
            return true;
        }
    }

    return sums_to_15(cell_value(0, 0), cell_value(1, 1), cell_value(2, 2)) ||    // القُطر الرئيسي
           sums_to_15(cell_value(0, 2), cell_value(1, 1), cell_value(2, 0));      // القُطر التاني
}

// تعادل = اللوح اتملى (9 حركات) ومحدش كسب
bool NumericalBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

// كل الحركات الممكنة: كل خانة فاضية مع كل رقم لسه ما اتستخدمش ومن نوع اللاعب اللي دوره
vector<bgf::Move<char>> NumericalBoard::get_valid_moves(char) const {
    vector<bgf::Move<char>> moves;
    bool odd_turn = (n_moves % 2 == 0);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != BLANK) continue;

            // الفردي بيبدأ من 1 والزوجي من 2، وبنزود 2 كل مرة
            for (int n = odd_turn ? 1 : 2; n <= 9; n += 2) {
                if (!used[n]) {
                    moves.emplace_back(i, j, static_cast<char>('0' + n));
                }
            }
        }
    }
    return moves;
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// بتسأل عن اسم ونوع اللاعيبة. اللاعب الأول رمزه 'O' (فردي) والتاني 'E' (زوجي)
array<shared_ptr<bgf::Player<char>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }

        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };

    return {
        create_player("Player 1 (odd numbers)", 'O'),
        create_player("Player 2 (even numbers)", 'E')
    };
}

// بتقرا الصف والعمود والرقم، وبتكرر السؤال لحد ما المدخل يبقى صح
optional<bgf::Move<char>> NumericalConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y, number;
    cout << "\n" << player.get_name() << " ("
        << (player.get_symbol() == 'O' ? "odd: 1 3 5 7 9" : "even: 2 4 6 8")
        << "), enter row, column and number: ";

    while (!(cin >> x >> y >> number) || x < 0 || x > 2 || y < 0 || y > 2 || number < 1 || number > 9) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter row (0-2), column (0-2) and number (1-9): ";
    }

    return bgf::Move<char>(x, y, static_cast<char>('0' + number));
}

// بتخفي نسخة الـ ConsoleUI الأصلية وبتعرض Human و Random Computer بس
bgf::PlayerType NumericalConsoleUI::prompt_player_type(const string& label) {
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
