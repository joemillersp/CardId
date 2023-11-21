#include "blackjack.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using blackjack::Action;
using Hand = std::vector<Rank>;
std::uint64_t checks = 0;

void check(bool condition, const char* description) {
    ++checks;
    if (!condition) throw std::runtime_error(description);
}

void near(double actual, double expected, const char* description) {
    check(std::isfinite(actual) && std::abs(actual - expected) < 1e-10, description);
}

template<class Exception, class Function>
void throws(Function function, const char* description) {
    try { function(); }
    catch (const Exception&) { ++checks; return; }
    throw std::runtime_error(description);
}

// Independent oracle enumerates EVERY possible 1/11 assignment for aces.
// Production instead starts all aces at 1, then promotes one when legal.
struct OracleHand { int total; bool soft; };
OracleHand oracleHand(const Hand& hand) {
    std::vector<std::pair<int, bool>> candidates{{0, false}};
    for (auto rank : hand) {
        std::vector<std::pair<int, bool>> next;
        for (auto entry : candidates) {
            int value = static_cast<int>(rank);
            if (value > 10) value = 10;
            next.emplace_back(entry.first + value, entry.second);
            if (rank == Rank::ACE) next.emplace_back(entry.first + 11, true);
        }
        candidates = std::move(next);
    }
    OracleHand result{std::numeric_limits<int>::max(), false};
    int best = -1;
    for (auto entry : candidates) {
        if (entry.first <= 21 && entry.first > best) {
            best = entry.first;
            result = {entry.first, entry.second};
        }
    }
    if (best == -1) {
        for (auto entry : candidates)
            if (entry.first < result.total) result = {entry.first, entry.second};
    }
    return result;
}

// Canonical Halves values, deliberately independent of halvesWeight().
constexpr std::array<double, 14> oracleWeights{{
    0.0, -1.0, 0.5, 1.0, 1.0, 1.5, 1.0, 0.5, 0.0, -0.5, -1.0, -1.0, -1.0, -1.0
}};

std::vector<Rank> makeShoe(int decks, std::mt19937& random) {
    std::vector<Rank> result;
    for (int deck = 0; deck < decks; ++deck)
        for (int suit = 0; suit < 4; ++suit)
            for (int rank = 1; rank <= 13; ++rank) result.push_back(static_cast<Rank>(rank));
    std::shuffle(result.begin(), result.end(), random);
    return result;
}

void handTests() {
    for (int rank = 1; rank <= 13; ++rank) {
        auto card = static_cast<Rank>(rank);
        near(blackjack::halvesWeight(card) / 2.0, oracleWeights[rank], "Halves tag mismatch");
    }
    for (Rank invalid : {Rank::UNKNOWN, static_cast<Rank>(-1), static_cast<Rank>(14)}) {
        check(!blackjack::isKnownRank(invalid), "Invalid enum was accepted");
        throws<std::invalid_argument>([&] { blackjack::evaluateHand({Rank::ACE, invalid}); }, "Invalid hand must throw");
        throws<std::invalid_argument>([&] { blackjack::halvesWeight(invalid); }, "Invalid weight must throw");
        throws<std::invalid_argument>([&] { blackjack::cardValue(invalid); }, "Invalid value must throw");
        check(blackjack::recommend({Rank::ACE, invalid}, Rank::TWO) == Action::Invalid, "Unknown player recommendation");
        check(blackjack::recommend({Rank::ACE, Rank::TEN}, invalid) == Action::Invalid, "Unknown dealer recommendation");
    }
    auto empty = blackjack::evaluateHand({});
    check(empty.total == 0 && !empty.soft && !empty.blackjack && !empty.bust, "Empty hand semantics");
    check(blackjack::recommend({}, Rank::TEN) == Action::Invalid, "Empty hand recommendation");
    check(blackjack::recommend({Rank::ACE}, Rank::TEN) == Action::Invalid, "Incomplete hand recommendation");

    // Exhaustive rank sequences up to four cards include multiple ace ordering,
    // soft-to-hard transitions, blackjack, and bust cases (30,941 hands).
    for (int length = 1; length <= 4; ++length) {
        int combinations = 1;
        for (int i = 0; i < length; ++i) combinations *= 13;
        for (int encoding = 0; encoding < combinations; ++encoding) {
            Hand hand;
            int remaining = encoding;
            for (int i = 0; i < length; ++i) {
                hand.push_back(static_cast<Rank>(remaining % 13 + 1));
                remaining /= 13;
            }
            auto expected = oracleHand(hand);
            auto actual = blackjack::evaluateHand(hand);
            check(actual.total == expected.total && actual.soft == expected.soft, "Hand oracle mismatch");
            check(actual.bust == (expected.total > 21), "Bust flag mismatch");
            check(actual.blackjack == (length == 2 && expected.total == 21), "Natural flag mismatch");
        }
    }
    check(blackjack::evaluateHand({Rank::ACE, Rank::ACE, Rank::NINE}).total == 21, "AA9 must be soft 21");
    check(blackjack::evaluateHand({Rank::ACE, Rank::ACE, Rank::TEN}).total == 12, "AAT must be hard 12");
    check(!blackjack::evaluateHand({Rank::ACE, Rank::SIX, Rank::TEN}).soft, "A6T must be hard");
}

void counterTests() {
    for (int decks : {0, -1, 9, std::numeric_limits<int>::max()})
        throws<std::invalid_argument>([&] { blackjack::ShoeCounter counter(decks); }, "Invalid deck count must throw");
    blackjack::ShoeCounter counter(1);
    check(counter.cardsSeen() == 0 && counter.cardsRemaining() == 52, "Initial shoe size");
    near(*counter.trueCount(), 0, "Initial true count");
    for (int i = 0; i < 4; ++i) check(counter.observe(Rank::FIVE), "Four fives should fit one deck");
    check(!counter.observe(Rank::FIVE), "Fifth five must be rejected");
    for (auto invalid : {Rank::UNKNOWN, static_cast<Rank>(-1), static_cast<Rank>(90)})
        check(!counter.observe(invalid), "Unknown observations must be rejected");
    check(counter.cardsSeen() == 4 && counter.rankSeen(Rank::FIVE) == 4, "Rejected observation mutated shoe");
    near(counter.runningCount(), 6, "Rejected observation mutated count");
    near(*counter.trueCount(), 6.0 * 52.0 / 48.0, "Fractional remaining deck denominator");
    counter.reset();
    check(counter.cardsSeen() == 0 && counter.rankSeen(Rank::FIVE) == 0, "Reset must clear rank inventory");
    near(counter.penetration(), 0, "Reset penetration");
    near(counter.runningCount(), 0, "Reset running count");
    near(*counter.trueCount(), 0, "Reset true count");
    check(counter.observe(Rank::FIVE), "Reset must allow previously exhausted rank");

    std::mt19937 random(0xC0FFEE);
    for (int decks : {1, 2, 6, 8}) {
        for (int trial = 0; trial < 100; ++trial) {
            blackjack::ShoeCounter shoe(decks);
            auto cards = makeShoe(decks, random);
            double expected = 0;
            int seen = 0;
            std::array<int, 14> inventory{};
            for (auto rank : cards) {
                check(shoe.observe(rank), "Valid complete shoe card rejected");
                expected += oracleWeights[static_cast<int>(rank)];
                ++seen;
                ++inventory[static_cast<int>(rank)];
                check(shoe.cardsSeen() == seen && shoe.cardsRemaining() == decks * 52 - seen, "Card conservation");
                check(shoe.rankSeen(rank) == inventory[static_cast<int>(rank)], "Rank inventory mismatch");
                near(shoe.runningCount(), expected, "Running count oracle mismatch");
                near(shoe.penetration(), seen / (52.0 * decks), "Penetration oracle mismatch");
                near(shoe.decksRemaining(), (decks * 52 - seen) / 52.0, "Deck estimate mismatch");
                if (seen < decks * 52)
                    near(*shoe.trueCount(), expected * 52.0 / (decks * 52 - seen), "True count oracle mismatch");
                else check(!shoe.trueCount(), "Exhausted shoe must have no true count");
            }
            near(shoe.runningCount(), 0, "Complete balanced shoe must return to zero");
            near(shoe.penetration(), 1, "Full shoe penetration");
            check(!shoe.observe(Rank::TWO), "Exhausted shoe accepted card");
            shoe.reset();
            check(shoe.deckCount() == decks && shoe.cardsRemaining() == decks * 52, "Reset must preserve deck count");
        }
    }
}

void strategyTests() {
    const blackjack::Rules s17{true, true, false};
    const blackjack::Rules h17{false, true, false};
    const blackjack::Rules noDas{true, false, false};
    const blackjack::Rules surrender{true, true, true};
    const blackjack::Rules h17Surrender{false, true, true};
    auto expect = [](Hand hand, Rank dealer, const blackjack::Rules& rules, Action expected,
                     blackjack::HandOptions options = {}) {
        check(blackjack::recommend(hand, dealer, rules, options) == expected, "Strategy fixture mismatch");
    };
    expect({Rank::ACE, Rank::TWO}, Rank::FIVE, s17, Action::Double);
    expect({Rank::ACE, Rank::TWO}, Rank::FOUR, s17, Action::Hit);
    expect({Rank::SIX, Rank::SIX}, Rank::TWO, noDas, Action::Hit);
    expect({Rank::SIX, Rank::SIX}, Rank::TWO, s17, Action::Split);
    expect({Rank::FOUR, Rank::FOUR}, Rank::FIVE, noDas, Action::Hit);
    expect({Rank::FOUR, Rank::FOUR}, Rank::FIVE, s17, Action::Split);
    expect({Rank::ACE, Rank::ACE}, Rank::TEN, s17, Action::Split);
    expect({Rank::ACE, Rank::ACE}, Rank::SIX, s17, Action::Double, {true, false, true, false});
    expect({Rank::ACE, Rank::ACE}, Rank::FIVE, s17, Action::Hit, {true, false, true, false});
    expect({Rank::EIGHT, Rank::EIGHT}, Rank::TEN, surrender, Action::Split);
    expect({Rank::EIGHT, Rank::EIGHT}, Rank::TEN, surrender, Action::Surrender, {true, false, true, false});
    expect({Rank::TEN, Rank::SIX}, Rank::TEN, surrender, Action::Surrender);
    expect({Rank::TEN, Rank::SIX}, Rank::TEN, s17, Action::Hit);
    expect({Rank::FIVE, Rank::SIX}, Rank::ACE, s17, Action::Hit);
    expect({Rank::FIVE, Rank::SIX}, Rank::ACE, h17, Action::Double);
    expect({Rank::ACE, Rank::SEVEN}, Rank::TWO, s17, Action::Stand);
    expect({Rank::ACE, Rank::SEVEN}, Rank::TWO, h17, Action::Double);
    expect({Rank::ACE, Rank::EIGHT}, Rank::SIX, s17, Action::Stand);
    expect({Rank::ACE, Rank::EIGHT}, Rank::SIX, h17, Action::Double);
    expect({Rank::TEN, Rank::FIVE}, Rank::ACE, h17Surrender, Action::Surrender);
    expect({Rank::TEN, Rank::SEVEN}, Rank::ACE, h17Surrender, Action::Surrender);
    expect({Rank::EIGHT, Rank::EIGHT}, Rank::ACE, h17Surrender, Action::Surrender);
    expect({Rank::TEN, Rank::FIVE}, Rank::ACE, surrender, Action::Hit);
    expect({Rank::TEN, Rank::SEVEN}, Rank::ACE, surrender, Action::Stand);
    expect({Rank::EIGHT, Rank::EIGHT}, Rank::ACE, surrender, Action::Split);
    expect({Rank::ACE, Rank::TWO, Rank::FIVE}, Rank::SIX, s17, Action::Stand);
    expect({Rank::TWO, Rank::THREE, Rank::SIX}, Rank::SIX, s17, Action::Hit);
    expect({Rank::ACE, Rank::SIX}, Rank::SIX, s17, Action::Hit, {false, true, true, false});
    expect({Rank::ACE, Rank::SEVEN}, Rank::SIX, s17, Action::Stand, {false, true, true, false});
    expect({Rank::FIVE, Rank::SIX}, Rank::SIX, noDas, Action::Hit, {true, true, true, true});
    expect({Rank::TEN, Rank::SIX}, Rank::TEN, surrender, Action::Hit, {true, true, true, true});
    expect({Rank::TEN, Rank::TEN, Rank::TWO}, Rank::TWO, s17, Action::Bust);

    // Reference fixtures transcribed as actions from the 4–8-deck strategy:
    // https://wizardofodds.com/games/blackjack/strategy/4-decks/
    // Dealer columns are 2,3,4,5,6,7,8,9,T,A. This table representation is
    // intentionally different from the production total/range decisions.
    const std::array<std::string, 18> hardRows{{
        "HHHHHHHHHH", "HHHHHHHHHH", "HHHHHHHHHH", "HHHHHHHHHH", "HHHHHHHHHH",
        "HDDDDHHHHH", "DDDDDDDDHH", "DDDDDDDDDH", "HHSSSHHHHH", "SSSSSHHHHH",
        "SSSSSHHHHH", "SSSSSHHHHH", "SSSSSHHHHH", "SSSSSSSSSS", "SSSSSSSSSS",
        "SSSSSSSSSS", "SSSSSSSSSS", "SSSSSSSSSS"
    }};
    const std::array<std::string, 8> softRows{{
        "HHHDDHHHHH", "HHHDDHHHHH", "HHDDDHHHHH", "HHDDDHHHHH",
        "HDDDDHHHHH", "SDDDDSSHHH", "SSSSSSSSSS", "SSSSSSSSSS"
    }};
    const std::array<std::string, 10> pairDasRows{{
        "PPPPPPPPPP", "PPPPPPHHHH", "PPPPPPHHHH", "HHHPPHHHHH", "DDDDDDDDHH",
        "PPPPPHHHHH", "PPPPPPHHHH", "PPPPPPPPPP", "PPPPPSPPSS", "SSSSSSSSSS"
    }};
    const std::array<Rank, 10> upcards{{Rank::TWO, Rank::THREE, Rank::FOUR, Rank::FIVE,
        Rank::SIX, Rank::SEVEN, Rank::EIGHT, Rank::NINE, Rank::TEN, Rank::ACE}};
    auto decode = [](char code) {
        if (code == 'S') return Action::Stand;
        if (code == 'D') return Action::Double;
        if (code == 'P') return Action::Split;
        return Action::Hit;
    };
    for (bool hitSoft17 : {false, true}) {
        blackjack::Rules rules{!hitSoft17, true, false};
        for (int total = 4; total <= 21; ++total) {
            Hand hand;
            if (total <= 11) hand = {Rank::TWO, static_cast<Rank>(total - 2)};
            else if (total <= 20) hand = {Rank::TEN, static_cast<Rank>(total - 10)};
            else hand = {Rank::TEN, Rank::NINE, Rank::TWO};
            for (std::size_t col = 0; col < upcards.size(); ++col) {
                auto expected = decode(hardRows[total - 4][col]);
                if (hitSoft17 && total == 11 && col == 9) expected = Action::Double;
                expect(hand, upcards[col], rules, expected, {true, false, false, false});
            }
        }
        for (int total = 13; total <= 20; ++total) {
            for (std::size_t col = 0; col < upcards.size(); ++col) {
                auto expected = decode(softRows[total - 13][col]);
                if (hitSoft17 && ((total == 18 && col == 0) || (total == 19 && col == 4))) expected = Action::Double;
                expect({Rank::ACE, static_cast<Rank>(total - 11)}, upcards[col], rules, expected);
            }
        }
        for (bool das : {false, true}) {
            rules.doubleAfterSplit = das;
            for (int pair = 1; pair <= 10; ++pair) {
                for (std::size_t col = 0; col < upcards.size(); ++col) {
                    auto expected = decode(pairDasRows[pair - 1][col]);
                    if (!das && (((pair == 2 || pair == 3) && col <= 1) || pair == 4 || (pair == 6 && col == 0)))
                        expected = Action::Hit;
                    expect({static_cast<Rank>(pair), static_cast<Rank>(pair)}, upcards[col], rules, expected);
                }
            }
        }
    }

    // All two-card hands/dealer cards, both S17/H17 and DAS/surrender settings:
    // the interface must never recommend a forbidden action.
    for (int bits = 0; bits < 8; ++bits) {
        blackjack::Rules rules{(bits & 1) != 0, (bits & 2) != 0, (bits & 4) != 0};
        for (int first = 1; first <= 13; ++first)
            for (int second = 1; second <= 13; ++second)
                for (int dealer = 1; dealer <= 13; ++dealer) {
                    Hand hand{static_cast<Rank>(first), static_cast<Rank>(second)};
                    auto upcard = static_cast<Rank>(dealer);
                    auto action = blackjack::recommend(hand, upcard, rules);
                    check(action != Action::Invalid && action != Action::Bust, "Valid initial hand must be actionable");
                    check(action != Action::Split || first == second, "Split of unequal ranks");
                    check(action != Action::Surrender || rules.lateSurrender, "Surrender unavailable");
                    action = blackjack::recommend(hand, upcard, rules, {false, false, false, true});
                    check(action == Action::Hit || action == Action::Stand, "Forbidden action offered");
                    hand.push_back(Rank::TWO);
                    action = blackjack::recommend(hand, upcard, rules);
                    check(action == Action::Hit || action == Action::Stand || action == Action::Bust,
                          "Double/split/surrender offered after hit");
                }
    }
}

struct SimulationStats {
    std::uint64_t rounds = 0, cards = 0, naturals = 0, outcomes = 0;
    std::uint64_t wins = 0, losses = 0, pushes = 0, splits = 0, doubles = 0, surrenders = 0;
    int interrupted = 0;
};

struct Exhausted {};

SimulationStats simulate(int decks, double cut, bool standOnSoft17, std::uint32_t seed) {
    std::mt19937 random(seed);
    auto cards = makeShoe(decks, random);
    blackjack::ShoeCounter counter(decks);
    blackjack::Rules rules{standOnSoft17, true, true};
    SimulationStats stats;
    std::size_t cursor = 0;
    double oracleCount = 0;
    int exposed = 0;
    std::optional<Rank> hidden;
    auto expose = [&](Rank rank) {
        check(counter.observe(rank), "Simulation exceeded physical rank inventory");
        ++exposed;
        oracleCount += oracleWeights[static_cast<int>(rank)];
        check(counter.cardsSeen() == exposed, "Simulation exposure count mismatch");
        near(counter.runningCount(), oracleCount, "Simulation running count mismatch");
        near(counter.penetration(), exposed / static_cast<double>(cards.size()), "Simulation penetration mismatch");
        if (counter.cardsRemaining() > 0)
            near(*counter.trueCount(), oracleCount * 52.0 / (cards.size() - exposed), "Simulation true count mismatch");
        else check(!counter.trueCount(), "Simulation exhausted true count must be unavailable");
    };
    auto draw = [&](bool visible = true) {
        if (cursor == cards.size()) throw Exhausted{};
        auto rank = cards[cursor++];
        if (visible) expose(rank);
        return rank;
    };
    auto reveal = [&] {
        if (hidden) { expose(*hidden); hidden.reset(); }
    };

    std::size_t lastRoundStart = 0;
    while (cursor / static_cast<double>(cards.size()) < cut && cards.size() - cursor >= 4) {
        lastRoundStart = cursor;
        try {
            Hand player{draw()};
            Hand dealer{draw()};
            player.push_back(draw());
            hidden = draw(false);
            dealer.push_back(*hidden);
            check(counter.cardsSeen() == static_cast<int>(cursor) - 1, "Hole card counted before reveal");
            const bool playerNatural = oracleHand(player).total == 21;
            const bool dealerNatural = oracleHand(dealer).total == 21;
            struct PlayingHand { Hand cards; bool split = false; bool surrendered = false; bool splitAces = false; };
            std::vector<PlayingHand> hands{{player}};
            if (!dealerNatural && !playerNatural) {
                for (std::size_t i = 0; i < hands.size(); ++i) {
                    while (true) {
                        auto& current = hands[i];
                        if (current.cards.size() == 1) current.cards.push_back(draw());
                        if (current.splitAces) break; // One card to split aces; no resplits.
                        auto value = oracleHand(current.cards);
                        auto production = blackjack::evaluateHand(current.cards);
                        check(value.total == production.total && value.soft == production.soft, "Simulation hand oracle mismatch");
                        auto action = blackjack::recommend(current.cards, dealer[0], rules,
                            {true, hands.size() < 4, !current.split, current.split});
                        if (action == Action::Hit) current.cards.push_back(draw());
                        else if (action == Action::Double) {
                            ++stats.doubles;
                            current.cards.push_back(draw());
                            break;
                        } else if (action == Action::Split) {
                            ++stats.splits;
                            const Rank rank = current.cards[0];
                            current.cards.resize(1);
                            current.split = true;
                            current.splitAces = rank == Rank::ACE;
                            hands.push_back({{rank}, true, false, rank == Rank::ACE});
                        } else if (action == Action::Surrender) {
                            ++stats.surrenders;
                            current.surrendered = true;
                            break;
                        } else {
                            check(action == Action::Stand || action == Action::Bust, "Simulation returned invalid action");
                            break;
                        }
                    }
                }
            }
            reveal();
            const bool liveHand = std::any_of(hands.begin(), hands.end(), [](const auto& hand) {
                return !hand.surrendered && oracleHand(hand.cards).total <= 21;
            });
            if (!playerNatural && !dealerNatural && liveHand) {
                while (true) {
                    auto value = oracleHand(dealer);
                    if (value.total > 17 || (value.total == 17 && (!value.soft || standOnSoft17))) break;
                    dealer.push_back(draw());
                }
            }
            const auto dealerValue = oracleHand(dealer);
            for (const auto& hand : hands) {
                const int total = oracleHand(hand.cards).total;
                ++stats.outcomes;
                if (hand.surrendered || total > 21 || (dealerNatural && !playerNatural)) ++stats.losses;
                else if ((playerNatural && !dealerNatural) || dealerValue.total > 21 || total > dealerValue.total) ++stats.wins;
                else if (total == dealerValue.total) ++stats.pushes;
                else ++stats.losses;
            }
            ++stats.rounds;
            stats.naturals += playerNatural ? 1 : 0;
            stats.cards += cursor - lastRoundStart;
            check(counter.cardsSeen() == static_cast<int>(cursor), "Every dealt card must be exposed by round end");
        } catch (const Exhausted&) {
            // Very deep single-deck games can run out mid-round. Abort the
            // round, reveal its existing hole card, and require a new shoe.
            reveal();
            ++stats.interrupted;
            check(counter.cardsRemaining() == 0, "Interrupted shoe still has cards");
            near(counter.runningCount(), 0, "Exhausted simulation shoe must balance");
            break;
        }
    }
    check(counter.cardsSeen() <= decks * 52, "Impossible observed card amount");
    check(counter.penetration() >= 0 && counter.penetration() <= 1, "Impossible penetration");
    check(lastRoundStart / static_cast<double>(cards.size()) < cut, "New round began after cut card");
    check(cursor / static_cast<double>(cards.size()) >= cut || cards.size() - cursor < 4,
          "Simulation stopped before cut without exhausting deal capacity");
    return stats;
}

void simulationTests() {
    SimulationStats total;
    for (int decks : {1, 2, 6, 8}) {
        for (int percentage : {50, 75, 90}) {
            SimulationStats scenario;
            for (int soft17 = 0; soft17 < 2; ++soft17) {
                for (int trial = 0; trial < 100; ++trial) {
                    auto stats = simulate(decks, percentage / 100.0, soft17 != 0,
                        static_cast<std::uint32_t>(decks * 100000 + percentage * 1000 + soft17 * 100 + trial));
                    scenario.rounds += stats.rounds;
                    scenario.cards += stats.cards;
                    scenario.naturals += stats.naturals;
                    scenario.interrupted += stats.interrupted;
                    total.outcomes += stats.outcomes;
                    total.wins += stats.wins; total.losses += stats.losses; total.pushes += stats.pushes;
                    total.splits += stats.splits; total.doubles += stats.doubles; total.surrenders += stats.surrenders;
                }
            }
            check(scenario.rounds > 0, "Simulation dealt no rounds");
            const double cardsPerRound = static_cast<double>(scenario.cards) / scenario.rounds;
            check(cardsPerRound >= 4 && cardsPerRound < 8, "Implausible average card consumption");
            std::cout << "  " << decks << " decks, " << percentage << "% cut: " << scenario.rounds
                      << " completed rounds, " << std::fixed << std::setprecision(2) << cardsPerRound
                      << " cards/round, " << scenario.interrupted << " exhausted rounds aborted\n";
            total.rounds += scenario.rounds;
            total.cards += scenario.cards;
            total.naturals += scenario.naturals;
            total.interrupted += scenario.interrupted;
        }
    }
    const double naturalRate = static_cast<double>(total.naturals) / total.rounds;
    check(naturalRate > 0.035 && naturalRate < 0.06, "Implausible natural blackjack frequency");
    check(total.outcomes == total.wins + total.losses + total.pushes, "Outcome accounting mismatch");
    check(total.splits > 0 && total.doubles > 0 && total.surrenders > 0, "Simulation missed key game actions");
    std::cout << "  Total: 2,400 simulated shoes; " << total.rounds << " completed rounds; "
              << total.cards << " cards in completed rounds; " << naturalRate * 100
              << "% initial player blackjacks; " << total.interrupted << " exhausted rounds aborted\n";
    std::cout << "  Actions: " << total.splits << " splits, " << total.doubles << " doubles, "
              << total.surrenders << " surrenders\n";
}
} // namespace

int main() {
    try {
        handTests();
        counterTests();
        strategyTests();
        simulationTests();
        std::cout << "PASS: " << checks << " checks (hand oracle, 400 complete shoes, strategy, blackjack simulations)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
