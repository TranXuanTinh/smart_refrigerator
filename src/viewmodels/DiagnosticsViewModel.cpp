#include "DiagnosticsViewModel.h"

namespace fridge::vm {

DiagnosticsViewModel::DiagnosticsViewModel(QObject* parent)
    : QObject(parent) {}

QString DiagnosticsViewModel::sensorStatusToString(bsw::NtcStatus status) {
    switch (status) {
        case bsw::NtcStatus::Ok:          return QStringLiteral("OK");
        case bsw::NtcStatus::ShortToGnd:  return QStringLiteral("SHORT");
        case bsw::NtcStatus::OpenCircuit: return QStringLiteral("OPEN");
    }
    return QStringLiteral("UNKNOWN");
}

void DiagnosticsViewModel::applySnapshot(const app::RefrigeratorSnapshot& snapshot) {
    hasCriticalFault_ = snapshot.hasCriticalFault;
    faultMessages_.clear();
    faultMessages_.reserve(static_cast<int>(snapshot.activeFaults.size()));
    for (bsw::FaultCode code : snapshot.activeFaults) {
        faultMessages_.append(QString::fromUtf8(bsw::faultCodeToString(code)));
    }

    fridgeSensorStatus_ = sensorStatusToString(snapshot.fridgeSensorStatus);
    freezerSensorStatus_ = sensorStatusToString(snapshot.freezerSensorStatus);
    evapSensorStatus_ = sensorStatusToString(snapshot.evapSensorStatus);

    fridgeRawAdc_ = static_cast<int>(snapshot.fridgeRawAdc);
    freezerRawAdc_ = static_cast<int>(snapshot.freezerRawAdc);
    evapRawAdc_ = static_cast<int>(snapshot.evapRawAdc);

    emit diagnosticsChanged();
}

}  // namespace fridge::vm
