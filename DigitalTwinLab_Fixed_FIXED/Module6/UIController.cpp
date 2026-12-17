#include "UIController.h"
#include <QDateTime>
#include <QRandomGenerator>

// ============================================================
//  UIController.cpp
// ============================================================

UIController::UIController(QObject* parent) : QObject(parent) {
    // Create the simulation timer (fires every 1 second).
    tickTimer = new QTimer(this);
    connect(tickTimer, &QTimer::timeout, this, &UIController::onSimTick);

    // Populate demo data so the GUI has something to show.
    initDemoData();
}

// ── Authentication ───────────────────────────────────────────
bool UIController::authenticate(const QString& username, const QString& pass) {
    // TODO: replace with a real credential check (database, hashed passwords).
    return (username == "admin" && pass == "1234");
}

// ── Simulation controls ──────────────────────────────────────
void UIController::startSimulation() {
    if (simRunning) return;
    simRunning = true;
    tickTimer->start(1000);                     // tick every second
    emit simulationStateChanged(true);
    emit logEvent("Simulation started", "INFO");
}

void UIController::pauseSimulation() {
    simRunning = false;
    tickTimer->stop();
    emit simulationStateChanged(false);
    emit logEvent("Simulation paused", "INFO");
}

void UIController::resetSimulation() {
    pauseSimulation();
    simTick = 0;
    initDemoData();                             // reset device/sensor state
    emit logEvent("Simulation reset", "INFO");
}

// ── Device commands ──────────────────────────────────────────
void UIController::commandTakeoff(int droneId) {
    // Find the drone and mark it as flying.
    for (auto& d : devices) {
        if (d.id == droneId) {
            d.altitude = 10.0f;
            d.speed    = 5.0f;
            d.active   = true;
            emit deviceUpdated(d);
            emit logEvent(d.name + " took off — altitude 10 m", "INFO");
            break;
        }
    }
    // TODO: call real Drone::takeOff() from Module 2 here.
}

void UIController::commandLand(int droneId) {
    for (auto& d : devices) {
        if (d.id == droneId) {
            d.altitude = 0.0f;
            d.speed    = 0.0f;
            emit deviceUpdated(d);
            emit logEvent(d.name + " landed successfully", "INFO");
            break;
        }
    }
    // TODO: call real Drone::land() from Module 2 here.
}

void UIController::commandMove(int droneId, float dx, float dy, float dz) {
    for (auto& d : devices) {
        if (d.id == droneId && d.altitude > 0) {
            d.altitude += dz;
            emit deviceUpdated(d);
            emit logEvent(d.name + " moved by dx=" + QString::number(dx)
                         + " dy=" + QString::number(dy)
                         + " dz=" + QString::number(dz), "INFO");
            break;
        }
    }
    // TODO: call real Drone::move() from Module 2 here.
}

void UIController::commandEmergencyStop(int droneId) {
    for (auto& d : devices) {
        if (d.id == droneId) {
            d.altitude = 0.0f;
            d.speed    = 0.0f;
            d.active   = false;
            emit deviceUpdated(d);
            emit logEvent("EMERGENCY STOP: " + d.name, "WARN");
            break;
        }
    }
}

void UIController::commandSetAltitude(int droneId, float targetAlt) {
    for (auto& d : devices) {
        if (d.id == droneId) {
            d.altitude = targetAlt;
            emit deviceUpdated(d);
            break;
        }
    }
}

void UIController::commandSetSpeed(int droneId, float targetSpeed) {
    for (auto& d : devices) {
        if (d.id == droneId) {
            d.speed = targetSpeed;
            emit deviceUpdated(d);
            break;
        }
    }
}

void UIController::commandToggleCamera(int droneId) {
    // Camera state not stored in DeviceInfo for now — just log the event.
    emit logEvent(QString("Drone %1: camera toggled").arg(droneId), "INFO");
    // TODO: call real SurveillanceDrone::captureImage() from Module 2.
}

void UIController::commandToggleTracking(int droneId) {
    emit logEvent(QString("Drone %1: tracking toggled").arg(droneId), "INFO");
    // TODO: call real SurveillanceDrone::trackTarget() from Module 2.
}

// ── Data queries ─────────────────────────────────────────────
QVector<DeviceInfo> UIController::getAllDevices() const  { return devices; }
QVector<SensorInfo> UIController::getAllSensors() const  { return sensors; }

DeviceInfo UIController::getDevice(int id) const {
    for (const auto& d : devices)
        if (d.id == id) return d;
    return {};   // empty struct if not found
}

SensorInfo UIController::getSensor(int id) const {
    for (const auto& s : sensors)
        if (s.id == id) return s;
    return {};
}

SimStats UIController::getSimStats() const {
    SimStats st;
    st.simTick       = simTick;
    st.alertCount    = 0;
    st.activeDevices = 0;
    int totalBat     = 0;

    for (const auto& d : devices) {
        if (d.active && d.battery > 0) st.activeDevices++;
        totalBat += d.battery;
        if (d.battery <= 15) st.alertCount++;
    }

    st.activeSensors = 0;
    for (const auto& s : sensors)
        if (s.active) st.activeSensors++;

    st.avgBattery     = devices.isEmpty() ? 0 : totalBat / devices.size();
    st.signalStrength = 85 + QRandomGenerator::global()->bounded(15);
    return st;
}

// ── Internal simulation tick ─────────────────────────────────
void UIController::onSimTick() {
    simTick++;

    // Drain each device's battery by 1–2 % per tick.
    for (auto& d : devices) {
        if (!d.active) continue;
        int drain  = QRandomGenerator::global()->bounded(1, 3);
        d.battery  = qMax(0, d.battery - drain);
        if (d.battery == 0) {
            d.active = false;
            emit logEvent("DEVICE OFFLINE: " + d.name + " battery depleted", "ERROR");
        } else if (d.battery == 15) {
            emit logEvent("BATTERY LOW: " + d.name + " at 15%", "WARN");
        }
        // Simulate altitude drift for flying drones.
        if (d.altitude > 0.0f)
            d.altitude += (QRandomGenerator::global()->bounded(10) - 5) * 0.01f;

        emit deviceUpdated(d);
    }

    // Simulate sensor reading fluctuation.
    for (auto& s : sensors) {
        if (!s.active) continue;
        s.temperature += (QRandomGenerator::global()->bounded(20) - 10) * 0.05f;
        s.humidity    += (QRandomGenerator::global()->bounded(10) - 5)  * 0.05f;
        s.pressure    += (QRandomGenerator::global()->bounded(6)  - 3)  * 0.02f;
        emit sensorUpdated(s);
    }

    // Broadcast aggregate stats to all listening windows.
    emit simTickUpdated(getSimStats());
}

// ── Demo data initialiser ─────────────────────────────────────
void UIController::initDemoData() {
    devices.clear();
    sensors.clear();

    // Two active drones
    devices << DeviceInfo{1, "Drone-Alpha", "Surveillance Drone", 88, true,  0.0f, 0.0f};
    devices << DeviceInfo{2, "Drone-Beta",  "Autonomous Drone",   72, true,  0.0f, 0.0f};
    // Two inactive drones (visible but grey)
    devices << DeviceInfo{3, "Drone-Gamma", "Autonomous Drone",   95, false, 0.0f, 0.0f};
    devices << DeviceInfo{4, "Drone-Delta", "Surveillance Drone", 40, false, 0.0f, 0.0f};

    // Three sensors
    sensors << SensorInfo{1, "ClimateNode-01",  "Climate Sensor",      22.4f, 65.0f, 1013.2f, 92.0f, true};
    sensors << SensorInfo{2, "EnvSensor-02",    "Environmental Sensor",19.8f, 71.0f, 1008.5f, 87.0f, true};
    sensors << SensorInfo{3, "ClimateSensor-03","Climate Sensor",       25.1f, 58.0f, 1016.0f, 95.0f, false};
}
