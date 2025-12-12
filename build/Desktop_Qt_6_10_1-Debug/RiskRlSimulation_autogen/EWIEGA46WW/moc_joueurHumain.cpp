/****************************************************************************
** Meta object code from reading C++ file 'joueurHumain.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../joueurHumain.h"
#include <QtCore/qmetatype.h>
#include <QtCore/QList>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'joueurHumain.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN12JoueurHumainE_t {};
} // unnamed namespace

template <> constexpr inline auto JoueurHumain::qt_create_metaobjectdata<qt_meta_tag_ZN12JoueurHumainE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "JoueurHumain",
        "mouvementStrategiqueRequis",
        "",
        "QList<Territoire*>",
        "territoiresPossedes",
        "decisionAttaqueRequise",
        "deplacementConqueteRequis",
        "Territoire*",
        "depart",
        "arrivee",
        "min",
        "max"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'mouvementStrategiqueRequis'
        QtMocHelpers::SignalData<void(const QList<Territoire*> &)>(1, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 4 },
        }}),
        // Signal 'decisionAttaqueRequise'
        QtMocHelpers::SignalData<void(const QList<Territoire*> &)>(5, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 4 },
        }}),
        // Signal 'deplacementConqueteRequis'
        QtMocHelpers::SignalData<void(Territoire *, Territoire *, int, int)>(6, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 7, 8 }, { 0x80000000 | 7, 9 }, { QMetaType::Int, 10 }, { QMetaType::Int, 11 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<JoueurHumain, qt_meta_tag_ZN12JoueurHumainE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject JoueurHumain::staticMetaObject = { {
    QMetaObject::SuperData::link<Joueur::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN12JoueurHumainE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN12JoueurHumainE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN12JoueurHumainE_t>.metaTypes,
    nullptr
} };

void JoueurHumain::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<JoueurHumain *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->mouvementStrategiqueRequis((*reinterpret_cast<std::add_pointer_t<QList<Territoire*>>>(_a[1]))); break;
        case 1: _t->decisionAttaqueRequise((*reinterpret_cast<std::add_pointer_t<QList<Territoire*>>>(_a[1]))); break;
        case 2: _t->deplacementConqueteRequis((*reinterpret_cast<std::add_pointer_t<Territoire*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<Territoire*>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[4]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (JoueurHumain::*)(const QList<Territoire*> & )>(_a, &JoueurHumain::mouvementStrategiqueRequis, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (JoueurHumain::*)(const QList<Territoire*> & )>(_a, &JoueurHumain::decisionAttaqueRequise, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (JoueurHumain::*)(Territoire * , Territoire * , int , int )>(_a, &JoueurHumain::deplacementConqueteRequis, 2))
            return;
    }
}

const QMetaObject *JoueurHumain::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *JoueurHumain::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN12JoueurHumainE_t>.strings))
        return static_cast<void*>(this);
    return Joueur::qt_metacast(_clname);
}

int JoueurHumain::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = Joueur::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 3)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 3;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 3)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 3;
    }
    return _id;
}

// SIGNAL 0
void JoueurHumain::mouvementStrategiqueRequis(const QList<Territoire*> & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 0, nullptr, _t1);
}

// SIGNAL 1
void JoueurHumain::decisionAttaqueRequise(const QList<Territoire*> & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 1, nullptr, _t1);
}

// SIGNAL 2
void JoueurHumain::deplacementConqueteRequis(Territoire * _t1, Territoire * _t2, int _t3, int _t4)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 2, nullptr, _t1, _t2, _t3, _t4);
}
QT_WARNING_POP
