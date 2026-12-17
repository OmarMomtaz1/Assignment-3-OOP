#include "FiveByFive_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

// ==================== FiveByFiveBoard ====================

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    char symbol = move.get_symbol();
    if (symbol != 'X' && symbol != 'O') {
        return false;
    }

    board[x][y] = symbol;
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// Counts every consecutive group of exactly 3 cells in a straight line.
// Overlapping groups are counted separately.
int FiveByFiveBoard::count_sequences(char symbol) const {
    int count = 0;

    const int directions[4][2] = {
        {0, 1},   // horizontal
        {1, 0},   // vertical
        {1, 1},   // diagonal down-right
        {1, -1}   // diagonal down-left
    };

    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 5; ++col) {
            for (const auto& direction : directions) {
                int endRow = row + 2 * direction[0];
                int endCol = col + 2 * direction[1];

                if (endRow < 0 || endRow >= 5 ||
                    endCol < 0 || endCol >= 5) {
                    continue;
                }

                if (board[row][col] == symbol &&
                    board[row + direction[0]][col + direction[1]] == symbol &&
                    board[endRow][endCol] == symbol) {
                    ++count;
                }
            }
        }
    }

    return count;
}

int FiveByFiveBoard::get_sequence_count(char symbol) const {
    return count_sequences(symbol);
}

// The game is decided only after all 24 moves have been played.
bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves != 24) {
        return false;
    }

    char symbol = player.get_symbol();
    char opponent = (symbol == 'X') ? 'O' : 'X';

    return count_sequences(symbol) > count_sequences(opponent);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves != 24) {
        return false;
    }

    char symbol = player.get_symbol();
    char opponent = (symbol == 'X') ? 'O' : 'X';

    return count_sequences(symbol) < count_sequences(opponent);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves != 24) {
        return false;
    }

    char symbol = player.get_symbol();
    char opponent = (symbol == 'X') ? 'O' : 'X';

    return count_sequences(symbol) == count_sequences(opponent);
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            if (board[row][col] == BLANK) {
                moves.emplace_back(row, col, symbol);
            }
        }
    }

    return moves;
}

// ==================== FiveByFiveAI ====================

FiveByFiveAI::FiveByFiveAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FiveByFiveAI::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

// A completed three-in-a-row is valuable. Two matching marks in a
// possible sequence are also valuable, while the opponent's chances
// reduce the score.
int FiveByFiveAI::evaluate(const bgf::Board<char>& currentBoard) const {
    const auto& cells = currentBoard.get_board_matrix();
    int score = 0;

    const int directions[4][2] = {
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    };

    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 5; ++col) {
            for (const auto& direction : directions) {
                int endRow = row + 2 * direction[0];
                int endCol = col + 2 * direction[1];

                if (endRow < 0 || endRow >= 5 ||
                    endCol < 0 || endCol >= 5) {
                    continue;
                }

                int mine = 0;
                int theirs = 0;

                for (int step = 0; step < 3; ++step) {
                    char cell = cells[row + step * direction[0]]
                                    [col + step * direction[1]];

                    if (cell == symbol) {
                        ++mine;
                    }
                    else if (cell == opponent_symbol()) {
                        ++theirs;
                    }
                }

                if (mine > 0 && theirs > 0) {
                    continue;
                }

                if (mine == 3) score += 100;
                else if (mine == 2) score += 8;
                else if (mine == 1) score += 2;

                if (theirs == 3) score -= 100;
                else if (theirs == 2) score -= 8;
                else if (theirs == 1) score -= 2;
            }
        }
    }

    return score;
}

// Two plies are searched: the AI's move and the opponent's reply.
// Alpha-beta pruning avoids checking branches that cannot improve
// the result.
int FiveByFiveAI::minimax(bgf::Board<char>& currentBoard, int depth,
                          bool maximizing, int alpha, int beta) const {
    if (depth == 0 || currentBoard.get_n_moves() == 24) {
        return evaluate(currentBoard);
    }

    char moveSymbol = maximizing ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves =
        currentBoard.get_valid_moves(moveSymbol);

    if (maximizing) {
        int bestScore = std::numeric_limits<int>::min();

        for (const auto& move : moves) {
            currentBoard.update_board(move);
            int score = minimax(currentBoard, depth - 1, false, alpha, beta);
            currentBoard.undo_move(move);

            bestScore = std::max(bestScore, score);
            alpha = std::max(alpha, bestScore);

            if (beta <= alpha) {
                break;
            }
        }

        return bestScore;
    }

    int bestScore = std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        currentBoard.update_board(move);
        int score = minimax(currentBoard, depth - 1, true, alpha, beta);
        currentBoard.undo_move(move);

        bestScore = std::min(bestScore, score);
        beta = std::min(beta, bestScore);

        if (beta <= alpha) {
            break;
        }
    }

    return bestScore;
}

std::optional<bgf::Move<char>> FiveByFiveAI::choose_move() {
    const bgf::Board<char>* originalBoard = get_board_ptr();
    if (!originalBoard) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> simulatedBoard = originalBoard->clone();
    if (!simulatedBoard) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> moves = simulatedBoard->get_valid_moves(symbol);
    if (moves.empty()) {
        return std::nullopt;
    }

    int bestScore = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> bestMove;

    for (const auto& move : moves) {
        simulatedBoard->update_board(move);

        // The opponent gets one reply after the AI's move.
        int score = minimax(*simulatedBoard, 1, false,
                            std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max());

        simulatedBoard->undo_move(move);

        if (score > bestScore) {
            bestScore = score;
            bestMove = move;
        }
    }

    return bestMove;
}

// ==================== FiveByFiveConsoleUI ====================

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(2) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
FiveByFiveConsoleUI::setup_players() {
    auto createPlayer = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }

        if (type == bgf::PlayerType::AI) {
            return std::make_shared<FiveByFiveAI>(name, symbol);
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
FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 4): ";

    while (!(std::cin >> row >> col) ||
           row < 0 || row > 4 || col < 0 || col > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(row, col, player.get_symbol());
}
