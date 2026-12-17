#include "Word_Game.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <utility>

// ==================== WordBoard ====================

WordBoard::WordBoard()
    : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary();
}

void WordBoard::load_dictionary() {
    std::ifstream file("dic.txt");
    std::string word;

    while (file >> word) {
        if (word.length() != 3) {
            continue;
        }

        for (char& letter : word) {
            letter = static_cast<char>(
                std::toupper(static_cast<unsigned char>(letter)));
        }

        dictionary.insert(word);
    }
}

bool WordBoard::is_dictionary_loaded() const {
    return !dictionary.empty();
}

std::string WordBoard::get_line(
    int row, int col, int rowStep, int colStep) const {

    std::string line;

    for (int i = 0; i < 3; ++i) {
        line += board[row + i * rowStep][col + i * colStep];
    }

    return line;
}

bool WordBoard::contains_word() const {
    // Three rows.
    for (int row = 0; row < 3; ++row) {
        if (dictionary.count(get_line(row, 0, 0, 1))) {
            return true;
        }
    }

    // Three columns.
    for (int col = 0; col < 3; ++col) {
        if (dictionary.count(get_line(0, col, 1, 0))) {
            return true;
        }
    }

    // Two diagonals.
    if (dictionary.count(get_line(0, 0, 1, 1))) {
        return true;
    }

    if (dictionary.count(get_line(0, 2, 1, -1))) {
        return true;
    }

    return false;
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();
    char letter = static_cast<char>(
        std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(row, col) || board[row][col] != BLANK ||
        !std::isalpha(static_cast<unsigned char>(letter)) ||
        n_moves >= 9) {
        return false;
    }

    // The framework alternates turns, starting with player X.
    last_player_symbol = (n_moves % 2 == 0) ? 'X' : 'O';

    board[row][col] = letter;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();

    if (!in_bounds(row, col) || board[row][col] == BLANK) {
        return false;
    }

    board[row][col] = BLANK;
    --n_moves;

    last_player_symbol = (n_moves == 0)
        ? ' '
        : ((n_moves % 2 == 0) ? 'O' : 'X');

    return true;
}

bool WordBoard::is_win(const bgf::Player<char>& player) const {
    return n_moves > 0 &&
           last_player_symbol == player.get_symbol() &&
           contains_word();
}

bool WordBoard::is_lose(const bgf::Player<char>& player) const {
    return n_moves > 0 &&
           last_player_symbol != player.get_symbol() &&
           contains_word();
}

bool WordBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && !contains_word();
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            if (board[row][col] == BLANK) {
                for (char letter = 'A'; letter <= 'Z'; ++letter) {
                    moves.emplace_back(row, col, letter);
                }
            }
        }
    }

    return moves;
}

// Counts dictionary words that still match the letters already placed
// in each row, column, and diagonal. This helps the AI choose useful letters.
int WordBoard::count_possible_words() const {
    const int lines[8][3][2] = {
        {{0,0}, {0,1}, {0,2}},
        {{1,0}, {1,1}, {1,2}},
        {{2,0}, {2,1}, {2,2}},
        {{0,0}, {1,0}, {2,0}},
        {{0,1}, {1,1}, {2,1}},
        {{0,2}, {1,2}, {2,2}},
        {{0,0}, {1,1}, {2,2}},
        {{0,2}, {1,1}, {2,0}}
    };

    int total = 0;

    for (const auto& line : lines) {
        for (const std::string& word : dictionary) {
            bool matches = true;

            for (int i = 0; i < 3; ++i) {
                char cell = board[line[i][0]][line[i][1]];

                if (cell != BLANK && cell != word[i]) {
                    matches = false;
                    break;
                }
            }

            if (matches) {
                ++total;
            }
        }
    }

    return total;
}

// ==================== WordAIPlayer ====================

WordAIPlayer::WordAIPlayer(std::string name, char playerSymbol)
    : bgf::Player<char>(std::move(name), playerSymbol, bgf::PlayerType::AI) {
}

char WordAIPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

std::optional<bgf::Move<char>> WordAIPlayer::choose_move() {
    const bgf::Board<char>* originalBoard = get_board_ptr();

    if (!originalBoard) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> simulatedBoard =
        originalBoard->clone();

    auto* wordBoard = dynamic_cast<WordBoard*>(simulatedBoard.get());

    if (!wordBoard || !wordBoard->is_dictionary_loaded()) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> moves =
        wordBoard->get_valid_moves(symbol);

    if (moves.empty()) {
        return std::nullopt;
    }

    bgf::Player<char> selfProbe("AI", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponentProbe(
        "Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    int bestScore = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> bestMove;

    for (const auto& move : moves) {
        wordBoard->update_board(move);

        int score;

        // Always take an immediate winning word.
        if (wordBoard->is_win(selfProbe)) {
            score = 100000;
        }
        else {
            // Prefer letters that keep more dictionary words possible.
            score = wordBoard->count_possible_words();

            // Check whether the opponent can win on their next move.
            bool opponentCanWin = false;
            auto opponentMoves =
                wordBoard->get_valid_moves(opponent_symbol());

            for (const auto& reply : opponentMoves) {
                wordBoard->update_board(reply);

                if (wordBoard->is_win(opponentProbe)) {
                    opponentCanWin = true;
                }

                wordBoard->undo_move(reply);

                if (opponentCanWin) {
                    break;
                }
            }

            if (opponentCanWin) {
                score -= 100000;
            }
        }

        wordBoard->undo_move(move);

        if (score > bestScore) {
            bestScore = score;
            bestMove = move;
        }
    }

    return bestMove;
}

// ==================== WordConsoleUI ====================

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(2) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
WordConsoleUI::setup_players() {
    auto createPlayer = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }

        if (type == bgf::PlayerType::AI) {
            return std::make_shared<WordAIPlayer>(name, symbol);
        }

        return std::make_shared<bgf::Player<char>>(
            name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        createPlayer("Player X", 'X'),
        createPlayer("Player O", 'O')
    };
}

std::optional<bgf::Move<char>>
WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    char letter;

    std::cout << "\n" << player.get_name()
              << " (" << player.get_symbol()
              << "), enter row, column, and letter (e.g. 1 2 A): ";

    while (!(std::cin >> row >> col >> letter) ||
           row < 0 || row > 2 || col < 0 || col > 2 ||
           !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), column (0-2), "
                     "and a letter (e.g. 1 2 A): ";
    }

    letter = static_cast<char>(
        std::toupper(static_cast<unsigned char>(letter)));

    return bgf::Move<char>(row, col, letter);
}
