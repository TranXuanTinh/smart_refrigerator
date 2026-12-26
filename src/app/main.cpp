#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QMetaObject>
#include <QDebug>

#include "fridge/app/RefrigeratorHsm.h"
#include "fridge/services/ScaledClock.h"
#include "fridge/services/SimulatedRefrigeratorHal.h"
#include "fridge/services/ThermalPlantSimulator.h"

#include "DiagnosticsViewModel.h"
#include "RefrigeratorViewModel.h"
#include "SimulationControlViewModel.h"

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Smart Refrigerator HMI Simulator"));
    QGuiApplication::setOrganizationName(QStringLiteral("Embedded Appliance Lab"));
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QQuickStyle::setStyle(QStringLiteral("Basic"));
#else
    QQuickStyle::setStyle(QStringLiteral("Default"));
#endif

    // ── Dependency Injection Composition Root ──────────────────────────────
    // Pure C++17 services & Core Active Object (zero Qt dependency inside Core)
    fridge::services::ScaledClock scaledClock(1.0);
    fridge::services::ThermalPlantSimulator thermalPlant;
    fridge::services::SimulatedRefrigeratorHal simulatedHal(thermalPlant);
    fridge::app::RefrigeratorHsm controller(simulatedHal, simulatedHal, scaledClock);

    // MVVM ViewModels (Qt bridge layer)
    fridge::vm::RefrigeratorViewModel fridgeVm(controller);
    fridge::vm::SimulationControlViewModel simVm(thermalPlant, scaledClock, controller);
    fridge::vm::DiagnosticsViewModel diagVm;

    // Marshal immutable snapshots from Core ActiveObject worker thread onto Qt GUI thread.
    controller.setSnapshotCallback([&fridgeVm, &diagVm](const fridge::app::RefrigeratorSnapshot& snapshot) {
        QMetaObject::invokeMethod(&fridgeVm, [&fridgeVm, snapshot]() {
            fridgeVm.applySnapshot(snapshot);
        }, Qt::QueuedConnection);

        QMetaObject::invokeMethod(&diagVm, [&diagVm, snapshot]() {
            diagVm.applySnapshot(snapshot);
        }, Qt::QueuedConnection);
    });

    // ── Register QML Theme singleton & expose ViewModels ──────────────────
    QQmlApplicationEngine engine;
    qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/qml/SmartFridge/Theme.qml")),
                             "SmartFridge", 1, 0, "Theme");

    QQmlContext* ctx = engine.rootContext();
    ctx->setContextProperty(QStringLiteral("fridgeViewModel"), &fridgeVm);
    ctx->setContextProperty(QStringLiteral("simViewModel"), &simVm);
    ctx->setContextProperty(QStringLiteral("diagViewModel"), &diagVm);

    const QUrl url(QStringLiteral("qrc:/qml/SmartFridge/Main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject* obj, const QUrl& objUrl) {
                         if (!obj && url == objUrl) {
                             QCoreApplication::exit(-1);
                         }
                     }, Qt::QueuedConnection);
    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    // ── Start Core Active Object & simulation tick timer ──────────────────
    controller.start();
    simVm.startSimulation();

    qInfo() << "Smart Refrigerator Controller & HMI Simulator started.";
    const int exitCode = app.exec();

    // ── Graceful shutdown order ───────────────────────────────────────────
    simVm.stopSimulation();
    controller.setSnapshotCallback(nullptr);
    controller.stop();

    return exitCode;
}
