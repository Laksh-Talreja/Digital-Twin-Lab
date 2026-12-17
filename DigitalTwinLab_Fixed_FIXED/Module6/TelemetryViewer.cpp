#include "TelemetryViewer.h"
#include <QDateTime>
#include <QFile>
#include <QTextStream>
#include <QFileDialog>
#include <QMessageBox>

TelemetryViewer::TelemetryViewer(UIController* ctrl, QWidget* parent)
    : QWidget(parent), controller(ctrl)
{
    setupUi();
    applyStyles();
    populateTables();

    connect(controller, &UIController::sensorUpdated,
            this,       &TelemetryViewer::onSensorUpdated);
    connect(controller, &UIController::deviceUpdated,
            this,       &TelemetryViewer::onDeviceUpdated);
    connect(controller, &UIController::simTickUpdated,
            this,       &TelemetryViewer::onSimTickUpdated);
}

void TelemetryViewer::setupUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(32, 28, 32, 28);
    root->setSpacing(20);

    // Header
    QLabel* title = new QLabel("Telemetry Viewer", this);
    title->setObjectName("pageTitle");
    QLabel* sub = new QLabel("Live data feed from all devices and sensors", this);
    sub->setObjectName("pageSubtitle");
    root->addWidget(title);
    root->addWidget(sub);

    // Export button row
    QHBoxLayout* btnRow = new QHBoxLayout();
    QPushButton* exportBtn = new QPushButton("⬇  Export CSV", this);
    exportBtn->setObjectName("exportBtn");
    exportBtn->setCursor(Qt::PointingHandCursor);
    connect(exportBtn, &QPushButton::clicked, this, &TelemetryViewer::onExportClicked);
    btnRow->addStretch();
    btnRow->addWidget(exportBtn);
    root->addLayout(btnRow);

    // Tab widget
    tabs = new QTabWidget(this);
    tabs->setObjectName("telemetryTabs");

    // ── Drone tab ──────────────────────────────────────────
    QWidget* droneTab = new QWidget();
    auto* dLay = new QVBoxLayout(droneTab);
    dLay->setContentsMargins(0, 12, 0, 0);
    droneTable = new QTableWidget(0, DC_COUNT, droneTab);
    droneTable->setObjectName("telTable");
    droneTable->setHorizontalHeaderLabels({"ID", "Name", "Type", "Battery %", "Altitude (m)", "Speed", "Status"});
    droneTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    droneTable->horizontalHeader()->setSectionResizeMode(DC_ID, QHeaderView::ResizeToContents);
    droneTable->verticalHeader()->setVisible(false);
    droneTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    droneTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    droneTable->setSortingEnabled(true);
    droneTable->setAlternatingRowColors(true);
    dLay->addWidget(droneTable);
    tabs->addTab(droneTab, "  ◈  Drones  ");

    // ── Sensor tab ─────────────────────────────────────────
    QWidget* sensorTab = new QWidget();
    auto* sLay = new QVBoxLayout(sensorTab);
    sLay->setContentsMargins(0, 12, 0, 0);
    sensorTable = new QTableWidget(0, SC_COUNT, sensorTab);
    sensorTable->setObjectName("telTable");
    sensorTable->setHorizontalHeaderLabels({"ID", "Name", "Type", "Temp (°C)", "Humidity %", "Pressure hPa", "Signal %", "Status"});
    sensorTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    sensorTable->horizontalHeader()->setSectionResizeMode(SC_ID, QHeaderView::ResizeToContents);
    sensorTable->verticalHeader()->setVisible(false);
    sensorTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    sensorTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    sensorTable->setSortingEnabled(true);
    sensorTable->setAlternatingRowColors(true);
    sLay->addWidget(sensorTable);
    tabs->addTab(sensorTab, "  ◉  Sensors  ");

    root->addWidget(tabs, 1);
}

void TelemetryViewer::populateTables() {
    for (const auto& d : controller->getAllDevices())
        latestDevices[d.id] = d;
    for (const auto& s : controller->getAllSensors())
        latestSensors[s.id] = s;
    refreshDroneTable();
    refreshSensorTable();
}

void TelemetryViewer::refreshDroneTable() {
    droneTable->setSortingEnabled(false);
    droneTable->setRowCount(0);
    for (const auto& d : latestDevices) {
        int row = droneTable->rowCount();
        droneTable->insertRow(row);
        auto cell = [&](int col, const QString& txt, Qt::AlignmentFlag align = Qt::AlignCenter) {
            auto* item = new QTableWidgetItem(txt);
            item->setTextAlignment(align | Qt::AlignVCenter);
            droneTable->setItem(row, col, item);
        };
        cell(DC_ID,      QString::number(d.id));
        cell(DC_NAME,    d.name,  Qt::AlignLeft);
        cell(DC_TYPE,    d.type,  Qt::AlignLeft);
        cell(DC_BATTERY, QString::number(d.battery) + "%");
        cell(DC_ALT,     QString::number(d.altitude, 'f', 1));
        cell(DC_SPEED,   QString::number(d.speed,    'f', 1));

        auto* st = new QTableWidgetItem(d.active ? "● Online" : "○ Offline");
        st->setTextAlignment(Qt::AlignCenter);
        st->setForeground(d.active ? QColor("#22c55e") : QColor("#94a3b8"));
        droneTable->setItem(row, DC_STATUS, st);

        // Battery colouring
        QColor batColor = d.battery > 50 ? QColor("#16a34a") :
                          d.battery > 20 ? QColor("#d97706") : QColor("#ef4444");
        droneTable->item(row, DC_BATTERY)->setForeground(batColor);
    }
    droneTable->setSortingEnabled(true);
}

void TelemetryViewer::refreshSensorTable() {
    sensorTable->setSortingEnabled(false);
    sensorTable->setRowCount(0);
    for (const auto& s : latestSensors) {
        int row = sensorTable->rowCount();
        sensorTable->insertRow(row);
        auto cell = [&](int col, const QString& txt, Qt::AlignmentFlag align = Qt::AlignCenter) {
            auto* item = new QTableWidgetItem(txt);
            item->setTextAlignment(align | Qt::AlignVCenter);
            sensorTable->setItem(row, col, item);
        };
        cell(SC_ID,   QString::number(s.id));
        cell(SC_NAME, s.name, Qt::AlignLeft);
        cell(SC_TYPE, s.type, Qt::AlignLeft);
        cell(SC_TEMP, QString::number(s.temperature, 'f', 1));
        cell(SC_HUM,  QString::number(s.humidity, 'f', 1));
        cell(SC_PRES, QString::number(s.pressure, 'f', 1));
        cell(SC_SIG,  QString::number(static_cast<int>(s.signalStrength)));

        auto* st = new QTableWidgetItem(s.active ? "● Online" : "○ Offline");
        st->setTextAlignment(Qt::AlignCenter);
        st->setForeground(s.active ? QColor("#22c55e") : QColor("#94a3b8"));
        sensorTable->setItem(row, SC_STATUS, st);

        // Temp colour
        QColor tc = s.temperature > 30.f ? QColor("#ef4444") :
                    s.temperature < 10.f ? QColor("#60a5fa") : QColor("#22c55e");
        sensorTable->item(row, SC_TEMP)->setForeground(tc);

        // Signal colour
        int sig = static_cast<int>(s.signalStrength);
        QColor sc2 = sig >= 80 ? QColor("#22c55e") : sig >= 50 ? QColor("#f59e0b") : QColor("#ef4444");
        sensorTable->item(row, SC_SIG)->setForeground(sc2);
    }
    sensorTable->setSortingEnabled(true);
}

void TelemetryViewer::onSensorUpdated(const SensorInfo& sensor) {
    latestSensors[sensor.id] = sensor;
    refreshSensorTable();
}

void TelemetryViewer::onDeviceUpdated(const DeviceInfo& device) {
    latestDevices[device.id] = device;
    refreshDroneTable();
}

void TelemetryViewer::onSimTickUpdated(const SimStats& /*stats*/) {
    // Refresh both tables each tick
    refreshDroneTable();
    refreshSensorTable();
}

void TelemetryViewer::onExportClicked() {
    QString path = QFileDialog::getSaveFileName(
        this, "Export Telemetry CSV", "telemetry_export.csv",
        "CSV Files (*.csv);;All Files (*)");
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export Failed", "Could not open file for writing.");
        return;
    }
    QTextStream out(&file);
    out << "--- DRONES ---\n";
    out << "ID,Name,Type,Battery,Altitude,Speed,Status\n";
    for (const auto& d : latestDevices)
        out << d.id << "," << d.name << "," << d.type << ","
            << d.battery << "," << d.altitude << "," << d.speed << ","
            << (d.active ? "Online" : "Offline") << "\n";

    out << "\n--- SENSORS ---\n";
    out << "ID,Name,Type,Temperature,Humidity,Pressure,Signal,Status\n";
    for (const auto& s : latestSensors)
        out << s.id << "," << s.name << "," << s.type << ","
            << s.temperature << "," << s.humidity << "," << s.pressure << ","
            << s.signalStrength << "," << (s.active ? "Online" : "Offline") << "\n";

    file.close();
    emit logEvent("Telemetry exported to " + path, "INFO");
    QMessageBox::information(this, "Export Successful", "Telemetry saved to:\n" + path);
}

void TelemetryViewer::applyStyles() {
    setStyleSheet(R"(
        QWidget { background:#f0f4f8; color:#1e293b;
                  font-family:"Segoe UI","Inter",sans-serif; font-size:13px; }
        QLabel#pageTitle    { font-size:22px; font-weight:700; color:#1e1b4b; }
        QLabel#pageSubtitle { color:#64748b; font-size:13px; }

        QPushButton#exportBtn {
            background:#ede9fe; color:#5b21b6;
            border:1px solid #c4b5fd; border-radius:8px;
            padding:6px 16px; font-weight:700; font-size:12px;
        }
        QPushButton#exportBtn:hover { background:#ddd6fe; }

        QTabWidget#telemetryTabs::pane {
            border:1px solid #ddd6fe; border-radius:12px;
            background:#ffffff;
        }
        QTabWidget#telemetryTabs::tab-bar { alignment: left; }
        QTabBar::tab {
            background:#f5f3ff; color:#7c3aed;
            border:1px solid #ddd6fe;
            border-bottom:none;
            border-top-left-radius:8px; border-top-right-radius:8px;
            padding:8px 20px; font-size:13px; font-weight:600;
            margin-right:2px;
        }
        QTabBar::tab:selected { background:#ffffff; color:#1e1b4b; border-bottom:2px solid #7c3aed; }
        QTabBar::tab:hover:!selected { background:#ede9fe; }

        QTableWidget#telTable {
            background:#ffffff;
            alternate-background-color:#faf5ff;
            gridline-color:#ede9fe;
            border:none;
            selection-background-color:#ede9fe;
            selection-color:#1e1b4b;
        }
        QHeaderView::section {
            background:#f5f3ff; color:#7c3aed;
            border:none; border-bottom:2px solid #ddd6fe;
            padding:8px; font-weight:700; font-size:11px;
            text-transform:uppercase;
        }

        QScrollBar:vertical { background:#f5f3ff; width:6px; border:none; }
        QScrollBar::handle:vertical { background:#c4b5fd; border-radius:3px; min-height:20px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
    )");
}
