#include "territoire.h"
#include "continent.h"
#include "joueur.h"
#include "partie.h"

Territoire::Territoire(QString nom, QObject *parent)
    : QObject(parent),
      m_nom(nom),
      m_troupes(0), // Initialisé à 0, les troupes seront ajoutées plus tard
      m_proprietaire(nullptr), // Initialisé à nullptr (non possédé)
      m_continent(nullptr)
{
    // Le reste de l'initialisation est fait dans la liste d'initialisation
}

// --- ACCESSEURS (GETTERS) ---

QString Territoire::getNom() const {
    return m_nom;
}

int Territoire::getTroupes() const {
    return m_troupes;
}

Joueur* Territoire::getProprietaire() const {
    return m_proprietaire;
}

Continent* Territoire::getContinent() const {
    return m_continent;
}

const QList<Territoire*>& Territoire::getAdjacents() const {
    return m_adjacents;
}

// --- MUTATEURS (SETTERS & ACTIONS) ---

void Territoire::ajouterTroupes(int nombre) {
    if (nombre > 0) {
        m_troupes += nombre;
        if (!m_modeSansCorps) {
            emit troupesChange(m_troupes);
        }
    }
}

void Territoire::retirerTroupes(int nombre) {
    if (nombre > 0) {
        m_troupes = (m_troupes >= nombre) ? m_troupes - nombre : 0;
        if (!m_modeSansCorps) {
            emit troupesChange(m_troupes);
        }
    }
}

void Territoire::setProprietaire(Joueur* nouveauProprietaire) {
    if (m_proprietaire != nouveauProprietaire) {
        m_proprietaire = nouveauProprietaire;
        if (!m_modeSansCorps) {
            emit proprietaireChange(nouveauProprietaire);
        }
    }
}

void Territoire::ajouterAdjacent(Territoire* territoireAdjacent) {
    if (territoireAdjacent && !m_adjacents.contains(territoireAdjacent)) {
        m_adjacents.append(territoireAdjacent);
        // Important : Ajouter la connexion dans les deux sens (si ce n'est pas déjà fait)
        // C'est souvent géré par une fonction utilitaire dans la classe Partie
    }
}


void Territoire::setContinent(Continent* continentParent) {
    m_continent = continentParent;
}
