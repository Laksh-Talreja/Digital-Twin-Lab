#include "DroneControlPanel.h"
#include <QDateTime>
#include <QFrame>
#include <QScrollArea>

// ============================================================
//  DroneSimWidget — visual simulation canvas
// ============================================================
DroneSimWidget::DroneSimWidget(bool isSurveillance, QWidget* parent)
    : QGraphicsView(parent), isSurv_(isSurveillance)
{
    scene_ = new QGraphicsScene(0, 0, SCENE_W, SCENE_H, this);
    setScene(scene_);
    setFixedHeight(200);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setRenderHint(QPainter::Antialiasing);
    setStyleSheet("background:#0d1117; border:1px solid #30363d; border-radius:8px;");

    QGraphicsRectItem* sky = scene_->addRect(0,0,SCENE_W,GROUND_Y);
    sky->setBrush(QColor("#0d1117"));
    sky->setPen(Qt::NoPen);

    ground_ = scene_->addRect(0, GROUND_Y, SCENE_W, SCENE_H - GROUND_Y);
    ground_->setBrush(QColor("#1c2128"));
    ground_->setPen(Qt::NoPen);

    QGraphicsRectItem* gline = scene_->addRect(0, GROUND_Y, SCENE_W, 2);
    gline->setBrush(isSurv_ ? QColor("#7c3aed") : QColor("#238636"));
    gline->setPen(Qt::NoPen);

    float droneR = isSurv_ ? 14 : 12;
    droneBody_ = scene_->addEllipse(
        posX_ - droneR, posY_ - droneR, droneR*2, droneR*2);
    droneBody_->setBrush(isSurv_ ? QColor("#7c3aed") : QColor("#1f6feb"));
    droneBody_->setPen(QPen(QColor(isSurv_ ? "#a78bfa" : "#388bfd"), 2));

    statusLabel_ = scene_->addText("LANDED");
    statusLabel_->setDefaultTextColor(QColor("#7d8590"));
    statusLabel_->setFont(QFont("Segoe UI", 8, QFont::Bold));
    statusLabel_->setPos(SCENE_W/2 - 28, GROUND_Y + 4);

    altLabel_ = scene_->addText("Alt: 0 m");
    altLabel_->setDefaultTextColor(QColor(isSurv_ ? "#a78bfa" : "#388bfd"));
    altLabel_->setFont(QFont("Consolas", 8));
    altLabel_->setPos(6, 4);
}

void DroneSimWidget::setFlying(bool flying) {
    flying_ = flying;
    if (!flying) resetPosition();
    updateVisuals();
}

void DroneSimWidget::moveDir(float dx, float dy, float dz) {
    if (!flying_) return;
    posX_ = qBound(20.0f, posX_ + dx * 18.0f, SCENE_W - 20.0f);
    altZ_ = qBound(0.0f,  altZ_ + dz, 200.0f);
    posY_ = GROUND_Y - altZ_ * ALT_SCALE;
    posY_ = qBound(20.0f, posY_, GROUND_Y);
    updateVisuals();
}

void DroneSimWidget::resetPosition() {
    posX_ = SCENE_W / 2;
    posY_ = GROUND_Y;
    altZ_ = 0.0f;
    updateVisuals();
}

void DroneSimWidget::updateVisuals() {
    float droneR = isSurv_ ? 14 : 12;
    droneBody_->setRect(posX_ - droneR, posY_ - droneR, droneR*2, droneR*2);
    altLabel_->setPlainText(QString("Alt: %1 m").arg(altZ_, 0, 'f', 1));
    if (!flying_) {
        statusLabel_->setPlainText("LANDED");
        statusLabel_->setDefaultTextColor(QColor("#7d8590"));
        droneBody_->setBrush(QColor(isSurv_ ? "#7c3aed" : "#1f6feb"));
    } else {
        statusLabel_->setPlainText("FLYING");
        statusLabel_->setDefaultTextColor(QColor(isSurv_ ? "#a78bfa" : "#3fb950"));
        droneBody_->setBrush(QColor(isSurv_ ? "#8b5cf6" : "#388bfd"));
        droneBody_->setPen(QPen(QColor(isSurv_ ? "#c4b5fd" : "#58a6ff"), 2));
    }
}

// ============================================================
//  Constructor
// ============================================================
DroneControlPanel::DroneControlPanel(UIController* ctrl, int id, QWidget* parent)
    : QWidget(parent), controller(ctrl), droneId(id)
{
    setWindowTitle(QString("Drone Control — %1").arg(id));
    setMinimumSize(1000, 680);
    resize(1100, 740);

    currentState = controller->getDevice(droneId);

    setupUi();
    applyStyles();
    refreshDisplay();

    connect(controller, &UIController::deviceUpdated,
            this, &DroneControlPanel::onDeviceUpdated);
}

// ============================================================
//  setupUi
// ============================================================
void DroneControlPanel::setupUi() {
    QVBoxLayout* mainLay = new QVBoxLayout(this);
    mainLay->setContentsMargins(0, 0, 0, 0);
    mainLay->setSpacing(0);

    QWidget* header = new QWidget(this);
    header->setObjectName("headerBar");
    header->setFixedHeight(56);
    QHBoxLayout* hLay = new QHBoxLayout(header);
    hLay->setContentsMargins(20, 0, 20, 0);
    hLay->setSpacing(12);

    QLabel* logoIcon = new QLabel("\u2b21", header);
    logoIcon->setObjectName("logoIcon");

    QVBoxLayout* logoText = new QVBoxLayout();
    logoText->setSpacing(0);
    QLabel* logoTitle = new QLabel("Digital Twin Lab", header);
    logoTitle->setObjectName("logoTitle");
    QLabel* logoSub = new QLabel("Drone Control Panel", header);
    logoSub->setObjectName("logoSub");
    logoText->addWidget(logoTitle);
    logoText->addWidget(logoSub);

    hLay->addWidget(logoIcon);
    hLay->addLayout(logoText);
    hLay->addStretch();

    mainLay->addWidget(header);

    tabWidget = new QTabWidget(this);
    tabWidget->setObjectName("droneTabWidget");
    tabWidget->addTab(buildStandardTab(),     "\U0001f681  Standard Drone");
    tabWidget->addTab(buildSurveillanceTab(), "\U0001f4f7  Surveillance Drone");

    mainLay->addWidget(tabWidget, 1);
}

// ============================================================
//  STANDARD DRONE TAB
// ============================================================
QWidget* DroneControlPanel::buildStandardTab() {
    QWidget* tab = new QWidget();
    QHBoxLayout* lay = new QHBoxLayout(tab);
    lay->setContentsMargins(0,0,0,0);
    lay->setSpacing(0);

    QWidget* left = new QWidget(tab);
    left->setObjectName("leftPanel");
    left->setFixedWidth(270);
    QVBoxLayout* ll = new QVBoxLayout(left);
    ll->setContentsMargins(20,20,20,20);
    ll->setSpacing(12);

    QLabel* droneName = new QLabel(currentState.name, left);
    droneName->setObjectName("droneName");
    QLabel* droneType = new QLabel("Standard Drone", left);
    droneType->setObjectName("droneType");

    statusBadge = new QLabel("\u25cb STANDBY", left);
    statusBadge->setObjectName("statusBadgeStandby");
    statusBadge->setAlignment(Qt::AlignCenter);
    statusBadge->setFixedHeight(30);

    QFrame* sep1 = new QFrame(left);
    sep1->setFrameShape(QFrame::HLine);
    sep1->setObjectName("sep");

    QLabel* teleLabel = new QLabel("LIVE TELEMETRY", left);
    teleLabel->setObjectName("sectionLabel");

    auto makeReadout = [&](const QString& lbl, QLabel*& valPtr, const QString& unit) {
        QHBoxLayout* row = new QHBoxLayout();
        QLabel* l = new QLabel(lbl, left); l->setObjectName("readoutLabel");
        valPtr = new QLabel("--", left);   valPtr->setObjectName("readoutValue");
        QLabel* u = new QLabel(unit, left);u->setObjectName("readoutUnit");
        row->addWidget(l); row->addStretch();
        row->addWidget(valPtr); row->addWidget(u);
        ll->addLayout(row);
    };

    ll->addWidget(droneName);
    ll->addWidget(droneType);
    ll->addWidget(statusBadge);
    ll->addWidget(sep1);
    ll->addWidget(teleLabel);
    makeReadout("Altitude",  altitudeVal, "m");
    makeReadout("Speed",     speedVal,    "m/s");
    makeReadout("Battery",   batteryVal,  "%");

    batteryBar = new QProgressBar(left);
    batteryBar->setObjectName("batteryBar");
    batteryBar->setRange(0,100); batteryBar->setValue(100);
    batteryBar->setFixedHeight(6); batteryBar->setTextVisible(false);
    ll->addWidget(batteryBar);

    coordLabel = new QLabel("GPS: --", left);
    coordLabel->setObjectName("coordLabel");
    ll->addWidget(coordLabel);

    QFrame* sep2 = new QFrame(left);
    sep2->setFrameShape(QFrame::HLine);
    sep2->setObjectName("sep");
    ll->addWidget(sep2);

    QLabel* simLabel2 = new QLabel("SIMULATION VIEW", left);
    simLabel2->setObjectName("sectionLabel");
    ll->addWidget(simLabel2);

    simView = new DroneSimWidget(false, left);
    ll->addWidget(simView);

    ll->addStretch();
    lay->addWidget(left);

    QWidget* right = new QWidget(tab);
    right->setObjectName("rightPanel");
    QVBoxLayout* rl = new QVBoxLayout(right);
    rl->setContentsMargins(24,20,24,20);
    rl->setSpacing(14);

    QLabel* pageSub = new QLabel("Issue flight commands, control movement, and manage payload", right);
    pageSub->setObjectName("pageSubtitle");
    rl->addWidget(pageSub);

    QLabel* flightLabel = new QLabel("FLIGHT CONTROLS", right);
    flightLabel->setObjectName("sectionLabel");
    rl->addWidget(flightLabel);

    QHBoxLayout* flightRow = new QHBoxLayout();
    flightRow->setSpacing(10);
    btnTakeoff   = new QPushButton("\u25b2  TAKE OFF",       right);
    btnLand      = new QPushButton("\u25bc  LAND",           right);
    btnEmergency = new QPushButton("\u2b1b  EMERGENCY STOP", right);
    btnTakeoff->setObjectName("btnTakeoff");
    btnLand->setObjectName("btnLand");
    btnEmergency->setObjectName("btnEmergency");
    for (auto* b : {btnTakeoff, btnLand, btnEmergency}) {
        b->setFixedHeight(48); b->setCursor(Qt::PointingHandCursor);
        flightRow->addWidget(b);
    }
    rl->addLayout(flightRow);
    connect(btnTakeoff,   &QPushButton::clicked, this, &DroneControlPanel::onTakeoff);
    connect(btnLand,      &QPushButton::clicked, this, &DroneControlPanel::onLand);
    connect(btnEmergency, &QPushButton::clicked, this, &DroneControlPanel::onEmergencyStop);

    QLabel* moveLabel = new QLabel("MOVEMENT CONTROLS", right);
    moveLabel->setObjectName("sectionLabel");
    rl->addWidget(moveLabel);

    QGridLayout* dpad = new QGridLayout();
    dpad->setSpacing(6);
    btnForward = new QPushButton("\u25b2  Forward", right);
    btnBack    = new QPushButton("\u25bc  Back",    right);
    btnLeft    = new QPushButton("\u25c0  Left",    right);
    btnRight   = new QPushButton("\u25b6  Right",   right);
    btnUp      = new QPushButton("\u2191  Up",      right);
    btnDown    = new QPushButton("\u2193  Down",    right);
    for (auto* b : {btnForward, btnBack, btnLeft, btnRight, btnUp, btnDown}) {
        b->setObjectName("btnMove");
        b->setFixedHeight(36); b->setCursor(Qt::PointingHandCursor);
    }
    dpad->addWidget(btnUp,      0, 0);
    dpad->addWidget(btnForward, 0, 1);
    dpad->addWidget(btnLeft,    1, 0);
    dpad->addWidget(btnRight,   1, 2);
    dpad->addWidget(btnDown,    2, 0);
    dpad->addWidget(btnBack,    2, 1);
    rl->addLayout(dpad);
    connect(btnForward, &QPushButton::clicked, this, &DroneControlPanel::onMoveForward);
    connect(btnBack,    &QPushButton::clicked, this, &DroneControlPanel::onMoveBack);
    connect(btnLeft,    &QPushButton::clicked, this, &DroneControlPanel::onMoveLeft);
    connect(btnRight,   &QPushButton::clicked, this, &DroneControlPanel::onMoveRight);
    connect(btnUp,      &QPushButton::clicked, this, &DroneControlPanel::onMoveUp);
    connect(btnDown,    &QPushButton::clicked, this, &DroneControlPanel::onMoveDown);

    QLabel* paramsLabel = new QLabel("FLIGHT PARAMETERS", right);
    paramsLabel->setObjectName("sectionLabel");
    rl->addWidget(paramsLabel);

    QGridLayout* sliders = new QGridLayout();
    sliders->setHorizontalSpacing(16); sliders->setVerticalSpacing(6);

    QLabel* altLbl = new QLabel("Target Altitude", right); altLbl->setObjectName("readoutLabel");
    altSliderLabel = new QLabel("0 m", right); altSliderLabel->setObjectName("sliderVal");
    altSlider = new QSlider(Qt::Horizontal, right);
    altSlider->setRange(0, 200); altSlider->setValue(0); altSlider->setObjectName("paramSlider");

    QLabel* spdLbl = new QLabel("Target Speed", right); spdLbl->setObjectName("readoutLabel");
    speedSliderLabel = new QLabel("0 m/s", right); speedSliderLabel->setObjectName("sliderVal");
    speedSlider = new QSlider(Qt::Horizontal, right);
    speedSlider->setRange(0, 30); speedSlider->setValue(0); speedSlider->setObjectName("paramSlider");

    sliders->addWidget(altLbl,          0,0); sliders->addWidget(altSlider,        0,1); sliders->addWidget(altSliderLabel,  0,2);
    sliders->addWidget(spdLbl,          1,0); sliders->addWidget(speedSlider,       1,1); sliders->addWidget(speedSliderLabel,1,2);
    rl->addLayout(sliders);
    connect(altSlider,   &QSlider::valueChanged, this, &DroneControlPanel::onAltitudeChanged);
    connect(speedSlider, &QSlider::valueChanged, this, &DroneControlPanel::onSpeedChanged);

    QLabel* payloadLabel = new QLabel("PAYLOAD & NAVIGATION", right);
    payloadLabel->setObjectName("sectionLabel");
    rl->addWidget(payloadLabel);

    QHBoxLayout* payloadRow = new QHBoxLayout();
    payloadRow->setSpacing(10);
    btnCamera   = new QPushButton("\u25ce  Camera OFF",   right);
    btnTracking = new QPushButton("\u25ce  Tracking OFF", right);
    btnCamera->setObjectName("btnToggle");
    btnTracking->setObjectName("btnToggle");
    btnCamera->setFixedHeight(36); btnTracking->setFixedHeight(36);
    btnCamera->setCursor(Qt::PointingHandCursor);
    btnTracking->setCursor(Qt::PointingHandCursor);
    navModeCombo = new QComboBox(right);
    navModeCombo->setObjectName("navCombo");
    navModeCombo->addItems({"Manual", "Auto", "Return-to-Home", "Waypoint"});
    navModeCombo->setFixedHeight(36);
    payloadRow->addWidget(btnCamera);
    payloadRow->addWidget(btnTracking);
    payloadRow->addWidget(navModeCombo, 1);
    rl->addLayout(payloadRow);
    connect(btnCamera,   &QPushButton::clicked, this, &DroneControlPanel::onToggleCamera);
    connect(btnTracking, &QPushButton::clicked, this, &DroneControlPanel::onToggleTracking);

    QLabel* logLabel = new QLabel("COMMAND LOG", right);
    logLabel->setObjectName("sectionLabel");
    rl->addWidget(logLabel);
    commandLog = new QListWidget(right);
    commandLog->setObjectName("commandLog");
    commandLog->setFrameShape(QFrame::NoFrame);
    rl->addWidget(commandLog, 1);

    lay->addWidget(right, 1);
    return tab;
}

// ============================================================
//  SURVEILLANCE DRONE TAB
// ============================================================
QWidget* DroneControlPanel::buildSurveillanceTab() {
    QWidget* tab = new QWidget();
    QHBoxLayout* lay = new QHBoxLayout(tab);
    lay->setContentsMargins(0,0,0,0);
    lay->setSpacing(0);

    QWidget* left = new QWidget(tab);
    left->setObjectName("survLeftPanel");
    left->setFixedWidth(270);
    QVBoxLayout* ll = new QVBoxLayout(left);
    ll->setContentsMargins(20,20,20,20);
    ll->setSpacing(12);

    QLabel* sName = new QLabel("Surveillance Drone", left);
    sName->setObjectName("droneName");
    QLabel* sType = new QLabel("ISR / Reconnaissance", left);
    sType->setObjectName("survDroneType");

    survStatusBadge = new QLabel("\u25cb STANDBY", left);
    survStatusBadge->setObjectName("statusBadgeStandby");
    survStatusBadge->setAlignment(Qt::AlignCenter);
    survStatusBadge->setFixedHeight(30);

    QFrame* sep1 = new QFrame(left);
    sep1->setFrameShape(QFrame::HLine);
    sep1->setObjectName("sep");

    QLabel* teleLabel = new QLabel("LIVE TELEMETRY", left);
    teleLabel->setObjectName("sectionLabel");

    auto makeReadout = [&](const QString& lbl, QLabel*& valPtr, const QString& unit) {
        QHBoxLayout* row = new QHBoxLayout();
        QLabel* l = new QLabel(lbl, left); l->setObjectName("readoutLabel");
        valPtr = new QLabel("--", left);   valPtr->setObjectName("readoutValue");
        QLabel* u = new QLabel(unit, left);u->setObjectName("readoutUnit");
        row->addWidget(l); row->addStretch();
        row->addWidget(valPtr); row->addWidget(u);
        ll->addLayout(row);
    };

    ll->addWidget(sName);
    ll->addWidget(sType);
    ll->addWidget(survStatusBadge);
    ll->addWidget(sep1);
    ll->addWidget(teleLabel);
    makeReadout("Altitude",  survAltVal,     "m");
    makeReadout("Speed",     survSpeedVal,   "m/s");
    makeReadout("Battery",   survBatteryVal, "%");

    survBatteryBar = new QProgressBar(left);
    survBatteryBar->setObjectName("batteryBarSurv");
    survBatteryBar->setRange(0,100); survBatteryBar->setValue(100);
    survBatteryBar->setFixedHeight(6); survBatteryBar->setTextVisible(false);
    ll->addWidget(survBatteryBar);

    survCoordLabel = new QLabel("GPS: --", left);
    survCoordLabel->setObjectName("coordLabel");
    ll->addWidget(survCoordLabel);

    QFrame* sep2 = new QFrame(left);
    sep2->setFrameShape(QFrame::HLine);
    sep2->setObjectName("sep");
    ll->addWidget(sep2);

    QLabel* camLabel = new QLabel("OPTICS STATUS", left);
    camLabel->setObjectName("sectionLabel");
    ll->addWidget(camLabel);

    survZoomLabel = new QLabel("Zoom: 1x", left);
    survZoomLabel->setObjectName("survStat");
    survMissionLabel = new QLabel("Recording: OFF  |  IR: OFF", left);
    survMissionLabel->setObjectName("survStat");
    ll->addWidget(survZoomLabel);
    ll->addWidget(survMissionLabel);

    QFrame* sep3 = new QFrame(left);
    sep3->setFrameShape(QFrame::HLine);
    sep3->setObjectName("sep");
    ll->addWidget(sep3);

    QLabel* simLabel = new QLabel("SIMULATION VIEW", left);
    simLabel->setObjectName("sectionLabel");
    ll->addWidget(simLabel);

    survSimView = new DroneSimWidget(true, left);
    ll->addWidget(survSimView);

    ll->addStretch();
    lay->addWidget(left);

    QWidget* right = new QWidget(tab);
    right->setObjectName("survRightPanel");
    QVBoxLayout* rl = new QVBoxLayout(right);
    rl->setContentsMargins(24,20,24,20);
    rl->setSpacing(14);

    QLabel* pageSub = new QLabel(
        "Surveillance & reconnaissance controls — camera, IR, zoom, and target tracking", right);
    pageSub->setObjectName("pageSubtitleSurv");
    rl->addWidget(pageSub);

    QLabel* flightLabel = new QLabel("FLIGHT CONTROLS", right);
    flightLabel->setObjectName("sectionLabel");
    rl->addWidget(flightLabel);

    QHBoxLayout* flightRow = new QHBoxLayout();
    flightRow->setSpacing(10);
    survBtnTakeoff   = new QPushButton("\u25b2  TAKE OFF",       right);
    survBtnLand      = new QPushButton("\u25bc  LAND",           right);
    survBtnEmergency = new QPushButton("\u2b1b  EMERGENCY STOP", right);
    survBtnTakeoff->setObjectName("btnTakeoffSurv");
    survBtnLand->setObjectName("btnLandSurv");
    survBtnEmergency->setObjectName("btnEmergency");
    for (auto* b : {survBtnTakeoff, survBtnLand, survBtnEmergency}) {
        b->setFixedHeight(48); b->setCursor(Qt::PointingHandCursor);
        flightRow->addWidget(b);
    }
    rl->addLayout(flightRow);
    connect(survBtnTakeoff,   &QPushButton::clicked, this, &DroneControlPanel::onSurvTakeoff);
    connect(survBtnLand,      &QPushButton::clicked, this, &DroneControlPanel::onSurvLand);
    connect(survBtnEmergency, &QPushButton::clicked, this, &DroneControlPanel::onSurvEmergencyStop);

    QLabel* moveLabel = new QLabel("MOVEMENT CONTROLS", right);
    moveLabel->setObjectName("sectionLabel");
    rl->addWidget(moveLabel);

    QGridLayout* dpad = new QGridLayout();
    dpad->setSpacing(6);
    survBtnForward = new QPushButton("\u25b2  Forward", right);
    survBtnBack    = new QPushButton("\u25bc  Back",    right);
    survBtnLeft    = new QPushButton("\u25c0  Left",    right);
    survBtnRight   = new QPushButton("\u25b6  Right",   right);
    survBtnUp      = new QPushButton("\u2191  Up",      right);
    survBtnDown    = new QPushButton("\u2193  Down",    right);
    for (auto* b : {survBtnForward, survBtnBack, survBtnLeft, survBtnRight, survBtnUp, survBtnDown}) {
        b->setObjectName("btnMoveSurv");
        b->setFixedHeight(36); b->setCursor(Qt::PointingHandCursor);
    }
    dpad->addWidget(survBtnUp,      0, 0);
    dpad->addWidget(survBtnForward, 0, 1);
    dpad->addWidget(survBtnLeft,    1, 0);
    dpad->addWidget(survBtnRight,   1, 2);
    dpad->addWidget(survBtnDown,    2, 0);
    dpad->addWidget(survBtnBack,    2, 1);
    rl->addLayout(dpad);
    connect(survBtnForward, &QPushButton::clicked, this, &DroneControlPanel::onSurvMoveForward);
    connect(survBtnBack,    &QPushButton::clicked, this, &DroneControlPanel::onSurvMoveBack);
    connect(survBtnLeft,    &QPushButton::clicked, this, &DroneControlPanel::onSurvMoveLeft);
    connect(survBtnRight,   &QPushButton::clicked, this, &DroneControlPanel::onSurvMoveRight);
    connect(survBtnUp,      &QPushButton::clicked, this, &DroneControlPanel::onSurvMoveUp);
    connect(survBtnDown,    &QPushButton::clicked, this, &DroneControlPanel::onSurvMoveDown);

    QLabel* camCtrlLabel = new QLabel("CAMERA & OPTICS", right);
    camCtrlLabel->setObjectName("sectionLabel");
    rl->addWidget(camCtrlLabel);

    QHBoxLayout* camRow1 = new QHBoxLayout();
    camRow1->setSpacing(8);
    btnZoomIn    = new QPushButton("Zoom In  +",   right);
    btnZoomOut   = new QPushButton("Zoom Out  -",  right);
    btnRecording = new QPushButton("Record OFF",   right);
    btnIR        = new QPushButton("IR Vision OFF",right);
    btnZoomIn->setObjectName("btnSurvCam");
    btnZoomOut->setObjectName("btnSurvCam");
    btnRecording->setObjectName("btnSurvToggle");
    btnIR->setObjectName("btnSurvToggle");
    for (auto* b : {btnZoomIn, btnZoomOut, btnRecording, btnIR}) {
        b->setFixedHeight(36); b->setCursor(Qt::PointingHandCursor);
        camRow1->addWidget(b);
    }
    rl->addLayout(camRow1);
    connect(btnZoomIn,    &QPushButton::clicked, this, &DroneControlPanel::onZoomIn);
    connect(btnZoomOut,   &QPushButton::clicked, this, &DroneControlPanel::onZoomOut);
    connect(btnRecording, &QPushButton::clicked, this, &DroneControlPanel::onToggleRecording);
    connect(btnIR,        &QPushButton::clicked, this, &DroneControlPanel::onToggleIR);

    QLabel* missionLabel = new QLabel("MISSION & TRACKING", right);
    missionLabel->setObjectName("sectionLabel");
    rl->addWidget(missionLabel);

    QHBoxLayout* missionRow = new QHBoxLayout();
    missionRow->setSpacing(10);
    btnSurvTracking = new QPushButton("Target Track OFF", right);
    btnSurvTracking->setObjectName("btnSurvToggle");
    btnSurvTracking->setFixedHeight(36);
    btnSurvTracking->setCursor(Qt::PointingHandCursor);
    survModeCombo = new QComboBox(right);
    survModeCombo->setObjectName("navCombo");
    survModeCombo->addItems({"Patrol", "Perimeter Scan", "Target Follow", "Stealth Mode", "Return-to-Base"});
    survModeCombo->setFixedHeight(36);
    missionRow->addWidget(btnSurvTracking);
    missionRow->addWidget(survModeCombo, 1);
    rl->addLayout(missionRow);
    connect(btnSurvTracking, &QPushButton::clicked, this, &DroneControlPanel::onToggleSurvTracking);

    QLabel* paramsLabel = new QLabel("FLIGHT PARAMETERS", right);
    paramsLabel->setObjectName("sectionLabel");
    rl->addWidget(paramsLabel);

    QGridLayout* sliders = new QGridLayout();
    sliders->setHorizontalSpacing(16); sliders->setVerticalSpacing(6);
    QLabel* altLbl = new QLabel("Target Altitude", right); altLbl->setObjectName("readoutLabel");
    survAltSliderLabel = new QLabel("0 m", right); survAltSliderLabel->setObjectName("sliderVal");
    survAltSlider = new QSlider(Qt::Horizontal, right);
    survAltSlider->setRange(0, 500); survAltSlider->setValue(0); survAltSlider->setObjectName("paramSliderSurv");
    QLabel* spdLbl = new QLabel("Target Speed", right); spdLbl->setObjectName("readoutLabel");
    survSpeedSliderLabel = new QLabel("0 m/s", right); survSpeedSliderLabel->setObjectName("sliderVal");
    survSpeedSlider = new QSlider(Qt::Horizontal, right);
    survSpeedSlider->setRange(0, 50); survSpeedSlider->setValue(0); survSpeedSlider->setObjectName("paramSliderSurv");
    sliders->addWidget(altLbl,             0,0); sliders->addWidget(survAltSlider,    0,1); sliders->addWidget(survAltSliderLabel,   0,2);
    sliders->addWidget(spdLbl,             1,0); sliders->addWidget(survSpeedSlider,   1,1); sliders->addWidget(survSpeedSliderLabel, 1,2);
    rl->addLayout(sliders);
    connect(survAltSlider,   &QSlider::valueChanged, this, &DroneControlPanel::onSurvAltitudeChanged);
    connect(survSpeedSlider, &QSlider::valueChanged, this, &DroneControlPanel::onSurvSpeedChanged);

    QLabel* logLabel = new QLabel("MISSION LOG", right);
    logLabel->setObjectName("sectionLabel");
    rl->addWidget(logLabel);
    survCommandLog = new QListWidget(right);
    survCommandLog->setObjectName("commandLog");
    survCommandLog->setFrameShape(QFrame::NoFrame);
    rl->addWidget(survCommandLog, 1);

    lay->addWidget(right, 1);
    return tab;
}

// ============================================================
//  Standard Drone Slots
// ============================================================
void DroneControlPanel::onTakeoff() {
    if (simView->isFlying()) {
        QMessageBox::warning(this, "Already Airborne",
            "Drone is already in the air!\nCannot take off while already flying.");
        addCommandLog("TAKEOFF refused — already airborne", "WARN");
        return;
    }
    if (currentState.battery <= 10) {
        addCommandLog("TAKEOFF refused — battery too low", "WARN");
        return;
    }
    controller->commandTakeoff(droneId);
    simView->setFlying(true);
    simView->moveDir(0, 0, 15);
    addCommandLog("TAKEOFF command issued");
    emit logEvent(currentState.name + " took off", "INFO");
    updateButtonStates();
}

void DroneControlPanel::onLand() {
    if (!simView->isFlying()) {
        QMessageBox::information(this, "Already Landed",
            "Drone is already on the ground!\nCannot land — already landed.");
        addCommandLog("LAND refused — already on ground", "WARN");
        return;
    }
    controller->commandLand(droneId);
    simView->setFlying(false);
    addCommandLog("LAND command issued");
    emit logEvent(currentState.name + " landed", "INFO");
    updateButtonStates();
}

void DroneControlPanel::onEmergencyStop() {
    controller->commandEmergencyStop(droneId);
    simView->setFlying(false);
    addCommandLog("!!! EMERGENCY STOP !!!", "WARN");
    emit logEvent(currentState.name + " EMERGENCY STOP", "WARN");
    updateButtonStates();
}

void DroneControlPanel::onMoveForward() {
    if (!simView->isFlying()) { addCommandLog("Cannot move — not airborne", "WARN"); return; }
    controller->commandMove(droneId,  0.0f,  1.0f, 0.0f);
    simView->moveDir( 0,  1, 0);
    addCommandLog("Move Forward");
    altitudeVal->setText(QString::number(simView->altitude(), 'f', 1));
}
void DroneControlPanel::onMoveBack() {
    if (!simView->isFlying()) { addCommandLog("Cannot move — not airborne", "WARN"); return; }
    controller->commandMove(droneId,  0.0f, -1.0f, 0.0f);
    simView->moveDir( 0, -1, 0);
    addCommandLog("Move Back");
    altitudeVal->setText(QString::number(simView->altitude(), 'f', 1));
}
void DroneControlPanel::onMoveLeft() {
    if (!simView->isFlying()) { addCommandLog("Cannot move — not airborne", "WARN"); return; }
    controller->commandMove(droneId, -1.0f,  0.0f, 0.0f);
    simView->moveDir(-1,  0, 0);
    addCommandLog("Move Left");
    altitudeVal->setText(QString::number(simView->altitude(), 'f', 1));
}
void DroneControlPanel::onMoveRight() {
    if (!simView->isFlying()) { addCommandLog("Cannot move — not airborne", "WARN"); return; }
    controller->commandMove(droneId,  1.0f,  0.0f, 0.0f);
    simView->moveDir( 1,  0, 0);
    addCommandLog("Move Right");
    altitudeVal->setText(QString::number(simView->altitude(), 'f', 1));
}
void DroneControlPanel::onMoveUp() {
    if (!simView->isFlying()) { addCommandLog("Cannot move — not airborne", "WARN"); return; }
    controller->commandMove(droneId,  0.0f,  0.0f, 2.0f);
    simView->moveDir( 0,  0, 2);
    addCommandLog(QString("Move Up  Alt: %1 m").arg(simView->altitude(), 0, 'f', 1));
    altitudeVal->setText(QString::number(simView->altitude(), 'f', 1));
}
void DroneControlPanel::onMoveDown() {
    if (!simView->isFlying()) { addCommandLog("Cannot move — not airborne", "WARN"); return; }
    controller->commandMove(droneId,  0.0f,  0.0f,-2.0f);
    simView->moveDir( 0,  0,-2);
    addCommandLog(QString("Move Down  Alt: %1 m").arg(simView->altitude(), 0, 'f', 1));
    altitudeVal->setText(QString::number(simView->altitude(), 'f', 1));
}

void DroneControlPanel::onToggleCamera() {
    cameraOn = !cameraOn;
    btnCamera->setText(cameraOn ? "Camera ON" : "Camera OFF");
    btnCamera->setObjectName(cameraOn ? "btnToggleOn" : "btnToggle");
    btnCamera->style()->unpolish(btnCamera);
    btnCamera->style()->polish(btnCamera);
    controller->commandToggleCamera(droneId);
    addCommandLog(cameraOn ? "Camera ON" : "Camera OFF");
}

void DroneControlPanel::onToggleTracking() {
    trackingOn = !trackingOn;
    btnTracking->setText(trackingOn ? "Tracking ON" : "Tracking OFF");
    btnTracking->setObjectName(trackingOn ? "btnToggleOn" : "btnToggle");
    btnTracking->style()->unpolish(btnTracking);
    btnTracking->style()->polish(btnTracking);
    controller->commandToggleTracking(droneId);
    addCommandLog(trackingOn ? "Tracking ENABLED" : "Tracking DISABLED");
}

void DroneControlPanel::onAltitudeChanged(int v) {
    altSliderLabel->setText(QString("%1 m").arg(v));
    controller->commandSetAltitude(droneId, (float)v);
}
void DroneControlPanel::onSpeedChanged(int v) {
    speedSliderLabel->setText(QString("%1 m/s").arg(v));
    controller->commandSetSpeed(droneId, (float)v);
}

// ============================================================
//  Surveillance Drone Slots
// ============================================================
void DroneControlPanel::onSurvTakeoff() {
    if (survSimView->isFlying()) {
        QMessageBox::warning(this, "Already Airborne",
            "Surveillance Drone is already in the air!\nCannot take off — already flying.");
        addSurvCommandLog("TAKEOFF refused — already airborne", "WARN");
        return;
    }
    survSimView->setFlying(true);
    survSimView->moveDir(0, 0, 20);
    addSurvCommandLog("TAKEOFF command issued");
    emit logEvent("Surveillance Drone took off", "INFO");
    updateSurvButtonStates();
    updateSurvStatusBadge();
}

void DroneControlPanel::onSurvLand() {
    if (!survSimView->isFlying()) {
        QMessageBox::information(this, "Already Landed",
            "Surveillance Drone is already on the ground!\nCannot land — already landed.");
        addSurvCommandLog("LAND refused — already on ground", "WARN");
        return;
    }
    survSimView->setFlying(false);
    addSurvCommandLog("LAND command issued");
    emit logEvent("Surveillance Drone landed", "INFO");
    updateSurvButtonStates();
    updateSurvStatusBadge();
}

void DroneControlPanel::onSurvEmergencyStop() {
    survSimView->setFlying(false);
    addSurvCommandLog("!!! EMERGENCY STOP !!!", "WARN");
    emit logEvent("Surveillance Drone EMERGENCY STOP", "WARN");
    updateSurvButtonStates();
    updateSurvStatusBadge();
}

void DroneControlPanel::onSurvMoveForward() {
    if (!survSimView->isFlying()) { addSurvCommandLog("Cannot move — not airborne", "WARN"); return; }
    survSimView->moveDir( 0,  1, 0);
    addSurvCommandLog("Move Forward");
    survAltVal->setText(QString::number(survSimView->altitude(), 'f', 1));
}
void DroneControlPanel::onSurvMoveBack() {
    if (!survSimView->isFlying()) { addSurvCommandLog("Cannot move — not airborne", "WARN"); return; }
    survSimView->moveDir( 0, -1, 0);
    addSurvCommandLog("Move Back");
    survAltVal->setText(QString::number(survSimView->altitude(), 'f', 1));
}
void DroneControlPanel::onSurvMoveLeft() {
    if (!survSimView->isFlying()) { addSurvCommandLog("Cannot move — not airborne", "WARN"); return; }
    survSimView->moveDir(-1,  0, 0);
    addSurvCommandLog("Move Left");
    survAltVal->setText(QString::number(survSimView->altitude(), 'f', 1));
}
void DroneControlPanel::onSurvMoveRight() {
    if (!survSimView->isFlying()) { addSurvCommandLog("Cannot move — not airborne", "WARN"); return; }
    survSimView->moveDir( 1,  0, 0);
    addSurvCommandLog("Move Right");
    survAltVal->setText(QString::number(survSimView->altitude(), 'f', 1));
}
void DroneControlPanel::onSurvMoveUp() {
    if (!survSimView->isFlying()) { addSurvCommandLog("Cannot move — not airborne", "WARN"); return; }
    survSimView->moveDir( 0,  0, 2);
    addSurvCommandLog(QString("Move Up  Alt: %1 m").arg(survSimView->altitude(), 0, 'f', 1));
    survAltVal->setText(QString::number(survSimView->altitude(), 'f', 1));
}
void DroneControlPanel::onSurvMoveDown() {
    if (!survSimView->isFlying()) { addSurvCommandLog("Cannot move — not airborne", "WARN"); return; }
    survSimView->moveDir( 0,  0,-2);
    addSurvCommandLog(QString("Move Down  Alt: %1 m").arg(survSimView->altitude(), 0, 'f', 1));
    survAltVal->setText(QString::number(survSimView->altitude(), 'f', 1));
}

void DroneControlPanel::onZoomIn() {
    if (zoomLevel < 10) {
        zoomLevel++;
        survZoomLabel->setText(QString("Zoom: %1x").arg(zoomLevel));
        addSurvCommandLog(QString("Zoom IN -> %1x").arg(zoomLevel));
    } else {
        addSurvCommandLog("Zoom at maximum (10x)", "WARN");
    }
}

void DroneControlPanel::onZoomOut() {
    if (zoomLevel > 1) {
        zoomLevel--;
        survZoomLabel->setText(QString("Zoom: %1x").arg(zoomLevel));
        addSurvCommandLog(QString("Zoom OUT -> %1x").arg(zoomLevel));
    } else {
        addSurvCommandLog("Zoom at minimum (1x)", "WARN");
    }
}

void DroneControlPanel::onToggleRecording() {
    survRecording = !survRecording;
    btnRecording->setText(survRecording ? "Record ON" : "Record OFF");
    btnRecording->setObjectName(survRecording ? "btnSurvToggleOn" : "btnSurvToggle");
    btnRecording->style()->unpolish(btnRecording);
    btnRecording->style()->polish(btnRecording);
    // ── FIX: call via this pointer so compiler finds the member function ──
    DroneControlPanel::updateSurvMissionLabel();
    addSurvCommandLog(survRecording ? "Video Recording STARTED" : "Video Recording STOPPED");
}

void DroneControlPanel::onToggleIR() {
    survIROn = !survIROn;
    btnIR->setText(survIROn ? "IR Vision ON" : "IR Vision OFF");
    btnIR->setObjectName(survIROn ? "btnSurvToggleOn" : "btnSurvToggle");
    btnIR->style()->unpolish(btnIR);
    btnIR->style()->polish(btnIR);
    // ── FIX: call via this pointer so compiler finds the member function ──
    DroneControlPanel::updateSurvMissionLabel();
    addSurvCommandLog(survIROn ? "IR Vision ENABLED" : "IR Vision DISABLED");
}

void DroneControlPanel::onToggleSurvTracking() {
    survTrackingOn = !survTrackingOn;
    btnSurvTracking->setText(survTrackingOn ? "Target Track ON" : "Target Track OFF");
    btnSurvTracking->setObjectName(survTrackingOn ? "btnSurvToggleOn" : "btnSurvToggle");
    btnSurvTracking->style()->unpolish(btnSurvTracking);
    btnSurvTracking->style()->polish(btnSurvTracking);
    addSurvCommandLog(survTrackingOn ? "Target Tracking ENABLED" : "Target Tracking DISABLED");
}

void DroneControlPanel::onSurvAltitudeChanged(int v) { survAltSliderLabel->setText(QString("%1 m").arg(v)); }
void DroneControlPanel::onSurvSpeedChanged(int v)    { survSpeedSliderLabel->setText(QString("%1 m/s").arg(v)); }

// ============================================================
//  Device update handler
// ============================================================
void DroneControlPanel::onDeviceUpdated(const DeviceInfo& device) {
    if (device.id != droneId) return;
    currentState = device;
    refreshDisplay();
}

// ============================================================
//  Standard Drone Helpers
// ============================================================
void DroneControlPanel::refreshDisplay() {
    altitudeVal->setText(QString::number(currentState.altitude, 'f', 1));
    speedVal->setText(QString::number(currentState.speed, 'f', 1));
    batteryVal->setText(QString::number(currentState.battery));
    batteryBar->setValue(currentState.battery);
    coordLabel->setText("GPS: simulated position");
    survAltVal->setText(QString::number(currentState.altitude, 'f', 1));
    survSpeedVal->setText(QString::number(currentState.speed, 'f', 1));
    survBatteryVal->setText(QString::number(currentState.battery));
    survBatteryBar->setValue(currentState.battery);
    survCoordLabel->setText("GPS: simulated position");
    updateStatusBadge();
    updateButtonStates();
    updateBatteryColor();
    updateSurvStatusBadge();
    updateSurvButtonStates();
}

void DroneControlPanel::updateStatusBadge() {
    bool flying  = simView->isFlying();
    bool offline = currentState.battery <= 0;
    if (offline) {
        statusBadge->setText("OFFLINE");
        statusBadge->setObjectName("statusBadgeOffline");
    } else if (flying) {
        statusBadge->setText("FLYING");
        statusBadge->setObjectName("statusBadgeFlying");
    } else {
        statusBadge->setText("STANDBY");
        statusBadge->setObjectName("statusBadgeStandby");
    }
    statusBadge->style()->unpolish(statusBadge);
    statusBadge->style()->polish(statusBadge);
}

void DroneControlPanel::updateButtonStates() {
    bool flying   = simView->isFlying();
    bool haspower = currentState.battery > 10;
    btnTakeoff->setEnabled(!flying && haspower);
    btnLand->setEnabled(flying);
    btnEmergency->setEnabled(flying);
    for (auto* b : {btnForward, btnBack, btnLeft, btnRight, btnUp, btnDown})
        b->setEnabled(flying);
}

void DroneControlPanel::updateBatteryColor() {
    int pct = currentState.battery;
    QString c = pct > 50 ? "#3fb950" : pct > 20 ? "#d29922" : "#f85149";
    QString ss = QString("QProgressBar { background:#21262d; border-radius:3px; border:none; }"
                         "QProgressBar::chunk { background:%1; border-radius:3px; }").arg(c);
    batteryBar->setStyleSheet(ss);
    survBatteryBar->setStyleSheet(ss);
}

void DroneControlPanel::addCommandLog(const QString& msg, const QString& type) {
    QString time   = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString prefix = (type == "WARN") ? "!" : ">";
    auto* item = new QListWidgetItem(QString("[%1] %2 %3").arg(time, prefix, msg));
    item->setForeground(type == "WARN" ? QColor("#d29922") : QColor("#3fb950"));
    commandLog->insertItem(0, item);
    while (commandLog->count() > 50) delete commandLog->takeItem(commandLog->count()-1);
    emit logEvent(currentState.name + ": " + msg, type == "WARN" ? "WARN" : "INFO");
}

// ============================================================
//  Surveillance Drone Helpers
// ============================================================
void DroneControlPanel::updateSurvStatusBadge() {
    bool flying = survSimView->isFlying();
    if (flying) {
        survStatusBadge->setText("ACTIVE");
        survStatusBadge->setObjectName("statusBadgeSurvActive");
    } else {
        survStatusBadge->setText("STANDBY");
        survStatusBadge->setObjectName("statusBadgeStandby");
    }
    survStatusBadge->style()->unpolish(survStatusBadge);
    survStatusBadge->style()->polish(survStatusBadge);
}

void DroneControlPanel::updateSurvButtonStates() {
    bool flying = survSimView->isFlying();
    survBtnTakeoff->setEnabled(!flying);
    survBtnLand->setEnabled(flying);
    survBtnEmergency->setEnabled(flying);
    for (auto* b : {survBtnForward, survBtnBack, survBtnLeft, survBtnRight, survBtnUp, survBtnDown})
        b->setEnabled(flying);
    btnZoomIn->setEnabled(flying);
    btnZoomOut->setEnabled(flying);
    btnRecording->setEnabled(flying);
    btnIR->setEnabled(flying);
    btnSurvTracking->setEnabled(flying);
}

// ── FIX: Definition placed BEFORE any call site in translation unit ──
void DroneControlPanel::updateSurvMissionLabel() {
    survMissionLabel->setText(
        QString("Recording: %1  |  IR: %2")
            .arg(survRecording ? "ON" : "OFF")
            .arg(survIROn      ? "ON" : "OFF"));
}

void DroneControlPanel::addSurvCommandLog(const QString& msg, const QString& type) {
    QString time   = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString prefix = (type == "WARN") ? "!" : ">";
    auto* item = new QListWidgetItem(QString("[%1] %2 %3").arg(time, prefix, msg));
    item->setForeground(type == "WARN" ? QColor("#d29922") : QColor("#a78bfa"));
    survCommandLog->insertItem(0, item);
    while (survCommandLog->count() > 50) delete survCommandLog->takeItem(survCommandLog->count()-1);
    emit logEvent("SurvDrone: " + msg, type == "WARN" ? "WARN" : "INFO");
}

// ============================================================
//  applyStyles
// ============================================================
void DroneControlPanel::applyStyles() {
    setStyleSheet(R"(
        QWidget { background:#0d1117; color:#e6edf3;
                  font-family:"Segoe UI",sans-serif; font-size:13px; }

        QWidget#headerBar {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0,
                stop:0 #4c1d95, stop:1 #3b0764);
            border-bottom: 2px solid #a78bfa; }
        QLabel#logoIcon  { font-size:30px; color:#ffffff; font-weight:700; }
        QLabel#logoTitle { font-size:18px; font-weight:800; color:#ffffff; }
        QLabel#logoSub   { font-size:12px; font-weight:700; color:#e9d5ff; letter-spacing:1px; }

        QTabWidget#droneTabWidget::pane { border:none; background:#0d1117; }
        QTabWidget#droneTabWidget > QTabBar::tab {
            background:#161b22; color:#7d8590;
            border:1px solid #30363d; border-bottom:none;
            padding:10px 22px; font-size:13px; font-weight:600;
            border-top-left-radius:6px; border-top-right-radius:6px; margin-right:4px; }
        QTabWidget#droneTabWidget > QTabBar::tab:selected {
            background:#0d1117; color:#a78bfa;
            border-color:#7c3aed; border-bottom:2px solid #7c3aed; }
        QTabWidget#droneTabWidget > QTabBar::tab:hover:!selected {
            color:#e6edf3; background:#1c2128; }

        QWidget#leftPanel, QWidget#survLeftPanel {
            background:#161b22; border-right:1px solid #21262d; }
        QWidget#rightPanel, QWidget#survRightPanel { background:#0d1117; }

        QLabel#droneName     { font-size:16px; font-weight:700; color:#e6edf3; }
        QLabel#droneType     { font-size:11px; color:#3fb950; font-weight:600; }
        QLabel#survDroneType { font-size:11px; color:#a78bfa; font-weight:600; }
        QLabel#pageSubtitle     { color:#7d8590; font-size:12px; }
        QLabel#pageSubtitleSurv { color:#8b5cf6; font-size:12px; }
        QLabel#sectionLabel  { color:#484f58; font-size:10px; font-weight:700; letter-spacing:1px; }
        QLabel#readoutLabel  { color:#7d8590; font-size:12px; }
        QLabel#readoutValue  { color:#e6edf3; font-size:14px; font-weight:600; }
        QLabel#readoutUnit   { color:#484f58; font-size:11px; }
        QLabel#coordLabel    { color:#484f58; font-size:10px; font-family:"Consolas",monospace; }
        QLabel#sliderVal     { color:#7c3aed; font-size:12px; min-width:52px; }
        QLabel#survStat      { color:#8b5cf6; font-size:11px; font-family:"Consolas",monospace; }

        QFrame#sep { color:#21262d; background:#21262d; max-height:1px; }

        QLabel#statusBadgeStandby {
            background:#1c2128; color:#7d8590;
            border:1px solid #30363d; border-radius:6px; font-size:12px; font-weight:600; }
        QLabel#statusBadgeFlying {
            background:#0d2a0d; color:#3fb950;
            border:1px solid #238636; border-radius:6px; font-size:12px; font-weight:600; }
        QLabel#statusBadgeSurvActive {
            background:#1e0938; color:#a78bfa;
            border:1px solid #7c3aed; border-radius:6px; font-size:12px; font-weight:600; }
        QLabel#statusBadgeOffline {
            background:#2d0d0d; color:#f85149;
            border:1px solid #6e2020; border-radius:6px; font-size:12px; font-weight:600; }

        QPushButton#btnTakeoff {
            background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #238636,stop:1 #196127);
            color:#fff; border:none; border-radius:8px; font-size:14px; font-weight:700; }
        QPushButton#btnTakeoff:hover    { background:#2ea043; }
        QPushButton#btnTakeoff:disabled { background:#21262d; color:#484f58; }

        QPushButton#btnLand {
            background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #1f6feb,stop:1 #155ab2);
            color:#fff; border:none; border-radius:8px; font-size:14px; font-weight:700; }
        QPushButton#btnLand:hover    { background:#388bfd; }
        QPushButton#btnLand:disabled { background:#21262d; color:#484f58; }

        QPushButton#btnTakeoffSurv {
            background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #7c3aed,stop:1 #5b21b6);
            color:#fff; border:none; border-radius:8px; font-size:14px; font-weight:700; }
        QPushButton#btnTakeoffSurv:hover    { background:#8b5cf6; }
        QPushButton#btnTakeoffSurv:disabled { background:#21262d; color:#484f58; }

        QPushButton#btnLandSurv {
            background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #4c1d95,stop:1 #2e1065);
            color:#e6edf3; border:1px solid #7c3aed; border-radius:8px; font-size:14px; font-weight:700; }
        QPushButton#btnLandSurv:hover    { background:#6d28d9; border-color:#a78bfa; }
        QPushButton#btnLandSurv:disabled { background:#21262d; color:#484f58; border:none; }

        QPushButton#btnEmergency {
            background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #b91c1c,stop:1 #7f1d1d);
            color:#fff; border:none; border-radius:8px; font-size:14px; font-weight:700; }
        QPushButton#btnEmergency:hover    { background:#dc2626; }
        QPushButton#btnEmergency:disabled { background:#21262d; color:#484f58; }

        QPushButton#btnMove {
            background:#1c2128; color:#e6edf3;
            border:1px solid #30363d; border-radius:6px; font-size:12px; }
        QPushButton#btnMove:hover    { background:#1f6feb; border-color:#388bfd; }
        QPushButton#btnMove:disabled { background:#161b22; color:#484f58; }

        QPushButton#btnMoveSurv {
            background:#1c2128; color:#e6edf3;
            border:1px solid #30363d; border-radius:6px; font-size:12px; }
        QPushButton#btnMoveSurv:hover    { background:#6d28d9; border-color:#7c3aed; }
        QPushButton#btnMoveSurv:disabled { background:#161b22; color:#484f58; }

        QPushButton#btnToggle {
            background:#1c2128; color:#7d8590;
            border:1px solid #30363d; border-radius:6px; font-size:12px; }
        QPushButton#btnToggle:hover { color:#e6edf3; }
        QPushButton#btnToggleOn {
            background:#0d2a0d; color:#3fb950;
            border:1px solid #238636; border-radius:6px; font-size:12px; }

        QPushButton#btnSurvCam {
            background:#1c2128; color:#a78bfa;
            border:1px solid #7c3aed; border-radius:6px; font-size:12px; }
        QPushButton#btnSurvCam:hover    { background:#4c1d95; color:#e6edf3; }
        QPushButton#btnSurvCam:disabled { background:#161b22; color:#484f58; border-color:#30363d; }

        QPushButton#btnSurvToggle {
            background:#1c2128; color:#7d8590;
            border:1px solid #30363d; border-radius:6px; font-size:12px; }
        QPushButton#btnSurvToggle:hover    { color:#a78bfa; border-color:#7c3aed; }
        QPushButton#btnSurvToggle:disabled { background:#161b22; color:#484f58; }
        QPushButton#btnSurvToggleOn {
            background:#1e0938; color:#a78bfa;
            border:1px solid #7c3aed; border-radius:6px; font-size:12px; }

        QComboBox#navCombo {
            background:#1c2128; border:1px solid #30363d;
            border-radius:6px; color:#e6edf3; padding:4px 8px; }
        QComboBox#navCombo:hover { border-color:#7c3aed; }
        QComboBox QAbstractItemView {
            background:#161b22; border:1px solid #30363d;
            color:#e6edf3; selection-background-color:#7c3aed; }

        QSlider#paramSlider::groove:horizontal    { background:#21262d; height:6px; border-radius:3px; }
        QSlider#paramSlider::handle:horizontal    { background:#388bfd; width:14px; height:14px; margin:-4px 0; border-radius:7px; }
        QSlider#paramSlider::sub-page:horizontal  { background:#1f6feb; border-radius:3px; }

        QSlider#paramSliderSurv::groove:horizontal   { background:#21262d; height:6px; border-radius:3px; }
        QSlider#paramSliderSurv::handle:horizontal   { background:#8b5cf6; width:14px; height:14px; margin:-4px 0; border-radius:7px; }
        QSlider#paramSliderSurv::sub-page:horizontal { background:#7c3aed; border-radius:3px; }

        QProgressBar#batteryBar, QProgressBar#batteryBarSurv {
            background:#21262d; border-radius:3px; border:none; }

        QListWidget#commandLog {
            background:#0d1117; border:1px solid #21262d; border-radius:6px;
            font-family:"Cascadia Code","Consolas",monospace; font-size:11px; }
        QListWidget#commandLog::item          { padding:3px 12px; }
        QListWidget#commandLog::item:selected { background:#1c2128; }

        QScrollBar:vertical { background:#161b22; width:6px; border:none; }
        QScrollBar::handle:vertical { background:#30363d; border-radius:3px; min-height:20px; }
        QScrollBar::handle:vertical:hover { background:#7c3aed; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
    )");
}