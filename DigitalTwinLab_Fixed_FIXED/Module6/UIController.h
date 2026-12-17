#ifndef UICONTROLLER_H
#define UICONTROLLER_H

// ============================================================
//  UIController.h
//  Acts as the single bridge between every GUI window and the
//  backend simulation / device layers (Modules 1–5).
//  All windows talk to this class — never directly to each other.
// ============================================================

#include <QObject>
#include <QString>
#include <QVector>
#include <QTimer>

// ── Simple data structs shared by all windows ────────────────
// These mirror the backend classes (Device, Sensor, Drone) but
// hold only the fields the GUI actually needs to display.

struct DeviceInfo {
    int     id;
    QString name;
    QString type;
    int     battery;   // 0–100 %
    bool    active;
    float   altitude;  // drones only; 0 for sensors
    float   speed;     // drones only
};

struct SensorInfo {
    int     id;
    QString name;
    QString type;
    float   temperature;
    float   humidity;
    float   pressure;
    float   signalStrength;
    bool    active;
};

struct SimStats {
    int     activeDevices;
    int     activeSensors;
    int     avgBattery;
    int     alertCount;
    int     signalStrength;
    int     simTick;          // seconds elapsed
};

// ============================================================
//  UIController  —  QObject so it can emit signals
// ============================================================
class UIController : public QObject {
    Q_OBJECT

public:
    explicit UIController(QObject* parent = nullptr);

    // ── Authentication ───────────────────────────────────────
    // Returns true if the username/password pair is valid.
    // TODO: replace hardcoded check with a real auth backend.
    bool authenticate(const QString& username, const QString& pass);

    // ── Simulation controls ──────────────────────────────────
    void startSimulation();
    void pauseSimulation();
    void resetSimulation();
    bool isSimulationRunning() const { return simRunning; }

    // ── Device commands ──────────────────────────────────────
    void commandTakeoff(int droneId);
    void commandLand(int droneId);
    void commandMove(int droneId, float dx, float dy, float dz);
    void commandEmergencyStop(int droneId);
    void commandSetAltitude(int droneId, float targetAlt);
    void commandSetSpeed(int droneId, float targetSpeed);
    void commandToggleCamera(int droneId);
    void commandToggleTracking(int droneId);

    // ── Data queries ─────────────────────────────────────────
    QVector<DeviceInfo> getAllDevices()  const;
    QVector<SensorInfo> getAllSensors()  const;
    SimStats            getSimStats()    const;
    DeviceInfo          getDevice(int id) const;
    SensorInfo          getSensor(int id) const;

signals:
    // Fired every simulation tick — all windows subscribe to this.
    void simTickUpdated(const SimStats& stats);

    // Fired when a specific device's state changes.
    void deviceUpdated(const DeviceInfo& device);

    // Fired when sensor readings change.
    void sensorUpdated(const SensorInfo& sensor);

    // Fired when something noteworthy happens (battery low, offline, etc.).
    void logEvent(const QString& message, const QString& level);  // level: INFO / WARN / ERROR

    // Fired when the simulation starts or stops.
    void simulationStateChanged(bool running);

private slots:
    // Internal: advances the simulation by one tick.
    void onSimTick();

private:
    bool simRunning = false;
    int  simTick    = 0;
    QTimer* tickTimer;

    // Placeholder in-memory device and sensor data.
    // TODO: replace with real Device* / Sensor* pointers from Module 2.
    QVector<DeviceInfo> devices;
    QVector<SensorInfo> sensors;

    void initDemoData();   // seeds devices and sensors for testing
};

#endif // UICONTROLLER_H
