#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"
#include "Memory_Game.h"
#include "Numerical_Game.h"
#include "Infinity_Game.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include <iostream>
#include <limits>

using namespace std;

// Classic X-O (3x3) - given example
void play_xo() {
    auto ui = make_shared<XOConsoleUI>();
    auto board = make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


// 5x5 Tic-Tac-Toe - the player with the most three-in-a-row sequences wins
void play_five_by_five() {
    auto ui = make_shared<FiveByFiveConsoleUI>();
    auto board = make_shared<FiveByFiveBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    cout << "\nThree-in-a-row totals:\n";
    cout << "X: " << board->get_sequence_count('X') << "\n";
    cout << "O: " << board->get_sequence_count('O') << "\n";
}


// Word Tic-Tac-Toe - form a valid three-letter dictionary word
void play_word() {
    auto ui = make_shared<WordConsoleUI>();
    auto board = make_shared<WordBoard>();

    if (!board->is_dictionary_loaded()) {
        cout << "Could not load dic.txt. Place dic.txt in the program's "
                "working directory and try again.\n";
        return;
    }

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// Memory Tic-Tac-Toe - marks are hidden while playing
void play_memory() {
    auto ui = make_shared<MemoryConsoleUI>();
    auto board = make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    // After the game ends, reveal the real board so the players can see where everything was
    cout << "Final board (revealed):";
    ui->display_board_matrix(board->get_board_matrix());
}

// Numerical Tic-Tac-Toe - first player uses odd numbers, second uses even, line sum = 15
void play_numerical() {
    auto ui = make_shared<NumericalConsoleUI>();
    auto board = make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// Infinity Tic-Tac-Toe - the oldest mark disappears when the board has 6 marks
void play_infinity() {
    auto ui = make_shared<InfinityConsoleUI>();
    auto board = make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_misere() {
    auto ui = make_shared<MisereConsoleUI>();
    auto board = make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond() {
    auto ui = make_shared<DiamondConsoleUI>();
    auto board = make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_fourbyfour() {
    auto ui = make_shared<FourByFourConsoleUI>();
    auto board = make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_pyramid() {
    auto ui = make_shared<PyramidConsoleUI>();
    auto board = make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// SUS (3x3) - score points for each S-U-S sequence formed
void play_sus() {
    auto ui = make_shared<SUSConsoleUI>();
    auto board = make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// Four-in-a-row (6x7) - drop pieces into columns and connect 4
void play_four_in_a_row() {
    auto ui = make_shared<FourInARowConsoleUI>();
    auto board = make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Classic X-O (3x3)\n"
            << "2. Memory Tic-Tac-Toe\n"
            << "3. Numerical Tic-Tac-Toe\n"
            << "4. Infinity Tic-Tac-Toe\n"
            << "5. Misere Tic-Tac-Toe\n"
            << "6. Diamond Tic-Tac-Toe\n"
            << "7. 4x4 Tic-Tac-Toe\n"
            << "8. Pyramid Tic-Tac-Toe\n"
            << "9. SUS (3x3)\n"
            << "10. Four-in-a-row (6x7)\n"
            << "11. 5x5 Tic-Tac-Toe\n"
            << "12. Word Tic-Tac-Toe\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_xo();
            break;
        case 2:
            play_memory();
            break;
        case 3:
            play_numerical();
            break;
        case 4:
            play_infinity();
            break;
        case 5:
            play_misere();
            break;
        case 6:
            play_diamond();
            break;
        case 7:
            play_fourbyfour();
            break;
        case 8:
            play_pyramid();
            break;
        case 9:
            play_sus();
            break;
        case 10:
            play_four_in_a_row();
            break;
        case 11:
            play_five_by_five();
            break;
        case 12:
            play_word();
            break;
        default:
            cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}