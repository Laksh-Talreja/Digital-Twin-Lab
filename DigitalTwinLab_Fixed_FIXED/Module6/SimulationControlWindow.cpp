#include "SimulationControlWindow.h"
#include <QDateTime>

// ============================================================
//  Constructor
// ============================================================
SimulationControlWindow::SimulationControlWindow(UIController* ctrl, QWidget* parent)
    : QWidget(parent), controller(ctrl)
{
    setupUi();
    applyStyles();
    updateButtonStates();

    // Subscribe to controller signals.
    connect(controller, &UIController::simTickUpdated,
            this, &SimulationControlWindow::onSimTickUpdated);
    connect(controller, &UIController::logEvent,
            this, &SimulationControlWindow::onLogEvent);
    connect(controller, &UIController::simulationStateChanged,
            this, &SimulationControlWindow::onSimStateChanged);
}

// ============================================================
//  UI Construction
// ============================================================
void SimulationControlWindow::setupUi() {
    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(32, 28, 32, 28);
    root->setSpacing(24);

    // ── Page header ───────────────────────────────────────────
    QHBoxLayout* header = new QHBoxLayout();
    QVBoxLayout* titleCol = new QVBoxLayout();
    QLabel* title = new QLabel("Simulation Control", this);
    title->setObjectName("pageTitle");
    QLabel* sub = new QLabel("Start, pause, and configure the simulation engine", this);
    sub->setObjectName("pageSubtitle");
    titleCol->addWidget(title);
    titleCol->addWidget(sub);
    titleCol->setSpacing(2);

    // Big status pill in the top-right corner.
    simStatusLabel = new QLabel("● PAUSED", this);
    simStatusLabel->setObjectName("simStatusPaused");
    simStatusLabel->setFixedHeight(36);
    simStatusLabel->setMinimumWidth(100);
    simStatusLabel->setAlignment(Qt::AlignCenter);

    header->addLayout(titleCol);
    header->addStretch();
    header->addWidget(simStatusLabel);
    root->addLayout(header);

    // ── Stat cards row ────────────────────────────────────────
    QWidget* statsRow = new QWidget(this);
    statsRow->setObjectName("statsRow");
    QHBoxLayout* statsLay = new QHBoxLayout(statsRow);
    statsLay->setContentsMargins(0, 0, 0, 0);
    statsLay->setSpacing(12);

    // Helper lambda: creates a small stat card.
    auto makeStatCard = [&](const QString& label, QLabel*& valPtr,
                            const QString& color) {
        QWidget* card = new QWidget(statsRow);
        card->setObjectName("miniCard");
        QVBoxLayout* cl = new QVBoxLayout(card);
        cl->setContentsMargins(14, 10, 14, 10);
        cl->setSpacing(4);

        // Coloured accent bar at the top.
        QFrame* bar = new QFrame(card);
        bar->setFixedHeight(3);
        bar->setStyleSheet(QString("background:%1; border-radius:2px;").arg(color));
        cl->addWidget(bar);

        QLabel* lbl = new QLabel(label, card);
        lbl->setObjectName("cardTitle");
        valPtr = new QLabel("--", card);
        valPtr->setObjectName("cardValue");
        cl->addWidget(lbl);
        cl->addWidget(valPtr);
        statsLay->addWidget(card, 1);
    };

    makeStatCard("Active Devices",  valActiveDevices, "#3fb950");
    makeStatCard("Active Sensors",  valActiveSensors, "#388bfd");
    makeStatCard("Avg Battery (%)", valAvgBattery,    "#d29922");
    makeStatCard("Alerts",          valAlerts,         "#f85149");
    makeStatCard("Signal (%)",      valSignal,         "#bc8cff");

    root->addWidget(statsRow);

    // ── Control panel ─────────────────────────────────────────
    QWidget* ctrlPanel = new QWidget(this);
    ctrlPanel->setObjectName("panel");
    QVBoxLayout* ctrlLay = new QVBoxLayout(ctrlPanel);
    ctrlLay->setContentsMargins(0, 0, 0, 0);
    ctrlLay->setSpacing(0);

    QWidget* ctrlHeader = new QWidget(ctrlPanel);
    ctrlHeader->setObjectName("panelHeader");
    ctrlHeader->setFixedHeight(48);
    QHBoxLayout* chLay = new QHBoxLayout(ctrlHeader);
    chLay->setContentsMargins(20, 0, 20, 0);
    QLabel* ctrlTitle = new QLabel("Engine Controls", ctrlHeader);
    ctrlTitle->setObjectName("panelTitle");

    // Simulation time displayed in the panel header.
    simTimeLabel = new QLabel("00:00", ctrlHeader);
    simTimeLabel->setObjectName("simTimeLabel");

    chLay->addWidget(ctrlTitle);
    chLay->addStretch();
    chLay->addWidget(simTimeLabel);
    ctrlLay->addWidget(ctrlHeader);

    // Buttons and speed slider inside the panel.
    QWidget* ctrlBody = new QWidget(ctrlPanel);
    QVBoxLayout* bodyLay = new QVBoxLayout(ctrlBody);
    bodyLay->setContentsMargins(20, 16, 20, 16);
    bodyLay->setSpacing(14);

    // Start / Pause / Reset buttons in a row.
    QHBoxLayout* btnRow = new QHBoxLayout();
    btnRow->setSpacing(12);

    btnStart = new QPushButton("▷  Start Simulation",  ctrlBody);
    btnPause = new QPushButton("⏸  Pause Simulation",  ctrlBody);
    btnReset = new QPushButton("↺  Reset Simulation",  ctrlBody);

    btnStart->setObjectName("btnStart");
    btnPause->setObjectName("btnPause");
    btnReset->setObjectName("btnReset");

    for (auto* b : {btnStart, btnPause, btnReset}) {
        b->setFixedHeight(48);
        b->setCursor(Qt::PointingHandCursor);
        btnRow->addWidget(b);
    }

    connect(btnStart, &QPushButton::clicked, this, &SimulationControlWindow::onStartClicked);
    connect(btnPause, &QPushButton::clicked, this, &SimulationControlWindow::onPauseClicked);
    connect(btnReset, &QPushButton::clicked, this, &SimulationControlWindow::onResetClicked);
    bodyLay->addLayout(btnRow);

    // Speed slider (1× to 5×).
    QLabel* speedSectionLabel = new QLabel("SIMULATION SPEED", ctrlBody);
    speedSectionLabel->setObjectName("sectionLabel");
    bodyLay->addWidget(speedSectionLabel);

    QHBoxLayout* speedRow = new QHBoxLayout();
    QLabel* slowLbl = new QLabel("1×", ctrlBody);
    slowLbl->setObjectName("readoutLabel");
    speedSlider = new QSlider(Qt::Horizontal, ctrlBody);
    speedSlider->setRange(1, 5);
    speedSlider->setValue(1);
    speedSlider->setObjectName("paramSlider");
    speedLabel = new QLabel("1×", ctrlBody);
    speedLabel->setObjectName("sliderVal");
    speedLabel->setFixedWidth(28);

    connect(speedSlider, &QSlider::valueChanged,
            this, &SimulationControlWindow::onSpeedChanged);

    speedRow->addWidget(slowLbl);
    speedRow->addWidget(speedSlider, 1);
    speedRow->addWidget(speedLabel);
    bodyLay->addLayout(speedRow);

    ctrlLay->addWidget(ctrlBody);
    root->addWidget(ctrlPanel);

    // ── Event log ─────────────────────────────────────────────
    QWidget* logPanel = new QWidget(this);
    logPanel->setObjectName("panel");
    QVBoxLayout* logLay = new QVBoxLayout(logPanel);
    logLay->setContentsMargins(0, 0, 0, 0);
    logLay->setSpacing(0);

    QWidget* logHeader = new QWidget(logPanel);
    logHeader->setObjectName("panelHeader");
    logHeader->setFixedHeight(48);
    QHBoxLayout* lhLay = new QHBoxLayout(logHeader);
    lhLay->setContentsMargins(20, 0, 20, 0);
    QLabel* logTitle = new QLabel("Event Log", logHeader);
    logTitle->setObjectName("panelTitle");
    QPushButton* clearBtn = new QPushButton("Clear", logHeader);
    clearBtn->setObjectName("clearBtn");
    clearBtn->setCursor(Qt::PointingHandCursor);
    connect(clearBtn, &QPushButton::clicked, [this]{ eventLog->clear(); });
    lhLay->addWidget(logTitle);
    lhLay->addStretch();
    lhLay->addWidget(clearBtn);
    logLay->addWidget(logHeader);

    eventLog = new QListWidget(logPanel);
    eventLog->setObjectName("logList");
    eventLog->setFrameShape(QFrame::NoFrame);
    logLay->addWidget(eventLog, 1);

    root->addWidget(logPanel, 1);
}

// ============================================================
//  Slot implementations
// ============================================================
void SimulationControlWindow::onStartClicked() {
    controller->startSimulation();
    // onSimStateChanged will update button states when the signal arrives.
}

void SimulationControlWindow::onPauseClicked() {
    controller->pauseSimulation();
}

void SimulationControlWindow::onResetClicked() {
    controller->resetSimulation();
    simTimeLabel->setText("00:00");
    // Clear stat cards.
    for (auto* lbl : {valActiveDevices, valActiveSensors,
                      valAvgBattery, valAlerts, valSignal})
        lbl->setText("0");
}

void SimulationControlWindow::onSpeedChanged(int value) {
    speedLabel->setText(QString("%1×").arg(value));
    // TODO: pass the multiplier to the backend timer interval.
    appendLog(QString("Simulation speed set to %1×").arg(value), "INFO");
}

void SimulationControlWindow::onSimTickUpdated(const SimStats& stats) {
    // Refresh all stat readouts.
    simTimeLabel->setText(formatTime(stats.simTick));
    valActiveDevices->setText(QString::number(stats.activeDevices));
    valActiveSensors->setText(QString::number(stats.activeSensors));
    valAvgBattery->setText(QString::number(stats.avgBattery));
    valAlerts->setText(QString::number(stats.alertCount));
    valSignal->setText(QString::number(stats.signalStrength));
}

void SimulationControlWindow::onLogEvent(const QString& msg, const QString& level) {
    appendLog(msg, level);
}

void SimulationControlWindow::onSimStateChanged(bool running) {
    isRunning = running;
    simStatusLabel->setText(running ? "● RUNNING" : "● PAUSED");
    simStatusLabel->setObjectName(running ? "simStatusRunning" : "simStatusPaused");
    simStatusLabel->style()->unpolish(simStatusLabel);
    simStatusLabel->style()->polish(simStatusLabel);
    updateButtonStates();
}

// ============================================================
//  Helpers
// ============================================================
void SimulationControlWindow::updateButtonStates() {
    btnStart->setEnabled(!isRunning);
    btnPause->setEnabled(isRunning);
    // Reset is always available.
}

QString SimulationControlWindow::formatTime(int ticks) {
    return QString("%1:%2")
        .arg(ticks / 60, 2, 10, QChar('0'))
        .arg(ticks % 60, 2, 10, QChar('0'));
}

void SimulationControlWindow::appendLog(const QString& msg, const QString& level) {
    QString time   = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString prefix = (level == "WARN") ? "⚠" : (level == "ERROR") ? "✕" : "●";
    auto* item     = new QListWidgetItem(
        QString("[%1] %2 %3").arg(time, prefix, msg));

    if      (level == "WARN")  item->setForeground(QColor("#d29922"));
    else if (level == "ERROR") item->setForeground(QColor("#f85149"));
    else                       item->setForeground(QColor("#7d8590"));

    eventLog->insertItem(0, item);
    while (eventLog->count() > 100)
        delete eventLog->takeItem(eventLog->count() - 1);
}

void SimulationControlWindow::applyStyles() {
    setStyleSheet(R"(
        QWidget { background:#f0f4f8; color:#1e293b;
                  font-family:"Segoe UI","Inter",sans-serif; font-size:13px; }

        QLabel#pageTitle    { font-size:22px; font-weight:700; color:#1e1b4b; }
        QLabel#pageSubtitle { color:#64748b; font-size:13px; }
        QLabel#sectionLabel { color:#7c3aed; font-size:10px; font-weight:700; letter-spacing:1px; }
        QLabel#readoutLabel { color:#64748b; font-size:12px; }
        QLabel#sliderVal    { color:#7c3aed; font-size:12px; font-weight:700; }
        QLabel#simTimeLabel { color:#7c3aed; font-size:20px; font-weight:700;
                              font-family:"Cascadia Code","Consolas",monospace; }

        QLabel#simStatusRunning {
            background:#ede9fe; color:#5b21b6;
            border:1px solid #a78bfa; border-radius:8px;
            font-size:12px; font-weight:700; padding:0 14px; }
        QLabel#simStatusPaused {
            background:#f1f5f9; color:#64748b;
            border:1px solid #cbd5e1; border-radius:8px;
            font-size:12px; font-weight:700; padding:0 14px; }

        QWidget#miniCard {
            background:#ffffff; border:1px solid #ddd6fe; border-radius:10px; }
        QLabel#cardTitle { color:#7c3aed; font-size:11px; font-weight:600; text-transform:uppercase; }
        QLabel#cardValue { color:#1e1b4b; font-size:22px; font-weight:700; }

        QWidget#panel { background:#ffffff; border:1px solid #ddd6fe; border-radius:14px; }
        QWidget#panelHeader {
            background:#faf5ff;
            border-top-left-radius:14px; border-top-right-radius:14px;
            border-bottom:1px solid #ede9fe; }
        QLabel#panelTitle { font-size:14px; font-weight:600; color:#1e1b4b; }

        QPushButton#btnStart {
            background:qlineargradient(x1:0,y1:0,x2:0,y2:1,
                stop:0 #7c3aed,stop:1 #5b21b6);
            color:#fff; border:none; border-radius:10px;
            font-size:14px; font-weight:700; }
        QPushButton#btnStart:hover    { background:#6d28d9; }
        QPushButton#btnStart:disabled { background:#e2e8f0; color:#94a3b8; }

        QPushButton#btnPause {
            background:qlineargradient(x1:0,y1:0,x2:0,y2:1,
                stop:0 #0369a1,stop:1 #075985);
            color:#fff; border:none; border-radius:10px;
            font-size:14px; font-weight:700; }
        QPushButton#btnPause:hover    { background:#0284c7; }
        QPushButton#btnPause:disabled { background:#e2e8f0; color:#94a3b8; }

        QPushButton#btnReset {
            background:#ffffff; color:#64748b;
            border:1px solid #e2e8f0; border-radius:10px;
            font-size:14px; font-weight:600; }
        QPushButton#btnReset:hover { background:#f5f3ff; color:#7c3aed; border-color:#ddd6fe; }

        QPushButton#clearBtn {
            background:#f5f3ff; color:#7c3aed;
            border:1px solid #ddd6fe; border-radius:6px;
            padding:3px 10px; font-size:11px; }
        QPushButton#clearBtn:hover { background:#ede9fe; color:#5b21b6; }

        QSlider#paramSlider::groove:horizontal {
            background:#e2e8f0; height:6px; border-radius:3px; }
        QSlider#paramSlider::handle:horizontal {
            background:#7c3aed; width:14px; height:14px;
            margin:-4px 0; border-radius:7px; }
        QSlider#paramSlider::sub-page:horizontal {
            background:#a78bfa; border-radius:3px; }

        QListWidget#logList {
            background:#faf5ff; border:none;
            font-family:"Cascadia Code","Consolas",monospace; font-size:11px; color:#334155; }
        QListWidget#logList::item { padding:4px 16px; }
        QListWidget#logList::item:selected { background:#ede9fe; color:#5b21b6; }

        QScrollBar:vertical { background:#f5f3ff; width:6px; border:none; }
        QScrollBar::handle:vertical { background:#c4b5fd; border-radius:3px; min-height:20px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
    )");
}
