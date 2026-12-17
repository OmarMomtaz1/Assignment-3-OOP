#include "Diamond_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace std;

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(SIZE, SIZE, OUTSIDE) {
    int center = SIZE / 2;

    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (abs(r - center) + abs(c - center) <= center) {
                board[r][c] = EMPTY;
            }
        }
    }
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != EMPTY) {
        return false;
    }

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

int DiamondBoard::longest_run(char symbol, int dr, int dc) const {
    int best = 0;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) continue;

            int length = 0;
            int rr = r;
            int cc = c;
            while (in_bounds(rr, cc) && board[rr][cc] == symbol) {
                ++length;
                rr += dr;
                cc += dc;
            }
            best = max(best, length);
        }
    }
    return best;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    const int dr[4] = { 0, 1, 1,  1 };
    const int dc[4] = { 1, 0, 1, -1 };

    int run[4];
    for (int d = 0; d < 4; ++d) {
        run[d] = longest_run(s, dr[d], dc[d]);
    }

    for (int a = 0; a < 4; ++a) {
        for (int b = 0; b < 4; ++b) {
            if (a != b && run[a] >= 3 && run[b] >= 4) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 25 && !is_win(player);
}

vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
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

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    cout << "Diamond rules: win by having a line of 3 and a line of 4 in different directions.\n";

    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }

        if (type == bgf::PlayerType::AI) {
            return make_shared<DiamondMinimaxPlayer>(name, symbol);
        }
        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 6): ";

    while (!(cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 6: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == EMPTY || board[x][y] == OUTSIDE) {
        return false;
    }

    board[x][y] = EMPTY;
    --n_moves;
    return true;
}

unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return make_unique<DiamondBoard>(*this);
}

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

DiamondMinimaxPlayer::DiamondMinimaxPlayer(string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char DiamondMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondMinimaxPlayer::evaluate(const bgf::Board<char>& sim_board) const {
    return line_score(sim_board.get_board_matrix(), this->symbol)
         - line_score(sim_board.get_board_matrix(), opponent_symbol());
}

int DiamondMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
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

optional<bgf::Move<char>> DiamondMinimaxPlayer::choose_move() {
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
