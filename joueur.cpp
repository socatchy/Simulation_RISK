#include "joueur.h"
#include "territoire.h"
#include "carterisk.h"
#include "partie.h"

#include <QDebug> // Pour l'affichage en console

Joueur::Joueur(QString nom, QColor couleur, Joueur::TypeJoueur type, QObject *parent)
    : QObject(parent),
      m_nom(nom),
      m_couleur(couleur),
      m_type(type),
      m_estElimine(false)
{
    // initialisation
}

void Joueur::setPartie(Partie* partie) {
    m_partieAssociee = partie;
}

// --- ACCESSEURS (GETTERS) ---

QString Joueur::getNom() const {
    return m_nom;
}

QColor Joueur::getCouleur() const {
    return m_couleur;
}

Joueur::TypeJoueur Joueur::getType() const {
    return m_type;
}

bool Joueur::estElimine() const {
    return m_estElimine;
}

Partie* Joueur::getPartie() const {
    return m_partieAssociee;
}


// --- GESTION DES CARTES ---

const QList<CarteRisk*>& Joueur::getCartes() const {
    return m_cartesRisk;
}

void Joueur::ajouterCarte(CarteRisk* carte) {
    if (carte) {
        m_cartesRisk.append(carte);
        // Notifie l'UI que la main du joueur a changé
        if (m_partieAssociee && !m_partieAssociee->getModeSansCorps()) {
            emit cartesMisesAJour();
        }
    }
}

bool Joueur::peutEchanger() const {
    // La logique de base : un joueur peut échanger s'il a 5 cartes ou plus (échange forcé).
    // La logique complète d'échange (Inf/Cav/Canon) sera vérifiée au moment de l'action.
    return m_cartesRisk.size() >= 3;
}

// --- STATUT ---

void Joueur::setElimine(bool elimine) {
    if (m_estElimine != elimine) {
        m_estElimine = elimine;

        if (m_estElimine) {
            qDebug() << "Le joueur" << m_nom << "a été éliminé.";
            emit joueurElimine(this);
        }
    }
}

