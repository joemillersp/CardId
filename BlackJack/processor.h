#pragma once

#include <array>
#include <string>
#include <vector>
#include <opencv2/core.hpp>
#include "blackjack.h"
#include "card.h"
#include "cardTracker.h"
#include "person.h"

struct CaptureSettings {
    int screenIndex = 0;
    // Normalized coordinates: table is screen-relative, other regions table-relative.
    cv::Rect2d tableRegion{0, 0, 1, 1};
    cv::Rect2d dealerRegion{0, 0, 1, .35};
    cv::Rect2d playerRegion{0, .45, 1, .55};
    cv::Rect2d blackoutRegion{};
    std::string templateDirectory = "cards";
    double templateScale = 1;
    double suitThreshold = .85;
    double rankThreshold = .65;
    // Unscaled template pixels, relative to the suit's top-left corner.
    double rankOffsetX = -15;
    double rankOffsetY = -30;
    double rankWidthPadding = 10;
    double rankHeightPadding = 0;
    int confirmationFrames = 2;
};

class Processor {
public:
    Processor() = default;
    void configure(const CaptureSettings& settings);
    static void validateSettings(const CaptureSettings& settings);
    static cv::Rect pixelRegion(const cv::Rect2d& region, cv::Size size, bool allowEmpty = false);
    void setGameRules(int decks, bool standOnSoft17, bool doubleAfterSplit);
    void setHandOptions(const blackjack::HandOptions& options) { handOptions_ = options; }
    void captureFrame(); // GUI-thread timer: processes exactly one frame.
    void processFrame(const cv::Mat& screen); // Deterministic fixtures use this too.
    void clearHands(); // Explicit next round after previous cards disappear.
    void resetAdviceHand(); // Switch active player hand without recounting the round.
    void startShoeCount();

    std::string getPlayersCardsStr() const;
    std::string getDealersCardsStr() const;
    const cv::Mat& getsPlayersImg() const noexcept { return playersImg_; }
    const cv::Mat& getsDealersImg() const noexcept { return dealersImg_; }
    const cv::Mat& getsTableImg() const noexcept { return tableImg_; }
    std::string getActionStr() const;
    std::string getHandTotalDisplay(Person person) const;
    std::string getCountData() const;
    double getHalvesCount() const noexcept { return counter_.runningCount(); }
    std::string getHalvesCountStr() const;
    std::string getHalvesTrueCountStr() const;
    std::string getOverallCardsStr() const;
    const std::string& getStatus() const noexcept { return status_; }
    int cardsSeen() const noexcept { return counter_.cardsSeen(); }

private:
    struct SuitTemplate { cv::Mat image; Suit suit; };
    struct RankTemplate { cv::Mat image; Rank rank; };
    struct Detection { Card card; cv::Rect suitBox; double confidence; };
    std::vector<Detection> recognize(const cv::Mat& gray, bool& uncertain) const;
    Rank recognizeRank(const cv::Mat& image, Suit suit) const;
    CaptureSettings settings_;
    std::vector<SuitTemplate> suitTemplates_;
    std::array<std::vector<RankTemplate>, 2> rankTemplates_;
    CardTracker tracker_;
    blackjack::ShoeCounter counter_;
    blackjack::Rules rules_;
    blackjack::HandOptions handOptions_;
    std::vector<Card> playersHand_, dealersHand_, tableCards_;
    std::array<int, 70> playerMaximum_{}, dealerMaximum_{};
    cv::Mat playersImg_, dealersImg_, tableImg_;
    bool configured_ = false;
    bool uncertain_ = true;
    bool countRejected_ = false;
    std::string status_ = "Choose a monitor and regions, then apply settings.";
};
