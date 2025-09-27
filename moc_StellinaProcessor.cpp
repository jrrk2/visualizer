/****************************************************************************
** Meta object code from reading C++ file 'StellinaProcessor.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.9.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "StellinaProcessor.h"
#include <QtCore/qmetatype.h>
#include <QtCore/QList>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'StellinaProcessor.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.9.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN17StellinaProcessorE_t {};
} // unnamed namespace

template <> constexpr inline auto StellinaProcessor::qt_create_metaobjectdata<qt_meta_tag_ZN17StellinaProcessorE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "StellinaProcessor",
        "onShowStretchedViewer",
        "",
        "onLoadImageInViewer",
        "onTestConversion",
        "onTestRevConversion",
        "onLoadImageData",
        "onTestBatch",
        "onRunPresetTest",
        "onTestSkyRegion",
        "onSelectSourceDirectory",
        "onSelectDarkDirectory",
        "onSelectCalibratedDirectory",
        "onSelectPlateSolvedDirectory",
        "onSelectStackedDirectory",
        "onStartProcessing",
        "onStopProcessing",
        "onClearLog",
        "onProcessingModeChanged",
        "onRefreshDarkFrames",
        "onProcessingTimer",
        "calibrateFromStackingJSON",
        "parseStackingJSON",
        "jsonPath",
        "StackingCorrectionData&",
        "data",
        "analyzeStackingCorrections",
        "QList<StackingCorrectionData>",
        "stackingData",
        "sessionStart",
        "analyzeMosaicCorrections",
        "QMap<QString,int>",
        "patternCount",
        "onWCSParametersChanged",
        "onWCSStackingComplete",
        "success",
        "onWCSProgressUpdated",
        "percentage",
        "onWCSStatusUpdated",
        "message",
        "onSaveWCSResult",
        "onLoadSpecificImageInViewer",
        "imagePath",
        "onStellarSolverProgress",
        "current",
        "total",
        "status"
    };

    QtMocHelpers::UintData qt_methods {
        // Slot 'onShowStretchedViewer'
        QtMocHelpers::SlotData<void()>(1, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onLoadImageInViewer'
        QtMocHelpers::SlotData<void()>(3, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onTestConversion'
        QtMocHelpers::SlotData<void()>(4, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onTestRevConversion'
        QtMocHelpers::SlotData<void()>(5, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onLoadImageData'
        QtMocHelpers::SlotData<void()>(6, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onTestBatch'
        QtMocHelpers::SlotData<void()>(7, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onRunPresetTest'
        QtMocHelpers::SlotData<void()>(8, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onTestSkyRegion'
        QtMocHelpers::SlotData<void()>(9, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onSelectSourceDirectory'
        QtMocHelpers::SlotData<void()>(10, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onSelectDarkDirectory'
        QtMocHelpers::SlotData<void()>(11, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onSelectCalibratedDirectory'
        QtMocHelpers::SlotData<void()>(12, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onSelectPlateSolvedDirectory'
        QtMocHelpers::SlotData<void()>(13, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onSelectStackedDirectory'
        QtMocHelpers::SlotData<void()>(14, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onStartProcessing'
        QtMocHelpers::SlotData<void()>(15, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onStopProcessing'
        QtMocHelpers::SlotData<void()>(16, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onClearLog'
        QtMocHelpers::SlotData<void()>(17, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onProcessingModeChanged'
        QtMocHelpers::SlotData<void()>(18, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onRefreshDarkFrames'
        QtMocHelpers::SlotData<void()>(19, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onProcessingTimer'
        QtMocHelpers::SlotData<void()>(20, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'calibrateFromStackingJSON'
        QtMocHelpers::SlotData<void()>(21, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'parseStackingJSON'
        QtMocHelpers::SlotData<bool(const QString &, StackingCorrectionData &)>(22, 2, QMC::AccessPrivate, QMetaType::Bool, {{
            { QMetaType::QString, 23 }, { 0x80000000 | 24, 25 },
        }}),
        // Slot 'analyzeStackingCorrections'
        QtMocHelpers::SlotData<void(const QList<StackingCorrectionData> &, const double &)>(26, 2, QMC::AccessPrivate, QMetaType::Void, {{
            { 0x80000000 | 27, 28 }, { QMetaType::Double, 29 },
        }}),
        // Slot 'analyzeMosaicCorrections'
        QtMocHelpers::SlotData<void(const QList<StackingCorrectionData> &, const QMap<QString,int> &)>(30, 2, QMC::AccessPrivate, QMetaType::Void, {{
            { 0x80000000 | 27, 28 }, { 0x80000000 | 31, 32 },
        }}),
        // Slot 'onWCSParametersChanged'
        QtMocHelpers::SlotData<void()>(33, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onWCSStackingComplete'
        QtMocHelpers::SlotData<void(bool)>(34, 2, QMC::AccessPrivate, QMetaType::Void, {{
            { QMetaType::Bool, 35 },
        }}),
        // Slot 'onWCSProgressUpdated'
        QtMocHelpers::SlotData<void(int)>(36, 2, QMC::AccessPrivate, QMetaType::Void, {{
            { QMetaType::Int, 37 },
        }}),
        // Slot 'onWCSStatusUpdated'
        QtMocHelpers::SlotData<void(const QString &)>(38, 2, QMC::AccessPrivate, QMetaType::Void, {{
            { QMetaType::QString, 39 },
        }}),
        // Slot 'onSaveWCSResult'
        QtMocHelpers::SlotData<void()>(40, 2, QMC::AccessPrivate, QMetaType::Void),
        // Slot 'onLoadSpecificImageInViewer'
        QtMocHelpers::SlotData<void(const QString &)>(41, 2, QMC::AccessPrivate, QMetaType::Void, {{
            { QMetaType::QString, 42 },
        }}),
        // Slot 'onStellarSolverProgress'
        QtMocHelpers::SlotData<void(int, int, const QString &)>(43, 2, QMC::AccessPrivate, QMetaType::Void, {{
            { QMetaType::Int, 44 }, { QMetaType::Int, 45 }, { QMetaType::QString, 46 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<StellinaProcessor, qt_meta_tag_ZN17StellinaProcessorE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject StellinaProcessor::staticMetaObject = { {
    QMetaObject::SuperData::link<QMainWindow::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN17StellinaProcessorE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN17StellinaProcessorE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN17StellinaProcessorE_t>.metaTypes,
    nullptr
} };

void StellinaProcessor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<StellinaProcessor *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->onShowStretchedViewer(); break;
        case 1: _t->onLoadImageInViewer(); break;
        case 2: _t->onTestConversion(); break;
        case 3: _t->onTestRevConversion(); break;
        case 4: _t->onLoadImageData(); break;
        case 5: _t->onTestBatch(); break;
        case 6: _t->onRunPresetTest(); break;
        case 7: _t->onTestSkyRegion(); break;
        case 8: _t->onSelectSourceDirectory(); break;
        case 9: _t->onSelectDarkDirectory(); break;
        case 10: _t->onSelectCalibratedDirectory(); break;
        case 11: _t->onSelectPlateSolvedDirectory(); break;
        case 12: _t->onSelectStackedDirectory(); break;
        case 13: _t->onStartProcessing(); break;
        case 14: _t->onStopProcessing(); break;
        case 15: _t->onClearLog(); break;
        case 16: _t->onProcessingModeChanged(); break;
        case 17: _t->onRefreshDarkFrames(); break;
        case 18: _t->onProcessingTimer(); break;
        case 19: _t->calibrateFromStackingJSON(); break;
        case 20: { bool _r = _t->parseStackingJSON((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<StackingCorrectionData&>>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 21: _t->analyzeStackingCorrections((*reinterpret_cast< std::add_pointer_t<QList<StackingCorrectionData>>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<double>>(_a[2]))); break;
        case 22: _t->analyzeMosaicCorrections((*reinterpret_cast< std::add_pointer_t<QList<StackingCorrectionData>>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QMap<QString,int>>>(_a[2]))); break;
        case 23: _t->onWCSParametersChanged(); break;
        case 24: _t->onWCSStackingComplete((*reinterpret_cast< std::add_pointer_t<bool>>(_a[1]))); break;
        case 25: _t->onWCSProgressUpdated((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 26: _t->onWCSStatusUpdated((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 27: _t->onSaveWCSResult(); break;
        case 28: _t->onLoadSpecificImageInViewer((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 29: _t->onStellarSolverProgress((*reinterpret_cast< std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<int>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[3]))); break;
        default: ;
        }
    }
}

const QMetaObject *StellinaProcessor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *StellinaProcessor::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN17StellinaProcessorE_t>.strings))
        return static_cast<void*>(this);
    return QMainWindow::qt_metacast(_clname);
}

int StellinaProcessor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QMainWindow::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 30)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 30;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 30)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 30;
    }
    return _id;
}
QT_WARNING_POP
