#include "processor.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <QGuiApplication>
#include <QImage>
#include <QPixmap>
#include <QScreen>
#include <QThread>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

namespace {
bool finiteRegion(const cv::Rect2d& r) {
    return std::isfinite(r.x) && std::isfinite(r.y) &&
        std::isfinite(r.width) && std::isfinite(r.height);
}

void validateRegion(const cv::Rect2d& r, bool allowEmpty = false) {
    if (!finiteRegion(r)) throw std::invalid_argument("Region coordinates must be finite.");
    if (allowEmpty && r == cv::Rect2d{}) return;
    if (r.x < 0 || r.y < 0 || r.width <= 0 || r.height <= 0 ||
        r.x + r.width > 1.000000001 || r.y + r.height > 1.000000001)
        throw std::invalid_argument("Regions must fit within their parent using coordinates from 0 to 1.");
}

cv::Mat loadTemplate(const std::filesystem::path& path, double scale) {
    // Reading through filesystem handles Unicode Windows directory names.
    std::ifstream stream(path, std::ios::binary);
    if (!stream) throw std::runtime_error("Cannot read template: " + path.filename().string());
    const std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(stream)), {});
    cv::Mat image = cv::imdecode(bytes, cv::IMREAD_GRAYSCALE);
    if (image.empty()) throw std::runtime_error("Invalid template: " + path.filename().string());
    if (scale != 1) {
        const cv::Size size(std::max(1, static_cast<int>(std::lround(image.cols * scale))),
                            std::max(1, static_cast<int>(std::lround(image.rows * scale))));
        cv::resize(image, image, size, 0, 0, scale < 1 ? cv::INTER_AREA : cv::INTER_LINEAR);
    }
    cv::Scalar mean, deviation;
    cv::meanStdDev(image, mean, deviation);
    if (deviation[0] < 1e-6) throw std::runtime_error("Template has no visual detail: " + path.filename().string());
    return image;
}

std::vector<Rank> ranks(const std::vector<Card>& cards) {
    std::vector<Rank> result;
    result.reserve(cards.size());
    for (const Card& card : cards) result.push_back(card.getRank());
    return result;
}

std::string describe(const std::vector<Card>& cards) {
    std::ostringstream text;
    for (const auto& card : cards) text << card.getRankStr() << " of " << card.getSuitStr() << '\n';
    return text.str();
}

std::string number(double value) {
    std::ostringstream text;
    text << std::fixed << std::setprecision(2) << value;
    return text.str();
}
}

void Processor::validateSettings(const CaptureSettings& s) {
    if (s.screenIndex < 0) throw std::invalid_argument("Choose a valid monitor.");
    validateRegion(s.tableRegion);
    validateRegion(s.playerRegion);
    validateRegion(s.dealerRegion);
    validateRegion(s.blackoutRegion, true);
    if ((s.playerRegion & s.dealerRegion).area() > 1e-9)
        throw std::invalid_argument("Player and dealer regions must not overlap.");
    if (s.templateDirectory.empty()) throw std::invalid_argument("Choose a template directory.");
    if (!std::isfinite(s.templateScale) || s.templateScale < .2 || s.templateScale > 5)
        throw std::invalid_argument("Template scale must be between 0.2 and 5.");
    if (!std::isfinite(s.suitThreshold) || s.suitThreshold < .5 || s.suitThreshold > 1 ||
        !std::isfinite(s.rankThreshold) || s.rankThreshold < .5 || s.rankThreshold > 1)
        throw std::invalid_argument("Recognition thresholds must be between 0.5 and 1.");
    for (double value : {s.rankOffsetX, s.rankOffsetY, s.rankWidthPadding, s.rankHeightPadding})
        if (!std::isfinite(value) || std::abs(value) > 2000)
            throw std::invalid_argument("Rank crop offsets and padding must be finite and within 2000 pixels.");
    if (s.confirmationFrames < 1 || s.confirmationFrames > 30)
        throw std::invalid_argument("Confirmation frames must be between 1 and 30.");
}

cv::Rect Processor::pixelRegion(const cv::Rect2d& region, cv::Size size, bool allowEmpty) {
    validateRegion(region, allowEmpty);
    if (size.width <= 0 || size.height <= 0) throw std::invalid_argument("Empty capture image.");
    if (allowEmpty && region == cv::Rect2d{}) return {};
    const int x = static_cast<int>(std::floor(region.x * size.width));
    const int y = static_cast<int>(std::floor(region.y * size.height));
    const int right = std::min(size.width, static_cast<int>(std::ceil((region.x + region.width) * size.width)));
    const int bottom = std::min(size.height, static_cast<int>(std::ceil((region.y + region.height) * size.height)));
    if (right <= x || bottom <= y) throw std::invalid_argument("Region is too small for this display.");
    return {x, y, right - x, bottom - y};
}

void Processor::configure(const CaptureSettings& settings) {
    validateSettings(settings);
    std::vector<SuitTemplate> suits;
    std::array<std::vector<RankTemplate>, 2> rankImages;
    const auto directory = std::filesystem::u8path(settings.templateDirectory);
    const std::pair<const char*, Suit> suitFiles[] = {
        {"_Hearts.png", Suit::Hearts}, {"_Diamonds.png", Suit::Diamonds},
        {"_Clubs.png", Suit::Clubs}, {"_Spades.png", Suit::Spades}
    };
    for (const auto& item : suitFiles) {
        cv::Mat image = loadTemplate(directory / item.first, settings.templateScale);
        if (image.cols + settings.rankWidthPadding * settings.templateScale <= 0 ||
            image.rows + settings.rankHeightPadding * settings.templateScale <= 0)
            throw std::invalid_argument("Rank crop width and height must be positive.");
        suits.push_back({image, item.second});
    }
    const char* names[] = {"a", "2", "3", "4", "5", "6", "7", "8", "9", "10", "j", "q", "k"};
    for (std::size_t color = 0; color < rankImages.size(); ++color) {
        for (int i = 0; i < 13; ++i) {
            const std::string filename = std::string(color == 0 ? "red_" : "black_") + names[i] + ".png";
            rankImages[color].push_back({loadTemplate(directory / filename, settings.templateScale), static_cast<Rank>(i + 1)});
        }
    }
    settings_ = settings;
    suitTemplates_ = std::move(suits);
    rankTemplates_ = std::move(rankImages);
    tracker_ = CardTracker(settings.confirmationFrames);
    configured_ = true;
    startShoeCount();
    status_ = "Ready. Start capture with a fresh shoe.";
}

void Processor::setGameRules(int decks, bool standOnSoft17, bool doubleAfterSplit) {
    if (decks != counter_.deckCount()) {
        counter_ = blackjack::ShoeCounter(decks);
        startShoeCount();
    }
    rules_.standOnSoft17 = standOnSoft17;
    rules_.doubleAfterSplit = doubleAfterSplit;
}

void Processor::captureFrame() {
    uncertain_ = true;
    if (!QGuiApplication::instance() || QThread::currentThread() != QGuiApplication::instance()->thread())
        throw std::runtime_error("Screen capture must run on the GUI thread.");
    const auto screens = QGuiApplication::screens();
    if (settings_.screenIndex >= screens.size()) throw std::runtime_error("Selected monitor is unavailable; choose a monitor again.");
    const QImage image = screens[settings_.screenIndex]->grabWindow(0).toImage().convertToFormat(QImage::Format_RGB888);
    if (image.isNull()) throw std::runtime_error("Screen capture failed. Check screen-recording permissions.");
    const cv::Mat rgb(image.height(), image.width(), CV_8UC3, const_cast<uchar*>(image.constBits()),
                      static_cast<std::size_t>(image.bytesPerLine()));
    cv::Mat bgr;
    cv::cvtColor(rgb, bgr, cv::COLOR_RGB2BGR);
    processFrame(bgr);
}

Rank Processor::recognizeRank(const cv::Mat& image, Suit suit) const {
    const std::size_t color = suit == Suit::Hearts || suit == Suit::Diamonds ? 0 : 1;
    double best = settings_.rankThreshold;
    Rank rank = Rank::UNKNOWN;
    for (const auto& item : rankTemplates_[color]) {
        if (image.cols < item.image.cols || image.rows < item.image.rows) continue;
        cv::Mat result;
        cv::matchTemplate(image, item.image, result, cv::TM_CCOEFF_NORMED);
        double maximum = 0;
        cv::minMaxLoc(result, nullptr, &maximum);
        if (std::isfinite(maximum) && maximum >= best) { best = maximum; rank = item.rank; }
    }
    return rank;
}

std::vector<Processor::Detection> Processor::recognize(const cv::Mat& gray, bool& uncertain) const {
    std::vector<Detection> candidates;
    for (const auto& item : suitTemplates_) {
        if (gray.cols < item.image.cols || gray.rows < item.image.rows) continue;
        cv::Mat result;
        cv::matchTemplate(gray, item.image, result, cv::TM_CCOEFF_NORMED);
        for (int n = 0; n < 256; ++n) {
            double maximum = 0;
            cv::Point location;
            cv::minMaxLoc(result, nullptr, &maximum, nullptr, &location);
            if (!std::isfinite(maximum) || maximum < settings_.suitThreshold) break;
            candidates.push_back({Card(Rank::UNKNOWN, item.suit, location),
                                  cv::Rect(location, item.image.size()), maximum});
            const cv::Rect suppression(location.x - item.image.cols / 2,
                                       location.y - item.image.rows / 2,
                                       item.image.cols + 1, item.image.rows + 1);
            result(suppression & cv::Rect({}, result.size())).setTo(-1);
            if (n == 255) uncertain = true;
        }
    }
    std::sort(candidates.begin(), candidates.end(), [](const Detection& a, const Detection& b) {
        return a.confidence > b.confidence;
    });
    std::vector<Detection> selected, recognized;
    for (const auto& candidate : candidates) {
        const bool duplicate = std::any_of(selected.begin(), selected.end(), [&](const Detection& other) {
            const auto overlap = (candidate.suitBox & other.suitBox).area();
            return overlap > std::min(candidate.suitBox.area(), other.suitBox.area()) / 3;
        });
        if (duplicate) continue;
        selected.push_back(candidate);
        const auto& box = candidate.suitBox;
        const double scale = settings_.templateScale;
        const cv::Rect rankBox(box.x + static_cast<int>(std::lround(settings_.rankOffsetX * scale)),
                               box.y + static_cast<int>(std::lround(settings_.rankOffsetY * scale)),
                               box.width + static_cast<int>(std::lround(settings_.rankWidthPadding * scale)),
                               box.height + static_cast<int>(std::lround(settings_.rankHeightPadding * scale)));
        // Do not clip a partial rank: that can turn a cropped ten into another rank.
        if (rankBox.area() <= 0 || (rankBox & cv::Rect({}, gray.size())) != rankBox) {
            uncertain = true;
            continue;
        }
        const Rank rank = recognizeRank(gray(rankBox), candidate.card.getSuit());
        if (rank == Rank::UNKNOWN) { uncertain = true; continue; }
        recognized.push_back({Card(rank, candidate.card.getSuit(), box.tl()), box, candidate.confidence});
    }
    return recognized;
}

void Processor::processFrame(const cv::Mat& screen) {
    uncertain_ = true;
    if (!configured_) throw std::runtime_error("Apply capture settings before starting.");
    if (screen.empty() || screen.depth() != CV_8U ||
        (screen.channels() != 1 && screen.channels() != 3 && screen.channels() != 4))
        throw std::invalid_argument("Capture frame must be a nonempty 8-bit gray, BGR, or BGRA image.");
    const auto tableRegion = pixelRegion(settings_.tableRegion, screen.size());
    const auto playerRegion = pixelRegion(settings_.playerRegion, tableRegion.size());
    const auto dealerRegion = pixelRegion(settings_.dealerRegion, tableRegion.size());
    const auto blackout = pixelRegion(settings_.blackoutRegion, tableRegion.size(), true);
    cv::Mat gray;
    if (screen.channels() == 1) gray = screen(tableRegion).clone();
    else cv::cvtColor(screen(tableRegion), gray, screen.channels() == 3 ? cv::COLOR_BGR2GRAY : cv::COLOR_BGRA2GRAY);
    if (blackout.area() > 0) gray(blackout).setTo(0);
    cv::cvtColor(gray, tableImg_, cv::COLOR_GRAY2BGR);
    bool uncertain = false;
    const auto detections = recognize(gray, uncertain);
    std::vector<CardTracker::Identity> identities;
    for (const auto& item : detections) identities.push_back({item.card.getRank(), item.card.getSuit()});
    for (const auto& identity : tracker_.update(identities)) {
        const auto copies = std::count_if(tableCards_.begin(), tableCards_.end(), [&](const Card& card) {
            return card.getRank() == identity.rank && card.getSuit() == identity.suit;
        });
        if (copies < counter_.deckCount() && counter_.observe(identity.rank))
            tableCards_.emplace_back(identity.rank, identity.suit);
        else countRejected_ = true;
    }
    playersHand_.clear();
    dealersHand_.clear();
    for (const auto& item : detections) {
        const Card& card = item.card;
        const bool stable = tracker_.stable(card.getRank(), card.getSuit());
        if (!stable) uncertain = true;
        else {
            const auto center = card.getLoco() + cv::Point(item.suitBox.width / 2, item.suitBox.height / 2);
            if (playerRegion.contains(center)) playersHand_.push_back(card);
            if (dealerRegion.contains(center)) dealersHand_.push_back(card);
        }
        const auto color = stable ? cv::Scalar(40, 180, 40) : cv::Scalar(0, 190, 255);
        cv::rectangle(tableImg_, item.suitBox, color, 1);
        cv::putText(tableImg_, card.getRankStr(), item.suitBox.tl() + cv::Point(0, -3),
                    cv::FONT_HERSHEY_SIMPLEX, .4, color, 1);
    }
    const auto leftToRight = [](const Card& a, const Card& b) { return a.getLoco().x < b.getLoco().x; };
    std::sort(playersHand_.begin(), playersHand_.end(), leftToRight);
    std::sort(dealersHand_.begin(), dealersHand_.end(), leftToRight);
    // A vanished suit match is not proof that a previously confirmed card left
    // the hand. Never advise from a silently truncated hand during the round.
    const auto incomplete = [](const std::vector<Card>& hand, std::array<int, 70>& maximum) {
        std::array<int, 70> present{};
        for (const auto& card : hand)
            ++present[static_cast<std::size_t>(static_cast<int>(card.getRank()) * 5 + static_cast<int>(card.getSuit()))];
        bool missing = false;
        for (std::size_t i = 0; i < present.size(); ++i) {
            if (present[i] < maximum[i]) missing = true;
            maximum[i] = std::max(maximum[i], present[i]);
        }
        return missing;
    };
    const bool missingPlayer = incomplete(playersHand_, playerMaximum_);
    const bool missingDealer = incomplete(dealersHand_, dealerMaximum_);
    uncertain = uncertain || missingPlayer || missingDealer;
    playersImg_ = tableImg_(playerRegion).clone();
    dealersImg_ = tableImg_(dealerRegion).clone();
    uncertain_ = uncertain || countRejected_;
    if (countRejected_) status_ = "Impossible shoe count rejected. Check recognition and start a new shoe.";
    else if (uncertain) status_ = "Waiting for stable, complete card recognition.";
    else status_ = "Capturing. Advance the round only after the previous cards clear.";
}

void Processor::clearHands() {
    handOptions_ = blackjack::HandOptions{};
    playerMaximum_.fill(0);
    dealerMaximum_.fill(0);
    playersHand_.clear();
    dealersHand_.clear();
    tracker_.reset();
    playersImg_.release();
    dealersImg_.release();
    tableImg_.release();
    uncertain_ = true;
    status_ = "Next round. Previous cards must be cleared before capture resumes.";
}

void Processor::resetAdviceHand() {
    // The caller explicitly confirms a changed active player hand, for example
    // after a split. Dealer completeness and round/shoe identity history remain.
    playerMaximum_.fill(0);
    playersHand_.clear();
    uncertain_ = true;
    status_ = "Player hand baseline cleared. Waiting for the current hand.";
}

void Processor::startShoeCount() {
    clearHands();
    tableCards_.clear();
    counter_.reset();
    countRejected_ = false;
    status_ = "New shoe. Begin before any cards are dealt.";
}

std::string Processor::getPlayersCardsStr() const { return describe(playersHand_); }
std::string Processor::getDealersCardsStr() const { return describe(dealersHand_); }

std::string Processor::getActionStr() const {
    if (uncertain_) return "Waiting for stable recognition";
    if (counter_.deckCount() < 4) return "Basic-strategy advice supports 4-8 deck games; counting remains available";
    if (playersHand_.size() < 2 || dealersHand_.empty()) return "Waiting for a player hand and dealer upcard";
    if (dealersHand_.size() > 1) return "Dealer's turn";
    const auto action = blackjack::recommend(ranks(playersHand_), dealersHand_[0].getRank(), rules_, handOptions_);
    return std::string(blackjack::actionName(action)) + " (basic strategy)";
}

std::string Processor::getHandTotalDisplay(Person person) const {
    const auto& cards = person == Person::DEALER ? dealersHand_ : playersHand_;
    if (cards.empty()) return "-";
    const auto hand = blackjack::evaluateHand(ranks(cards));
    if (hand.soft) return std::to_string(hand.hardTotal) + "/" + std::to_string(hand.total);
    return std::to_string(hand.total);
}

std::string Processor::getCountData() const {
    return std::to_string(counter_.cardsSeen()) + " / " + std::to_string(counter_.deckCount() * 52) +
        " cards (" + number(counter_.penetration() * 100) + "% observed; " +
        number(counter_.decksRemaining()) + " decks remaining)";
}

std::string Processor::getHalvesCountStr() const { return number(counter_.runningCount()); }
std::string Processor::getHalvesTrueCountStr() const {
    const auto count = counter_.trueCount();
    return count ? number(*count) : "N/A (shoe exhausted)";
}
std::string Processor::getOverallCardsStr() const { return describe(tableCards_); }
