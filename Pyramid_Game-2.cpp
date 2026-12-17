#include "Pyramid_Game.h"
#include <iostream>
#include <algorithm>
#include <limits>

using namespace std;

// كل الخانات برا الهرم، وبعدين نفتح الصف الأول (خانة 2)، والتاني (من 1 لـ 3)، والتالت (من 0 لـ 4)
PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, OUTSIDE) {
    const int first[3] = { 2, 1, 0 };
    const int last[3]  = { 2, 3, 4 };

    for (int r = 0; r < 3; ++r) {
        for (int c = first[r]; c <= last[r]; ++c) {
            board[r][c] = EMPTY;
        }
    }
}

// بتحط علامة. بترفض (false) لو الخانة برا اللوح أو برا الهرم أو مشغولة
bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != EMPTY) {
        return false;
    }

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

// الفوز: 3 علامات متتالية للاعب في أي اتجاه. الخانات برا الهرم مش بتساوي علامة اللاعب فبتقطع الخط تلقائي
bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    const int dr[4] = { 0, 1, 1,  1 };
    const int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            for (int d = 0; d < 4; ++d) {
                bool all_mine = true;
                for (int k = 0; k < 3; ++k) {
                    int rr = r + dr[d] * k;
                    int cc = c + dc[d] * k;
                    if (!in_bounds(rr, cc) || board[rr][cc] != s) {
                        all_mine = false;
                        break;
                    }
                }
                if (all_mine) return true;
            }
        }
    }
    return false;
}

// تعادل = الـ 9 خانات اتملت ومحدش كسب
bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == EMPTY) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    cout << "Pyramid rules: align three of your marks in a row, column or diagonal. Playable cells are shown as dots.\n";

    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }

        if (type == bgf::PlayerType::AI) {
            return make_shared<PyramidMinimaxPlayer>(name, symbol);
        }
        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

// بتقرا الصف (0 لـ 2) والعمود (0 لـ 4). لو الخانة برا الهرم الـ board هيرفضها
optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row (0 to 2) and column (0 to 4): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Row must be 0-2 and column 0-4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

// بتشيل علامة (للـ Smart AI عشان يتراجع عن الحركات التجريبية)
bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == EMPTY || board[x][y] == OUTSIDE) {
        return false;
    }

    board[x][y] = EMPTY;
    --n_moves;
    return true;
}

// نسخة من اللوح (للـ Smart AI عشان يجرب عليها من غير ما يبوظ اللوح الحقيقي)
unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return make_unique<PyramidBoard>(*this);
}

PyramidMinimaxPlayer::PyramidMinimaxPlayer(string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char PyramidMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Minimax: فوزي بياخد 10 ناقص العمق (الفوز الأسرع أحسن)، وفوز الخصم بياخد العمق ناقص 10، والتعادل صفر
int PyramidMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best_score = numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = max(best_score, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);
            alpha = max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
    else {
        int best_score = numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = min(best_score, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);
            beta = min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

// بتجرب كل حركة على نسخة من اللوح وبتختار الحركة اللي نتيجتها الأفضل
optional<bgf::Move<char>> PyramidMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return nullopt;

    unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return nullopt;

    vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return nullopt;

    int best_score = numeric_limits<int>::min();
    optional<bgf::Move<char>> best_move = nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, numeric_limits<int>::min(), numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}
