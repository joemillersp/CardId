#include "cardTracker.h"
#include <iostream>
#include <stdexcept>

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}

int main() {
    try {
        const CardTracker::Identity ace{Rank::ACE, Suit::Spades};
        const CardTracker::Identity five{Rank::FIVE, Suit::Hearts};
        CardTracker tracker(2);
        check(tracker.update({ace}).empty(), "Single frame must not count");
        check(!tracker.stable(ace.rank, ace.suit), "Pending card must not drive advice");
        check(tracker.update({ace}).size() == 1, "Stable card should count once");
        check(tracker.stable(ace.rank, ace.suit), "Confirmed card should be stable");
        for (int i = 0; i < 10000; ++i)
            check(tracker.update({ace}).empty(), "Repeated frame must not count again");
        check(tracker.update({}).empty(), "Missing frame must not reset history");
        check(tracker.update({ace}).empty(), "Reappearing card must not recount");
        check(tracker.update({ace}).empty(), "Confirmed reappearance must not recount");
        check(tracker.update({ace, ace}).empty(), "Extra identical card needs confirmation");
        check(tracker.update({ace, ace}).size() == 1, "Second simultaneous copy counts once");
        check(tracker.update({ace}).empty(), "One disappearing copy does not alter shoe");
        check(tracker.update({ace, ace}).empty(), "Second copy reappearance does not recount");
        check(tracker.update({ace, ace}).empty(), "Maximum round multiplicity is preserved");
        check(tracker.update({ace, five}).empty(), "New rank needs confirmation");
        check(tracker.update({ace}).empty(), "One-frame false detection is discarded");
        check(tracker.update({ace, five}).empty(), "False detection streak must restart");
        auto added = tracker.update({ace, five});
        check(added.size() == 1 && added.front().rank == Rank::FIVE, "Only genuinely new identity counts");
        tracker.reset();
        check(tracker.update({ace}).empty(), "New round needs confirmation");
        check(tracker.update({ace}).size() == 1, "Same identity can count in a later round");
        tracker.reset();
        for (int i = 0; i < 4; ++i)
            check(tracker.update({{Rank::UNKNOWN, Suit::Spades}, {Rank::ACE, Suit::UNKNOWN},
                {static_cast<Rank>(99), Suit::Spades}}).empty(), "Invalid observations never count");
        bool rejected = false;
        try { CardTracker invalid(0); } catch (const std::invalid_argument&) { rejected = true; }
        check(rejected, "Invalid confirmation configuration must fail");
        CardTracker immediate(1);
        check(immediate.update({ace, five}).size() == 2, "One-frame mode must work when explicitly configured");
        std::cout << "Tracker tests passed: stable frames, repeated/missing/moving identities, duplicates, round resets, invalid ranks.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
