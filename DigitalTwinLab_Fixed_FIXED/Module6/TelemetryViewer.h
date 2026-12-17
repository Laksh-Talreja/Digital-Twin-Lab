#ifndef TELEMETRYVIEWER_H
#define TELEMETRYVIEWER_H

#include <QWidget>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QComboBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListWidget>
#include <QLineEdit>
#include <QTabWidget>
#include "UIController.h"

// ── TelemetryViewer ─────────────────────────────────────────
class TelemetryViewer : public QWidget {
    Q_OBJECT

public:
    explicit TelemetryViewer(UIController* ctrl, QWidget* parent = nullptr);

public slots:
    void onSensorUpdated(const SensorInfo& sensor);
    void onDeviceUpdated(const DeviceInfo& device);
    void onSimTickUpdated(const SimStats& stats);

signals:
    void logEvent(const QString& msg, const QString& level);

private slots:
    void onExportClicked();

private:
    UIController* controller;
    QTabWidget*   tabs;

    // Drone tab
    QTableWidget* droneTable;
    QMap<int, DeviceInfo> latestDevices;

    // Sensor tab
    QTableWidget* sensorTable;
    QMap<int, SensorInfo> latestSensors;

    void setupUi();
    void applyStyles();
    void populateTables();
    void refreshDroneTable();
    void refreshSensorTable();

    enum DroneCol  { DC_ID=0, DC_NAME, DC_TYPE, DC_BATTERY, DC_ALT, DC_SPEED, DC_STATUS, DC_COUNT };
    enum SensorCol { SC_ID=0, SC_NAME, SC_TYPE, SC_TEMP, SC_HUM, SC_PRES, SC_SIG, SC_STATUS, SC_COUNT };
};

#endif // TELEMETRYVIEWER_H
