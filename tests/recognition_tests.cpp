#include "processor.h"
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template <class Function> void rejects(Function function, const char* message) {
    bool rejected = false;
    try { function(); } catch (const std::exception&) { rejected = true; }
    check(rejected, message);
}

struct Fixtures {
    std::filesystem::path directory;
    Fixtures() {
        directory = std::filesystem::temp_directory_path() /
            ("cardid-fixtures-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        std::filesystem::create_directories(directory);
        cv::RNG random(112358);
        const char* suits[] = {"_Hearts", "_Diamonds", "_Clubs", "_Spades"};
        const char* ranks[] = {"a", "2", "3", "4", "5", "6", "7", "8", "9", "10", "j", "q", "k"};
        const auto write = [&](const std::string& name) {
            cv::Mat pattern(12, 12, CV_8UC1);
            random.fill(pattern, cv::RNG::UNIFORM, 0, 255);
            check(cv::imwrite((directory / (name + ".png")).string(), pattern), "Fixture write failed");
        };
        for (const auto suit : suits) write(suit);
        for (const auto rank : ranks) { write(std::string("red_") + rank); write(std::string("black_") + rank); }
    }
    ~Fixtures() {
        std::error_code error;
        std::filesystem::remove_all(directory, error);
    }
    void put(cv::Mat& frame, const std::string& name, cv::Point point, double scale = 1) const {
        cv::Mat pattern = cv::imread((directory / (name + ".png")).string(), cv::IMREAD_GRAYSCALE);
        if (scale != 1) cv::resize(pattern, pattern, {}, scale, scale, scale < 1 ? cv::INTER_AREA : cv::INTER_LINEAR);
        pattern.copyTo(frame(cv::Rect(point, pattern.size())));
    }
    void card(cv::Mat& frame, cv::Point point, const char* suit = "_Spades", const char* rank = "black_a", double scale = 1) const {
        put(frame, suit, point, scale);
        put(frame, rank, point - cv::Point(0, static_cast<int>(16 * scale)), scale);
    }
};
}

int main(int argc, char** argv) {
    try {
        Fixtures fixtures;
        CaptureSettings settings;
        settings.templateDirectory = fixtures.directory.u8string();
        settings.rankOffsetX = 0;
        settings.rankOffsetY = -16;
        settings.rankWidthPadding = 0;
        settings.suitThreshold = .99;
        settings.rankThreshold = .99;
        Processor processor;
        processor.configure(settings);
        cv::Mat frame = cv::Mat::zeros(200, 300, CV_8UC1);
        fixtures.card(frame, {40, 140});
        processor.processFrame(frame);
        check(processor.cardsSeen() == 0, "Recognition needs stable frames");
        processor.processFrame(frame);
        check(processor.cardsSeen() == 1 && processor.getHalvesCount() == -1, "Recognized ace must update real counter");
        check(processor.getPlayersCardsStr().find("Ace of Spades") != std::string::npos, "Player region assignment failed");
        for (int i = 0; i < 10; ++i) processor.processFrame(frame);
        check(processor.cardsSeen() == 1, "Repeated image must not double count");
        frame.setTo(0);
        fixtures.card(frame, {110, 140});
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.cardsSeen() == 1, "Moving card must not double count");
        frame.setTo(0);
        processor.processFrame(frame);
        fixtures.card(frame, {110, 140});
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.cardsSeen() == 1, "Card returning after a missing frame must not double count");
        fixtures.card(frame, {170, 140});
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.cardsSeen() == 2, "Two simultaneous identical cards must count twice");
        fixtures.card(frame, {40, 40}, "_Hearts", "red_5");
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.cardsSeen() == 3 && processor.getHalvesCount() == -.5, "Dealer card must count once with correct weight");
        check(processor.getDealersCardsStr().find("Five of Hearts") != std::string::npos, "Dealer region assignment failed");
        const auto original = frame.clone();
        processor.processFrame(frame);
        check(cv::norm(original, frame, cv::NORM_INF) == 0, "Processing must not annotate source pixels");

        auto bad = settings;
        bad.tableRegion = {-0.1, 0, 1, 1};
        rejects([&] { processor.configure(bad); }, "Out-of-bounds ROI must be rejected");
        bad = settings;
        bad.playerRegion = bad.dealerRegion;
        rejects([&] { processor.configure(bad); }, "Overlapping hand regions must be rejected");
        bad = settings;
        bad.templateScale = std::numeric_limits<double>::quiet_NaN();
        rejects([&] { processor.configure(bad); }, "NaN scale must be rejected");
        bad = settings;
        bad.templateDirectory = (fixtures.directory / "missing").u8string();
        rejects([&] { processor.configure(bad); }, "Missing templates must be reported");
        check(processor.cardsSeen() == 3, "Failed reconfiguration must preserve existing shoe");
        processor.processFrame(frame);
        check(processor.cardsSeen() == 3, "Previous config must remain usable after failure");
        rejects([&] { processor.processFrame({}); }, "Empty image must be rejected");
        rejects([&] { processor.processFrame(cv::Mat::zeros(20, 20, CV_32F)); }, "Unsupported image depth must be rejected");

        processor.startShoeCount();
        frame.setTo(0);
        fixtures.card(frame, {40, 40}, "_Hearts", "red_5");
        fixtures.card(frame, {40, 140}, "_Spades", "black_a");
        fixtures.card(frame, {100, 140}, "_Hearts", "red_6");
        fixtures.card(frame, {160, 140}, "_Clubs", "black_10");
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.getHandTotalDisplay(Person::PLAYER) == "17", "Three-card hard seventeen fixture failed");
        check(processor.getActionStr().find("Stand") != std::string::npos, "Complete hard seventeen must stand");
        frame(cv::Rect(160, 120, 20, 40)).setTo(0);
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.getActionStr().find("Waiting") != std::string::npos,
              "A fully missing card must suppress advice from the truncated hand");
        blackjack::HandOptions splitOptions;
        splitOptions.afterSplit = true;
        splitOptions.canDouble = false;
        processor.setHandOptions(splitOptions);
        const int beforeHandSwitch = processor.cardsSeen();
        processor.resetAdviceHand();
        check(processor.cardsSeen() == beforeHandSwitch, "Switching advice hand must preserve shoe count");
        check(processor.getActionStr().find("Waiting") != std::string::npos, "Hand switch must wait for an observation");
        processor.processFrame(frame);
        check(processor.cardsSeen() == beforeHandSwitch, "Hand switch must not recount visible cards");
        check(processor.getActionStr().find("Hit") != std::string::npos,
              "New active soft seventeen must advise using preserved no-double split options");
        const auto dealerBackup = frame(cv::Rect(40, 20, 20, 40)).clone();
        frame(cv::Rect(40, 20, 20, 40)).setTo(0);
        processor.resetAdviceHand();
        processor.processFrame(frame);
        check(processor.getActionStr().find("Waiting") != std::string::npos,
              "Switching player hand must preserve dealer completeness expectations");
        dealerBackup.copyTo(frame(cv::Rect(40, 20, 20, 40)));
        fixtures.card(frame, {160, 140}, "_Clubs", "black_10");
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.getActionStr().find("Stand") != std::string::npos, "Restored full hand must recover advice");
        fixtures.card(frame, {100, 40}, "_Hearts", "red_9");
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.getActionStr() == "Dealer's turn", "Second dealer card fixture failed");
        frame(cv::Rect(100, 20, 20, 40)).setTo(0);
        processor.resetAdviceHand();
        processor.processFrame(frame);
        check(processor.getActionStr().find("Waiting") != std::string::npos,
              "A vanished dealer hole card must remain uncertain after resetting only player advice");

        processor.startShoeCount();
        frame.setTo(0);
        fixtures.put(frame, "_Spades", {1, 1});
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.cardsSeen() == 0, "Out-of-bounds rank crop must not be counted");
        check(processor.getActionStr().find("Waiting") != std::string::npos, "Partial cards must suppress advice");
        frame.setTo(0);
        fixtures.put(frame, "_Spades", {40, 140});
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.cardsSeen() == 0, "Unknown rank must not count");
        processor.processFrame(cv::Mat::zeros(5, 5, CV_8UC1));

        processor.clearHands();
        frame.setTo(0);
        fixtures.card(frame, {40, 140});
        processor.processFrame(frame);
        processor.processFrame(frame);
        processor.clearHands();
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.cardsSeen() == 2, "Explicit next round permits same identity to count again");

        processor.setGameRules(1, true, true);
        processor.processFrame(frame);
        processor.processFrame(frame);
        processor.clearHands();
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.cardsSeen() == 1, "More copies of an exact card than decks must be rejected");
        check(processor.getStatus().find("Impossible") != std::string::npos, "Impossible observation needs visible warning");

        settings.templateScale = 2;
        processor.configure(settings);
        frame.setTo(0);
        fixtures.card(frame, {40, 140}, "_Spades", "black_a", 2);
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.cardsSeen() == 1, "Scaled template and rank offsets must recognize correctly");
        settings.blackoutRegion = settings.playerRegion;
        processor.configure(settings);
        processor.processFrame(frame);
        processor.processFrame(frame);
        check(processor.cardsSeen() == 0, "Blackout region must exclude duplicate displays");
        check(Processor::pixelRegion({.25, .25, .5, .5}, {800, 600}) == cv::Rect(200, 150, 400, 300),
              "Normalized region must scale with screen resolution");
        if (argc > 1) {
            CaptureSettings bundled;
            bundled.templateDirectory = argv[1];
            processor.setGameRules(6, true, true);
            processor.configure(bundled);
            const char* suitNames[] = {"Hearts", "Diamonds", "Clubs", "Spades"};
            const char* rankNames[] = {"a", "2", "3", "4", "5", "6", "7", "8", "9", "10", "j", "q", "k"};
            for (int suit = 0; suit < 4; ++suit) {
                for (int rank = 0; rank < 13; ++rank) {
                    processor.startShoeCount();
                    cv::Mat composite(300, 400, CV_8UC1, cv::Scalar(255));
                    const auto directory = std::filesystem::u8path(bundled.templateDirectory);
                    const auto suitFile = directory / (std::string("_") + suitNames[suit] + ".png");
                    const auto rankFile = directory / (std::string(suit < 2 ? "red_" : "black_") + rankNames[rank] + ".png");
                    const auto suitImage = cv::imread(suitFile.string(), cv::IMREAD_GRAYSCALE);
                    const auto rankImage = cv::imread(rankFile.string(), cv::IMREAD_GRAYSCALE);
                    check(!suitImage.empty() && !rankImage.empty(), "Bundled fixture template must load");
                    suitImage.copyTo(composite(cv::Rect({100, 200}, suitImage.size())));
                    rankImage.copyTo(composite(cv::Rect({85, 170}, rankImage.size())));
                    if (rank % 3 == 1) cv::cvtColor(composite, composite, cv::COLOR_GRAY2BGR);
                    if (rank % 3 == 2) cv::cvtColor(composite, composite, cv::COLOR_GRAY2BGRA);
                    processor.processFrame(composite);
                    processor.processFrame(composite);
                    const Card expected(static_cast<Rank>(rank + 1), static_cast<Suit>(suit + 1));
                    const std::string identity = expected.getRankStr() + " of " + expected.getSuitStr();
                    if (processor.cardsSeen() != 1 || processor.getPlayersCardsStr().find(identity) == std::string::npos)
                        throw std::runtime_error("Bundled template recognition failed: " + identity + "; " + processor.getPlayersCardsStr());
                }
            }
            std::cout << "All 52 bundled suit/rank composites recognized with default crop and grayscale/BGR/BGRA input.\n";
        }
        std::cout << "Recognition tests passed: configured regions, cached templates, stable/moving cards, unknown ranks, count integration, bounds, scaling, blackout.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
