#pragma once

#include <algorithm>
#include <functional>
#include <generator>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace puzzle
{

template<typename Position, typename Digit>
class Board {
public:
    virtual ~Board() = default;
    virtual std::span<const Position>& all_positions() const = 0;
    virtual std::span<const Digit>& all_digits() const = 0;
    virtual Digit blank() const = 0;
    virtual Digit at(Position position) const = 0;
    virtual void set(Position position, Digit digit) = 0;
    bool empty(Position position) const { return at(position) == blank(); }
    bool solved() const { 
        return not std::any_of(
            all_positions().begin(),
            all_positions().end(),
            [&] (Position position) { return empty(position); }
        );
    }
};


template<typename Position, typename Digit>
class Rule {
public:
    virtual ~Rule() = default;
    virtual bool check(const Board<Position, Digit>&) = 0;
    virtual void filter_candidates(const Board<Position, Digit>&, Position, std::set<Digit>&) = 0;
};


template<typename Position, typename Digit>
class Puzzle {
    using BoardType = Board<Position, Digit>;
    using RuleType = Rule<Position, Digit>;

public:
    Puzzle(std::unique_ptr<BoardType> board, std::vector<std::unique_ptr<RuleType>> rules) : 
        board_(std::move(board)), rules_(std::move(rules)) {

    }

    std::generator<const BoardType&> solve() {
        if (board_->solved()) {
            if (not satisfies_rules()) co_return;
            co_yield *board_;
        }

        std::optional<Choice> choice = first_position_with_fewest_candidates();
        if (not choice) { co_return; }
        for (Digit candidate : choice->candidates) {
            board_->set(choice->position, candidate);
            co_yield std::ranges::elements_of(solve());
            board_->set(choice->position, board_->blank());
        }
    };

private:
    struct Choice {
        Position position = nullptr;
        std::set<Digit> candidates;
    };

    std::unique_ptr<BoardType> board_;
    std::vector<std::unique_ptr<RuleType>> rules_;

    bool satisfies_rules() {
        return std::find_if(
            rules_.begin(),
            rules_.end(), 
            [&] (const std::unique_ptr<RuleType>& rule) { return not rule->check(*board_); }
        ) == rules_.end();
    };

    std::set<Digit> valid_digits(Position position) {
        const auto digits = board_->all_digits();
        std::set<Digit> valid_digits(digits.begin(), digits.end());
        std::for_each(
            rules_.begin(),
            rules_.end(),
            [&] (const std::unique_ptr<RuleType>& rule) {
                rule->filter_candidates(*board_, position, valid_digits);
            }
        );
        return valid_digits;
    }

    std::optional<Choice> first_position_with_fewest_candidates() {
        std::optional<Choice> choice = std::nullopt;
        for (Position position : board_->all_positions()) {
            if (!board_->empty(position)) { continue; }
            std::set<Digit> candidates = valid_digits(position);
            if (!choice || candidates.size() < choice->candidates.size()) {
                choice = Choice{position, std::move(candidates)};
            }
        }
        return choice;
    }
};

}
