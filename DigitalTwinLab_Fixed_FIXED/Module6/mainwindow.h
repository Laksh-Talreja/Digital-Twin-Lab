#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QTimer>
#include <QPushButton>
#include <QProgressBar>
#include <QListWidget>
#include <QFrame>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QPropertyAnimation>
#include <QRandomGenerator>
#include <QStackedWidget>
#include "UIController.h"
#include "DeviceDashboard.h"
#include "SensorMonitoringWindow.h"
#include "SimulationControlWindow.h"
#include "TelemetryViewer.h"
#include "DroneControlPanel.h"

// ── Stat Card widget ───────────────────────────────────────────────────────
class StatCard : public QFrame {
    Q_OBJECT
public:
    explicit StatCard(const QString& title,
                      const QString& value,
                      const QString& unit,
                      const QString& accent,
                      QWidget* parent = nullptr);

    void setValue(const QString& val);
    void setSubtext(const QString& sub);
    void pulse();

private:
    QLabel* valueLabel;
    QLabel* subtextLabel;
    QString accentColor;
};

// ── Device row in the live dashboard list ──────────────────────────────────
class MainDeviceRow : public QFrame {
    Q_OBJECT
public:
    explicit MainDeviceRow(const QString& name,
                           const QString& type,
                           int battery,
                           bool active,
                           QWidget* parent = nullptr);

    void updateBattery(int pct);
    void setActive(bool active);
    bool active() const { return isActive; }
    QString name() const { return nameLabel ? nameLabel->text() : QString(); }

private:
    QLabel*      statusDot;
    QLabel*      nameLabel;
    QLabel*      typeLabel;
    QProgressBar* batteryBar;
    QLabel*      batteryLabel;
    bool         isActive;
};

// ── Main Dashboard Window ──────────────────────────────────────────────────
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onSimTickUpdated(const SimStats& stats);
    void onDeviceUpdated(const DeviceInfo& device);
    void onLogEvent(const QString& msg, const QString& level);

private:
    UIController* controller;

    // Stat cards
    StatCard* cardActiveDevices;
    StatCard* cardActiveSensors;
    StatCard* cardAvgBattery;
    StatCard* cardAlerts;
    StatCard* cardSignal;

    // Dashboard device list (read-only, synced from controller)
    QVBoxLayout* deviceListLayout;
    QVector<MainDeviceRow*> deviceRows;
    QLabel* countBadge;

    // Simulation log
    QListWidget* logList;
    QListWidget* alertList;

    // Navigation
    QStackedWidget* mainStack;
    QVector<QPushButton*> navButtons;

    // Sub-pages (owned by mainStack)
    DeviceDashboard*        deviceDashboard;
    SensorMonitoringWindow* sensorWindow;
    SimulationControlWindow* simWindow;
    TelemetryViewer*        telemetryViewer;
    DroneControlPanel*      droneControlPanel;

    void setupUi();
    void applyStyles();
    void buildSidebar(QWidget* parent);
    void buildMainArea(QWidget* parent);
    QWidget* buildStatGrid();
    QWidget* buildDevicePanel();
    QWidget* buildLogPanel();
    QWidget* buildAlertsPage();
    void addLog(const QString& msg, const QString& level = "INFO");
};

#endif // MAINWINDOW_H
