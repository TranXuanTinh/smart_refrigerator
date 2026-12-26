#pragma once

#include "fridge/app/RefrigeratorSnapshot.h"

#include <QObject>
#include <QString>
#include <QStringList>

namespace fridge::vm {

/// MVVM ViewModel exposing DTC diagnostics and NTC sensor health status to QML.
class DiagnosticsViewModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool hasCriticalFault READ hasCriticalFault NOTIFY diagnosticsChanged)
    Q_PROPERTY(bool hasAnyFault READ hasAnyFault NOTIFY diagnosticsChanged)
    Q_PROPERTY(int faultCount READ faultCount NOTIFY diagnosticsChanged)
    Q_PROPERTY(QStringList faultMessages READ faultMessages NOTIFY diagnosticsChanged)
    Q_PROPERTY(QString fridgeSensorStatus READ fridgeSensorStatus NOTIFY diagnosticsChanged)
    Q_PROPERTY(QString freezerSensorStatus READ freezerSensorStatus NOTIFY diagnosticsChanged)
    Q_PROPERTY(QString evapSensorStatus READ evapSensorStatus NOTIFY diagnosticsChanged)
    Q_PROPERTY(int fridgeRawAdc READ fridgeRawAdc NOTIFY diagnosticsChanged)
    Q_PROPERTY(int freezerRawAdc READ freezerRawAdc NOTIFY diagnosticsChanged)
    Q_PROPERTY(int evapRawAdc READ evapRawAdc NOTIFY diagnosticsChanged)

public:
    explicit DiagnosticsViewModel(QObject* parent = nullptr);

    bool hasCriticalFault() const { return hasCriticalFault_; }
    bool hasAnyFault() const { return !faultMessages_.isEmpty(); }
    int faultCount() const { return faultMessages_.size(); }
    QStringList faultMessages() const { return faultMessages_; }

    QString fridgeSensorStatus() const { return fridgeSensorStatus_; }
    QString freezerSensorStatus() const { return freezerSensorStatus_; }
    QString evapSensorStatus() const { return evapSensorStatus_; }

    int fridgeRawAdc() const { return fridgeRawAdc_; }
    int freezerRawAdc() const { return freezerRawAdc_; }
    int evapRawAdc() const { return evapRawAdc_; }

public slots:
    void applySnapshot(const fridge::app::RefrigeratorSnapshot& snapshot);

signals:
    void diagnosticsChanged();

private:
    static QString sensorStatusToString(bsw::NtcStatus status);

    bool hasCriticalFault_{false};
    QStringList faultMessages_;
    QString fridgeSensorStatus_{QStringLiteral("OK")};
    QString freezerSensorStatus_{QStringLiteral("OK")};
    QString evapSensorStatus_{QStringLiteral("OK")};
    int fridgeRawAdc_{0};
    int freezerRawAdc_{0};
    int evapRawAdc_{0};
};

}  // namespace fridge::vm
