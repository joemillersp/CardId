#include "card.h"

std::string Card::getRankStr() const {
    static const char* names[] = {"Unknown", "Ace", "Two", "Three", "Four", "Five", "Six",
                                  "Seven", "Eight", "Nine", "Ten", "Jack", "Queen", "King"};
    const auto index = static_cast<unsigned>(rank_);
    return index < 14 ? names[index] : names[0];
}

std::string Card::getSuitStr() const {
    switch (suit_) {
    case Suit::Hearts: return "Hearts";
    case Suit::Diamonds: return "Diamonds";
    case Suit::Clubs: return "Clubs";
    case Suit::Spades: return "Spades";
    default: return "Unknown";
    }
}
