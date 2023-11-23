#pragma once

#include <array>
#include <stdexcept>
#include <vector>
#include "rank.h"
#include "suit.h"

// Count the maximum simultaneous multiplicity of each card identity in a round.
// Positions deliberately do not identify cards: animation and resizing move them.
// Identical cards that never appear together are inherently ambiguous; this policy
// conservatively undercounts them instead of repeatedly counting a moving card.
class CardTracker {
public:
    struct Identity { Rank rank; Suit suit; };

    explicit CardTracker(int confirmationFrames = 2) : confirmationFrames_(confirmationFrames) {
        if (confirmationFrames < 1 || confirmationFrames > 30)
            throw std::invalid_argument("Confirmation frames must be between 1 and 30.");
    }

    std::vector<Identity> update(const std::vector<Identity>& observations) {
        std::array<int, 70> visible{};
        for (const auto& card : observations) {
            const auto r = static_cast<int>(card.rank);
            const auto s = static_cast<int>(card.suit);
            if (r >= 1 && r <= 13 && s >= 1 && s <= 4)
                ++visible[static_cast<std::size_t>(r * 5 + s)];
        }
        std::vector<Identity> added;
        for (std::size_t i = 0; i < visible.size(); ++i) {
            if (visible[i] == candidate_[i]) ++streak_[i];
            else { candidate_[i] = visible[i]; streak_[i] = 1; }
            if (streak_[i] >= confirmationFrames_ && visible[i] > confirmed_[i]) {
                for (int n = confirmed_[i]; n < visible[i]; ++n)
                    added.push_back({static_cast<Rank>(i / 5), static_cast<Suit>(i % 5)});
                confirmed_[i] = visible[i];
            }
            if (streak_[i] > confirmationFrames_) streak_[i] = confirmationFrames_;
        }
        return added;
    }

    bool stable(Rank rank, Suit suit) const noexcept {
        const auto r = static_cast<int>(rank);
        const auto s = static_cast<int>(suit);
        if (r < 1 || r > 13 || s < 1 || s > 4) return false;
        const auto i = static_cast<std::size_t>(r * 5 + s);
        return streak_[i] >= confirmationFrames_ && candidate_[i] <= confirmed_[i];
    }

    void reset() noexcept { candidate_.fill(0); confirmed_.fill(0); streak_.fill(0); }

private:
    int confirmationFrames_;
    std::array<int, 70> candidate_{};
    std::array<int, 70> confirmed_{};
    std::array<int, 70> streak_{};
};
