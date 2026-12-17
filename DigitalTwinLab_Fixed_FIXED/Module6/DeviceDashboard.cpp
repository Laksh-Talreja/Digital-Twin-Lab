#include <QInputDialog>
#include <QMessageBox>
#include "DeviceDashboard.h"
#include <QProgressBar>
#include <QScrollArea>
#include <QTimer>

// ============================================================
//  DeviceRow
// ============================================================
DeviceRow::DeviceRow(const DeviceInfo& info, QWidget* parent)
    : QFrame(parent), id(info.id), active(info.active)
{
    setObjectName("deviceRow");
    setFixedHeight(56);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QHBoxLayout* lay = new QHBoxLayout(this);
    lay->setContentsMargins(16, 0, 16, 0);
    lay->setSpacing(12);

    // Green/grey dot shows whether the device is online.
    statusDot = new QLabel(this);
    statusDot->setFixedSize(10, 10);
    statusDot->setObjectName(active ? "dotActive" : "dotInactive");

    // Device name and type stacked vertically.
    QVBoxLayout* info_col = new QVBoxLayout();
    info_col->setSpacing(2);
    nameLabel = new QLabel(info.name, this);
    nameLabel->setObjectName("devName");
    typeLabel = new QLabel(info.type, this);
    typeLabel->setObjectName("devType");
    info_col->addWidget(nameLabel);
    info_col->addWidget(typeLabel);

    // Battery progress bar (colour-coded green/amber/red).
    batteryBar = new QProgressBar(this);
    batteryBar->setObjectName("batteryBar");
    batteryBar->setRange(0, 100);
    batteryBar->setFixedWidth(80);
    batteryBar->setFixedHeight(6);
    batteryBar->setTextVisible(false);

    batteryLabel = new QLabel(this);
    batteryLabel->setObjectName("batteryLabel");
    batteryLabel->setFixedWidth(36);
    batteryLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    // "Open" button — lets the user drill into the drone control panel.
    openButton = new QPushButton("Open", this);
    openButton->setObjectName("openBtn");
    openButton->setFixedSize(52, 26);
    openButton->setCursor(Qt::PointingHandCursor);
    connect(openButton, &QPushButton::clicked,
            this, [this]{ emit openRequested(id); });

    lay->addWidget(statusDot,   0, Qt::AlignVCenter);
    lay->addLayout(info_col,    1);
    lay->addWidget(batteryBar,  0, Qt::AlignVCenter);
    lay->addWidget(batteryLabel,0, Qt::AlignVCenter);
    lay->addWidget(openButton,  0, Qt::AlignVCenter);

    refresh(info);  // apply initial values
}

void DeviceRow::refresh(const DeviceInfo& info) {
    active = info.active;
    statusDot->setObjectName(active ? "dotActive" : "dotInactive");
    statusDot->style()->unpolish(statusDot);
    statusDot->style()->polish(statusDot);

    batteryBar->setValue(info.battery);
    batteryLabel->setText(QString("%1%").arg(info.battery));
    applyBatteryColor(info.battery);
}

QString DeviceRow::deviceName() const {
    return nameLabel ? nameLabel->text() : QString();
}

void DeviceRow::applyBatteryColor(int pct) {
    // Choose colour based on remaining charge.
    QString color = pct > 50 ? "#16a34a" : pct > 20 ? "#d97706" : "#ef4444";

    QTimer::singleShot(0, this, [this, color]() {
        if (batteryBar)
            batteryBar->setStyleSheet(
                QString("QProgressBar { background:#f1f5f9; border-radius:3px; border:none; }"
                        "QProgressBar::chunk { background:%1; border-radius:3px; }").arg(color));
        if (batteryLabel)
            batteryLabel->setStyleSheet(
                QString("color:%1; font-size:11px;").arg(color));
    });
}

// ============================================================
//  DeviceDashboard
// ============================================================
DeviceDashboard::DeviceDashboard(UIController* ctrl, QWidget* parent)
    : QWidget(parent), controller(ctrl)
{
    setupUi();
    applyStyles();
    populateList();

    // Listen for live updates from the controller.
    connect(controller, &UIController::deviceUpdated,
            this, &DeviceDashboard::onDeviceUpdated);
    connect(controller, &UIController::simTickUpdated,
            this, &DeviceDashboard::onSimTickUpdated);
}

void DeviceDashboard::setupUi() {
    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(32, 28, 32, 28);
    root->setSpacing(16);

    // ── Page header ───────────────────────────────────────────
    QHBoxLayout* header = new QHBoxLayout();
    QVBoxLayout* titleCol = new QVBoxLayout();
    QLabel* title = new QLabel("Device Dashboard", this);
    title->setObjectName("pageTitle");
    QLabel* sub = new QLabel("Manage and monitor all registered devices", this);
    sub->setObjectName("pageSubtitle");
    titleCol->addWidget(title);
    titleCol->addWidget(sub);
    titleCol->setSpacing(2);

    // Active-device count badge (top-right).
    countBadge = new QLabel("0", this);
    countBadge->setObjectName("countBadge");

    header->addLayout(titleCol);
    header->addStretch();
    header->addWidget(countBadge);
    root->addLayout(header);

    // ── Toolbar: Add / Remove ─────────────────────────────────
    QHBoxLayout* toolbar = new QHBoxLayout();
    QPushButton* addBtn = new QPushButton("+ Add Device", this);
    addBtn->setObjectName("toolbarBtn");
    addBtn->setCursor(Qt::PointingHandCursor);
    QPushButton* removeBtn = new QPushButton("- Remove Last", this);
    removeBtn->setObjectName("toolbarBtnDanger");
    removeBtn->setCursor(Qt::PointingHandCursor);

    connect(addBtn,    &QPushButton::clicked, this, &DeviceDashboard::onAddDevice);
    connect(removeBtn, &QPushButton::clicked, this, &DeviceDashboard::onRemoveDevice);

    toolbar->addWidget(addBtn);
    toolbar->addWidget(removeBtn);
    toolbar->addStretch();
    root->addLayout(toolbar);

    // ── Scrollable device list ────────────────────────────────
    QWidget* panel = new QWidget(this);
    panel->setObjectName("panel");
    QVBoxLayout* panelLay = new QVBoxLayout(panel);
    panelLay->setContentsMargins(0, 0, 0, 0);
    panelLay->setSpacing(0);

    // Panel header bar with column labels.
    QWidget* panelHeader = new QWidget(panel);
    panelHeader->setObjectName("panelHeader");
    panelHeader->setFixedHeight(36);
    QHBoxLayout* phLay = new QHBoxLayout(panelHeader);
    phLay->setContentsMargins(16, 0, 16, 0);
    auto makeColLabel = [&](const QString& t) {
        QLabel* l = new QLabel(t, panelHeader);
        l->setObjectName("colLabel");
        return l;
    };
    phLay->addWidget(makeColLabel(""),         0);          // dot
    phLay->addSpacing(10);
    phLay->addWidget(makeColLabel("NAME"),      1);
    phLay->addWidget(makeColLabel("BATTERY"),   0);
    phLay->addSpacing(40);
    phLay->addWidget(makeColLabel(""),          0);          // open btn
    panelLay->addWidget(panelHeader);

    // The scroll area holds the list of DeviceRow widgets.
    QScrollArea* scroll = new QScrollArea(panel);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setObjectName("deviceScroll");

    QWidget* listContainer = new QWidget();
    listContainer->setObjectName("listContainer");
    listLayout = new QVBoxLayout(listContainer);
    listLayout->setContentsMargins(0, 0, 0, 0);
    listLayout->setSpacing(1);
    listLayout->addStretch();   // stretch at bottom keeps rows packed to the top

    scroll->setWidget(listContainer);
    panelLay->addWidget(scroll, 1);

    root->addWidget(panel, 1);
}

void DeviceDashboard::populateList() {
    // Build one DeviceRow for each device the controller knows about.
    QWidget* container = listLayout->parentWidget();
    for (const auto& info : controller->getAllDevices()) {
        auto* row = new DeviceRow(info, container);
        connect(row, &DeviceRow::openRequested,
                this, &DeviceDashboard::onOpenDevice);
        rows.append(row);
        // Insert before the stretch at the end.
        listLayout->insertWidget(listLayout->count() - 1, row);
    }

    // Update the badge with the initial active count.
    SimStats st = controller->getSimStats();
    countBadge->setText(QString::number(st.activeDevices));
}

// ── Slots ─────────────────────────────────────────────────────
void DeviceDashboard::onDeviceUpdated(const DeviceInfo& device) {
    // Find the row for this device and refresh it.
    for (auto* row : rows) {
        if (row->deviceId() == device.id) {
            row->refresh(device);
            return;
        }
    }
}

void DeviceDashboard::onSimTickUpdated(const SimStats& stats) {
    // Keep the count badge in sync with the live active-device count.
    countBadge->setText(QString::number(stats.activeDevices));
}

void DeviceDashboard::onAddDevice() {
    bool ok;
    QString name = QInputDialog::getText(this, "Add Device",
        "Device Name:", QLineEdit::Normal, "", &ok);
    if (!ok || name.trimmed().isEmpty()) return;

    QStringList types = {"Surveillance Drone", "Autonomous Drone", "Ground Sensor", "Climate Sensor"};
    QString type = QInputDialog::getItem(this, "Add Device",
        "Device Type:", types, 0, false, &ok);
    if (!ok) return;

    int newId = rows.size() + 10;
    DeviceInfo newDev{newId, name.trimmed(), type, 100, true, 0.0f, 0.0f};
    QWidget* container = listLayout->parentWidget();
    auto* row = new DeviceRow(newDev, container);
    connect(row, &DeviceRow::openRequested,
            this, &DeviceDashboard::onOpenDevice);
    rows.append(row);
    listLayout->insertWidget(listLayout->count() - 1, row);
    emit logEvent(QString("Device added: %1 (%2)").arg(newDev.name, type), "INFO");
}

void DeviceDashboard::onRemoveDevice() {
    if (rows.isEmpty()) return;

    // Build list of device names for user to choose from
    QStringList names;
    for (auto* r : rows) names << r->deviceName();
    bool ok;
    QString chosen = QInputDialog::getItem(this, "Remove Device",
        "Select device to remove:", names, names.size()-1, false, &ok);
    if (!ok || chosen.isEmpty()) return;

    int idx = -1;
    for (int i = 0; i < rows.size(); ++i)
        if (rows[i]->deviceName() == chosen) { idx = i; break; }
    if (idx < 0) return;

    auto reply = QMessageBox::question(this, "Confirm Removal",
        QString("Remove device \'%1\'?").arg(chosen),
        QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes) return;

    auto* row = rows.takeAt(idx);
    emit logEvent(QString("Device removed: %1").arg(row->deviceName()), "INFO");
    listLayout->removeWidget(row);
    delete row;
}

void DeviceDashboard::onOpenDevice(int deviceId) {
    // Forward to the parent window which will show the Drone Control Panel.
    emit openDronePanel(deviceId);
}

void DeviceDashboard::applyStyles() {
    setStyleSheet(R"(
        QWidget { background:#f0f4f8; color:#1e293b;
                  font-family:"Segoe UI","Inter",sans-serif; font-size:13px; }

        QLabel#pageTitle    { font-size:22px; font-weight:700; color:#1e1b4b; }
        QLabel#pageSubtitle { color:#64748b; font-size:13px; }
        QLabel#colLabel     { color:#7c3aed; font-size:10px; font-weight:700; letter-spacing:1px; }

        QLabel#countBadge {
            background:#ede9fe; color:#7c3aed;
            font-size:11px; font-weight:700;
            padding:2px 10px; border-radius:10px;
        }

        QPushButton#toolbarBtn {
            background:#7c3aed; color:#ffffff;
            border:none; border-radius:8px;
            padding:6px 16px; font-size:12px; font-weight:700;
        }
        QPushButton#toolbarBtn:hover { background:#6d28d9; }

        QPushButton#toolbarBtnDanger {
            background:#fff1f2; color:#be123c;
            border:1px solid #fca5a5; border-radius:8px;
            padding:6px 16px; font-size:12px; font-weight:700;
        }
        QPushButton#toolbarBtnDanger:hover { background:#ffe4e6; }

        QWidget#panel { background:#ffffff; border:1px solid #ddd6fe; border-radius:14px; }
        QWidget#panelHeader {
            background:#faf5ff;
            border-top-left-radius:14px; border-top-right-radius:14px;
            border-bottom:1px solid #ede9fe;
        }

        QFrame#deviceRow { background:#ffffff; border-bottom:1px solid #f5f3ff; }
        QFrame#deviceRow:hover { background:#faf5ff; }
        QLabel#devName { font-size:13px; color:#1e293b; font-weight:500; }
        QLabel#devType { font-size:11px; color:#94a3b8; }

        QLabel#dotActive   { background:#22c55e; border-radius:5px;
                             min-width:10px; min-height:10px;
                             max-width:10px; max-height:10px; }
        QLabel#dotInactive { background:#cbd5e1; border-radius:5px;
                             min-width:10px; min-height:10px;
                             max-width:10px; max-height:10px; }

        QPushButton#openBtn {
            background:#ede9fe; color:#5b21b6;
            border:1px solid #c4b5fd; border-radius:6px; font-size:11px;
        }
        QPushButton#openBtn:hover { background:#7c3aed; color:#ffffff; }

        QScrollBar:vertical { background:#f5f3ff; width:6px; border:none; }
        QScrollBar::handle:vertical { background:#c4b5fd; border-radius:3px; min-height:20px; }
        QScrollBar::handle:vertical:hover { background:#a78bfa; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
        QScrollArea { background:transparent; border:none; }
        QWidget#listContainer { background:#ffffff; }
    )");
}
