/****************************************************************************
** Meta object code from reading C++ file 'partie.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../partie.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'partie.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.10.1. It"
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
struct qt_meta_tag_ZN6PartieE_t {};
} // unnamed namespace

template <> constexpr inline auto Partie::qt_create_metaobjectdata<qt_meta_tag_ZN6PartieE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "Partie",
        "phaseChangee",
        "",
        "Partie::PhaseJeu",
        "nouvellePhase",
        "tourChange",
        "Joueur*",
        "nouveauJoueur",
        "partieTerminee",
        "gagnant",
        "messageJeu",
        "message",
        "decisionCombatRequise",
        "Territoire*",
        "attaquant",
        "defenseur",
        "maxDesDisponibles",
        "demandeDecisionPhaseAttaque",
        "demandeDeplacementConquete",
        "depart",
        "arrivee",
        "minTroupes",
        "maxTroupes",
        "recevoirPlacement",
        "cible",
        "nombreTroupes",
        "continuerAttaque",
        "nbChoisis",
        "retirerAttaque",
        "terminerDeplacement",
        "recevoirDecisionAttaque",
        "continuerAttaques",
        "demanderDeplacement",
        "recevoirDeplacementConquete",
        "PhaseJeu",
        "PhaseRenforts",
        "PhaseAttaque",
        "PhaseDeplacement"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'phaseChangee'
        QtMocHelpers::SignalData<void(Partie::PhaseJeu)>(1, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 4 },
        }}),
        // Signal 'tourChange'
        QtMocHelpers::SignalData<void(Joueur *)>(5, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 7 },
        }}),
        // Signal 'partieTerminee'
        QtMocHelpers::SignalData<void(Joueur *)>(8, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 9 },
        }}),
        // Signal 'messageJeu'
        QtMocHelpers::SignalData<void(const QString &)>(10, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 11 },
        }}),
        // Signal 'decisionCombatRequise'
        QtMocHelpers::SignalData<void(Territoire *, Territoire *, int)>(12, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 13, 14 }, { 0x80000000 | 13, 15 }, { QMetaType::Int, 16 },
        }}),
        // Signal 'demandeDecisionPhaseAttaque'
        QtMocHelpers::SignalData<void()>(17, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'demandeDeplacementConquete'
        QtMocHelpers::SignalData<void(Territoire *, Territoire *, int, int)>(18, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 13, 19 }, { 0x80000000 | 13, 20 }, { QMetaType::Int, 21 }, { QMetaType::Int, 22 },
        }}),
        // Slot 'recevoirPlacement'
        QtMocHelpers::SlotData<void(Territoire *, int)>(23, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 13, 24 }, { QMetaType::Int, 25 },
        }}),
        // Slot 'continuerAttaque'
        QtMocHelpers::SlotData<void(int)>(26, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 27 },
        }}),
        // Slot 'retirerAttaque'
        QtMocHelpers::SlotData<void()>(28, 2, QMC::AccessPublic, QMetaType::Void),
        // Slot 'terminerDeplacement'
        QtMocHelpers::SlotData<void()>(29, 2, QMC::AccessPublic, QMetaType::Void),
        // Slot 'recevoirDecisionAttaque'
        QtMocHelpers::SlotData<void(bool)>(30, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Bool, 31 },
        }}),
        // Slot 'demanderDeplacement'
        QtMocHelpers::SlotData<void()>(32, 2, QMC::AccessPublic, QMetaType::Void),
        // Slot 'recevoirDeplacementConquete'
        QtMocHelpers::SlotData<void(int)>(33, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 25 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
        // enum 'PhaseJeu'
        QtMocHelpers::EnumData<enum PhaseJeu>(34, 34, QMC::EnumFlags{}).add({
            {   35, PhaseJeu::PhaseRenforts },
            {   36, PhaseJeu::PhaseAttaque },
            {   37, PhaseJeu::PhaseDeplacement },
        }),
    };
    return QtMocHelpers::metaObjectData<Partie, qt_meta_tag_ZN6PartieE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject Partie::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN6PartieE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN6PartieE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN6PartieE_t>.metaTypes,
    nullptr
} };

void Partie::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<Partie *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->phaseChangee((*reinterpret_cast<std::add_pointer_t<Partie::PhaseJeu>>(_a[1]))); break;
        case 1: _t->tourChange((*reinterpret_cast<std::add_pointer_t<Joueur*>>(_a[1]))); break;
        case 2: _t->partieTerminee((*reinterpret_cast<std::add_pointer_t<Joueur*>>(_a[1]))); break;
        case 3: _t->messageJeu((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 4: _t->decisionCombatRequise((*reinterpret_cast<std::add_pointer_t<Territoire*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<Territoire*>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[3]))); break;
        case 5: _t->demandeDecisionPhaseAttaque(); break;
        case 6: _t->demandeDeplacementConquete((*reinterpret_cast<std::add_pointer_t<Territoire*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<Territoire*>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[4]))); break;
        case 7: _t->recevoirPlacement((*reinterpret_cast<std::add_pointer_t<Territoire*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2]))); break;
        case 8: _t->continuerAttaque((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 9: _t->retirerAttaque(); break;
        case 10: _t->terminerDeplacement(); break;
        case 11: _t->recevoirDecisionAttaque((*reinterpret_cast<std::add_pointer_t<bool>>(_a[1]))); break;
        case 12: _t->demanderDeplacement(); break;
        case 13: _t->recevoirDeplacementConquete((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (Partie::*)(Partie::PhaseJeu )>(_a, &Partie::phaseChangee, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (Partie::*)(Joueur * )>(_a, &Partie::tourChange, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (Partie::*)(Joueur * )>(_a, &Partie::partieTerminee, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (Partie::*)(const QString & )>(_a, &Partie::messageJeu, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (Partie::*)(Territoire * , Territoire * , int )>(_a, &Partie::decisionCombatRequise, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (Partie::*)()>(_a, &Partie::demandeDecisionPhaseAttaque, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (Partie::*)(Territoire * , Territoire * , int , int )>(_a, &Partie::demandeDeplacementConquete, 6))
            return;
    }
}

const QMetaObject *Partie::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Partie::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN6PartieE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int Partie::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 14)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 14;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 14)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 14;
    }
    return _id;
}

// SIGNAL 0
void Partie::phaseChangee(Partie::PhaseJeu _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 0, nullptr, _t1);
}

// SIGNAL 1
void Partie::tourChange(Joueur * _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 1, nullptr, _t1);
}

// SIGNAL 2
void Partie::partieTerminee(Joueur * _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 2, nullptr, _t1);
}

// SIGNAL 3
void Partie::messageJeu(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 3, nullptr, _t1);
}

// SIGNAL 4
void Partie::decisionCombatRequise(Territoire * _t1, Territoire * _t2, int _t3)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 4, nullptr, _t1, _t2, _t3);
}

// SIGNAL 5
void Partie::demandeDecisionPhaseAttaque()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void Partie::demandeDeplacementConquete(Territoire * _t1, Territoire * _t2, int _t3, int _t4)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 6, nullptr, _t1, _t2, _t3, _t4);
}
QT_WARNING_POP
