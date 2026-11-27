#include "game.hpp"
#include <iostream>
#include <string>

void draw(const trolley::Snapshot& s) {
    std::cout << "\n--- TROLLEY TROUBLES (prototype) ---\n";
    for (int lane = 0; lane < 3; ++lane) {
        std::cout << (lane == 0 ? "TOP    " : lane == 1 ? "MIDDLE " : "BOTTOM ");
        std::cout << (s.selected_track == lane ? "[TROLLEY]" : "[       ]");
        std::cout << " -------- " << (s.blocked_track == lane ? "[BLOCKED]" : "[ CLEAR ]") << '\n';
    }
    std::cout << "Score: " << s.score << " | Misses: " << s.misses
              << "/3 | Junction in: " << s.ticks_until_junction << " ticks\n";
    if (s.phase == trolley::Phase::GameOver) std::cout << "GAME OVER (r to reset)\n";
    else if (s.ticks_until_junction <= 2) std::cout << "WARNING: switch away from blocked track!\n";
    std::cout << "Commands: a=up, d=down, t=tick, r=reset, q=quit\n";
}
int main() {
    trolley::Game game;
    std::string command;
    while (true) {
        draw(game.snapshot());
        std::cout << "> ";
        if (!std::getline(std::cin, command) || command == "q") break;
        if (command == "a") game.move_left();
        else if (command == "d") game.move_right();
        else if (command == "t" || command.empty()) game.tick();
        else if (command == "r") game.reset();
    }
}
