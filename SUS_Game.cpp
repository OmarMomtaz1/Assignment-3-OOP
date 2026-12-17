#include "SUS_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

using namespace std;

// ==================== SUSBoard ====================

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SUSBoard::count_new_sus(int x, int y) const {
    int count = 0;

    if (board[x][0] == 'S' && board[x][1] == 'U' && board[x][2] == 'S') ++count;
    if (board[0][y] == 'S' && board[1][y] == 'U' && board[2][y] == 'S') ++count;
    if (x == y && board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S') ++count;
    if (x + y == 2 && board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S') ++count;

    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (sym != 'S' && sym != 'U') return false;

    board[x][y] = sym;
    ++n_moves;

    int points = count_new_sus(x, y);
    if (sym == 'S') score_s += points;
    else score_u += points;

    return true;
}

// بنخصم النقاط اللي الخانة دي عملتها قبل ما نمسحها، عشان اللوح يرجع زي ما كان بالظبط
bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    char sym = board[x][y];
    int points = count_new_sus(x, y);
    if (sym == 'S') score_s -= points;
    else if (sym == 'U') score_u -= points;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    return (player.get_symbol() == 'S') ? (score_s > score_u) : (score_u > score_s);
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    return (player.get_symbol() == 'S') ? (score_s < score_u) : (score_u < score_s);
}

bool SUSBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && score_s == score_u;
}

unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return make_unique<SUSBoard>(*this);
}

vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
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

// ==================== SUSMinimaxPlayer ====================

SUSMinimaxPlayer::SUSMinimaxPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {
}

char SUSMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SUSMinimaxPlayer::minimax(SUSBoard& sim_board, int alpha, int beta, bool is_maximizing) const {
    // لما اللوح يتملي بنرجع فرق السكور (موجب = AI كسب، سالب = خسر، صفر = تعادل)
    if (sim_board.is_full()) {
        int my_score = (this->symbol == 'S') ? sim_board.get_score_s() : sim_board.get_score_u();
        int opp_score = (this->symbol == 'S') ? sim_board.get_score_u() : sim_board.get_score_s();
        return my_score - opp_score;
    }

    if (is_maximizing) {
        int best_score = -1000;
        for (const auto& m : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(m);
            best_score = max(best_score, minimax(sim_board, alpha, beta, false));
            sim_board.undo_move(m);

            alpha = max(alpha, best_score);
            if (beta <= alpha) break; // Alpha-Beta Pruning
        }
        return best_score;
    }
    else {
        int best_score = 1000;
        for (const auto& m : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(m);
            best_score = min(best_score, minimax(sim_board, alpha, beta, true));
            sim_board.undo_move(m);

            beta = min(beta, best_score);
            if (beta <= alpha) break; // Alpha-Beta Pruning
        }
        return best_score;
    }
}

optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return nullopt;

    auto cloned = board->clone();
    auto* sim_board = dynamic_cast<SUSBoard*>(cloned.get());
    if (!sim_board) return nullopt;

    vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return nullopt;

    int best_score = -1000;
    int alpha = -1000;
    int beta = 1000;
    optional<bgf::Move<char>> best_move = nullopt;

    for (const auto& m : candidates) {
        sim_board->update_board(m);
        int score = minimax(*sim_board, alpha, beta, false);
        sim_board->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
        alpha = max(alpha, best_score);
    }

    return best_move;
}

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return make_shared<SUSMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player 1 (S)", 'S'),
        create_player("Player 2 (U)", 'U')
    };
}

optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const auto* sus_board = dynamic_cast<const SUSBoard*>(player.get_board_ptr());
    if (sus_board) {
        cout << "\nScore -> S: " << sus_board->get_score_s()
            << " | U: " << sus_board->get_score_u();
    }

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