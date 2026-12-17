#include "mainwindow.h"
#include <QApplication>
#include <QDateTime>
#include <QScrollArea>
#include <QSizePolicy>
#include <QInputDialog>
#include <QMessageBox>
#include <QComboBox>
#include <QTabWidget>
#include <QRandomGenerator>

// ════════════════════════════════════════════════════════════════════════════
//  StatCard
// ════════════════════════════════════════════════════════════════════════════
StatCard::StatCard(const QString& title, const QString& value,
                   const QString& unit, const QString& accent, QWidget* parent)
    : QFrame(parent), accentColor(accent)
{
    setObjectName("statCard");
    setMinimumSize(160, 110);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QVBoxLayout* lay = new QVBoxLayout(this);
    lay->setContentsMargins(20, 16, 20, 16);
    lay->setSpacing(4);

    QFrame* bar = new QFrame(this);
    bar->setFixedHeight(3);
    bar->setStyleSheet(QString("background: %1; border-radius: 2px;").arg(accent));
    lay->addWidget(bar);
    lay->addSpacing(8);

    QLabel* titleLbl = new QLabel(title, this);
    titleLbl->setObjectName("cardTitle");
    lay->addWidget(titleLbl);

    QHBoxLayout* valRow = new QHBoxLayout();
    valRow->setSpacing(4);
    valRow->setContentsMargins(0,0,0,0);
    valueLabel = new QLabel(value, this);
    valueLabel->setObjectName("cardValue");
    QLabel* unitLbl = new QLabel(unit, this);
    unitLbl->setObjectName("cardUnit");
    valRow->addWidget(valueLabel);
    valRow->addWidget(unitLbl, 0, Qt::AlignBottom);
    valRow->addStretch();
    lay->addLayout(valRow);

    subtextLabel = new QLabel("", this);
    subtextLabel->setObjectName("cardSubtext");
    lay->addWidget(subtextLabel);
}

void StatCard::setValue(const QString& val) { valueLabel->setText(val); }
void StatCard::setSubtext(const QString& sub) { subtextLabel->setText(sub); }
void StatCard::pulse() {
    QString orig = styleSheet();
    setStyleSheet(styleSheet() + QString("QFrame#statCard { border-color: %1; }").arg(accentColor));
    QTimer::singleShot(300, this, [this, orig]{ setStyleSheet(orig); });
}

// ════════════════════════════════════════════════════════════════════════════
//  MainDeviceRow
// ════════════════════════════════════════════════════════════════════════════
MainDeviceRow::MainDeviceRow(const QString& name, const QString& type,
                             int battery, bool active, QWidget* parent)
    : QFrame(parent), isActive(active)
{
    setObjectName("deviceRow");
    setFixedHeight(56);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QHBoxLayout* lay = new QHBoxLayout(this);
    lay->setContentsMargins(16, 0, 16, 0);
    lay->setSpacing(12);

    statusDot = new QLabel(this);
    statusDot->setFixedSize(10, 10);
    statusDot->setObjectName(active ? "dotActive" : "dotInactive");

    QVBoxLayout* info = new QVBoxLayout();
    info->setSpacing(2);
    nameLabel = new QLabel(name, this);
    nameLabel->setObjectName("devName");
    typeLabel = new QLabel(type, this);
    typeLabel->setObjectName("devType");
    info->addWidget(nameLabel);
    info->addWidget(typeLabel);

    batteryBar = new QProgressBar(this);
    batteryBar->setObjectName("batteryBar");
    batteryBar->setRange(0, 100);
    batteryBar->setValue(battery);
    batteryBar->setFixedWidth(80);
    batteryBar->setFixedHeight(6);
    batteryBar->setTextVisible(false);
    batteryLabel = new QLabel(QString("%1%").arg(battery), this);
    batteryLabel->setObjectName("batteryLabel");
    batteryLabel->setFixedWidth(36);
    batteryLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    updateBattery(battery);

    lay->addWidget(statusDot, 0, Qt::AlignVCenter);
    lay->addLayout(info, 1);
    lay->addWidget(batteryBar, 0, Qt::AlignVCenter);
    lay->addWidget(batteryLabel, 0, Qt::AlignVCenter);
}

void MainDeviceRow::updateBattery(int pct) {
    if (!batteryBar || !batteryLabel) return;
    batteryBar->setValue(pct);
    batteryLabel->setText(QString("%1%").arg(pct));
    QString color = pct > 50 ? "#16a34a" : pct > 20 ? "#d97706" : "#ef4444";
    QString barStyle = QString(
        "QProgressBar { background: #e8edf5; border-radius: 3px; border: none; }"
        "QProgressBar::chunk { background: %1; border-radius: 3px; }"
    ).arg(color);
    QTimer::singleShot(0, this, [this, barStyle, color]() {
        if (batteryBar) batteryBar->setStyleSheet(barStyle);
        if (batteryLabel) batteryLabel->setStyleSheet(QString("color: %1; font-size: 11px;").arg(color));
    });
}

void MainDeviceRow::setActive(bool active) {
    isActive = active;
    statusDot->setObjectName(active ? "dotActive" : "dotInactive");
    statusDot->style()->unpolish(statusDot);
    statusDot->style()->polish(statusDot);
}

// ════════════════════════════════════════════════════════════════════════════
//  MainWindow
// ════════════════════════════════════════════════════════════════════════════
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Digital Twin Laboratory");
    setMinimumSize(1100, 700);
    resize(1320, 800);

    controller = new UIController(this);

    setupUi();
    applyStyles();

    // Connect controller signals
    connect(controller, &UIController::simTickUpdated,  this, &MainWindow::onSimTickUpdated);
    connect(controller, &UIController::deviceUpdated,   this, &MainWindow::onDeviceUpdated);
    connect(controller, &UIController::logEvent,        this, &MainWindow::onLogEvent);

    // Wire sub-page signals to main log/alerts
    connect(deviceDashboard, &DeviceDashboard::logEvent, this, &MainWindow::onLogEvent);
    connect(sensorWindow,    &SensorMonitoringWindow::logEvent, this, &MainWindow::onLogEvent);
    connect(telemetryViewer, &TelemetryViewer::logEvent, this, &MainWindow::onLogEvent);

    // Auto-start simulation
    controller->startSimulation();
    addLog("Digital Twin Laboratory started", "INFO");
    addLog("Simulation engine online", "INFO");
}

void MainWindow::setupUi() {
    QWidget* root = new QWidget(this);
    setCentralWidget(root);

    QHBoxLayout* rootLayout = new QHBoxLayout(root);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // Sidebar
    QWidget* sidebar = new QWidget(root);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(230);
    buildSidebar(sidebar);
    rootLayout->addWidget(sidebar);

    // Stacked pages
    mainStack = new QStackedWidget(root);
    mainStack->setObjectName("mainStack");

    // 0: Dashboard
    QWidget* dashPage = new QWidget(mainStack);
    dashPage->setObjectName("dashboardPage");
    buildMainArea(dashPage);
    mainStack->addWidget(dashPage);

    // 1: Devices (DeviceDashboard, uses UIController)
    deviceDashboard = new DeviceDashboard(controller, mainStack);
    mainStack->addWidget(deviceDashboard);

    // 2: Sensors
    sensorWindow = new SensorMonitoringWindow(controller, mainStack);
    mainStack->addWidget(sensorWindow);

    // 3: Simulation
    simWindow = new SimulationControlWindow(controller, mainStack);
    mainStack->addWidget(simWindow);

    // 4: Telemetry
    telemetryViewer = new TelemetryViewer(controller, mainStack);
    mainStack->addWidget(telemetryViewer);

    // 5: Alerts
    mainStack->addWidget(buildAlertsPage());

    // 6: Drone Control Panel
    droneControlPanel = new DroneControlPanel(controller, 1, mainStack);
    mainStack->addWidget(droneControlPanel);

    // Connect DroneControlPanel log signal
    connect(droneControlPanel, &DroneControlPanel::logEvent, this, &MainWindow::onLogEvent);

    rootLayout->addWidget(mainStack, 1);
}

void MainWindow::buildSidebar(QWidget* parent) {
    QVBoxLayout* lay = new QVBoxLayout(parent);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    // Logo
    QWidget* logoArea = new QWidget(parent);
    logoArea->setObjectName("logoArea");
    logoArea->setFixedHeight(80);
    QHBoxLayout* logoLay = new QHBoxLayout(logoArea);
    logoLay->setContentsMargins(20, 0, 20, 0);

    // Hexagon icon
    QLabel* logoIcon = new QLabel("⬡", logoArea);
    logoIcon->setObjectName("logoIcon");

    QVBoxLayout* logoTextCol = new QVBoxLayout();
    logoTextCol->setSpacing(0);
    QLabel* logoText = new QLabel("Digital Twin Lab", logoArea);
    logoText->setObjectName("logoText");
    QLabel* logoSub  = new QLabel("Digital Twin Lab", logoArea);
    logoSub->setObjectName("logoSub");
    logoTextCol->addWidget(logoText);
    logoTextCol->addWidget(logoSub);

    logoLay->addWidget(logoIcon);
    logoLay->addSpacing(8);
    logoLay->addLayout(logoTextCol);
    logoLay->addStretch();
    lay->addWidget(logoArea);

    QFrame* div = new QFrame(parent);
    div->setFrameShape(QFrame::HLine);
    div->setObjectName("sideDiv");
    lay->addWidget(div);
    lay->addSpacing(8);

    struct NavItem { QString icon; QString label; };
    QVector<NavItem> navItems = {
        {"⊞", "Dashboard"},
        {"◈", "Devices"},
        {"◉", "Sensors"},
        {"▷", "Simulation"},
        {"◫", "Telemetry"},
        {"⚐", "Alerts"},
        {"✈", "Drone Control"},
    };

    for (int i = 0; i < navItems.size(); ++i) {
        auto& item = navItems[i];
        QPushButton* btn = new QPushButton(
            QString("  %1   %2").arg(item.icon, item.label), parent);
        btn->setObjectName(i == 0 ? "navBtnActive" : "navBtn");
        btn->setFixedHeight(46);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFlat(true);
        navButtons.append(btn);
        lay->addWidget(btn);

        connect(btn, &QPushButton::clicked, this, [this, i]() {
            if (mainStack) mainStack->setCurrentIndex(i);
            for (int j = 0; j < navButtons.size(); ++j)
                if (navButtons[j])
                    navButtons[j]->setObjectName(j == i ? "navBtnActive" : "navBtn");
            for (auto b : navButtons) if (b) { b->style()->unpolish(b); b->style()->polish(b); }
        });
    }

    lay->addStretch();

    QFrame* div2 = new QFrame(parent);
    div2->setFrameShape(QFrame::HLine);
    div2->setObjectName("sideDiv");
    lay->addWidget(div2);

    // Status area
    QWidget* statusArea = new QWidget(parent);
    statusArea->setFixedHeight(64);
    QHBoxLayout* statusLay = new QHBoxLayout(statusArea);
    statusLay->setContentsMargins(20, 0, 20, 0);
    QLabel* dot = new QLabel(statusArea);
    dot->setObjectName("dotActive");
    dot->setFixedSize(8, 8);
    QVBoxLayout* stCol = new QVBoxLayout();
    stCol->setSpacing(0);
    QLabel* statusTxt = new QLabel("Simulation Live", statusArea);
    statusTxt->setObjectName("statusTxt");
    QLabel* versionTxt = new QLabel("v1.0.0", statusArea);
    versionTxt->setObjectName("versionTxt");
    stCol->addWidget(statusTxt);
    stCol->addWidget(versionTxt);
    statusLay->addWidget(dot, 0, Qt::AlignVCenter);
    statusLay->addSpacing(8);
    statusLay->addLayout(stCol);
    statusLay->addStretch();
    lay->addWidget(statusArea);
}

void MainWindow::buildMainArea(QWidget* parent) {
    QVBoxLayout* lay = new QVBoxLayout(parent);
    lay->setContentsMargins(32, 28, 32, 28);
    lay->setSpacing(24);

    // Header
    QHBoxLayout* header = new QHBoxLayout();
    QVBoxLayout* headerText = new QVBoxLayout();
    QLabel* pageTitle = new QLabel("Dashboard", parent);
    pageTitle->setObjectName("pageTitle");
    QLabel* pageSubtitle = new QLabel("Real-time digital twin overview", parent);
    pageSubtitle->setObjectName("pageSubtitle");
    headerText->addWidget(pageTitle);
    headerText->addWidget(pageSubtitle);
    headerText->setSpacing(2);

    // Right-side info pill (shifted from old sim time)
    QWidget* headerRight = new QWidget(parent);
    headerRight->setObjectName("headerPill");
    QHBoxLayout* pillLay = new QHBoxLayout(headerRight);
    pillLay->setContentsMargins(14, 8, 14, 8);
    QLabel* pillDot = new QLabel(headerRight);
    pillDot->setObjectName("dotActive");
    pillDot->setFixedSize(8, 8);
    QLabel* pillTxt = new QLabel("Live Monitoring Active", headerRight);
    pillTxt->setObjectName("pillTxt");
    pillLay->addWidget(pillDot, 0, Qt::AlignVCenter);
    pillLay->addSpacing(6);
    pillLay->addWidget(pillTxt);

    header->addLayout(headerText);
    header->addStretch();
    header->addWidget(headerRight);
    lay->addLayout(header);

    lay->addWidget(buildStatGrid());

    QHBoxLayout* panels = new QHBoxLayout();
    panels->setSpacing(24);
    panels->addWidget(buildDevicePanel(), 1);
    panels->addWidget(buildLogPanel(), 1);
    lay->addLayout(panels, 1);
}

QWidget* MainWindow::buildStatGrid() {
    QWidget* grid = new QWidget();
    QHBoxLayout* lay = new QHBoxLayout(grid);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(16);

    SimStats st = controller->getSimStats();

    cardActiveDevices = new StatCard("Active Devices",  QString::number(st.activeDevices), "", "#7c3aed", grid);
    cardActiveSensors = new StatCard("Active Sensors",  QString::number(st.activeSensors), "", "#0369a1", grid);
    cardAvgBattery    = new StatCard("Avg Battery",     QString::number(st.avgBattery),    "%","#b45309", grid);
    cardAlerts        = new StatCard("Alerts",          QString::number(st.alertCount),    "", "#be123c", grid);
    cardSignal        = new StatCard("Signal Strength", QString::number(st.signalStrength),"%","#6d28d9", grid);

    cardActiveDevices->setSubtext("All nominal");
    cardActiveSensors->setSubtext("Monitoring");
    cardAvgBattery->setSubtext("Draining slowly");
    cardAlerts->setSubtext("No issues");
    cardSignal->setSubtext("Strong");

    lay->addWidget(cardActiveDevices);
    lay->addWidget(cardActiveSensors);
    lay->addWidget(cardAvgBattery);
    lay->addWidget(cardAlerts);
    lay->addWidget(cardSignal);

    return grid;
}

QWidget* MainWindow::buildDevicePanel() {
    QWidget* panel = new QWidget();
    panel->setObjectName("panel");
    QVBoxLayout* lay = new QVBoxLayout(panel);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    QWidget* panelHeader = new QWidget(panel);
    panelHeader->setObjectName("panelHeader");
    panelHeader->setFixedHeight(48);
    QHBoxLayout* phLay = new QHBoxLayout(panelHeader);
    phLay->setContentsMargins(20, 0, 20, 0);
    QLabel* panelTitle = new QLabel("Live Devices", panelHeader);
    panelTitle->setObjectName("panelTitle");

    // Load devices from controller
    auto devices = controller->getAllDevices();
    int activeCount = 0;
    for (const auto& d : devices) if (d.active) activeCount++;

    countBadge = new QLabel(QString::number(activeCount), panelHeader);
    countBadge->setObjectName("countBadge");

    phLay->addWidget(panelTitle);
    phLay->addStretch();
    phLay->addWidget(countBadge);
    lay->addWidget(panelHeader);

    QScrollArea* scroll = new QScrollArea(panel);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setObjectName("deviceScroll");
    scroll->setFrameShape(QFrame::NoFrame);

    QWidget* listContainer = new QWidget();
    listContainer->setObjectName("listContainer");
    deviceListLayout = new QVBoxLayout(listContainer);
    deviceListLayout->setContentsMargins(0, 0, 0, 0);
    deviceListLayout->setSpacing(1);

    // Populate from controller
    for (const auto& d : devices) {
        MainDeviceRow* row = new MainDeviceRow(d.name, d.type, d.battery, d.active, listContainer);
        deviceRows.append(row);
        deviceListLayout->addWidget(row);
    }
    deviceListLayout->addStretch();

    scroll->setWidget(listContainer);
    lay->addWidget(scroll, 1);
    return panel;
}

QWidget* MainWindow::buildLogPanel() {
    QWidget* panel = new QWidget();
    panel->setObjectName("panel");
    QVBoxLayout* lay = new QVBoxLayout(panel);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    QWidget* panelHeader = new QWidget(panel);
    panelHeader->setObjectName("panelHeader");
    panelHeader->setFixedHeight(48);
    QHBoxLayout* phLay = new QHBoxLayout(panelHeader);
    phLay->setContentsMargins(20, 0, 20, 0);
    QLabel* panelTitle = new QLabel("Simulation Log", panelHeader);
    panelTitle->setObjectName("panelTitle");
    QPushButton* clearBtn = new QPushButton("Clear", panelHeader);
    clearBtn->setObjectName("clearBtn");
    clearBtn->setCursor(Qt::PointingHandCursor);
    connect(clearBtn, &QPushButton::clicked, [this]{ logList->clear(); });
    phLay->addWidget(panelTitle);
    phLay->addStretch();
    phLay->addWidget(clearBtn);
    lay->addWidget(panelHeader);

    logList = new QListWidget(panel);
    logList->setObjectName("logList");
    logList->setFrameShape(QFrame::NoFrame);
    lay->addWidget(logList, 1);

    return panel;
}

QWidget* MainWindow::buildAlertsPage() {
    QWidget* page = new QWidget(mainStack);
    page->setObjectName("alertsPage");
    QVBoxLayout* lay = new QVBoxLayout(page);
    lay->setContentsMargins(32, 28, 32, 28);
    lay->setSpacing(24);

    QLabel* title = new QLabel("Alerts", page);
    title->setObjectName("pageTitle");
    QLabel* sub = new QLabel("System warnings and critical events", page);
    sub->setObjectName("pageSubtitle");
    lay->addWidget(title);
    lay->addWidget(sub);

    QWidget* panel = new QWidget(page);
    panel->setObjectName("panel");
    QVBoxLayout* pLay = new QVBoxLayout(panel);
    pLay->setContentsMargins(0, 0, 0, 0);
    pLay->setSpacing(0);

    QWidget* panelHeader = new QWidget(panel);
    panelHeader->setObjectName("panelHeader");
    panelHeader->setFixedHeight(48);
    QHBoxLayout* phLay = new QHBoxLayout(panelHeader);
    phLay->setContentsMargins(20, 0, 20, 0);
    QLabel* panelTitle = new QLabel("Alert Log", panelHeader);
    panelTitle->setObjectName("panelTitle");
    QPushButton* clearBtn = new QPushButton("Clear All", panelHeader);
    clearBtn->setObjectName("clearBtn");
    clearBtn->setCursor(Qt::PointingHandCursor);
    connect(clearBtn, &QPushButton::clicked, [this]{ alertList->clear(); });
    phLay->addWidget(panelTitle);
    phLay->addStretch();
    phLay->addWidget(clearBtn);
    pLay->addWidget(panelHeader);

    alertList = new QListWidget(panel);
    alertList->setObjectName("alertList");
    alertList->setFrameShape(QFrame::NoFrame);
    pLay->addWidget(alertList, 1);
    lay->addWidget(panel, 1);

    return page;
}

// ── Slots ─────────────────────────────────────────────────────────────────
void MainWindow::onSimTickUpdated(const SimStats& stats) {
    if (cardActiveDevices) cardActiveDevices->setValue(QString::number(stats.activeDevices));
    if (cardActiveSensors) cardActiveSensors->setValue(QString::number(stats.activeSensors));
    if (cardAvgBattery) {
        cardAvgBattery->setValue(QString::number(stats.avgBattery));
        if (stats.avgBattery < 20)      cardAvgBattery->setSubtext("⚠ Low battery");
        else if (stats.avgBattery < 50) cardAvgBattery->setSubtext("Moderate");
        else                            cardAvgBattery->setSubtext("Nominal");
    }
    if (cardAlerts) {
        cardAlerts->setValue(QString::number(stats.alertCount));
        cardAlerts->setSubtext(stats.alertCount > 0 ? "⚠ Check devices" : "No issues");
        if (stats.alertCount > 0) cardAlerts->pulse();
    }
    if (cardSignal) {
        cardSignal->setValue(QString::number(stats.signalStrength));
        cardSignal->setSubtext(stats.signalStrength > 70 ? "Stable" : "Weak");
    }
    if (countBadge) countBadge->setText(QString::number(stats.activeDevices));
}

void MainWindow::onDeviceUpdated(const DeviceInfo& device) {
    // Update matching row in the dashboard live list
    for (auto* row : deviceRows) {
        if (row->name() == device.name) {
            row->updateBattery(device.battery);
            row->setActive(device.active);
            return;
        }
    }
}

void MainWindow::onLogEvent(const QString& msg, const QString& level) {
    // Separate alerts from general log
    if (level == "WARN" || level == "ERROR") {
        QString time   = QDateTime::currentDateTime().toString("hh:mm:ss");
        QString prefix = (level == "ERROR") ? "✕" : "⚠";
        QListWidgetItem* aitem = new QListWidgetItem(
            QString("[%1] %2 %3").arg(time, prefix, msg));
        aitem->setForeground(level == "ERROR" ? QColor("#be123c") : QColor("#b45309"));
        if (alertList) {
            alertList->insertItem(0, aitem);
            while (alertList->count() > 100)
                delete alertList->takeItem(alertList->count() - 1);
        }
    }
    addLog(msg, level);
}

void MainWindow::addLog(const QString& msg, const QString& level) {
    if (!logList) return;
    QString time   = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString prefix = (level == "WARN") ? "⚠" : (level == "ERROR") ? "✕" : "●";
    QListWidgetItem* item = new QListWidgetItem(
        QString("[%1] %2 %3").arg(time, prefix, msg));
    if      (level == "WARN")  item->setForeground(QColor("#b45309"));
    else if (level == "ERROR") item->setForeground(QColor("#be123c"));
    else                       item->setForeground(QColor("#64748b"));
    logList->insertItem(0, item);
    while (logList->count() > 100)
        delete logList->takeItem(logList->count() - 1);
}

void MainWindow::applyStyles() {
    setStyleSheet(R"(
        /* ── Base ─────────────────────────────────────────────────── */
        QMainWindow, QWidget {
            background: #f0f4f8;
            color: #1e293b;
            font-family: "Segoe UI", "Inter", sans-serif;
            font-size: 13px;
        }

        /* ── Sidebar ───────────────────────────────────────────────── */
        QWidget#sidebar {
            background: #1e1b4b;
            border-right: none;
        }
        QWidget#logoArea  { background: #4c1d95; border-bottom: 1px solid #6d28d9; }
        QLabel#logoIcon   { font-size: 26px; color: #a78bfa; }
        QLabel#logoText   { font-size: 15px; font-weight: 700; color: #f1f5f9; }
        QLabel#logoSub    { font-size: 10px; color: #c4b5fd; letter-spacing: 1px; }
        QFrame#sideDiv    { color: #312e81; background: #312e81; max-height: 1px; }
        QLabel#statusTxt  { color: #a5b4fc; font-size: 12px; }
        QLabel#versionTxt { color: #6d28d9; font-size: 10px; }

        QPushButton#navBtn {
            text-align: left;
            padding-left: 22px;
            color: #a5b4fc;
            background: transparent;
            border: none;
            font-size: 13px;
        }
        QPushButton#navBtn:hover { background: #312e81; color: #e0e7ff; border-radius: 0px; }
        QPushButton#navBtnActive {
            text-align: left;
            padding-left: 22px;
            color: #ffffff;
            background: #4f46e5;
            border-left: 4px solid #a78bfa;
            border-top: none; border-right: none; border-bottom: none;
            font-size: 13px;
            font-weight: 700;
        }

        /* ── Header pill ───────────────────────────────────────────── */
        QWidget#headerPill {
            background: #ede9fe;
            border: 1px solid #c4b5fd;
            border-radius: 20px;
        }
        QLabel#pillTxt { color: #5b21b6; font-size: 12px; font-weight: 600; }

        /* ── Main area ─────────────────────────────────────────────── */
        QWidget#dashboardPage, QWidget#alertsPage { background: #f0f4f8; }
        QLabel#pageTitle  { font-size: 22px; font-weight: 700; color: #1e1b4b; }
        QLabel#pageSubtitle { color: #64748b; font-size: 13px; }

        /* ── Stat cards ────────────────────────────────────────────── */
        QFrame#statCard {
            background: #ffffff;
            border: 1px solid #ddd6fe;
            border-radius: 14px;
        }
        QLabel#cardTitle   { color: #6d28d9; font-size: 11px; font-weight: 600; text-transform: uppercase; letter-spacing: 0.5px; }
        QLabel#cardValue   { color: #1e1b4b; font-size: 28px; font-weight: 700; }
        QLabel#cardUnit    { color: #7c3aed; font-size: 14px; padding-bottom: 4px; }
        QLabel#cardSubtext { color: #94a3b8; font-size: 11px; }

        /* ── Panels ────────────────────────────────────────────────── */
        QWidget#panel {
            background: #ffffff;
            border: 1px solid #ddd6fe;
            border-radius: 14px;
        }
        QWidget#panelHeader {
            background: #faf5ff;
            border-top-left-radius: 14px;
            border-top-right-radius: 14px;
            border-bottom: 1px solid #ede9fe;
        }
        QLabel#panelTitle  { font-size: 14px; font-weight: 600; color: #1e1b4b; }
        QLabel#countBadge  {
            background: #ede9fe;
            color: #7c3aed;
            font-size: 11px;
            font-weight: 700;
            padding: 2px 10px;
            border-radius: 10px;
        }
        QPushButton#clearBtn {
            background: #f5f3ff;
            color: #7c3aed;
            border: 1px solid #ddd6fe;
            border-radius: 6px;
            padding: 3px 10px;
            font-size: 11px;
        }
        QPushButton#clearBtn:hover { background: #ede9fe; color: #5b21b6; }

        /* ── Device rows ───────────────────────────────────────────── */
        QFrame#deviceRow { background: #ffffff; border-bottom: 1px solid #f5f3ff; }
        QFrame#deviceRow:hover { background: #faf5ff; }
        QLabel#devName    { font-size: 13px; color: #1e293b; font-weight: 500; }
        QLabel#devType    { font-size: 11px; color: #94a3b8; }
        QLabel#dotActive  {
            background: #22c55e; border-radius: 5px;
            min-width: 10px; min-height: 10px;
            max-width: 10px; max-height: 10px;
        }
        QLabel#dotInactive {
            background: #cbd5e1; border-radius: 5px;
            min-width: 10px; min-height: 10px;
            max-width: 10px; max-height: 10px;
        }

        /* ── Log lists ─────────────────────────────────────────────── */
        QListWidget#logList, QListWidget#alertList {
            background: #faf5ff;
            border: none;
            font-family: "Cascadia Code", "Consolas", monospace;
            font-size: 11px;
            color: #334155;
        }
        QListWidget#logList::item, QListWidget#alertList::item { padding: 4px 16px; }
        QListWidget#logList::item:selected,
        QListWidget#alertList::item:selected { background: #ede9fe; color: #4f46e5; }

        /* ── Scrollbars ────────────────────────────────────────────── */
        QScrollBar:vertical { background: #f5f3ff; width: 6px; border: none; }
        QScrollBar::handle:vertical { background: #c4b5fd; border-radius: 3px; min-height: 20px; }
        QScrollBar::handle:vertical:hover { background: #a78bfa; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QScrollArea { background: transparent; border: none; }
        QWidget#listContainer { background: #ffffff; }
    )");
}
