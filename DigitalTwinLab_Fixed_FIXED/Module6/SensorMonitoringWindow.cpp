#include "SensorMonitoringWindow.h"
#include <QDateTime>
#include <QFont>
#include <QSizePolicy>
#include <QScrollBar>

// ============================================================
//  SensorCard  implementation
// ============================================================

SensorCard::SensorCard(const SensorInfo& info, QWidget* parent)
    : QFrame(parent), id(info.id), active(info.active)
{
    setObjectName("SensorCard");
    setFrameShape(QFrame::StyledPanel);
    setMinimumWidth(260);
    setMaximumWidth(340);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(8);

    // ── Header row ──────────────────────────────────────────
    auto* header = new QHBoxLayout;

    statusDot = new QLabel("●", this);
    statusDot->setFixedWidth(16);

    nameLabel = new QLabel(info.name, this);
    QFont nf = nameLabel->font();
    nf.setBold(true);
    nf.setPointSize(10);
    nameLabel->setFont(nf);

    typeLabel = new QLabel(info.type, this);
    typeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    QFont tf = typeLabel->font();
    tf.setPointSize(8);
    typeLabel->setFont(tf);
    typeLabel->setObjectName("TypeLabel");

    header->addWidget(statusDot);
    header->addWidget(nameLabel, 1);
    header->addWidget(typeLabel);
    root->addLayout(header);

    // ── Separator ───────────────────────────────────────────
    auto* sep = new QFrame(this);
    sep->setFrameShape(QFrame::HLine);
    sep->setObjectName("Separator");
    root->addWidget(sep);

    // ── Reading grid ─────────────────────────────────────────
    auto* grid = new QGridLayout;
    grid->setColumnStretch(1, 1);
    grid->setSpacing(6);

    auto makeReadingRow = [&](const QString& icon, const QString& labelText,
                               int row) -> QLabel* {
        auto* ico = new QLabel(icon, this);
        ico->setFixedWidth(22);
        auto* lbl = new QLabel(labelText, this);
        lbl->setObjectName("ReadingLabel");
        QFont sf = lbl->font(); sf.setPointSize(8); lbl->setFont(sf);
        auto* val = new QLabel("—", this);
        val->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        QFont vf = val->font(); vf.setBold(true); val->setFont(vf);
        grid->addWidget(ico,  row, 0);
        grid->addWidget(lbl,  row, 1);
        grid->addWidget(val,  row, 2);
        return val;
    };

    tempVal     = makeReadingRow("🌡", "Temperature", 0);
    humidityVal = makeReadingRow("💧", "Humidity",    1);
    pressureVal = makeReadingRow("🔵", "Pressure",    2);

    root->addLayout(grid);

    // ── Signal bar ──────────────────────────────────────────
    auto* sigRow = new QHBoxLayout;
    auto* sigIcon = new QLabel("📶", this);
    sigIcon->setFixedWidth(22);
    signalBar = new QProgressBar(this);
    signalBar->setRange(0, 100);
    signalBar->setFixedHeight(8);
    signalBar->setTextVisible(false);
    signalLabel = new QLabel("—", this);
    signalLabel->setFixedWidth(42);
    signalLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    QFont sigf = signalLabel->font(); sigf.setPointSize(8); signalLabel->setFont(sigf);
    sigRow->addWidget(sigIcon);
    sigRow->addWidget(signalBar, 1);
    sigRow->addWidget(signalLabel);
    root->addLayout(sigRow);

    // ── Details button ───────────────────────────────────────
    detailsBtn = new QPushButton("Details", this);
    detailsBtn->setObjectName("DetailsButton");
    detailsBtn->setCursor(Qt::PointingHandCursor);
    connect(detailsBtn, &QPushButton::clicked, this,
            [this]() { emit openRequested(id); });
    root->addWidget(detailsBtn, 0, Qt::AlignRight);

    refresh(info);
}

void SensorCard::refresh(const SensorInfo& info)
{
    active = info.active;

    // Status dot colour
    statusDot->setStyleSheet(
        QString("color: %1; font-size: 14px;")
            .arg(active ? "#22c55e" : "#6b7280"));

    tempVal->setText(QString::number(info.temperature, 'f', 1) + " °C");
    humidityVal->setText(QString::number(info.humidity, 'f', 1) + " %");
    pressureVal->setText(QString::number(info.pressure, 'f', 1) + " hPa");

    int sig = static_cast<int>(info.signalStrength);
    signalBar->setValue(qBound(0, sig, 100));
    signalLabel->setText(QString::number(sig) + "%");
    applySignalColor(info.signalStrength);

    // Dim card when sensor is offline
    setStyleSheet(active ? "" : "QFrame#SensorCard { opacity: 0.6; }");
}

void SensorCard::applySignalColor(float strength)
{
    QString color;
    if (strength >= 80)      color = "#22c55e";
    else if (strength >= 50) color = "#f59e0b";
    else                     color = "#ef4444";

    signalBar->setStyleSheet(
        QString("QProgressBar::chunk { background: %1; border-radius: 4px; }").arg(color));
    signalLabel->setStyleSheet(QString("color: %1;").arg(color));
}

// ============================================================
//  SensorMonitoringWindow  implementation
// ============================================================

SensorMonitoringWindow::SensorMonitoringWindow(UIController* ctrl, QWidget* parent)
    : QWidget(parent), controller(ctrl)
{
    setupUi();
    applyStyles();
    populateCards();

    // Connect to UIController signals
    connect(controller, &UIController::sensorUpdated,
            this,       &SensorMonitoringWindow::onSensorUpdated);
    connect(controller, &UIController::simTickUpdated,
            this,       &SensorMonitoringWindow::onSimTickUpdated);
    connect(controller, &UIController::logEvent,
            this, [this](const QString& msg, const QString& level) {
                if (level == "WARN" || level == "ERROR")
                    addAlertEntry(msg, level);
            });
}

void SensorMonitoringWindow::setupUi()
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 16, 20, 16);
    root->setSpacing(12);

    // ── Page header ─────────────────────────────────────────
    auto* header = new QHBoxLayout;

    auto* titleLabel = new QLabel("Sensor Monitoring", this);
    QFont tf = titleLabel->font();
    tf.setBold(true); tf.setPointSize(14);
    titleLabel->setFont(tf);
    titleLabel->setObjectName("PageTitle");

    countBadge = new QLabel("0 sensors", this);
    countBadge->setObjectName("CountBadge");
    countBadge->setAlignment(Qt::AlignCenter);

    activeBadge = new QLabel("0 active", this);
    activeBadge->setObjectName("ActiveBadge");
    activeBadge->setAlignment(Qt::AlignCenter);

    auto* addBtn = new QPushButton("+ Add Sensor", this);
    addBtn->setObjectName("PrimaryButton");
    addBtn->setCursor(Qt::PointingHandCursor);
    connect(addBtn, &QPushButton::clicked, this, &SensorMonitoringWindow::onAddSensor);

    auto* removeBtn = new QPushButton("− Remove", this);
    removeBtn->setObjectName("DangerButton");
    removeBtn->setCursor(Qt::PointingHandCursor);
    connect(removeBtn, &QPushButton::clicked, this, &SensorMonitoringWindow::onRemoveSensor);

    header->addWidget(titleLabel);
    header->addSpacing(12);
    header->addWidget(countBadge);
    header->addWidget(activeBadge);
    header->addStretch();
    header->addWidget(addBtn);
    header->addWidget(removeBtn);
    root->addLayout(header);

    // ── Scrollable card grid ─────────────────────────────────
    scrollArea  = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    cardContainer = new QWidget;
    cardGrid      = new QGridLayout(cardContainer);
    cardGrid->setContentsMargins(0, 0, 0, 0);
    cardGrid->setSpacing(14);
    scrollArea->setWidget(cardContainer);

    root->addWidget(scrollArea, 1);

    // ── Alert / event log ────────────────────────────────────
    auto* logFrame  = new QFrame(this);
    logFrame->setObjectName("LogFrame");
    auto* logLayout = new QVBoxLayout(logFrame);
    logLayout->setContentsMargins(10, 8, 10, 8);
    logLayout->setSpacing(4);

    auto* logTitle = new QLabel("⚠  Sensor Alerts", logFrame);
    logTitle->setObjectName("LogTitle");
    QFont ltf = logTitle->font(); ltf.setBold(true); logTitle->setFont(ltf);

    alertLog = new QListWidget(logFrame);
    alertLog->setFixedHeight(110);
    alertLog->setObjectName("AlertLog");
    alertLog->setAlternatingRowColors(true);

    logLayout->addWidget(logTitle);
    logLayout->addWidget(alertLog);
    root->addWidget(logFrame);
}

void SensorMonitoringWindow::applyStyles()
{
    setStyleSheet(R"(
        QWidget { background:#f0f4f8; color:#1e293b;
                  font-family:"Segoe UI","Inter",sans-serif; font-size:13px; }
        QLabel#PageTitle  { font-size:22px; font-weight:700; color:#1e1b4b; }
        QLabel#PageSubtitle { color:#64748b; font-size:13px; }
        QLabel#CountBadge {
            background:#ede9fe; color:#7c3aed;
            border-radius:10px; padding:2px 10px; font-size:11px; font-weight:700;
        }
        QLabel#ActiveBadge {
            background:#dcfce7; color:#16a34a;
            border-radius:10px; padding:2px 10px; font-size:11px; font-weight:700;
        }
        QPushButton#PrimaryButton {
            background:#7c3aed; color:white; border:none;
            border-radius:8px; padding:6px 16px; font-weight:700;
        }
        QPushButton#PrimaryButton:hover { background:#6d28d9; }
        QPushButton#DangerButton {
            background:#fff1f2; color:#be123c;
            border:1px solid #fca5a5; border-radius:8px; padding:6px 16px; font-weight:700;
        }
        QPushButton#DangerButton:hover { background:#ffe4e6; }

        QFrame#SensorCard {
            background:#ffffff; border:1px solid #ddd6fe; border-radius:12px;
        }
        QFrame#SensorCard:hover { border-color:#a78bfa; }
        QLabel#ReadingLabel { color:#64748b; }
        QLabel#TypeLabel    { color:#94a3b8; font-size:9pt; }
        QFrame#Separator    { color:#ede9fe; }
        QPushButton#DetailsButton {
            background:#ede9fe; color:#5b21b6;
            border:1px solid #c4b5fd; border-radius:6px;
            padding:3px 10px; font-size:9pt;
        }
        QPushButton#DetailsButton:hover { background:#7c3aed; color:white; }

        QFrame#LogFrame {
            background:#faf5ff; border:1px solid #ede9fe; border-radius:10px;
        }
        QLabel#LogTitle { color:#7c3aed; font-weight:700; }
        QListWidget#AlertLog {
            background:transparent; border:none;
            color:#64748b; font-size:9pt;
        }
        QScrollArea { background:transparent; border:none; }
        QScrollBar:vertical { background:#f5f3ff; width:6px; border:none; }
        QScrollBar::handle:vertical { background:#c4b5fd; border-radius:3px; min-height:20px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
    )");
}

void SensorMonitoringWindow::populateCards()
{
    // Clear old cards
    QLayoutItem* item;
    while ((item = cardGrid->takeAt(0)) != nullptr) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
    cards.clear();

    const auto& sensors = controller->getAllSensors();
    int col = 0, row = 0;
    constexpr int COLS = 3;

    for (const auto& s : sensors) {
        auto* card = new SensorCard(s, cardContainer);
        connect(card, &SensorCard::openRequested,
                this, &SensorMonitoringWindow::onOpenSensor);
        cards.append(card);
        cardGrid->addWidget(card, row, col);
        if (++col >= COLS) { col = 0; ++row; }
    }
    // Fill remaining cells so cards don't stretch
    cardGrid->setRowStretch(row + 1, 1);
    updateBadges();
}

void SensorMonitoringWindow::onSensorUpdated(const SensorInfo& sensor)
{
    for (auto* card : cards) {
        if (card->sensorId() == sensor.id) {
            card->refresh(sensor);
            break;
        }
    }
    updateBadges();
}

void SensorMonitoringWindow::onSimTickUpdated(const SimStats& /*stats*/)
{
    updateBadges();
}

void SensorMonitoringWindow::onAddSensor()
{
    // Demo: manufacture a new sensor entry via UIController demo data.
    emit logEvent("New sensor registration requested (demo mode)", "INFO");
    addAlertEntry("New sensor request sent to controller.", "INFO");
}

void SensorMonitoringWindow::onRemoveSensor()
{
    if (cards.isEmpty()) return;
    emit logEvent("Sensor removal requested (demo mode)", "WARN");
    addAlertEntry("Sensor removal request sent.", "WARN");
}

void SensorMonitoringWindow::onOpenSensor(int sensorId)
{
    SensorInfo si = controller->getSensor(sensorId);
    addAlertEntry(
        QString("Opened details for: %1 (%2)").arg(si.name, si.type),
        "INFO");
    emit logEvent("Sensor details opened: " + si.name, "INFO");
}

void SensorMonitoringWindow::addAlertEntry(const QString& msg, const QString& level)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString prefix    = (level == "ERROR") ? "🔴 " :
                        (level == "WARN")  ? "🟡 " : "🔵 ";
    auto* item = new QListWidgetItem(prefix + "[" + timestamp + "] " + msg, alertLog);
    item->setForeground(
        (level == "ERROR") ? QColor("#ef4444") :
        (level == "WARN")  ? QColor("#f59e0b") : QColor("#94a3b8"));
    alertLog->scrollToBottom();
    if (alertLog->count() > 200) delete alertLog->takeItem(0);
}

void SensorMonitoringWindow::updateBadges()
{
    int total  = cards.size();
    int active = 0;
    for (const auto* c : cards) if (c->isActive()) ++active;

    countBadge ->setText(QString::number(total)  + " sensors");
    activeBadge->setText(QString::number(active) + " active");
}
