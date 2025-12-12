#include "joueurIA.h"
#include "partie.h"
#include "continent.h"
#include "territoire.h"
#include <QDebug>
#include "utility"
#include <QRandomGenerator>

static std::mt19937& getThreadLocalRng() {
    thread_local std::mt19937 rng(std::random_device{}());
    return rng;
}

static int randomBounded(int max) {
    if (max <= 0) return 0;  // PROTECTION
    std::uniform_int_distribution<int> dist(0, max - 1);
    return dist(getThreadLocalRng());
}

// --- I. CONSTRUCTEUR ---

JoueurIA::JoueurIA(QString nom, QColor couleur, TypeJoueur type, QObject *parent)
    // Appel du constructeur parent
    : Joueur(nom, couleur, type, parent)
{
    // Aucune logique spécifique ici, tout est géré par la classe Joueur
}

// --- II. LOGIQUE DE PLACEMENT (L'exécution de la boucle) ---
// Cette méthode est appelée par Partie::demarrerPlacementInitial().
// C'est le point où l'IA prend le relais et agit immédiatement.

void JoueurIA::placerRenforts(int troupesDisponibles, const QList<Territoire*>& territoiresPossedes){
    Partie* partie = m_partieAssociee;
    if(!partie || !partie->getModeSansCorps()){
        qDebug() << this->getNom() << " (IA) reçoit l'ordre de placer " << troupesDisponibles << " troupes.";
    }

    if (troupesDisponibles <= 0 || territoiresPossedes.isEmpty()) {
        if(!partie->getModeSansCorps()){
            qWarning() << "JoueurIA::placerRenforts - Erreur ou aucune troupe à placer.";
        }
        return;
    }

    // 1. Logique de Décision de l'IA (Simplifiée : placement aléatoire sur ses territoires)

    // Sélectionne un index aléatoire dans la liste des territoires possédés
    int randomIndex = randomBounded(territoiresPossedes.size());
    Territoire* cible = territoiresPossedes.at(randomIndex);

    // 2. Exécution de l'Action et Rappel de la Partie

    // Récupérer le pointeur vers la classe Partie (le parent de JoueurIA)

    if (cible && partie) {
        if(!partie->getModeSansCorps()){
            qDebug() << "   -> IA place " << troupesDisponibles << " sur " << cible->getNom();
        }

        // C'est cette ligne qui fait avancer la boucle de jeu
        // L'IA exécute son action et appelle le slot de la Partie pour continuer le jeu.
        partie->recevoirPlacement(cible, troupesDisponibles);
    } else {
        if(!partie->getModeSansCorps()){
            qWarning() << "JoueurIA::placerRenforts - Impossible d'exécuter l'action (cible/partie manquante).";
        }
    }
}

bool JoueurIA::conqueteCompleteContinent(Territoire* cible, const QList<Territoire*>& carteMonde) {
    Partie* partie = getPartie();
    if (!partie) return false;

    // Trouver le continent de la cible
    Continent* continentCible = nullptr;
    for (Continent* c : partie->getListeContinents()) {
        for (Territoire* t : c->getTerritoires()) {
            if (t == cible) {
                continentCible = c;
                break;
            }
        }
        if (continentCible) break;
    }

    if (!continentCible) return false;

    // Vérifier si on possède tous les autres territoires de ce continent
    for (Territoire* t : continentCible->getTerritoires()) {
        if (t == cible) continue;  // On va le conquérir
        if (t->getProprietaire() != this) {
            return false;  // Un autre territoire n'est pas à nous
        }
    }

    return true;  // Conquérir cette cible nous donne le continent !
}


int JoueurIA::calculerBonusContinent(Territoire* territoire) {
    Partie* partie = getPartie();
    if (!partie) return 0;

    for (Continent* c : partie->getListeContinents()) {
        for (Territoire* t : c->getTerritoires()) {
            if (t == territoire) {
                return c->getBonusRenforts();
            }
        }
    }
    return 0;
}




QPair<Territoire*, Territoire*> JoueurIA::trouverMeilleureAttaque(
    ActionAttaque action, const QList<Territoire*>& carteMonde) {

    // Collecter TOUTES les attaques possibles qui respectent le seuil
    QList<QPair<Territoire*, Territoire*>> attaquesPossibles;

    float seuilRatio;
    switch (action) {
    case ActionAttaque::SiAvantageFort:   seuilRatio = 3.0f; break;
    case ActionAttaque::SiAvantageMoyen:  seuilRatio = 2.0f; break;
    case ActionAttaque::SiAvantageFaible: seuilRatio = 1.5f; break;
    case ActionAttaque::PlusFaible:       seuilRatio = 1.0f; break;
    case ActionAttaque::PourContinent:    seuilRatio = 1.2f; break;
    default: return {nullptr, nullptr};
    }

    for (Territoire* t : carteMonde) {
        if (t->getProprietaire() != this) continue;
        if (t->getTroupes() <= 1) continue;

        for (Territoire* adj : t->getAdjacents()) {
            if (adj->getProprietaire() == this) continue;

            float ratio = (float)t->getTroupes() / std::max(1, adj->getTroupes());

            if (ratio < seuilRatio) continue;

            // Pour PourContinent, ne garder que les cibles qui complètent un continent
            if (action == ActionAttaque::PourContinent) {
                if (!conqueteCompleteContinent(adj, carteMonde)) continue;
            }

            attaquesPossibles.append(qMakePair(t, adj));
        }
    }

    // Choix ALÉATOIRE parmi les attaques valides
    if (attaquesPossibles.isEmpty()) {
        return {nullptr, nullptr};
    }

    int idx = randomBounded(attaquesPossibles.size());
    return attaquesPossibles.at(idx);
}


bool JoueurIA::deciderContinuerCombat(Territoire* attaquant, Territoire* defenseur) {
    Partie* partie = getPartie();
    if (!partie || !attaquant || !defenseur) return false;

    if (defenseur->getTroupes() <= 0) return false;
    if (defenseur->getProprietaire() == this) return false;
    if (attaquant->getTroupes() <= 1) return false;

    float ratio = (float)attaquant->getTroupes() / std::max(1, defenseur->getTroupes());

    if (m_modeRL && m_agent) {
        // MODE RL - décision basée uniquement sur le ratio (pas d'heuristique)
        EtatAttaque etat = extraireEtatAttaque(partie->getCarteMonde());
        etat.ratioForcesMeilleurCible = ratio;

        ActionAttaque action = m_agent->choisirAttaque(etat);

        switch (action) {
        case ActionAttaque::Stop:
            return false;
        case ActionAttaque::SiAvantageFort:
            return (ratio >= 3.0f);
        case ActionAttaque::SiAvantageMoyen:
            return (ratio >= 2.0f);
        case ActionAttaque::SiAvantageFaible:
            return (ratio >= 1.5f);
        case ActionAttaque::PourContinent:
        case ActionAttaque::PlusFaible:
            return true;
        default:
            return true;
        }
    } else {
        // MODE CLASSIQUE
        return (attaquant->getTroupes() > 1);
    }
}



void JoueurIA::demanderMouvementStrategique(const QList<Territoire*>& territoiresPossedes) {
    Partie* partie = getPartie();
    if (!partie) return;

    // PROTECTION : pas de territoires = on termine
    if (territoiresPossedes.isEmpty()) {
        partie->terminerDeplacement();
        return;
    }

    if(!partie->getModeSansCorps()){
        qDebug() << this->getNom() << " (IA) Phase Déplacement : Décision.";
    }
    // 1. Logique Aléatoire (Déplacer ou Passer)
    if (randomBounded(2) == 0) { // 50% de chance de ne pas bouger
        partie->terminerDeplacement(); // L'IA choisit de terminer sa phase de déplacement
        return;
    }

    // 2. Tenter de trouver un mouvement valide (simple)
    for (Territoire* depart : territoiresPossedes) {
        if (depart->getTroupes() > 1) {
            for (Territoire* arrivee : depart->getAdjacents()) {
                // Vérification basique : arrivee doit appartenir à l'IA et être connexe (simplifié ici par adjacence)
                if (arrivee->getProprietaire() == this && depart != arrivee) {
                    int nombre = depart->getTroupes() - 1; // Déplace toutes les troupes sauf une

                    // Exécuter le mouvement et sortir de la fonction (le mouvement est unique)
                    partie->deplacerTroupes(depart, arrivee, nombre);
                    partie->terminerDeplacement();
                    return;
                }
            }
        }
    }

    // Si aucune boucle ne trouve de déplacement valide ou si la première vérification a échoué
    partie->terminerDeplacement();
}


void JoueurIA::demanderDecisionAttaque(const QList<Territoire*>& carteMonde) {
    Partie* partie = getPartie();
    if (!partie) return;

    if (!partie->getModeSansCorps()) {
        qDebug() << this->getNom() << " (IA) Phase Attaque : Décision.";
    }

    Territoire* territoireAttaquant = nullptr;
    Territoire* territoireDefenseur = nullptr;

    if (m_modeRL && m_agent) {
        // === MODE RL ===
        EtatAttaque etat = extraireEtatAttaque(carteMonde);
        ActionAttaque action = m_agent->choisirAttaque(etat);

        // Si l'agent choisit de ne pas attaquer
        if (action == ActionAttaque::Stop) {
            if (!partie->getModeSansCorps()) {
                qDebug() << this->getNom() << " (IA-RL) choisit de NE PAS attaquer.";
            }
            partie->demanderDeplacement();
            return;
        }

        // Trouver la meilleure attaque selon l'action choisie
        auto paire = trouverMeilleureAttaque(action, carteMonde);
        territoireAttaquant = paire.first;
        territoireDefenseur = paire.second;

    } else {
        // === MODE CLASSIQUE (ton code actuel) ===

        // 1. DÉCISION ALÉATOIRE : 90% de chance d'attaquer
        if (randomBounded(10) == 0) {
            if (!partie->getModeSansCorps()) {
                qDebug() << this->getNom() << " (IA) choisit de NE PAS attaquer.";
            }
            partie->demanderDeplacement();
            return;
        }

        // 2. TROUVER UNE CIBLE AU HASARD
        QList<Territoire*> territoiresPossedes = partie->getTerritoiresPossedes(this);
        std::shuffle(territoiresPossedes.begin(), territoiresPossedes.end(), getThreadLocalRng());

        for (Territoire* attaquant : std::as_const(territoiresPossedes)) {
            if (attaquant->getTroupes() > 1) {
                QList<Territoire*> voisins = attaquant->getAdjacents();
                std::shuffle(voisins.begin(), voisins.end(), getThreadLocalRng());

                for (Territoire* defenseur : std::as_const(voisins)) {
                    if (defenseur->getProprietaire() != this) {
                        territoireAttaquant = attaquant;
                        territoireDefenseur = defenseur;
                        break;
                    }
                }
            }
            if (territoireAttaquant) break;
        }
    }

    // 3. EXÉCUTION DE L'ATTAQUE OU FIN DE PHASE
    if (territoireAttaquant && territoireDefenseur) {
        if (!partie->getModeSansCorps()) {
            qDebug() << this->getNom() << " (IA) attaque " << territoireDefenseur->getNom()
            << " depuis " << territoireAttaquant->getNom();
        }
        partie->demarrerCombat(territoireAttaquant, territoireDefenseur,
                               territoireAttaquant->getTroupes() - 1);
    } else {
        if (!partie->getModeSansCorps()) {
            qDebug() << this->getNom() << " (IA) n'a trouvé aucune cible valide.";
        }
        partie->demanderDeplacement();
    }
}

void JoueurIA::decisionRenfortsRequise(int troupesDisponibles, const QList<Territoire*>& territoiresPossedes) {
    Partie* partie = getPartie();
    if (!partie) {
        return;
    }

    if (territoiresPossedes.isEmpty()) {
        partie->demarrerPhaseAttaque();
        return;
    }

    while (troupesDisponibles > 0) {
        Territoire* cible = nullptr;

        if (m_modeRL && m_agent) {
            // === MODE RL ===
            EtatPlacement etat = extraireEtatPlacement(partie->getCarteMonde());
            ActionPlacement action = m_agent->choisirPlacement(etat);
            cible = actionPlacementVersTeritoire(action, territoiresPossedes);
        } else {
            // === MODE CLASSIQUE (aléatoire) ===
            if (territoiresPossedes.isEmpty()) break;  // PROTECTION SUPPLÉMENTAIRE
            int randomIndex = randomBounded(territoiresPossedes.size());
            cible = territoiresPossedes.at(randomIndex);
        }

        if (!cible) break;

        partie->placerTroupes(cible, 1);
        troupesDisponibles -= 1;
    }

    partie->demarrerPhaseAttaque();
}

Territoire* JoueurIA::actionPlacementVersTeritoire(ActionPlacement action,
                                                   const QList<Territoire*>& mesTerritoires) {
    if (mesTerritoires.isEmpty()) return nullptr;

    Partie* partie = getPartie();
    if (!partie) return mesTerritoires.first();

    const QList<Continent*>& continents = partie->getListeContinents();

    switch (action) {
    case ActionPlacement::Afrique:
    case ActionPlacement::Asie:
    case ActionPlacement::Europe:
    case ActionPlacement::AmeriqueDuNord:
    case ActionPlacement::AmeriqueDuSud:
    case ActionPlacement::Oceanie: {
        int indexContinent = static_cast<int>(action);
        if (indexContinent >= continents.size()) return mesTerritoires.first();

        Continent* c = continents[indexContinent];

        // Collecter mes territoires dans ce continent
        QList<Territoire*> territoiresDansContinent;
        for (Territoire* t : c->getTerritoires()) {
            if (t->getProprietaire() == this) {
                territoiresDansContinent.append(t);
            }
        }

        // Choix ALÉATOIRE parmi les territoires du continent
        if (!territoiresDansContinent.isEmpty()) {
            int idx = randomBounded(territoiresDansContinent.size());
            return territoiresDansContinent.at(idx);
        }

        // Fallback : territoire aléatoire
        return mesTerritoires.at(randomBounded(mesTerritoires.size()));
    }

    case ActionPlacement::Frontiere: {
        // Collecter les territoires qui ont au moins un voisin ennemi
        QList<Territoire*> frontieres;
        for (Territoire* t : mesTerritoires) {
            for (Territoire* adj : t->getAdjacents()) {
                if (adj->getProprietaire() != this) {
                    frontieres.append(t);
                    break;
                }
            }
        }

        // Choix ALÉATOIRE parmi les frontières
        if (!frontieres.isEmpty()) {
            return frontieres.at(randomBounded(frontieres.size()));
        }
        return mesTerritoires.at(randomBounded(mesTerritoires.size()));
    }

    case ActionPlacement::Offensif: {
        // Collecter les territoires qui peuvent attaquer (>1 troupe et voisin ennemi)
        QList<Territoire*> offensifs;
        for (Territoire* t : mesTerritoires) {
            if (t->getTroupes() > 1) {
                for (Territoire* adj : t->getAdjacents()) {
                    if (adj->getProprietaire() != this) {
                        offensifs.append(t);
                        break;
                    }
                }
            }
        }

        // Choix ALÉATOIRE parmi les offensifs
        if (!offensifs.isEmpty()) {
            return offensifs.at(randomBounded(offensifs.size()));
        }
        return mesTerritoires.at(randomBounded(mesTerritoires.size()));
    }

    default:
        return mesTerritoires.at(randomBounded(mesTerritoires.size()));
    }
}

EtatAttaque JoueurIA::extraireEtatAttaque(const QList<Territoire*>& carteMonde) {
    EtatAttaque etat;

    int mesTerritoires = 0;
    int mesToupes = 0, troupesTotal = 0;
    float meilleurRatio = 0.0f;
    bool peutCompleter = false;
    float valeurCible = 0.0f;

    for (Territoire* t : carteMonde) {
        troupesTotal += t->getTroupes();
        if (t->getProprietaire() == this) {
            mesTerritoires++;
            mesToupes += t->getTroupes();

            if (t->getTroupes() > 1) {
                for (Territoire* adj : t->getAdjacents()) {
                    if (adj->getProprietaire() != this) {
                        float ratio = (float)t->getTroupes() / std::max(1, adj->getTroupes());

                        if (ratio > meilleurRatio) {
                            meilleurRatio = ratio;
                            valeurCible = 1.0f;

                            // Vérifier si cette cible complète un continent
                            if (conqueteCompleteContinent(adj, carteMonde)) {
                                peutCompleter = true;
                                valeurCible += calculerBonusContinent(adj) / 7.0f;  // Normaliser (max bonus = 7 pour Asie)
                            }
                        }
                    }
                }
            }
        }
    }

    etat.ratioTerritoires = (float)mesTerritoires / carteMonde.size();
    etat.ratioTroupes = (float)mesToupes / std::max(1, troupesTotal);
    etat.ratioForcesMeilleurCible = std::min(meilleurRatio / 5.0f, 1.0f);  // Normaliser
    etat.valeurStrategiqueCible = std::min(valeurCible, 1.0f);
    etat.peutCompleterContinent = peutCompleter;

    return etat;
}

EtatPlacement JoueurIA::extraireEtatPlacement(const QList<Territoire*>& carteMonde) {
    EtatPlacement etat;

    Partie* partie = getPartie();
    if (!partie) return etat;

    int mesTerritoires = 0;
    int mesToupes = 0, troupesTotal = 0;

    for (Territoire* t : carteMonde) {
        troupesTotal += t->getTroupes();
        if (t->getProprietaire() == this) {
            mesTerritoires++;
            mesToupes += t->getTroupes();
        }
    }

    etat.ratioTerritoires = (float)mesTerritoires / carteMonde.size();
    etat.ratioTroupes = (float)mesToupes / std::max(1, troupesTotal);

    // Calcul par continent
    const QList<Continent*>& continents = partie->getListeContinents();

    for (int i = 0; i < 6 && i < continents.size(); i++) {
        Continent* c = continents[i];
        int mesTerr = 0;
        int totalTerr = c->getTerritoires().size();
        int menace = 0;

        for (Territoire* t : c->getTerritoires()) {
            if (t->getProprietaire() == this) {
                mesTerr++;
                for (Territoire* adj : t->getAdjacents()) {
                    if (adj->getProprietaire() != this) {
                        menace += adj->getTroupes();
                    }
                }
            }
        }

        etat.controleContinents[i] = (float)mesTerr / std::max(1, totalTerr);
        etat.menaceParContinent[i] = std::min((float)menace / 20.0f, 1.0f);
    }

    return etat;
}



void JoueurIA::choisirSuiteCombat(Territoire* attaquant, Territoire* defenseur) {
    Partie* partie = getPartie();
    if (!partie) return;

    // === PROTECTIONS ANTI-BOUCLE INFINIE ===

    // 1. Pointeurs valides ?
    if (!attaquant || !defenseur) {
        partie->retirerAttaque();
        return;
    }

    // 2. Défenseur déjà conquis (0 troupes OU propriétaire changé) ?
    if (defenseur->getTroupes() <= 0 || defenseur->getProprietaire() == this) {
        return;  // La conquête est gérée par Partie::continuerAttaque
    }

    // 3. Attaquant trop faible ?
    if (attaquant->getTroupes() <= 1) {
        partie->retirerAttaque();
        return;
    }

    // === LOGIQUE DE DÉCISION ===

    bool continuer = true;

    if (m_modeRL && m_agent) {
        // === MODE RL ===
        EtatAttaque etat = extraireEtatAttaque(partie->getCarteMonde());

        etat.ratioForcesMeilleurCible = (float)attaquant->getTroupes() /
                                        std::max(1, defenseur->getTroupes());
        etat.peutCompleterContinent = conqueteCompleteContinent(defenseur, partie->getCarteMonde());
        etat.valeurStrategiqueCible = etat.peutCompleterContinent ? 1.0f : 0.5f;

        ActionAttaque action = m_agent->choisirAttaque(etat);

        switch (action) {
        case ActionAttaque::Stop:
            continuer = false;
            break;
        case ActionAttaque::SiAvantageFort:
            continuer = (etat.ratioForcesMeilleurCible >= 3.0f);
            break;
        case ActionAttaque::SiAvantageMoyen:
            continuer = (etat.ratioForcesMeilleurCible >= 2.0f);
            break;
        case ActionAttaque::SiAvantageFaible:
            continuer = (etat.ratioForcesMeilleurCible >= 1.5f);
            break;
        case ActionAttaque::PourContinent:
            continuer = etat.peutCompleterContinent || (etat.ratioForcesMeilleurCible >= 2.0f);
            break;
        case ActionAttaque::PlusFaible:
            continuer = true;
            break;
        default:
            continuer = true;
        }

        float reward = (etat.ratioForcesMeilleurCible - 1.0f) * 0.1f;
        m_agent->rewardAttaque(reward, etat);

    } else {
        // === MODE CLASSIQUE ===
        continuer = (attaquant->getTroupes() > 1);
    }

    // === EXÉCUTION ===

    if (continuer && attaquant->getTroupes() > 1) {  // Double vérification !
        int troupesEngagees = attaquant->getTroupes() - 1;
        partie->continuerAttaque(troupesEngagees);
    } else {
        partie->retirerAttaque();
    }
}


void JoueurIA::demanderDeplacementConquete(Territoire* depart, Territoire* arrivee, int minTroupes, int maxTroupes) {
    Partie* partie = getPartie();
    if (!partie) return;

    // Stratégie IA simple : On déplace le maximum pour sécuriser la conquête
    int troupesADeplacer = maxTroupes;

    if(!partie->getModeSansCorps()){
        qDebug() << this->getNom() << " (IA) Victoire ! Je déplace " << troupesADeplacer << " troupes.";
    }

    // attention ici, l'IA doit rappeler la Partie pour valider le mouvement et continuer le jeu
    partie->recevoirDeplacementConquete(troupesADeplacer);
}
