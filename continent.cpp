
#include "territoire.h"
#include "continent.h"

Continent::Continent(QString nom, int bonus, QObject *parent)
    : QObject(parent),
      m_nom(nom),
      m_bonusRenforts(bonus)
{
}

// --- ACCESSEURS (GETTERS) ---

QString Continent::getNom() const {
    return m_nom;
}

int Continent::getBonusRenforts() const {
    return m_bonusRenforts;
}

const QList<Territoire*>& Continent::getTerritoires() const {
    return m_territoires;
}

// --- MUTATEURS ---

void Continent::ajouterTerritoire(Territoire* territoire) {
    if (territoire && !m_territoires.contains(territoire)) {
        m_territoires.append(territoire);
        // On s'assure que le territoire pointe vers ce continent (liaison bidirectionnelle)
        // Note: cette fonction sera appelée lors de la phase Partie::creerCarteMonde()
    }
}

// --- LOGIQUE ---

bool Continent::estControlePar(Joueur* joueur) const {
    if (!joueur) {
        return false;
    }

    // Parcourt tous les territoires du continent
    for (Territoire* territoire : m_territoires) {
        // Si UN seul territoire n'appartient pas au joueur
        if (territoire->getProprietaire() != joueur) {
            return false;
        }
    }

    // Si la boucle est terminée, cela signifie que le joueur possède tous les territoires
    return true;
}
