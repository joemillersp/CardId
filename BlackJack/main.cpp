#include "processor.h"
#include "regionSelector.h"
#include "uiFunctions.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QSettings>
#include <QSpinBox>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>
#include <functional>
#include <stdexcept>

namespace {
QString rectText(const cv::Rect2d& r) {
    return QString("%1, %2, %3, %4").arg(r.x, 0, 'f', 4).arg(r.y, 0, 'f', 4)
        .arg(r.width, 0, 'f', 4).arg(r.height, 0, 'f', 4);
}
cv::Rect2d parseRect(const QString& text) {
    const auto parts = text.split(',');
    if (parts.size() != 4) throw std::invalid_argument("Regions need x, y, width, height fractions separated by commas.");
    double v[4];
    for (int i = 0; i < 4; ++i) {
        bool ok = false; v[i] = parts[i].trimmed().toDouble(&ok);
        if (!ok || !std::isfinite(v[i])) throw std::invalid_argument("Region values must be finite numbers.");
    }
    return {v[0], v[1], v[2], v[3]};
}
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("CardId");
    QCoreApplication::setApplicationName("CardId");
    const bool smokeTest = app.arguments().contains("--smoke-test");
    QSettings saved;
    Processor processor;
    CaptureSettings defaults;
    QWidget window;
    window.setWindowTitle("CardId - Wong Halves counter"); window.resize(1100, 850);
    auto* layout = new QVBoxLayout(&window);
    auto* tabs = new QTabWidget; layout->addWidget(tabs);
    auto* mainTab = new QWidget; auto* mainLayout = new QVBoxLayout(mainTab); tabs->addTab(mainTab, "Table");
    auto* note = new QLabel("Observe every exposed card in a continuous shoe. Reset after shuffles.\n"
        "Begin a new round only after the previous cards clear. Recognition requires matching card templates.");
    note->setWordWrap(true); mainLayout->addWidget(note);
    auto* metrics = new QFormLayout;
    auto output = [&](const QString& title) { auto* label = new QLabel("-"); label->setWordWrap(true); metrics->addRow(title, label); return label; };
    auto* count = output("Observed cards / penetration");
    auto* running = output("Wong Halves running count"); auto* trueCount = output("True count");
    auto* action = output("4-8 deck basic strategy (U.S. peek)");
    auto* player = output("Player hand"); auto* dealer = output("Dealer hand");
    mainLayout->addLayout(metrics);
    auto* handControls = new QHBoxLayout;
    auto* afterSplit = new QCheckBox("Current hand is after split");
    auto* canDouble = new QCheckBox("Doubling allowed"); canDouble->setChecked(true);
    auto* canSplit = new QCheckBox("Splitting allowed"); canSplit->setChecked(true);
    auto* adviceOff = new QCheckBox("Advice off (split aces / uncertain rules)");
    for (auto* field : {afterSplit, canDouble, canSplit, adviceOff}) handControls->addWidget(field);
    mainLayout->addLayout(handControls);
    auto* activeHand = new QPushButton("Use current active hand (keep count)");
    mainLayout->addWidget(activeHand);
    auto* status = new QLabel("Calibrate Capture settings, then apply and start."); status->setWordWrap(true); mainLayout->addWidget(status);
    auto* imageLabel = new QLabel; imageLabel->setAlignment(Qt::AlignCenter); imageLabel->setMinimumSize(320, 180);
    auto* preview = new QScrollArea; preview->setWidget(imageLabel); preview->setWidgetResizable(true); mainLayout->addWidget(preview, 1);
    auto* controls = new QHBoxLayout;
    auto* start = new QPushButton("Start capture"); auto* pause = new QPushButton("Pause");
    auto* round = new QPushButton("New round (keep count)"); auto* shoe = new QPushButton("New shoe (reset count)");
    for (auto* button : {start, pause, round, shoe}) controls->addWidget(button);
    mainLayout->addLayout(controls);

    auto* settingsTab = new QWidget; auto* settingsLayout = new QVBoxLayout(settingsTab);
    auto* scroll = new QScrollArea; scroll->setWidgetResizable(true); scroll->setWidget(settingsTab); tabs->addTab(scroll, "Capture settings");
    auto* form = new QFormLayout; settingsLayout->addLayout(form);
    // Each persistence callback runs only after the complete configuration validates.
    std::vector<std::function<void()>> persist;
    auto decimal = [&](const QString& key, const QString& title, double low, double high, double initial) {
        auto* field = new QDoubleSpinBox; field->setDecimals(2); field->setRange(low, high); field->setSingleStep(.05);
        field->setValue(saved.value(key, initial).toDouble()); form->addRow(title, field);
        persist.push_back([&, key, field] { saved.setValue(key, field->value()); }); return field;
    };
    auto integer = [&](const QString& key, const QString& title, int low, int high, int initial) {
        auto* field = new QSpinBox; field->setRange(low, high); field->setValue(saved.value(key, initial).toInt()); form->addRow(title, field);
        persist.push_back([&, key, field] { saved.setValue(key, field->value()); }); return field;
    };
    auto check = [&](const QString& key, const QString& title, bool initial) {
        auto* field = new QCheckBox(title); field->setChecked(saved.value(key, initial).toBool()); form->addRow(field);
        persist.push_back([&, key, field] { saved.setValue(key, field->isChecked()); }); return field;
    };
    auto* screens = new QComboBox;
    for (auto* screen : QGuiApplication::screens()) screens->addItem(screen->name());
    const int previousScreen = screens->findText(saved.value("capture/screenName").toString());
    screens->setCurrentIndex(previousScreen >= 0 ? previousScreen : 0); form->addRow("Monitor", screens);
    persist.push_back([&] { saved.setValue("capture/screenName", screens->currentText()); });
    auto region = [&](const QString& key, const QString& title, const cv::Rect2d& initial) {
        auto* field = new QLineEdit(saved.value(key, rectText(initial)).toString());
        auto* select = new QPushButton("Select on screenshot"); auto* row = new QHBoxLayout;
        row->addWidget(field); row->addWidget(select); form->addRow(title, row);
        persist.push_back([&, key, field] { saved.setValue(key, field->text()); }); return std::make_pair(field, select);
    };
    const auto tableRegion = region("capture/table", "Table: monitor x,y,width,height (0-1)", defaults.tableRegion);
    const auto dealerRegion = region("capture/dealer", "Dealer: table-relative", defaults.dealerRegion);
    const auto playerRegion = region("capture/player", "Player: table-relative", defaults.playerRegion);
    const auto blackoutRegion = region("capture/blackout", "Ignore: 0,0,0,0 disables", defaults.blackoutRegion);
    auto* templatePath = new QLineEdit(saved.value("capture/templates", QDir(QCoreApplication::applicationDirPath()).filePath("cards")).toString());
    auto* browse = new QPushButton("Browse"); auto* pathRow = new QHBoxLayout;
    pathRow->addWidget(templatePath); pathRow->addWidget(browse); form->addRow("Template folder", pathRow);
    persist.push_back([&] { saved.setValue("capture/templates", templatePath->text()); });
    auto* scale = decimal("capture/scale", "Template scale (card size / DPI)", .2, 5, 1);
    auto* suitThreshold = decimal("capture/suitThreshold", "Suit confidence", .5, 1, defaults.suitThreshold);
    auto* rankThreshold = decimal("capture/rankThreshold", "Rank confidence", .5, 1, defaults.rankThreshold);
    auto* offsetX = decimal("capture/offsetX", "Rank crop X offset (unscaled pixels)", -500, 500, defaults.rankOffsetX);
    auto* offsetY = decimal("capture/offsetY", "Rank crop Y offset", -500, 500, defaults.rankOffsetY);
    auto* widthPadding = decimal("capture/widthPadding", "Rank crop width added to suit width", -500, 500, defaults.rankWidthPadding);
    auto* heightPadding = decimal("capture/heightPadding", "Rank crop height added to suit height", -500, 500, defaults.rankHeightPadding);
    auto* confirmations = integer("capture/confirmations", "Consecutive frames before counting", 1, 10, 2);
    auto* interval = integer("capture/interval", "Capture interval (ms)", 100, 5000, 400);
    auto* decks = integer("game/decks", "Decks (1-3: counting only)", 1, 8, 6);
    auto* standSoft = check("game/standSoft17", "Dealer stands on soft 17", true);
    auto* das = check("game/das", "Double after split allowed", true);
    auto* penetration = integer("game/penetration", "Penetration reminder (%)", 10, 100, 75);
    auto* apply = new QPushButton("Apply settings and reset shoe"); settingsLayout->addWidget(apply);
    auto* help = new QLabel("Select the table first, then select dealer/player regions within it. Ignore excludes duplicate displays.\n"
        "Applying settings pauses capture and resets the shoe. Settings stay in your local OS preferences.\n"
        "Strategy assumes 4-8 decks, dealer peek, double on any first two cards, and no surrender.\n"
        "Split hands require manual separation. Hidden cards and unobserved burns cannot be counted.");
    help->setWordWrap(true); settingsLayout->addWidget(help); settingsLayout->addStretch();

    QTimer timer;
    bool configured = false;
    int appliedDecks = 6, appliedPenetration = 75, appliedScreenIndex = 0;
    QString appliedScreen;
    auto refresh = [&] {
        blackjack::HandOptions options;
        options.afterSplit = afterSplit->isChecked(); options.canDouble = canDouble->isChecked(); options.canSplit = canSplit->isChecked();
        processor.setHandOptions(options);
        count->setText(QString::fromStdString(processor.getCountData())); running->setText(QString::fromStdString(processor.getHalvesCountStr()));
        trueCount->setText(QString::fromStdString(processor.getHalvesTrueCountStr())); action->setText(QString::fromStdString(processor.getActionStr()));
        if (adviceOff->isChecked()) action->setText("Advice disabled for this hand");
        if (!timer.isActive()) action->setText("Capture paused");
        player->setText(QString::fromStdString(processor.getPlayersCardsStr() + " (" + processor.getHandTotalDisplay(Person::PLAYER) + ")"));
        dealer->setText(QString::fromStdString(processor.getDealersCardsStr() + " (" + processor.getHandTotalDisplay(Person::DEALER) + ")"));
        updateImageFromMat(imageLabel, processor.getsTableImg());
    };
    auto resetHandControls = [&] { afterSplit->setChecked(false); canDouble->setChecked(true); canSplit->setChecked(true); adviceOff->setChecked(false); };
    auto applySettings = [&]() -> bool {
        timer.stop();
        try {
            CaptureSettings config;
            config.screenIndex = screens->currentIndex(); config.tableRegion = parseRect(tableRegion.first->text());
            config.dealerRegion = parseRect(dealerRegion.first->text()); config.playerRegion = parseRect(playerRegion.first->text());
            config.blackoutRegion = parseRect(blackoutRegion.first->text()); config.templateDirectory = templatePath->text().toStdString();
            config.templateScale = scale->value(); config.suitThreshold = suitThreshold->value(); config.rankThreshold = rankThreshold->value();
            config.rankOffsetX = offsetX->value(); config.rankOffsetY = offsetY->value();
            config.rankWidthPadding = widthPadding->value(); config.rankHeightPadding = heightPadding->value(); config.confirmationFrames = confirmations->value();
            processor.configure(config); processor.setGameRules(decks->value(), standSoft->isChecked(), das->isChecked()); processor.startShoeCount();
            resetHandControls();
            timer.setInterval(interval->value()); configured = true; appliedDecks = decks->value(); appliedPenetration = penetration->value();
            appliedScreen = screens->currentText(); appliedScreenIndex = screens->currentIndex();
            for (const auto& save : persist) save();
            saved.sync(); refresh();
            status->setText(saved.status() == QSettings::NoError ? "Settings applied. Ready to start." : "Settings applied; could not save preferences.");
            return true;
        } catch (const std::exception& error) { configured = false; status->setText(QString::fromUtf8(error.what())); return false; }
    };
    QObject::connect(apply, &QPushButton::clicked, [&] { applySettings(); });
    QObject::connect(start, &QPushButton::clicked, [&] { if (configured || applySettings()) timer.start(); });
    QObject::connect(pause, &QPushButton::clicked, [&] { timer.stop(); refresh(); status->setText("Paused. Resume only if no cards were dealt while paused."); });
    QObject::connect(round, &QPushButton::clicked, [&] { processor.clearHands(); resetHandControls(); refresh(); status->setText("New round. Shoe count preserved."); });
    QObject::connect(shoe, &QPushButton::clicked, [&] { processor.startShoeCount(); resetHandControls(); refresh(); status->setText("New shoe. Count reset."); });
    QObject::connect(activeHand, &QPushButton::clicked, [&] { processor.resetAdviceHand(); refresh(); status->setText("Waiting for the displayed active hand. Shoe count preserved."); });
    for (auto* field : {afterSplit, canDouble, canSplit, adviceOff})
        QObject::connect(field, &QCheckBox::toggled, [&] { refresh(); });
    QObject::connect(&timer, &QTimer::timeout, [&] {
        try {
            const auto current = QGuiApplication::screens();
            // Monitor indices may change when a display is disconnected.
            if (appliedScreenIndex < 0 || appliedScreenIndex >= current.size() || current[appliedScreenIndex]->name() != appliedScreen)
                throw std::runtime_error("Monitor list changed. Restart CardId to refresh the list.");
            processor.captureFrame(); refresh();
            QString message = QString::fromStdString(processor.getStatus());
            if (processor.cardsSeen() * 100.0 / (appliedDecks * 52) >= appliedPenetration)
                message += " Penetration reminder reached; reset only after an actual shuffle.";
            status->setText(message);
        } catch (const std::exception& error) { timer.stop(); refresh(); action->setText("Capture stopped"); status->setText("Capture stopped: " + QString::fromUtf8(error.what())); }
    });
    QObject::connect(browse, &QPushButton::clicked, [&] {
        const auto path = QFileDialog::getExistingDirectory(&window, "Choose templates", templatePath->text());
        if (!path.isEmpty()) templatePath->setText(path);
    });
    auto picker = [&](const std::pair<QLineEdit*, QPushButton*>& widgets, bool tableRelative, const QString& title) {
        QObject::connect(widgets.second, &QPushButton::clicked, [&, field = widgets.first, tableRelative, title] {
            timer.stop(); refresh(); window.hide();
            // Give the desktop time to repaint without CardId covering the target.
            QTimer::singleShot(250, &window, [&, field, tableRelative, title] {
            try {
                const auto current = QGuiApplication::screens(); const int index = screens->currentIndex();
                if (index < 0 || index >= current.size() || current[index]->name() != screens->currentText())
                    throw std::runtime_error("Monitor list changed. Restart CardId.");
                QPixmap image = current[index]->grabWindow(0);
                if (image.isNull()) throw std::runtime_error("Capture unavailable. Check OS screen-recording permissions.");
                image.setDevicePixelRatio(1);
                if (tableRelative) {
                    const auto r = Processor::pixelRegion(parseRect(tableRegion.first->text()), {image.width(), image.height()});
                    image = image.copy(r.x, r.y, r.width, r.height);
                }
                window.show();
                const auto selected = selectRegion(&window, image, "Select " + title);
                if (selected) field->setText(rectText({selected->x(), selected->y(), selected->width(), selected->height()}));
                status->setText("Capture paused. Apply settings when calibration is complete.");
            } catch (const std::exception& error) { window.show(); status->setText(QString::fromUtf8(error.what())); }
            });
        });
    };
    picker(tableRegion, false, "table"); picker(dealerRegion, true, "dealer"); picker(playerRegion, true, "player"); picker(blackoutRegion, true, "ignored region");
    auto changed = [&] { timer.stop(); configured = false; refresh(); status->setText("Settings changed. Apply before capturing; this starts a fresh shoe."); };
    for (auto* field : settingsTab->findChildren<QLineEdit*>())
        QObject::connect(field, &QLineEdit::textChanged, changed);
    for (auto* field : {standSoft, das}) QObject::connect(field, &QCheckBox::toggled, changed);
    QObject::connect(screens, QOverload<int>::of(&QComboBox::currentIndexChanged), changed);
    if (smokeTest) QTimer::singleShot(0, &app, &QApplication::quit);
    window.show();
    return app.exec();
}
