#pragma once

#include "fridge/app/RefrigeratorHsm.h"
#include "fridge/services/ScaledClock.h"
#include "fridge/services/ThermalPlantSimulator.h"

#include <QObject>
#include <QTimer>

namespace fridge::vm {

/// MVVM ViewModel for interactive simulation controls (ambient temp, door switch,
/// NTC sensor fault injection, and accelerated simulation clock).
class SimulationControlViewModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(double ambientTempC READ ambientTempC WRITE setAmbientTempC NOTIFY controlChanged)
    Q_PROPERTY(bool doorOpen READ doorOpen WRITE setDoorOpen NOTIFY controlChanged)
    Q_PROPERTY(double timeScale READ timeScale WRITE setTimeScale NOTIFY controlChanged)
    Q_PROPERTY(int fridgeFaultMode READ fridgeFaultMode WRITE setFridgeFaultMode NOTIFY controlChanged)
    Q_PROPERTY(int freezerFaultMode READ freezerFaultMode WRITE setFreezerFaultMode NOTIFY controlChanged)
    Q_PROPERTY(int evapFaultMode READ evapFaultMode WRITE setEvapFaultMode NOTIFY controlChanged)

public:
    SimulationControlViewModel(services::ThermalPlantSimulator& plant,
                               services::ScaledClock& clock,
                               app::RefrigeratorHsm& controller,
                               QObject* parent = nullptr);

    void startSimulation();
    void stopSimulation();

    double ambientTempC() const { return plant_.ambientTempC(); }
    void setAmbientTempC(double tempC);

    bool doorOpen() const { return plant_.isDoorOpen(); }
    void setDoorOpen(bool open);

    double timeScale() const { return clock_.timeScale(); }
    void setTimeScale(double scale);

    int fridgeFaultMode() const;
    void setFridgeFaultMode(int mode);

    int freezerFaultMode() const;
    void setFreezerFaultMode(int mode);

    int evapFaultMode() const;
    void setEvapFaultMode(int mode);

    Q_INVOKABLE void toggleDoor();
    Q_INVOKABLE void resetAllFaults();

signals:
    void controlChanged();

private slots:
    void onSimTick();

private:
    static hal::SensorFaultInjection toFault(int mode);

    services::ThermalPlantSimulator& plant_;
    services::ScaledClock& clock_;
    app::RefrigeratorHsm& controller_;
    QTimer simTimer_;
    hal::Milliseconds lastVirtualMs_{0};
};

}  // namespace fridge::vm
