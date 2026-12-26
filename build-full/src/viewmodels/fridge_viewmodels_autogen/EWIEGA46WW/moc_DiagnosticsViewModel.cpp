/****************************************************************************
** Meta object code from reading C++ file 'DiagnosticsViewModel.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.13)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../../../src/viewmodels/DiagnosticsViewModel.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'DiagnosticsViewModel.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.13. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_fridge__vm__DiagnosticsViewModel_t {
    QByteArrayData data[16];
    char stringdata0[258];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_fridge__vm__DiagnosticsViewModel_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_fridge__vm__DiagnosticsViewModel_t qt_meta_stringdata_fridge__vm__DiagnosticsViewModel = {
    {
QT_MOC_LITERAL(0, 0, 32), // "fridge::vm::DiagnosticsViewModel"
QT_MOC_LITERAL(1, 33, 18), // "diagnosticsChanged"
QT_MOC_LITERAL(2, 52, 0), // ""
QT_MOC_LITERAL(3, 53, 13), // "applySnapshot"
QT_MOC_LITERAL(4, 67, 33), // "fridge::app::RefrigeratorSnap..."
QT_MOC_LITERAL(5, 101, 8), // "snapshot"
QT_MOC_LITERAL(6, 110, 16), // "hasCriticalFault"
QT_MOC_LITERAL(7, 127, 11), // "hasAnyFault"
QT_MOC_LITERAL(8, 139, 10), // "faultCount"
QT_MOC_LITERAL(9, 150, 13), // "faultMessages"
QT_MOC_LITERAL(10, 164, 18), // "fridgeSensorStatus"
QT_MOC_LITERAL(11, 183, 19), // "freezerSensorStatus"
QT_MOC_LITERAL(12, 203, 16), // "evapSensorStatus"
QT_MOC_LITERAL(13, 220, 12), // "fridgeRawAdc"
QT_MOC_LITERAL(14, 233, 13), // "freezerRawAdc"
QT_MOC_LITERAL(15, 247, 10) // "evapRawAdc"

    },
    "fridge::vm::DiagnosticsViewModel\0"
    "diagnosticsChanged\0\0applySnapshot\0"
    "fridge::app::RefrigeratorSnapshot\0"
    "snapshot\0hasCriticalFault\0hasAnyFault\0"
    "faultCount\0faultMessages\0fridgeSensorStatus\0"
    "freezerSensorStatus\0evapSensorStatus\0"
    "fridgeRawAdc\0freezerRawAdc\0evapRawAdc"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_fridge__vm__DiagnosticsViewModel[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       2,   14, // methods
      10,   28, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   24,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       3,    1,   25,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 4,    5,

 // properties: name, type, flags
       6, QMetaType::Bool, 0x00495001,
       7, QMetaType::Bool, 0x00495001,
       8, QMetaType::Int, 0x00495001,
       9, QMetaType::QStringList, 0x00495001,
      10, QMetaType::QString, 0x00495001,
      11, QMetaType::QString, 0x00495001,
      12, QMetaType::QString, 0x00495001,
      13, QMetaType::Int, 0x00495001,
      14, QMetaType::Int, 0x00495001,
      15, QMetaType::Int, 0x00495001,

 // properties: notify_signal_id
       0,
       0,
       0,
       0,
       0,
       0,
       0,
       0,
       0,
       0,

       0        // eod
};

void fridge::vm::DiagnosticsViewModel::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<DiagnosticsViewModel *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->diagnosticsChanged(); break;
        case 1: _t->applySnapshot((*reinterpret_cast< const fridge::app::RefrigeratorSnapshot(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (DiagnosticsViewModel::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DiagnosticsViewModel::diagnosticsChanged)) {
                *result = 0;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        auto *_t = static_cast<DiagnosticsViewModel *>(_o);
        (void)_t;
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< bool*>(_v) = _t->hasCriticalFault(); break;
        case 1: *reinterpret_cast< bool*>(_v) = _t->hasAnyFault(); break;
        case 2: *reinterpret_cast< int*>(_v) = _t->faultCount(); break;
        case 3: *reinterpret_cast< QStringList*>(_v) = _t->faultMessages(); break;
        case 4: *reinterpret_cast< QString*>(_v) = _t->fridgeSensorStatus(); break;
        case 5: *reinterpret_cast< QString*>(_v) = _t->freezerSensorStatus(); break;
        case 6: *reinterpret_cast< QString*>(_v) = _t->evapSensorStatus(); break;
        case 7: *reinterpret_cast< int*>(_v) = _t->fridgeRawAdc(); break;
        case 8: *reinterpret_cast< int*>(_v) = _t->freezerRawAdc(); break;
        case 9: *reinterpret_cast< int*>(_v) = _t->evapRawAdc(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
    } else if (_c == QMetaObject::ResetProperty) {
    }
#endif // QT_NO_PROPERTIES
}

QT_INIT_METAOBJECT const QMetaObject fridge::vm::DiagnosticsViewModel::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_fridge__vm__DiagnosticsViewModel.data,
    qt_meta_data_fridge__vm__DiagnosticsViewModel,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *fridge::vm::DiagnosticsViewModel::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *fridge::vm::DiagnosticsViewModel::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_fridge__vm__DiagnosticsViewModel.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int fridge::vm::DiagnosticsViewModel::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 2)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 2;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 2)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 2;
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 10;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 10;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 10;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 10;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 10;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 10;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void fridge::vm::DiagnosticsViewModel::diagnosticsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
