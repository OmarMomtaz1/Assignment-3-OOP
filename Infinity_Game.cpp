#include "Infinity_Game.h"
#include <iostream>
#include <limits>

using namespace std;

// ==================== InfinityBoard ====================

// لوح 3x3 وكل الخانات فاضية
InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

// بتحط علامة. بترجع false لو الخانة برا اللوح أو مشغولة.
// لو فيه 6 علامات على اللوح، أقدم علامة بتتمسح قبل ما العلامة الجديدة تتحط.
bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    // مسح أقدم علامة (هي اللي في أول الـ deque)
    if (order.size() == MAX_MARKS) {
        board[order.front().first][order.front().second] = BLANK;
        order.pop_front();
    }

    board[x][y] = move.get_symbol();
    order.push_back({ x, y });   // العلامة الجديدة هي الأحدث
    ++n_moves;
    return true;
}

// بترجع true لو اللاعب عنده 3 علامات بتاعته في صف أو عمود أو قُطر
bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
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

// اللعبة مفيهاش تعادل، لأن العلامات القديمة بتختفي واللوح عمره ما بيتملي
bool InfinityBoard::is_draw(const bgf::Player<char>&) const {
    return false;
}

// بترجع كل الخانات الفاضية (RandomPlayer بيختار منها حركة عشوائية)
vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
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

// ==================== InfinityConsoleUI ====================

InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// بتسأل عن اسم ونوع اللاعيبة وبعدين بتعملهم
array<shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    cout << "Infinity rules: when the board has 6 marks, the oldest mark disappears before each new move.\n";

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

// بتقرا الصف والعمود (من 0 لـ 2) وبتكرر السؤال لحد ما المدخل يبقى صح
optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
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
bgf::PlayerType InfinityConsoleUI::prompt_player_type(const string& label) {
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
