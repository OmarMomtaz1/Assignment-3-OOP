#include "FourInARow_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

using namespace std;

// ==================== FourInARowBoard ====================

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    if (col < 0 || col >= columns) return false;

    for (int r = rows - 1; r >= 0; --r) {
        if (board[r][col] == BLANK) {
            board[r][col] = move.get_symbol();
            ++n_moves;
            return true;
        }
    }
    return false;
}

// التراجع عن آخر قطعة نزلت في العمود ده = مسح أعلى خانة مشغولة في العمود
bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int col = move.get_y();
    if (col < 0 || col >= columns) return false;

    for (int r = 0; r < rows; ++r) {
        if (board[r][col] != BLANK) {
            board[r][col] = BLANK;
            --n_moves;
            return true;
        }
    }
    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == s && board[r][c + 1] == s &&
                board[r][c + 2] == s && board[r][c + 3] == s) return true;
        }
    }

    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == s && board[r + 1][c] == s &&
                board[r + 2][c] == s && board[r + 3][c] == s) return true;
        }
    }

    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == s && board[r + 1][c + 1] == s &&
                board[r + 2][c + 2] == s && board[r + 3][c + 3] == s) return true;
        }
    }

    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 3; c < columns; ++c) {
            if (board[r][c] == s && board[r + 1][c - 1] == s &&
                board[r + 2][c - 2] == s && board[r + 3][c - 3] == s) return true;
        }
    }

    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return make_unique<FourInARowBoard>(*this);
}

vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;

    for (int c = 0; c < columns; ++c) {
        for (int r = rows - 1; r >= 0; --r) {
            if (board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
                break;
            }
        }
    }
    return moves;
}

// ==================== FourInARowAIPlayer ====================

FourInARowAIPlayer::FourInARowAIPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {
}

char FourInARowAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// تقييم مجموعة من 4 خانات متتالية
int FourInARowAIPlayer::score_window(char a, char b, char c, char d) const {
    char opp = opponent_symbol();
    int me = 0, enemy = 0, empty = 0;

    for (char cell : {a, b, c, d}) {
        if (cell == this->symbol) ++me;
        else if (cell == opp) ++enemy;
        else ++empty;
    }

    if (me == 3 && empty == 1) return 10;      // فرصة فوز للـ AI
    if (me == 2 && empty == 2) return 3;       // بداية خط للـ AI
    if (enemy == 3 && empty == 1) return -12;  // تهديد فوز للخصم (أولوية أكبر للصد)
    if (enemy == 2 && empty == 2) return -3;

    return 0;
}

// دالة الـ Heuristic: بتدي نقاط للعمود اللي في النص ولكل نافذة 4 خانات على اللوح
int FourInARowAIPlayer::evaluate(const FourInARowBoard& b) const {
    int score = 0;
    char opp = opponent_symbol();

    // السيطرة على العمود اللي في النص (عمود 3) بتفتح أكتر فرص فوز
    for (int r = 0; r < 6; ++r) {
        if (b.get_cell(r, 3) == this->symbol) score += 3;
        else if (b.get_cell(r, 3) == opp) score -= 3;
    }

    // أفقي
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c <= 3; ++c) {
            score += score_window(b.get_cell(r, c), b.get_cell(r, c + 1),
                b.get_cell(r, c + 2), b.get_cell(r, c + 3));
        }
    }

    // رأسي
    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c < 7; ++c) {
            score += score_window(b.get_cell(r, c), b.get_cell(r + 1, c),
                b.get_cell(r + 2, c), b.get_cell(r + 3, c));
        }
    }

    // قطري لتحت يمين
    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c <= 3; ++c) {
            score += score_window(b.get_cell(r, c), b.get_cell(r + 1, c + 1),
                b.get_cell(r + 2, c + 2), b.get_cell(r + 3, c + 3));
        }
    }

    // قطري لتحت شمال
    for (int r = 0; r <= 2; ++r) {
        for (int c = 3; c < 7; ++c) {
            score += score_window(b.get_cell(r, c), b.get_cell(r + 1, c - 1),
                b.get_cell(r + 2, c - 2), b.get_cell(r + 3, c - 3));
        }
    }

    return score;
}

int FourInARowAIPlayer::minimax(FourInARowBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10000 - depth;  // كل ما يكسب أسرع أفضل
    if (sim_board.is_win(opp_probe)) return depth - 10000;   // كل ما يأخر الخسارة أفضل
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth == MAX_DEPTH) return evaluate(sim_board);      // وصلنا لأقصى عمق بحث

    if (is_maximizing) {
        int best_score = -100000;
        for (const auto& m : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(m);
            best_score = max(best_score, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(m);

            alpha = max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
    else {
        int best_score = 100000;
        for (const auto& m : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(m);
            best_score = min(best_score, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(m);

            beta = min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

optional<bgf::Move<char>> FourInARowAIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return nullopt;

    auto cloned = board->clone();
    auto* sim_board = dynamic_cast<FourInARowBoard*>(cloned.get());
    if (!sim_board) return nullopt;

    vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return nullopt;

    int best_score = -100000;
    int alpha = -100000;
    int beta = 100000;
    optional<bgf::Move<char>> best_move = nullopt;

    for (const auto& m : candidates) {
        sim_board->update_board(m);
        int score = minimax(*sim_board, 0, alpha, beta, false);
        sim_board->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
        alpha = max(alpha, best_score);
    }

    return best_move;
}

// ==================== FourInARowConsoleUI ====================

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return make_shared<FourInARowAIPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter column (0 to 6): ";

    while (!(cin >> col) || col < 0 || col > 6) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter a column between 0 and 6: ";
    }

    return bgf::Move<char>(0, col, player.get_symbol());
}