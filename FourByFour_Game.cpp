#include "FourByFour_Game.h"
#include <cstdlib>
#include <iostream>
#include <algorithm>
#include <limits>

using namespace std;

// اللوح 4x4 وكل لاعب بيبدأ بـ 4 قطع في الصف الأول والأخير (زي الصورة في الـ PDF)
FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    const char top[4]    = { 'O', 'X', 'O', 'X' };
    const char bottom[4] = { 'X', 'O', 'X', 'O' };

    for (int c = 0; c < 4; ++c) {
        board[0][c] = top[c];
        board[3][c] = bottom[c];
    }
}

// بتحرك قطعة من خانة (origin) لخانة جديدة. بترفض الحركة (false) لو:
// مفيش origin، أو أي خانة برا اللوح، أو الخانة القديمة مش فيها قطعة اللاعب،
// أو الخانة الجديدة مش فاضية، أو الحركة مش خطوة واحدة أفقي أو رأسي
bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    int x = move.get_x();
    int y = move.get_y();
    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    char s = move.get_symbol();

    if (!in_bounds(x, y) || !in_bounds(fx, fy)) {
        return false;
    }
    if (board[fx][fy] != s || board[x][y] != BLANK) {
        return false;
    }
    if (abs(x - fx) + abs(y - fy) != 1) {
        return false;
    }

    board[x][y] = s;
    board[fx][fy] = BLANK;
    ++n_moves;
    return true;
}

// الفوز: 3 قطع متتالية للاعب في أي اتجاه (أفقي، رأسي، أو قُطرين) من أي خانة
bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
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

// اللعبة مفيهاش تعادل لأن القطع بتتحرك ومفيش لوح بيتملي
bool FourByFourBoard::is_draw(const bgf::Player<char>&) const {
    return false;
}

// كل حركة ممكنة للاعب: لكل قطعة بتاعته، كل جار (فوق/تحت/يمين/شمال) فاضي
vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    const int dr[4] = { -1, 1, 0, 0 };
    const int dc[4] = { 0, 0, -1, 1 };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) continue;

            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d];
                int nc = c + dc[d];
                if (in_bounds(nr, nc) && board[nr][nc] == BLANK) {
                    moves.emplace_back(nr, nc, symbol, r, c);
                }
            }
        }
    }
    return moves;
}

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    cout << "4x4 rules: move one of your tokens one step (up/down/left/right) to an empty cell. Align 3 to win.\n";

    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }

        if (type == bgf::PlayerType::AI) {
            return make_shared<FourByFourMinimaxPlayer>(name, symbol);
        }
        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

// بتقرا 4 أرقام: (صف وعمود القطعة الحالية) ثم (صف وعمود المكان الجديد)، كلهم من 0 لـ 3
optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter from-row from-col to-row to-col (0 to 3): ";

    while (!(cin >> fx >> fy >> x >> y) ||
           fx < 0 || fx > 3 || fy < 0 || fy > 3 || x < 0 || x > 3 || y < 0 || y > 3) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter four numbers between 0 and 3: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol(), fx, fy);
}

// بترجّع القطعة من مكانها الجديد لمكانها القديم (origin)، للـ Smart AI
bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    int x = move.get_x();
    int y = move.get_y();
    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    char s = move.get_symbol();

    if (!in_bounds(x, y) || !in_bounds(fx, fy)) {
        return false;
    }
    if (board[x][y] != s || board[fx][fy] != BLANK) {
        return false;
    }

    board[fx][fy] = s;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// نسخة من اللوح (للـ Smart AI)
unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return make_unique<FourByFourBoard>(*this);
}

// مجموع مربعات أطول سلسلة متتالية للرمز في 4 اتجاهات (كل ما السلسلة أطول التقييم أعلى)
static int line_score(const vector<vector<char>>& m, char s) {
    const int dr[4] = { 0, 1, 1,  1 };
    const int dc[4] = { 1, 0, 1, -1 };
    int rows = static_cast<int>(m.size());
    int cols = static_cast<int>(m[0].size());
    int total = 0;

    for (int d = 0; d < 4; ++d) {
        int best = 0;
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (m[r][c] != s) continue;
                int length = 0;
                int rr = r;
                int cc = c;
                while (rr >= 0 && rr < rows && cc >= 0 && cc < cols && m[rr][cc] == s) {
                    ++length;
                    rr += dr[d];
                    cc += dc[d];
                }
                best = max(best, length);
            }
        }
        total += best * best;
    }
    return total;
}

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char FourByFourMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// تقييم لوح لسه ماخلصش: سلاسلي ناقص سلاسل الخصم
int FourByFourMinimaxPlayer::evaluate(const bgf::Board<char>& sim_board) const {
    return line_score(sim_board.get_board_matrix(), this->symbol)
         - line_score(sim_board.get_board_matrix(), opponent_symbol());
}

// Minimax مع Alpha-Beta: بيقص الفروع اللي مش هتغيّر القرار، وبيقف عند MAX_DEPTH ويقيّم اللوح
int FourByFourMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return WIN_SCORE - depth;
    if (sim_board.is_win(opp_probe)) return depth - WIN_SCORE;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >= MAX_DEPTH) return evaluate(sim_board);

    char current = is_maximizing ? this->symbol : opponent_symbol();
    vector<bgf::Move<char>> moves = sim_board.get_valid_moves(current);
    if (moves.empty()) return 0;

    int best_score = is_maximizing ? numeric_limits<int>::min() : numeric_limits<int>::max();
    for (const auto& move : moves) {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, alpha, beta, !is_maximizing);
        sim_board.undo_move(move);

        if (is_maximizing) {
            best_score = max(best_score, score);
            alpha = max(alpha, best_score);
        }
        else {
            best_score = min(best_score, score);
            beta = min(beta, best_score);
        }
        if (beta <= alpha) break;
    }
    return best_score;
}

optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move() {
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
