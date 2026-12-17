#ifndef DRONECONTROLPANEL_H
#define DRONECONTROLPANEL_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QProgressBar>
#include <QListWidget>
#include <QComboBox>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsEllipseItem>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QTimer>
#include <QMessageBox>
#include "UIController.h"

// Drone simulation canvas
class DroneSimWidget : public QGraphicsView {
    Q_OBJECT
public:
    explicit DroneSimWidget(bool isSurveillance = false, QWidget* parent = nullptr);
    void setFlying(bool flying);
    void moveDir(float dx, float dy, float dz);
    void resetPosition();
    bool  isFlying() const { return flying_; }
    float altitude() const { return altZ_; }

private:
    QGraphicsScene*       scene_;
    QGraphicsEllipseItem* droneBody_;
    QGraphicsRectItem*    ground_;
    QGraphicsTextItem*    altLabel_;
    QGraphicsTextItem*    statusLabel_;
    bool  flying_  = false;
    float posX_    = 200.0f;
    float posY_    = 290.0f;
    float altZ_    = 0.0f;
    bool  isSurv_  = false;
    static constexpr float GROUND_Y  = 295.0f;
    static constexpr float SCENE_W   = 400.0f;
    static constexpr float SCENE_H   = 320.0f;
    static constexpr float ALT_SCALE = 1.2f;
    void updateVisuals();
};

class DroneControlPanel : public QWidget {
    Q_OBJECT
public:
    explicit DroneControlPanel(UIController* ctrl, int droneId, QWidget* parent = nullptr);

public slots:
    void onDeviceUpdated(const DeviceInfo& device);

signals:
    void logEvent(const QString& msg, const QString& level);

private slots:
    void onTakeoff();       void onLand();          void onEmergencyStop();
    void onMoveForward();   void onMoveBack();       void onMoveLeft();
    void onMoveRight();     void onMoveUp();         void onMoveDown();
    void onToggleCamera();  void onToggleTracking();
    void onAltitudeChanged(int v); void onSpeedChanged(int v);

    void onSurvTakeoff();    void onSurvLand();       void onSurvEmergencyStop();
    void onSurvMoveForward();void onSurvMoveBack();   void onSurvMoveLeft();
    void onSurvMoveRight();  void onSurvMoveUp();     void onSurvMoveDown();
    void onZoomIn();         void onZoomOut();
    void onToggleRecording();void onToggleIR();       void onToggleSurvTracking();
    void onSurvAltitudeChanged(int v); void onSurvSpeedChanged(int v);

private:
    UIController* controller;
    int           droneId;
    DeviceInfo    currentState;
    bool cameraOn=false, trackingOn=false;
    bool survRecording=false, survIROn=false, survTrackingOn=false;
    int  zoomLevel=1;
    QTabWidget* tabWidget;

    // Standard drone widgets
    QLabel *statusBadge, *altitudeVal, *speedVal, *batteryVal, *coordLabel;
    QProgressBar* batteryBar;
    QPushButton *btnTakeoff, *btnLand, *btnEmergency;
    QPushButton *btnForward, *btnBack, *btnLeft, *btnRight, *btnUp, *btnDown;
    QPushButton *btnCamera, *btnTracking;
    QSlider *altSlider, *speedSlider;
    QLabel *altSliderLabel, *speedSliderLabel;
    QComboBox* navModeCombo;
    QListWidget* commandLog;
    DroneSimWidget* simView;

    // Surveillance drone widgets
    QLabel *survStatusBadge, *survAltVal, *survSpeedVal, *survBatteryVal;
    QLabel *survCoordLabel, *survZoomLabel, *survMissionLabel;
    QProgressBar* survBatteryBar;
    QPushButton *survBtnTakeoff, *survBtnLand, *survBtnEmergency;
    QPushButton *survBtnForward, *survBtnBack, *survBtnLeft, *survBtnRight, *survBtnUp, *survBtnDown;
    QPushButton *btnZoomIn, *btnZoomOut, *btnRecording, *btnIR, *btnSurvTracking;
    QSlider *survAltSlider, *survSpeedSlider;
    QLabel *survAltSliderLabel, *survSpeedSliderLabel;
    QComboBox* survModeCombo;
    QListWidget* survCommandLog;
    DroneSimWidget* survSimView;

    void setupUi(); void applyStyles();
    QWidget* buildStandardTab();
    QWidget* buildSurveillanceTab();
    void refreshDisplay(); void updateButtonStates();
    void updateStatusBadge(); void updateBatteryColor();
    void addCommandLog(const QString& msg, const QString& type="CMD");
    void updateSurvButtonStates(); void updateSurvStatusBadge();
    void addSurvCommandLog(const QString& msg, const QString& type="CMD");
    void updateSurvMissionLabel();
};
#endif
