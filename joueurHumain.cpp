#include "joueurHumain.h"
#include "partie.h"    // Nécessaire pour appeler Partie::recevoirPlacement
#include "territoire.h"
#include <QDebug>



// --- I. CONSTRUCTEUR ---
    // Le constructeur prend tous les arguments et les transmet au constructeur de la classe Joueur.
    JoueurHumain::JoueurHumain(QString nom, QColor couleur, TypeJoueur type, QObject *parent)
    // Appel du constructeur parent
    : Joueur(nom, couleur, type, parent)
{
    // Aucune logique spécifique ici, tout est géré par la classe Joueur
}

void JoueurHumain::placerRenforts(int troupesDisponibles, const QList<Territoire*>& territoiresPossedes)
{
    // L'humain doit signaler à l'UI de démarrer le placement des renforts
    // (Cette logique est similaire à demanderMouvementStrategique)
    // emit demandeRenfortsRequis(troupesDisponibles, territoiresPossedes);
}

void JoueurHumain::demanderMouvementStrategique(const QList<Territoire*>& territoiresPossedes) {
    // 1. Émettre un signal à l'UI
    // L'interface utilisateur reçoit ce signal et active les boutons/clics pour
    // choisir le déplacement unique (Départ, Arrivée, Nombre) ou pour passer.
    emit mouvementStrategiqueRequis(territoiresPossedes);

    // 2. Le contrôle est maintenant entre les mains de l'utilisateur (via l'UI).
    // L'UI appellera soit :
    // - Partie::deplacerTroupes(...)
    // - Partie::terminerDeplacement()
    // Le programme attend la prochaine action du joueur.
}


void JoueurHumain::demanderDeplacementConquete(Territoire* depart, Territoire* arrivee, int minTroupes, int maxTroupes) {
    qDebug() << this->getNom() << " (Humain) : Conquête ! Attente de la décision de l'utilisateur.";

    // On passe le relais à l'interface graphique
    emit deplacementConqueteRequis(depart, arrivee, minTroupes, maxTroupes);
}
