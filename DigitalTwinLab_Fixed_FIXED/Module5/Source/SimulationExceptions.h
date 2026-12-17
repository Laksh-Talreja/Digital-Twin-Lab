#ifndef SIMULATION_EXCEPTIONS_H
#define SIMULATION_EXCEPTIONS_H

// FIX: Exception headers had number-prefixed filenames ("1.SimulationException.h",
//   "2.BatteryExceptions.h", etc.) which is non-standard and unnecessary.
//   All exceptions consolidated into a single, self-contained header.
// FIX: File 7 was named "PossibleExceptions.h" — renamed to SimulationEngineExceptions.h
//   to match the class name it contains.

#include <stdexcept>
#include <string>

// ═══════════════════════════════════════════════════════════════════════════
//  Root
// ═══════════════════════════════════════════════════════════════════════════
class SimulationException : public std::runtime_error {
public:
    explicit SimulationException(const std::string& msg)
        : std::runtime_error("[SimulationException] " + msg) {}
};

// ═══════════════════════════════════════════════════════════════════════════
//  Battery
// ═══════════════════════════════════════════════════════════════════════════
class BatteryException : public SimulationException {
public:
    explicit BatteryException(const std::string& msg)
        : SimulationException("[Battery] " + msg) {}
};

class BatteryLowException : public BatteryException {
public:
    // FIX: Accept the actual percentage so the message is informative.
    explicit BatteryLowException(float pct = 0.0f)
        : BatteryException("Battery critically low (" +
                           std::to_string(static_cast<int>(pct)) + " %)") {}
};

class BatteryOverchargeException : public BatteryException {
public:
    BatteryOverchargeException()
        : BatteryException("Battery overcharged beyond safe limit") {}
};

class BatteryFailureException : public BatteryException {
public:
    BatteryFailureException()
        : BatteryException("Battery malfunction detected") {}
};

// ═══════════════════════════════════════════════════════════════════════════
//  Device
// ═══════════════════════════════════════════════════════════════════════════
class DeviceException : public SimulationException {
public:
    explicit DeviceException(const std::string& msg)
        : SimulationException("[Device] " + msg) {}
};

class DeviceNotFoundException : public DeviceException {
public:
    explicit DeviceNotFoundException(int id)
        : DeviceException("Device ID " + std::to_string(id) + " not found") {}
};

class DeviceInactiveException : public DeviceException {
public:
    DeviceInactiveException()
        : DeviceException("Device is inactive and cannot perform this operation") {}
};

class DeviceOverloadException : public DeviceException {
public:
    DeviceOverloadException()
        : DeviceException("Device overloaded due to excessive tasks") {}
};

// ═══════════════════════════════════════════════════════════════════════════
//  Coordinate
// ═══════════════════════════════════════════════════════════════════════════
class CoordinateException : public SimulationException {
public:
    explicit CoordinateException(const std::string& msg)
        : SimulationException("[Coordinate] " + msg) {}
};

class InvalidCoordinateException : public CoordinateException {
public:
    InvalidCoordinateException()
        : CoordinateException("Invalid coordinate detected") {}
};

class OutOfBoundsException : public CoordinateException {
public:
    OutOfBoundsException()
        : CoordinateException("Coordinate is outside simulation bounds") {}
};

// ═══════════════════════════════════════════════════════════════════════════
//  Telemetry
// ═══════════════════════════════════════════════════════════════════════════
class TelemetryException : public SimulationException {
public:
    explicit TelemetryException(const std::string& msg)
        : SimulationException("[Telemetry] " + msg) {}
};

class TelemetryDataCorruptException : public TelemetryException {
public:
    TelemetryDataCorruptException()
        : TelemetryException("Telemetry data is corrupted") {}
};

class TelemetryTimeoutException : public TelemetryException {
public:
    TelemetryTimeoutException()
        : TelemetryException("Telemetry data not received within time limit") {}
};

// ═══════════════════════════════════════════════════════════════════════════
//  Sensor
// ═══════════════════════════════════════════════════════════════════════════
class SensorException : public SimulationException {
public:
    explicit SensorException(const std::string& msg)
        : SimulationException("[Sensor] " + msg) {}
};

class SensorFailureException : public SensorException {
public:
    SensorFailureException()
        : SensorException("Sensor malfunction detected") {}
};

class SensorCalibrationException : public SensorException {
public:
    SensorCalibrationException()
        : SensorException("Sensor calibration failed") {}
};

class SensorDisconnectedException : public SensorException {
public:
    SensorDisconnectedException()
        : SensorException("Sensor disconnected from system") {}
};

// ═══════════════════════════════════════════════════════════════════════════
//  Simulation Engine
// ═══════════════════════════════════════════════════════════════════════════
class SimulationEngineException : public SimulationException {
public:
    explicit SimulationEngineException(const std::string& msg)
        : SimulationException("[Engine] " + msg) {}
};

class SimulationTimeoutException : public SimulationEngineException {
public:
    SimulationTimeoutException()
        : SimulationEngineException("Simulation exceeded the time limit") {}
};

class SimulationDataPersistenceException : public SimulationEngineException {
public:
    SimulationDataPersistenceException()
        : SimulationEngineException("Failed to save or load simulation data") {}
};

#endif // SIMULATION_EXCEPTIONS_H
