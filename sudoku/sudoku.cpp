#include "solver.hpp"

#include <array>
#include <iostream>
#include <set>
#include <utility>

using Position = std::pair<int, int>;
using Digit = int;

namespace puzzle 
{

class Sudoku9 : public Board<Position, Digit> {
public:
    Sudoku9() {
        for (auto& row : data_) {
            row.fill(blank());
        }
    }

    std::span<const Position>& all_positions() const override {
        return positions_view_;
    }

    std::span<const Digit>& all_digits() const override {
        return digits_view_;
    }

    Digit blank() const override { return -1; }

    Digit at(Position position) const override {
        return data_.at(position.first).at(position.second);
    }

    void set(Position position, Digit digit) override {
        data_.at(position.first).at(position.second) = digit;
    }

public:
    static constexpr int side = 9;
    static constexpr int block = 3;

private:
    static constexpr auto positions_ = [] {
        std::array<Position, side * side> positions{};
        for (int row = 0; row < side; ++row) {
            for (int column = 0; column < side; ++column) {
                positions[row * side + column] = {row, column};
            }
        }
        return positions;
    }();
    static constexpr std::array<Digit, side> digits_{1, 2, 3, 4, 5, 6, 7, 8, 9};

    mutable std::span<const Position> positions_view_{positions_};
    mutable std::span<const Digit> digits_view_{digits_};
    std::array<std::array<Digit, side>, side> data_;
};

class ClassicSudoku : public Rule<Position, Digit> {
    bool check(const Board<Position, Digit>& board) override {
        for (int row = 0; row < Sudoku9::side; row++) {
            std::vector<bool> seen(Sudoku9::side + 1, false);
            for (int col = 0; col < Sudoku9::side; col++) {
                Digit digit = board.at(std::make_pair(row, col));
                if (digit != board.blank()) {
                    if (seen[digit]) return false;
                    seen[digit] = true;
                }
            }
        }
        
        for (int col = 0; col < Sudoku9::side; col++) {
            std::vector<bool> seen(Sudoku9::side + 1, false);
            for (int row = 0; row < Sudoku9::side; row++) {
                Digit digit = board.at(std::make_pair(row, col));
                if (digit != board.blank()) {
                    if (seen[digit]) return false;
                    seen[digit] = true;
                }
            }
        }

        for (int qrow = 0; qrow < Sudoku9::side; qrow += Sudoku9::block) {
            for (int qcol = 0; qcol < Sudoku9::side; qcol += Sudoku9::block) {
                std::vector<bool> seen(Sudoku9::side + 1, false);
                for (int r = 0; r < Sudoku9::block; r++) {
                    for (int c = 0; c < Sudoku9::block; c++) {
                        Digit digit = board.at(std::make_pair(qrow + r, qcol + c));
                        if (digit != board.blank()) {
                            if (seen[digit]) return false;
                            seen[digit] = true;
                        }
                    }
                }
            }
        }

        return true;
    }

    void filter_candidates(const Board<Position, Digit>& board, Position position, std::set<Digit>& digits) override {
        auto [prow, pcol] = position;
        int qrow = (prow / 3) * 3, qcol = (pcol / 3) * 3;

        for (int row = 0; row < Sudoku9::side; row++) {
            Digit digit = board.at(std::make_pair(row, pcol));
            digits.erase(digit);
        }

        for (int col = 0; col < Sudoku9::side; col++) {
            Digit digit = board.at(std::make_pair(prow, col));
            digits.erase(digit);
        }

        for (int r = 0; r < Sudoku9::block; r++) {
            for (int c = 0; c < Sudoku9::block; c++) {
                Digit digit = board.at(std::make_pair(qrow + r, qcol + c));
                digits.erase(digit);
            }
        }
    }
};

}

int main() {
    puzzle::Sudoku9 board;
    for (int row = 0; row < 9; row++) {
        for (int col = 0; col < 9; col++) {
            int hint;
            std::cin >> hint;
            board.set(std::make_pair(row, col), hint);
        }
    }

    std::vector<std::unique_ptr<puzzle::Rule<Position, Digit>>> rules;
    rules.push_back(std::make_unique<puzzle::ClassicSudoku>());

    puzzle::Puzzle<Position, Digit> puzzle(
        std::make_unique<puzzle::Sudoku9>(board),
        std::move(rules)
    );

    std::size_t count = 0;
    for ([[maybe_unused]] const auto& solution : puzzle.solve()) {
        ++count;
    }
    std::cout << count << std::endl;
}
