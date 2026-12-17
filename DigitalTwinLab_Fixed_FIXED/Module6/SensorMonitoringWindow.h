#ifndef SENSORMONITORINGWINDOW_H
#define SENSORMONITORINGWINDOW_H

// ============================================================
//  SensorMonitoringWindow.h
//  Displays real-time environmental data from all sensors.
//  Each sensor gets its own SensorCard showing temperature,
//  humidity, pressure, and signal strength.
//  Subscribes to UIController::sensorUpdated and
//  UIController::simTickUpdated.
// ============================================================

#include <QWidget>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QListWidget>
#include <QTimer>
#include "UIController.h"

// ── SensorCard ─────────────────────────────────────────────
// A self-contained card that visualises one SensorInfo entry.
// ──────────────────────────────────────────────────────────
class SensorCard : public QFrame {
    Q_OBJECT

public:
    explicit SensorCard(const SensorInfo& info, QWidget* parent = nullptr);

    // Refresh all displayed values from the latest SensorInfo.
    void refresh(const SensorInfo& info);

    int  sensorId()   const { return id; }
    bool isActive()   const { return active; }

signals:
    void openRequested(int sensorId);   // "Details" button clicked

private:
    int  id;
    bool active;

    // Header
    QLabel*       statusDot;
    QLabel*       nameLabel;
    QLabel*       typeLabel;

    // Live readings
    QLabel*       tempVal;
    QLabel*       humidityVal;
    QLabel*       pressureVal;

    // Signal bar
    QProgressBar* signalBar;
    QLabel*       signalLabel;

    // Action button
    QPushButton*  detailsBtn;

    void applySignalColor(float strength);
};

// ── SensorMonitoringWindow ─────────────────────────────────
class SensorMonitoringWindow : public QWidget {
    Q_OBJECT

public:
    explicit SensorMonitoringWindow(UIController* ctrl, QWidget* parent = nullptr);

public slots:
    // Connected to UIController::sensorUpdated
    void onSensorUpdated(const SensorInfo& sensor);

    // Connected to UIController::simTickUpdated
    void onSimTickUpdated(const SimStats& stats);

signals:
    void logEvent(const QString& msg, const QString& level);

private slots:
    void onAddSensor();
    void onRemoveSensor();
    void onOpenSensor(int sensorId);

private:
    UIController*        controller;
    QScrollArea*         scrollArea;
    QWidget*             cardContainer;
    QGridLayout*         cardGrid;
    QVector<SensorCard*> cards;
    QLabel*              countBadge;
    QLabel*              activeBadge;
    QListWidget*         alertLog;

    void setupUi();
    void applyStyles();
    void populateCards();
    void addAlertEntry(const QString& msg, const QString& level);
    void updateBadges();
};

#endif // SENSORMONITORINGWINDOW_H
