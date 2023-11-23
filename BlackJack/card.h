#pragma once

#include <opencv2/core.hpp>
#include <string>
#include "rank.h"
#include "suit.h"

// A recognized card is data. Template loading and matching belong to Processor.
class Card {
public:
    Card() = default;
    Card(Rank rank, Suit suit, cv::Point location = {})
        : rank_(rank), suit_(suit), location_(location) {}

    Rank getRank() const noexcept { return rank_; }
    Suit getSuit() const noexcept { return suit_; }
    cv::Point getLoco() const noexcept { return location_; }
    void setLoco(cv::Point location) noexcept { location_ = location; }
    std::string getRankStr() const;
    std::string getSuitStr() const;

private:
    Rank rank_ = Rank::UNKNOWN;
    Suit suit_ = Suit::UNKNOWN;
    cv::Point location_{};
};
