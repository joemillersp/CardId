#include "blackjack.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace blackjack {
namespace {
constexpr std::array<int, 14> weights{{0, -2, 1, 2, 2, 3, 2, 1, 0, -1, -2, -2, -2, -2}};
}

bool isKnownRank(Rank rank) noexcept {
    return rank >= Rank::ACE && rank <= Rank::KING;
}

int cardValue(Rank rank) {
    if (!isKnownRank(rank)) throw std::invalid_argument("Unknown card rank");
    return std::min(static_cast<int>(rank), 10);
}

int halvesWeight(Rank rank) {
    if (!isKnownRank(rank)) throw std::invalid_argument("Unknown card rank");
    return weights[static_cast<std::size_t>(rank)];
}

HandValue evaluateHand(const std::vector<Rank>& hand) {
    if (hand.size() > static_cast<std::size_t>(std::numeric_limits<int>::max() / 11))
        throw std::length_error("Hand is too large");
    HandValue value;
    bool hasAce = false;
    for (Rank rank : hand) {
        value.hardTotal += cardValue(rank);
        hasAce = hasAce || rank == Rank::ACE;
    }
    value.soft = hasAce && value.hardTotal + 10 <= 21;
    value.total = value.hardTotal + (value.soft ? 10 : 0);
    value.blackjack = hand.size() == 2 && value.total == 21;
    value.bust = value.total > 21;
    return value;
}

ShoeCounter::ShoeCounter(int decks) : decks_(decks) {
    if (decks < 1 || decks > 8) throw std::invalid_argument("Deck count must be between 1 and 8");
}

bool ShoeCounter::observe(Rank rank) noexcept {
    if (!isKnownRank(rank)) return false;
    const auto index = static_cast<std::size_t>(rank);
    if (seen_ >= decks_ * 52 || rankCounts_[index] >= decks_ * 4) return false;
    ++rankCounts_[index];
    ++seen_;
    halfUnits_ += weights[index];
    return true;
}

void ShoeCounter::reset() noexcept {
    seen_ = 0;
    halfUnits_ = 0;
    rankCounts_.fill(0);
}

int ShoeCounter::rankSeen(Rank rank) const noexcept {
    return isKnownRank(rank) ? rankCounts_[static_cast<std::size_t>(rank)] : 0;
}

std::optional<double> ShoeCounter::trueCount() const noexcept {
    if (cardsRemaining() == 0) return std::nullopt;
    return runningCount() / decksRemaining();
}

Action recommend(const std::vector<Rank>& hand, Rank dealer,
                 const Rules& rules, const HandOptions& options) {
    if (hand.size() < 2 || !isKnownRank(dealer) ||
        !std::all_of(hand.begin(), hand.end(), isKnownRank)) return Action::Invalid;
    const auto value = evaluateHand(hand);
    if (value.bust) return Action::Bust;
    if (value.total == 21) return Action::Stand;
    const int upcard = dealer == Rank::ACE ? 11 : cardValue(dealer);
    const bool pair = hand.size() == 2 && hand[0] == hand[1];
    const bool pairOfEights = pair && hand[0] == Rank::EIGHT;
    const bool hitSoft17 = !rules.standOnSoft17;
    const bool canDouble = hand.size() == 2 && options.canDouble &&
                           (!options.afterSplit || rules.doubleAfterSplit);
    const bool canSurrender = hand.size() == 2 && !options.afterSplit &&
                              options.canSurrender && rules.lateSurrender;

    if (canSurrender && !value.soft) {
        if ((value.total == 16 && !(pairOfEights && options.canSplit) && upcard >= 9) ||
            (value.total == 15 && upcard == 10) ||
            (hitSoft17 && upcard == 11 &&
             (value.total == 15 || value.total == 17 || pairOfEights)))
            return Action::Surrender;
    }

    if (pair && options.canSplit) {
        const int rank = cardValue(hand[0]);
        bool split = rank == 1 || rank == 8;
        if (rank == 2 || rank == 3)
            split = upcard >= (rules.doubleAfterSplit ? 2 : 4) && upcard <= 7;
        else if (rank == 4)
            split = rules.doubleAfterSplit && upcard >= 5 && upcard <= 6;
        else if (rank == 6)
            split = upcard >= (rules.doubleAfterSplit ? 2 : 3) && upcard <= 6;
        else if (rank == 7)
            split = upcard >= 2 && upcard <= 7;
        else if (rank == 9)
            split = (upcard >= 2 && upcard <= 6) || upcard == 8 || upcard == 9;
        if (split) return Action::Split;
    }

    if (value.soft) {
        bool doubleRecommended = false;
        if (value.total <= 14) doubleRecommended = upcard == 5 || upcard == 6;
        else if (value.total <= 16) doubleRecommended = upcard >= 4 && upcard <= 6;
        else if (value.total == 17) doubleRecommended = upcard >= 3 && upcard <= 6;
        else if (value.total == 18) doubleRecommended = upcard >= (hitSoft17 ? 2 : 3) && upcard <= 6;
        else if (value.total == 19) doubleRecommended = hitSoft17 && upcard == 6;
        // A,A with no split available is soft 12, a special fallback.
        if (value.total == 12) doubleRecommended = upcard == 6;
        if (doubleRecommended && canDouble) return Action::Double;
        if (value.total >= 19) return Action::Stand;
        if (value.total == 18 && upcard <= 8) return Action::Stand;
        return Action::Hit;
    }

    const bool doubleRecommended =
        (value.total == 9 && upcard >= 3 && upcard <= 6) ||
        (value.total == 10 && upcard <= 9) ||
        (value.total == 11 && (upcard <= 10 || hitSoft17));
    if (doubleRecommended && canDouble) return Action::Double;
    if (value.total >= 17 ||
        (value.total >= 13 && upcard <= 6) ||
        (value.total == 12 && upcard >= 4 && upcard <= 6)) return Action::Stand;
    return Action::Hit;
}

const char* actionName(Action action) noexcept {
    switch (action) {
    case Action::Hit: return "Hit";
    case Action::Stand: return "Stand";
    case Action::Double: return "Double";
    case Action::Split: return "Split";
    case Action::Surrender: return "Surrender";
    case Action::Bust: return "Bust";
    case Action::Invalid: return "Waiting for known cards";
    }
    return "Unknown action";
}

} // namespace blackjack
