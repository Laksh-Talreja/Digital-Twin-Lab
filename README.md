# Digital Twin Laboratory

A C++ and Qt 6 based Digital Twin Laboratory application developed using Object-Oriented Programming (OOP). The project provides an interactive graphical interface for managing digital devices, monitoring sensors, and controlling simulations.

## About the Project

Digital Twin Laboratory is designed to simulate and manage digital devices through a graphical user interface. It demonstrates how real-world device structures and behaviors can be represented using object-oriented programming principles.

The application combines device management, sensor monitoring, simulation control, exception handling, and file persistence in one system.

## Features

- Interactive GUI developed using Qt 6.
- User login and dashboard interface.
- Digital device management.
- Device hierarchy and class relationships.
- Sensor monitoring and telemetry viewing.
- Drone control panel.
- Simulation control.
- Device configuration.
- Exception handling.
- File persistence for saving and loading data.

## Object-Oriented Programming Concepts

This project demonstrates the following OOP concepts:

- **Encapsulation:** Protecting data through classes and access control.
- **Inheritance:** Creating specialized classes from base classes.
- **Polymorphism:** Supporting different device behaviors.
- **Abstraction:** Representing common device functionality through abstract interfaces and base classes.
- **Exception Handling:** Managing runtime errors and exceptional situations.
- **File Handling:** Storing and retrieving application data.

## Technologies Used

| Technology | Purpose |
|---|---|
| C++ | Core programming language |
| Qt 6 | Graphical User Interface |
| CMake | Build system |
| MinGW / MSYS2 | C++ compiler |
| Visual Studio Code | Development environment |

## Project Structure

```text
DigitalTwinLab/
│
├── ControllerLayer/
├── DeviceHierarchy/
├── ExceptionHandling/
├── FilePersistance/
├── SimulationLayer/
├── UtilityLayer/
│
└── Module6/
    ├── QtGUI/
    ├── CMakeLists.txt
    ├── README.md
    └── build/
```

## Requirements

- C++17 compatible compiler
- CMake 3.20 or higher
- Qt 6 Widgets
- MinGW / MSYS2 UCRT64

## Build and Run

Open the `Module6` directory in the terminal and execute:

**1. Configure the project**

```bash
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/msys64/ucrt64"
```

**2. Build the application**

```bash
cmake --build build -j 4
```

**3. Run the application**

```bash
./build/DigitalTwinLab.exe
```

## Project Purpose

The main objective of this project is to apply object-oriented programming concepts in a practical software application while developing an understanding of GUI development, device modeling, simulation, and data management.

## Author

Developed as an academic Object-Oriented Programming project.

---

**Digital Twin Laboratory — Modeling Devices, Monitoring Sensors, and Simulating Real-World Systems.**
