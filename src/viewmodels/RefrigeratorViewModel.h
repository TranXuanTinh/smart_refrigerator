#pragma once

#include "fridge/app/RefrigeratorHsm.h"
#include "fridge/app/RefrigeratorSnapshot.h"

#include <QObject>
#include <QString>

namespace fridge::vm {

/// MVVM ViewModel exposing live RefrigeratorHsm telemetry to QML and forwarding
/// user mode/setpoint commands back into the Core Active Object EventQueue.
class RefrigeratorViewModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(double fridgeTempC READ fridgeTempC NOTIFY snapshotChanged)
    Q_PROPERTY(double freezerTempC READ freezerTempC NOTIFY snapshotChanged)
    Q_PROPERTY(double evapTempC READ evapTempC NOTIFY snapshotChanged)
    Q_PROPERTY(double fridgeSetpointC READ fridgeSetpointC NOTIFY snapshotChanged)
    Q_PROPERTY(double freezerSetpointC READ freezerSetpointC NOTIFY snapshotChanged)

    Q_PROPERTY(QString hsmState READ hsmState NOTIFY snapshotChanged)
    Q_PROPERTY(QString hsmStateColor READ hsmStateColor NOTIFY snapshotChanged)
    Q_PROPERTY(QString activeModeKey READ activeModeKey NOTIFY snapshotChanged)
    Q_PROPERTY(QString doorState READ doorState NOTIFY snapshotChanged)

    Q_PROPERTY(bool compressorOn READ compressorOn NOTIFY snapshotChanged)
    Q_PROPERTY(bool evaporatorFanOn READ evaporatorFanOn NOTIFY snapshotChanged)
    Q_PROPERTY(bool defrostHeaterOn READ defrostHeaterOn NOTIFY snapshotChanged)
    Q_PROPERTY(bool buzzerOn READ buzzerOn NOTIFY snapshotChanged)

    Q_PROPERTY(bool antiShortCycleBlocked READ antiShortCycleBlocked NOTIFY snapshotChanged)
    Q_PROPERTY(int antiShortCycleRemainingSec READ antiShortCycleRemainingSec NOTIFY snapshotChanged)
    Q_PROPERTY(int doorOpenElapsedSec READ doorOpenElapsedSec NOTIFY snapshotChanged)
    Q_PROPERTY(int accumulatedCompressorSec READ accumulatedCompressorSec NOTIFY snapshotChanged)
    Q_PROPERTY(int defrostIntervalSec READ defrostIntervalSec NOTIFY snapshotChanged)
    Q_PROPERTY(int superFreezeRemainingSec READ superFreezeRemainingSec NOTIFY snapshotChanged)
    Q_PROPERTY(int defrostRemainingSec READ defrostRemainingSec NOTIFY snapshotChanged)
    Q_PROPERTY(int safeModeRemainingSec READ safeModeRemainingSec NOTIFY snapshotChanged)

public:
    explicit RefrigeratorViewModel(app::RefrigeratorHsm& controller, QObject* parent = nullptr);

    double fridgeTempC() const;
    double freezerTempC() const;
    double evapTempC() const;
    double fridgeSetpointC() const { return snapshot_.fridgeSetpointC; }
    double freezerSetpointC() const { return snapshot_.freezerSetpointC; }

    QString hsmState() const;
    QString hsmStateColor() const;
    QString activeModeKey() const;
    QString doorState() const;

    bool compressorOn() const { return snapshot_.actuators.compressor; }
    bool evaporatorFanOn() const { return snapshot_.actuators.evaporatorFan; }
    bool defrostHeaterOn() const { return snapshot_.actuators.defrostHeater; }
    bool buzzerOn() const { return snapshot_.actuators.buzzer; }

    bool antiShortCycleBlocked() const { return snapshot_.antiShortCycleBlocked; }
    int antiShortCycleRemainingSec() const { return static_cast<int>(snapshot_.antiShortCycleRemainingMs / 1000); }
    int doorOpenElapsedSec() const { return static_cast<int>(snapshot_.doorOpenElapsedMs / 1000); }
    int accumulatedCompressorSec() const { return static_cast<int>(snapshot_.accumulatedCompressorMs / 1000); }
    int defrostIntervalSec() const { return static_cast<int>(snapshot_.defrostIntervalMs / 1000); }
    int superFreezeRemainingSec() const { return static_cast<int>(snapshot_.superFreezeRemainingMs / 1000); }
    int defrostRemainingSec() const { return static_cast<int>(snapshot_.defrostRemainingMs / 1000); }
    int safeModeRemainingSec() const { return static_cast<int>(snapshot_.safeModeRemainingMs / 1000); }

    Q_INVOKABLE void setNormalMode();
    Q_INVOKABLE void setEcoMode();
    Q_INVOKABLE void setSuperFreezeMode();
    Q_INVOKABLE void forceDefrost();
    Q_INVOKABLE void adjustFridgeSetpoint(double deltaC);
    Q_INVOKABLE void adjustFreezerSetpoint(double deltaC);

public slots:
    /// Called on the GUI thread (via Qt::QueuedConnection) when Core publishes a snapshot.
    void applySnapshot(const fridge::app::RefrigeratorSnapshot& snapshot);

signals:
    void snapshotChanged();

private:
    app::RefrigeratorHsm& controller_;
    app::RefrigeratorSnapshot snapshot_{};
    double userFridgeSetpointC_{4.0};
    double userFreezerSetpointC_{-18.0};
};

}  // namespace fridge::vm
