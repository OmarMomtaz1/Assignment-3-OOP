#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

// Stores letters and checks words using dic.txt.
class WordBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    std::unordered_set<std::string> dictionary;
    char last_player_symbol = ' ';

    void load_dictionary();
    bool contains_word() const;
    std::string get_line(int row, int col, int rowStep, int colStep) const;

public:
    WordBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char playerSymbol) const override;

    bool is_dictionary_loaded() const;
    int count_possible_words() const;
};

// Chooses a letter and an empty cell using dictionary-based evaluation.
class WordAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;

public:
    WordAIPlayer(std::string name, char playerSymbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

// Console interface for Word Tic-Tac-Toe.
class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player) override;
};
