#pragma once

#include "rank.h"

#include <array>
#include <optional>
#include <vector>

namespace blackjack {

bool isKnownRank(Rank rank) noexcept;
int cardValue(Rank rank);
// Integer half-units avoid floating-point accumulation: a five is +3 (= +1.5).
int halvesWeight(Rank rank);

struct HandValue {
    int total = 0;
    int hardTotal = 0;
    bool soft = false;
    bool blackjack = false;
    bool bust = false;
};

// Throws for unknown/invalid ranks. Empty hands have total zero.
HandValue evaluateHand(const std::vector<Rank>& hand);

class ShoeCounter {
public:
    explicit ShoeCounter(int decks = 6);
    // Failed observations leave every field unchanged.
    bool observe(Rank rank) noexcept;
    void reset() noexcept;
    int deckCount() const noexcept { return decks_; }
    int cardsSeen() const noexcept { return seen_; }
    int cardsRemaining() const noexcept { return decks_ * 52 - seen_; }
    int rankSeen(Rank rank) const noexcept;
    double runningCount() const noexcept { return halfUnits_ / 2.0; }
    double decksRemaining() const noexcept { return cardsRemaining() / 52.0; }
    double penetration() const noexcept { return seen_ / (decks_ * 52.0); }
    std::optional<double> trueCount() const noexcept;

private:
    int decks_;
    int seen_ = 0;
    int halfUnits_ = 0;
    std::array<int, 14> rankCounts_{};
};

struct Rules {
    bool standOnSoft17 = true;
    bool doubleAfterSplit = true;
    bool lateSurrender = false;
};

struct HandOptions {
    bool canDouble = true;
    bool canSplit = true;
    bool canSurrender = true;
    bool afterSplit = false;
};

enum class Action { Hit, Stand, Double, Split, Surrender, Bust, Invalid };

// Total-dependent 4–8 deck basic strategy for U.S. hole-card/peek games.
// Assumes doubling on any first two cards. The caller supplies split-hand
// restrictions; surrender is late (dealer blackjack has been ruled out).
// These are basic-strategy decisions, NOT count-index deviations.
Action recommend(const std::vector<Rank>& hand, Rank dealer,
                 const Rules& rules = {}, const HandOptions& options = {});
const char* actionName(Action action) noexcept;

} // namespace blackjack
