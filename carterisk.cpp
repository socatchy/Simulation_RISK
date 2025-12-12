#include "carterisk.h"
#include "territoire.h"

CarteRisk::CarteRisk(TypeUnite type, Territoire* territoireAssocie, QObject *parent)
    : QObject(parent),
      m_type(type),
      m_territoireAssocie(territoireAssocie)
{
}

QString CarteRisk::getTypeString() const
{
    switch (m_type) {
        case Infanterie: return "Infanterie";
        case Cavalerie: return "Cavalerie";
        case Canon: return "Canon";
        case Joker: return "Joker";
    }
    return "Inconnu";
}

