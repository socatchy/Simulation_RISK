#include "partie.h"
#include "joueur.h"
#include "joueurIA.h"
#include "territoire.h"
#include "continent.h"
#include "carterisk.h"
#include <QDebug>
#include "QQueue"
#include "QSet"
#include "random"
#include <QRandomGenerator>
#include <algorithm> // Pour std::random_shuffle ou qShuffle
#include <QTimer>

static std::mt19937& getThreadLocalRng() {
    thread_local std::mt19937 rng(std::random_device{}());
    return rng;
}

static int randomBounded(int max) {
    if (max <= 0) return 0;  // PROTECTION
    std::uniform_int_distribution<int> dist(0, max - 1);
    return dist(getThreadLocalRng());
}

Partie::Partie(QObject *parent)
    : QObject(parent),
      m_tourActuel(0),
      m_indexJoueurActuel(-1),
      m_phaseActuelle(PhaseRenforts),
      m_valeurEchangeCartes(4), // Première valeur d'échange
      m_modeSansCorps(false)
{
    // Connexions entre les éléments du jeu (IA, GUI, etc.) peuvent être faites ici ou dans MainWindow
}

Partie::~Partie()
{
    // Nettoyer les ressources (Territoire, Continent, CarteRisk, Joueur)
    qDeleteAll(m_carteMonde);
    qDeleteAll(m_continents);
    qDeleteAll(m_pioche);
    qDeleteAll(m_defausse);
    qDeleteAll(m_joueurs);
}


            // ACCESSEURS //

Joueur* Partie::getJoueurActuel() const{
    if (m_joueurs.isEmpty()) {
        return nullptr;
    }
    // Utilisez l'index du joueur actuel pour retourner le Joueur* approprié
    return m_joueurs.at(m_indexJoueurActuel);
}

const QList<Territoire*>& Partie::getCarteMonde() const {
    return m_carteMonde;
}

const QList<Continent*>& Partie::getListeContinents() const {
    return m_continents;
}

const QList<Joueur*>& Partie::getListeJoueurs() const {
    return m_joueurs;
}

Partie::PhaseJeu Partie::getPhaseActuelle() const {
    return m_phaseActuelle;
}


        //.........//


        //METHODES D'INITIALISATION//

void Partie::piocherCarte(Joueur* joueur) {
    // VALIDATION DU POINTEUR CRITIQUE
    if (this == nullptr) {
        qCritical() << "CRITIQUE : Appel de piocherCarte sur une Partie NULL !";
        return;
    }
    if (!joueur) {
        if(!m_modeSansCorps){
            qWarning() << "PiocherCarte: Joueur cible est null.";
        }
        return;
    }

    if (getTerritoiresPossedes(joueur).isEmpty()) {
        return;
    }

    // Vérifier que le joueur est toujours dans la liste des joueurs actifs
    if (!m_joueurs.contains(joueur)) {
        if(!m_modeSansCorps){
            qWarning() << "PiocherCarte: Le joueur n'est plus dans la partie !";
        }
        return;
    }

    // Vérification de l'état de la pioche
    if (m_pioche.isEmpty()) {
        if(!m_modeSansCorps){
            qDebug() << "Pioche vide. Mélange de la défausse en cours.";
        }
        if (m_defausse.isEmpty()) {
            if(!m_modeSansCorps){
                qWarning() << "PiocherCarte: Pioche et défausse sont vides.";
            }
            return;
        }

        m_pioche = m_defausse;
        m_defausse.clear();

        std::random_device rd;
        std::mt19937 rng(rd());
        std::shuffle(m_pioche.begin(), m_pioche.end(), rng);

        if(!m_modeSansCorps){
            qDebug() << "La pioche a été reconstituée avec " << m_pioche.size() << " cartes.";
        }
    }

    CarteRisk* cartePiochee = m_pioche.takeFirst();

    // PROTECTION : Vérifier que la carte est valide
    if (!cartePiochee) {
        if(!m_modeSansCorps){
            qWarning() << "PiocherCarte: Carte piochée invalide !";
        }
        return;
    }

    joueur->ajouterCarte(cartePiochee);

    if(!m_modeSansCorps){
        emit messageJeu(joueur->getNom() + " pioche une nouvelle carte.");
    }
}


void Partie::setModeSansCorps(bool sanscorps) { //activer le mode sans Corps
    m_modeSansCorps = sanscorps;
}


void Partie::initialiserNouvellePartie(QList<Joueur*> joueurs) {
    m_joueurs = joueurs;
    m_troupesInitialesRestantes.clear();
    m_tourActuel = 0;
    m_indexJoueurActuel = 0;
    m_valeurEchangeCartes = 4;
    m_mouvementUniqueEffectue = false;
    m_attaquantActuel = nullptr;
    m_défenseurActuel = nullptr;

    // OPTIMISATION : Ne créer la carte qu'une seule fois !
    if (m_carteMonde.isEmpty()) {
        creerCarteMonde();
    } else {
        // Réinitialiser l'état des territoires existants
        reinitialiserTerritoires();
    }

    distribuerTerritoires(m_joueurs);
    demarrerPlacementInitial();

    if(!m_modeSansCorps){
        emit tourChange(getJoueurActuel());
        emit messageJeu("Début de la partie. Tour de " + getJoueurActuel()->getNom());
    }
    demarrerTour();
}

void Partie::reinitialiserTerritoires() {
    for (Territoire* t : m_carteMonde) {
        t->setProprietaire(nullptr);
        t->setTroupes(0);  // Nouvelle méthode à ajouter dans Territoire
    }
    invaliderCache();
}

void Partie::creerCarteMonde() {
    // Nettoyage avant de commencer
        qDeleteAll(m_carteMonde);
        qDeleteAll(m_continents);
        m_carteMonde.clear();
        m_continents.clear();

        // Utilisation d'une map pour un accès rapide aux territoires par leur nom
        QMap<QString, Territoire*> territoireMap;

        // --- 1. CRÉATION DES CONTINENTS ---

        // (Nom, Bonus de Renforts)
        Continent* amNord = new Continent("Amerique du Nord", 5, this);
        Continent* amSud = new Continent("Amerique du Sud", 2, this);
        Continent* europe = new Continent("Europe", 5, this);
        Continent* afrique = new Continent("Afrique", 3, this);
        Continent* asie = new Continent("Asie", 7, this);
        Continent* australie = new Continent("Australie", 2, this);

        m_continents.append({amNord, amSud, europe, afrique, asie, australie});

        // --- 2. CRÉATION DES TERRITOIRES ET ASSIGNATION AUX CONTINENTS ---

        auto creerEtAjouterTerritoire = [&](const QString& nom, Continent* continent) {
            Territoire* t = new Territoire(nom, this);
            t->setModeSansCorps(m_modeSansCorps);
            territoireMap[nom] = t;
            m_carteMonde.append(t);
            continent->ajouterTerritoire(t);
            t->setContinent(continent); // Liaison bidirectionnelle
        };

        // Amérique du Nord (9)
        creerEtAjouterTerritoire("Alaska", amNord);
        creerEtAjouterTerritoire("Alberta", amNord);
        creerEtAjouterTerritoire("Amerique Centrale", amNord);
        creerEtAjouterTerritoire("Est USA", amNord);
        creerEtAjouterTerritoire("Groenland", amNord);
        creerEtAjouterTerritoire("Territoires du Nord Ouest", amNord);
        creerEtAjouterTerritoire("Ontario", amNord);
        creerEtAjouterTerritoire("Quebec", amNord);
        creerEtAjouterTerritoire("Ouest USA", amNord);

        // Amérique du Sud (4)
        creerEtAjouterTerritoire("Argentine", amSud);
        creerEtAjouterTerritoire("Bresil", amSud);
        creerEtAjouterTerritoire("Perou", amSud);
        creerEtAjouterTerritoire("Venezuela", amSud);

        // Europe (7)
        creerEtAjouterTerritoire("Grande Bretagne", europe);
        creerEtAjouterTerritoire("Islande", europe);
        creerEtAjouterTerritoire("Europe du Nord", europe);
        creerEtAjouterTerritoire("Scandinavie", europe);
        creerEtAjouterTerritoire("Europe du Sud", europe);
        creerEtAjouterTerritoire("Ukraine", europe);
        creerEtAjouterTerritoire("Europe de l'Ouest", europe);

        // Afrique (6)
        creerEtAjouterTerritoire("Congo", afrique);
        creerEtAjouterTerritoire("Afrique de l'Est", afrique);
        creerEtAjouterTerritoire("Egypte", afrique);
        creerEtAjouterTerritoire("Afrique du Nord", afrique);
        creerEtAjouterTerritoire("Afrique du Sud", afrique);
        creerEtAjouterTerritoire("Madagascar", afrique);

        // Asie (12)
        creerEtAjouterTerritoire("Afghanistan", asie);
        creerEtAjouterTerritoire("Chine", asie);
        creerEtAjouterTerritoire("Inde", asie);
        creerEtAjouterTerritoire("Tchita", asie);
        creerEtAjouterTerritoire("Japon", asie);
        creerEtAjouterTerritoire("Kamtchatka", asie);
        creerEtAjouterTerritoire("Moyen Orient", asie);
        creerEtAjouterTerritoire("Mongolie", asie);
        creerEtAjouterTerritoire("Siam", asie);
        creerEtAjouterTerritoire("Siberie", asie);
        creerEtAjouterTerritoire("Oural", asie);
        creerEtAjouterTerritoire("Yakoutie", asie);

        // Australie (4)
        creerEtAjouterTerritoire("Australie Occidentale", australie);
        creerEtAjouterTerritoire("Australie Orientale", australie);
        creerEtAjouterTerritoire("Indonésie", australie);
        creerEtAjouterTerritoire("Nouvelle Guinée", australie);

        // Vérification: Il devrait y avoir 42 territoires
        Q_ASSERT(m_carteMonde.size() == 42);

        // --- 3. DÉFINITION DES ADJACENCES (Liaisons Bidirectionnelles) ---

        // Fonction d'aide pour relier deux territoires
        auto relier = [&](const QString& nom1, const QString& nom2) {
            Territoire* t1 = territoireMap[nom1];
            Territoire* t2 = territoireMap[nom2];
            if (t1 && t2) {
                t1->ajouterAdjacent(t2);
                t2->ajouterAdjacent(t1);
            } else {
                if(!m_modeSansCorps){
                    qWarning() << "Erreur: Territoire non trouvé pour la liaison:" << nom1 << "ou" << nom2;
                }
            }
        };

        // Amérique du Nord
        relier("Alaska", "Territoires du Nord Ouest");
        relier("Alaska", "Kamtchatka"); // Connexion trans-océanique
        relier("Territoires du Nord Ouest", "Alaska");
        relier("Territoires du Nord Ouest", "Alberta");
        relier("Territoires du Nord Ouest", "Ontario");
        relier("Territoires du Nord Ouest", "Groenland");
        relier("Alberta", "Territoires du Nord Ouest");
        relier("Alberta", "Ontario");
        relier("Alberta", "Ouest USA");
        relier("Groenland", "Territoires du Nord Ouest");
        relier("Groenland", "Ontario");
        relier("Groenland", "Quebec");
        relier("Groenland", "Islande"); // Connexion trans-océanique
        relier("Ontario", "Territoires du Nord Ouest");
        relier("Ontario", "Alberta");
        relier("Ontario", "Ouest USA");
        relier("Ontario", "Est USA");
        relier("Ontario", "Quebec");
        relier("Quebec", "Ontario");
        relier("Quebec", "Est USA");
        relier("Ouest USA", "Alberta");
        relier("Ouest USA", "Ontario");
        relier("Ouest USA", "Est USA");
        relier("Ouest USA", "Amerique Centrale");
        relier("Est USA", "Ontario");
        relier("Est USA", "Quebec");
        relier("Est USA", "Ouest USA");
        relier("Est USA", "Amerique Centrale");
        relier("Amerique Centrale", "Ouest USA");
        relier("Amerique Centrale", "Est USA");
        relier("Amerique Centrale", "Venezuela"); // Connexion au Sud

        // Amérique du Sud
        relier("Venezuela", "Amerique Centrale");
        relier("Venezuela", "Bresil");
        relier("Venezuela", "Perou");
        relier("Bresil", "Venezuela");
        relier("Bresil", "Perou");
        relier("Bresil", "Argentine");
        relier("Bresil", "Afrique du Nord"); // Connexion trans-océanique
        relier("Perou", "Venezuela");
        relier("Perou", "Bresil");
        relier("Perou", "Argentine");
        relier("Argentine", "Perou");
        relier("Argentine", "Bresil");

        // Europe
        relier("Islande", "Groenland");
        relier("Islande", "Grande Bretagne");
        relier("Islande", "Scandinavie");
        relier("Grande Bretagne", "Islande");
        relier("Grande Bretagne", "Scandinavie");
        relier("Grande Bretagne", "Europe du Nord");
        relier("Grande Bretagne", "Europe de l'Ouest");
        relier("Europe de l'Ouest", "Grande Bretagne");
        relier("Europe de l'Ouest", "Europe du Nord");
        relier("Europe de l'Ouest", "Europe du Sud");
        relier("Europe de l'Ouest", "Afrique du Nord");
        relier("Europe du Nord", "Grande Bretagne");
        relier("Europe du Nord", "Europe de l'Ouest");
        relier("Europe du Nord", "Scandinavie");
        relier("Europe du Nord", "Ukraine");
        relier("Scandinavie", "Islande");
        relier("Scandinavie", "Grande Bretagne");
        relier("Scandinavie", "Europe du Nord");
        relier("Scandinavie", "Ukraine");
        relier("Ukraine", "Scandinavie");
        relier("Ukraine", "Europe du Nord");
        relier("Ukraine", "Europe du Sud");
        relier("Ukraine", "Moyen Orient");
        relier("Ukraine", "Afghanistan");
        relier("Europe du Sud", "Europe de l'Ouest");
        relier("Europe du Sud", "Europe du Nord");
        relier("Europe du Sud", "Ukraine");
        relier("Europe du Sud", "Egypte");
        relier("Europe du Sud", "Afrique du Nord");
        relier("Europe du Sud", "Moyen Orient");

        // Afrique
        relier("Afrique du Nord", "Bresil");
        relier("Afrique du Nord", "Europe de l'Ouest");
        relier("Afrique du Nord", "Europe du Sud");
        relier("Afrique du Nord", "Egypte");
        relier("Afrique du Nord", "Congo");
        relier("Afrique du Nord", "Afrique de l'Est");
        relier("Egypte", "Europe du Sud");
        relier("Egypte", "Afrique du Nord");
        relier("Egypte", "Afrique de l'Est");
        relier("Egypte", "Moyen Orient");
        relier("Afrique de l'Est", "Egypte");
        relier("Afrique de l'Est", "Afrique du Nord");
        relier("Afrique de l'Est", "Congo");
        relier("Afrique de l'Est", "Afrique du Sud");
        relier("Afrique de l'Est", "Madagascar");
        relier("Congo", "Afrique du Nord");
        relier("Congo", "Afrique de l'Est");
        relier("Congo", "Afrique du Sud");
        relier("Afrique du Sud", "Congo");
        relier("Afrique du Sud", "Afrique de l'Est");
        relier("Afrique du Sud", "Madagascar");
        relier("Madagascar", "Afrique de l'Est");
        relier("Madagascar", "Afrique du Sud");

        // Asie
        relier("Moyen Orient", "Europe du Sud");
        relier("Moyen Orient", "Ukraine");
        relier("Moyen Orient", "Afghanistan");
        relier("Moyen Orient", "Inde");
        relier("Moyen Orient", "Egypte");
        relier("Afghanistan", "Ukraine");
        relier("Afghanistan", "Moyen Orient");
        relier("Afghanistan", "Inde");
        relier("Afghanistan", "Chine");
        relier("Afghanistan", "Oural");
        relier("Oural", "Ukraine");
        relier("Oural", "Afghanistan");
        relier("Oural", "Chine");
        relier("Siberie", "Oural");
        relier("Siberie", "Tchita");
        relier("Siberie", "Yakoutie");
        relier("Siberie", "Mongolie");
        relier("Yakoutie", "Siberie");
        relier("Yakoutie", "Tchita");
        relier("Yakoutie", "Kamtchatka");
        relier("Tchita", "Siberie");
        relier("Tchita", "Yakoutie");
        relier("Tchita", "Mongolie");
        relier("Tchita", "Chine");
        relier("Mongolie", "Tchita");
        relier("Mongolie", "Siberie");
        relier("Mongolie", "Kamtchatka");
        relier("Mongolie", "Japon");
        relier("Mongolie", "Chine");
        relier("Kamtchatka", "Yakoutie");
        relier("Kamtchatka", "Mongolie");
        relier("Kamtchatka", "Japon");
        relier("Kamtchatka", "Alaska"); // Connexion trans-océanique
        relier("Inde", "Moyen Orient");
        relier("Inde", "Afghanistan");
        relier("Inde", "Chine");
        relier("Inde", "Siam");
        relier("Chine", "Afghanistan");
        relier("Chine", "Oural");
        relier("Chine", "Tchita");
        relier("Chine", "Mongolie");
        relier("Chine", "Inde");
        relier("Chine", "Siam");
        relier("Siam", "Inde");
        relier("Siam", "Chine");
        relier("Siam", "Indonésie"); // Connexion à l'Australie
        relier("Japon", "Kamtchatka");
        relier("Japon", "Mongolie");

        // Australie
        relier("Indonésie", "Siam");
        relier("Indonésie", "Australie Occidentale");
        relier("Indonésie", "Nouvelle Guinée");
        relier("Nouvelle Guinée", "Indonésie");
        relier("Nouvelle Guinée", "Australie Orientale");
        relier("Australie Occidentale", "Indonésie");
        relier("Australie Occidentale", "Australie Orientale");
        relier("Australie Occidentale", "Australie Occidentale");
        relier("Australie Orientale", "Nouvelle Guinée");
        relier("Australie Orientale", "Australie Occidentale");

        if(!m_modeSansCorps){
            emit messageJeu(QString("Carte de jeu de Risk classique (42 territoires) créée avec succès."));
        }
    }


void Partie::demarrerPlacementInitial() {

    // ------------------------------------------------------------------
    // --- PARTIE 1 : CALCUL ET INITIALISATION DU BUDGET (Executée 1 seule fois) ---
    // ------------------------------------------------------------------

    // Le calcul est fait uniquement lors du premier appel.
    if (m_troupesInitialesRestantes.isEmpty()) {
        int troupesParJoueur = 0;
        // Détermination du contingent total initial
        switch (m_joueurs.size()) {
        case 2: troupesParJoueur = 40; break;
        case 3: troupesParJoueur = 35; break;
        case 4: troupesParJoueur = 30; break;
        case 5: troupesParJoueur = 25; break;
        case 6: troupesParJoueur = 20; break;
        default: troupesParJoueur = 40; break;
        }

        for (Joueur* joueur : std::as_const(m_joueurs)) {
            int nbTerritoiresPossedes = getTerritoiresPossedes(joueur).size();
            int budgetInitialRestant = troupesParJoueur - nbTerritoiresPossedes;

            m_troupesInitialesRestantes.insert(joueur, budgetInitialRestant);
            if(!m_modeSansCorps){
                qDebug() << joueur->getNom() << "doit placer" << budgetInitialRestant << "troupes au total.";
            }
        }

        m_indexJoueurActuel = 0;
    }

    // --------------------------------------------------------------------
    // --- PARTIE 2 : LOGIQUE DE LA "BOUCLE" NON BLOQUANTE ---
    // --------------------------------------------------------------------

    // 1. VÉRIFICATION GLOBALE DE LA FIN
    bool toutLeMondeATermine = true;
    for (int budget : std::as_const(m_troupesInitialesRestantes)) {
        if (budget > 0) {
            toutLeMondeATermine = false;
            break;
        }
    }

    if (toutLeMondeATermine) {
        // FIN DU PROCESSUS
        if(!m_modeSansCorps){
            qDebug() << "Placement initial terminé. Début du Tour 1.";
        }
        m_tourActuel = 1;
        m_indexJoueurActuel = 0;
        changerPhase(PhaseRenforts);
        if(!m_modeSansCorps){
            emit tourChange(getJoueurActuel());
        }
        return;
    }

    // 2. RECHERCHE DU PROCHAIN JOUEUR AVEC BUDGET > 0
    int maxIterations = m_joueurs.size();

    // La boucle FOR remplace la boucle WHILE externe que vous vouliez
    // en recherchant l'état du jeu avant de relancer l'attente d'événement.
    for (int i = 0; i < maxIterations; ++i) {
        Joueur* joueurActuel = getJoueurActuel();
        int budgetJoueurActuel = m_troupesInitialesRestantes.value(joueurActuel, 0);

        if (budgetJoueurActuel > 0) {
            // Joueur trouvé : déterminer le lot (3 ou le reste)
            int troupesAPlacer = std::min(budgetJoueurActuel, 3);

            if(!m_modeSansCorps){
                qDebug() << "Tour de placement de" << joueurActuel->getNom() << ". Lot demandé: " << troupesAPlacer;
            }

            // Délégation de la décision au joueur.
            // L'exécution du jeu est mise en pause ici.
            joueurActuel->placerRenforts(troupesAPlacer, getTerritoiresPossedes(joueurActuel));

            return; //On sort de la fonction sans bloquer le GUI.
        }

        // Si le budget est <= 0, on passe au joueur suivant et on continue la boucle FOR
        m_indexJoueurActuel = (m_indexJoueurActuel + 1) % m_joueurs.size();
    }
}


void Partie::distribuerTerritoires(QList<Joueur*> joueurs){
    if (joueurs.isEmpty()) {
        return;
    }

    // Utiliser le générateur thread_local
    std::shuffle(m_carteMonde.begin(), m_carteMonde.end(), getThreadLocalRng());

    int indexJoueur = 0;
    int nombreJoueurs = joueurs.size();

    for (Territoire* territoire : std::as_const(m_carteMonde)) {
        Joueur* joueurActuel = joueurs.at(indexJoueur % nombreJoueurs);
        territoire->setProprietaire(joueurActuel);
        territoire->ajouterTroupes(1);
        indexJoueur++;
    }
    invaliderCache();
}
        //....    .... //










void Partie::recevoirPlacement(Territoire* cible, int nombreTroupes) {
    Joueur* joueurActuel = getJoueurActuel();
    if (!joueurActuel) return;

    // 1. Mise à jour du jeu et des logs (Inchangé)
    placerTroupes(cible, nombreTroupes);
    if(!m_modeSansCorps){
        emit messageJeu(joueurActuel->getNom() + " a placé " + QString::number(nombreTroupes) +
                    " troupes sur " + cible->getNom());
    }

    // 2. Mise à jour de la carte des budgets
    int budgetRestant = m_troupesInitialesRestantes.value(joueurActuel, 0);
    budgetRestant -= nombreTroupes;
    m_troupesInitialesRestantes.insert(joueurActuel, budgetRestant);

    // 3. Passer au joueur suivant
    m_indexJoueurActuel = (m_indexJoueurActuel + 1) % m_joueurs.size();

    // 4. Relancer le point de contrôle pour continuer la boucle
    // La fonction demarrerPlacementInitial va immédiatement soit trouver le prochain joueur
    // actif, soit déclarer la fin de la phase.
    demarrerPlacementInitial();
}

int Partie::calculerRenforts(Joueur* joueur) const {
    if (!joueur) {
        return 0;
    }

    int renforts = 0;

    // --- 1. RENFORTS TERRITOIRES (Minimum 3) ---

    const QList<Territoire*>& territoiresDuJoueur = getTerritoiresPossedes(joueur);
    int nbTerritoires = territoiresDuJoueur.size();

    // Règle : Nb Territoires / 3, minimum 3.
    int renfortsTerritoires = nbTerritoires / 3;
    renforts += std::max(renfortsTerritoires, 3);

    if(!m_modeSansCorps){
        qDebug() << joueur->getNom() << " Renforts Territoires (" << nbTerritoires << "/3): " << std::max(renfortsTerritoires, 3);
    }


    // --- 2. RENFORTS CONTINENTS (Appel à la méthode du continent) ---

    for (Continent* continent : std::as_const(m_continents)) {
        if (continent->estControlePar(joueur)) {
            // Supposons que Continent a une méthode getBonus()
            int bonus = continent->getBonusRenforts();
            renforts += bonus;
            if(!m_modeSansCorps){
                qDebug() << " + Bonus Continent: " << continent->getNom() << " (" << bonus << ")";
            }
        }
    }

    // --- 3. RENFORTS CARTES ---
    // ... (à ajouter par la suite) ...


    if(!m_modeSansCorps){
        qDebug() << "Total Renforts pour " << joueur->getNom() << ": " << renforts;
    }
    return renforts;
}

bool Partie::estAdjacente(Territoire* t1, Territoire* t2) const {
    // 1. Vérification de sécurité des pointeurs
    if (!t1 || !t2) {
        return false;
    }

    // 2. Un territoire n'est jamais adjacent à lui-même.
    if (t1 == t2) {
        return false;
    }

    // 3. Utilisation de la méthode de Territoire pour vérifier la liste d'adjacence.
    // Cette ligne vérifie si t2 est présent dans la QList<Territoire*> retournée par t1->getAdjacents().
    return t1->getAdjacents().contains(t2);
}

void Partie::placerTroupes(Territoire* territoire, int nombre) {
    Joueur* joueurActuel = getJoueurActuel();

    // 1. VALIDATION
    if (!territoire || nombre <= 0) {
        if(!m_modeSansCorps){
            qWarning() << "PlacerTroupes: Tentative de placement non valide (nombre/cible invalide).";
        }
        return;
    }

    // Règle critique : Le joueur ne peut placer des troupes que sur ses propres territoires.
    if (territoire->getProprietaire() != joueurActuel) {
        if(!m_modeSansCorps){
            qWarning() << "PlacerTroupes: Le joueur" << joueurActuel->getNom()
        << "a tenté de placer des troupes sur un territoire ennemi:"
        << territoire->getNom();
        }
        return; // Échec de la validation
    }

    // 2. EXÉCUTION (Modification d'état)
    territoire->ajouterTroupes(nombre);

    // Territoire emet déja un signal pour prevenir l'interface

}

void Partie::changerPhase(PhaseJeu nouvellePhase) {
    if (m_phaseActuelle != nouvellePhase) {
        m_phaseActuelle = nouvellePhase;

        // Notifier l'interface utilisateur du changement
        if(!m_modeSansCorps){
            emit phaseChangee(nouvellePhase);
        }

        // Ajouter un message de log (utile pour le débogage)
        if(!m_modeSansCorps){
            qDebug() << "PHASE CHANGÉE : Nouvelle phase" << nouvellePhase;
        }
    }
}


void Partie::demarrerTour() {
    //qDebug() << ">>> demarrerTour() ENTREE - Tour" << m_tourActuel;
    Joueur* joueurActuel = getJoueurActuel();

    if (!joueurActuel) {
        if(!m_modeSansCorps){
            qWarning() << "Erreur: Impossible de démarrer le tour, aucun joueur actuel.";
        }
        return;
    }

    // PROTECTION : Vérifier que le joueur est toujours valide
    if (!m_modeSansCorps && !m_joueurs.contains(joueurActuel)) {
        if(!m_modeSansCorps){
            qWarning() << "Erreur: Le joueur actuel n'est plus dans la liste !";
        }
        // Passer au joueur suivant
        m_indexJoueurActuel = (m_indexJoueurActuel + 1) % m_joueurs.size();
        if (m_joueurs.size() > 0) {
            demarrerTour();
        }
        return;
    }

    int nbTerritoires = getTerritoiresPossedes(joueurActuel).size();

    // VICTOIRE TOTALE
    if (nbTerritoires == 42) {
        if (!m_modeSansCorps) {
            emit messageJeu("VICTOIRE TOTALE ! " + joueurActuel->getNom() + " a conquis le monde !");
        }
        emit partieTerminee(joueurActuel);
        return;
    }

    // JOUEUR ÉLIMINÉ
    if (nbTerritoires == 0) {
        if (!m_modeSansCorps) {
            qDebug() << "Le joueur " << joueurActuel->getNom() << " est éliminé.";
        }
        finirTour();
        return;
    }

    joueurActuel->setAConquisUnTerritoire(false);

    if (m_indexJoueurActuel == 0) {
        m_tourActuel++;
    }

    if (!m_modeSansCorps) {
        qDebug() << "TOUR " << m_tourActuel << " - " << joueurActuel->getNom();
        emit tourChange(joueurActuel);
    }

    changerPhase(PhaseRenforts);
    int renfortsDisponibles = calculerRenforts(joueurActuel);
    //qDebug() << ">>> AVANT decisionRenfortsRequise";
    joueurActuel->decisionRenfortsRequise(renfortsDisponibles, getTerritoiresPossedes(joueurActuel));
    //qDebug() << ">>> AVANT decisionRenfortsRequise";

    //qDebug() << ">>> demarrerTour() FIN";
}


void Partie::finirTour() {
    Joueur* joueurQuiTermine = getJoueurActuel();

    // PROTECTION : joueur valide ?
    if (!joueurQuiTermine) {
        if (m_joueurs.size() > 0) {
            m_indexJoueurActuel = (m_indexJoueurActuel + 1) % m_joueurs.size();
            demarrerTour();
        }
        return;
    }

    if (!m_modeSansCorps) {
        qDebug() << joueurQuiTermine->getNom() << " termine son tour.";
    }

    // PROTECTION : vérifier que le joueur est toujours dans la partie
    if (joueurQuiTermine->aConquisUnTerritoire() && m_joueurs.contains(joueurQuiTermine)) {
        piocherCarte(joueurQuiTermine);
    }

    if (m_joueurs.size() > 0) {
        m_indexJoueurActuel = (m_indexJoueurActuel + 1) % m_joueurs.size();
    } else {
        qFatal("Erreur critique: La liste des joueurs est vide.");
        return;
    }

    if (m_modeSansCorps) {
        demarrerTour();
    } else {
        QTimer::singleShot(500, this, [this](){
            demarrerTour();
        });
    }
}

void Partie::demarrerCombat(Territoire* attaquant, Territoire* défenseur, int TroupesEngagees) {
    // 1. Validation de la propriété et de l'adjacence
    if (attaquant->getProprietaire() != getJoueurActuel() || !estAdjacente(attaquant, défenseur)) {
        qWarning() << "Erreur: Combat non valide.";
        return;
    }

    // 2. Stocker l'état du combat en cours
    m_attaquantActuel = attaquant;
    m_défenseurActuel = défenseur;

    // 3. Lancer un round avec le nombre de troupes engagées restantes
    continuerAttaque(TroupesEngagees);
}


bool Partie::deciderSuiteCombat() {
    Joueur* joueurActuel = getJoueurActuel();
    if (!joueurActuel) return false;

    // Vérifier si c'est une IA avec agent RL ou IA classique
    JoueurIA* ia = qobject_cast<JoueurIA*>(joueurActuel);
    if (ia) {
        return ia->deciderContinuerCombat(m_attaquantActuel, m_défenseurActuel);
    }

    // Pour un joueur humain, on sort de la boucle et on attend l'input
    // (à implémenter plus tard si nécessaire)
    return false;
}



void Partie::continuerAttaque(int nbChoisis) {
    // === BOUCLE DE COMBAT ITÉRATIVE ===
    while (true) {
        // 1. Pointeurs valides ?
        if (!m_attaquantActuel || !m_défenseurActuel) {
            nettoyerCombat();
            return;
        }

        // 2. Défenseur déjà conquis ?
        if (m_défenseurActuel->getProprietaire() == m_attaquantActuel->getProprietaire()) {
            nettoyerCombat();
            return;
        }

        // 3. Défenseur déjà vaincu ?
        if (m_défenseurActuel->getTroupes() <= 0) {
            nettoyerCombat();
            return;
        }

        // 4. Attaquant trop faible ?
        if (m_attaquantActuel->getTroupes() <= 1) {
            retirerAttaque();
            return;
        }

        // 5. Ajuster nbChoisis
        int troupesDisponibles = m_attaquantActuel->getTroupes() - 1;
        if (nbChoisis > troupesDisponibles) {
            nbChoisis = troupesDisponibles;
        }
        if (nbChoisis <= 0) {
            retirerAttaque();
            return;
        }

        // --- EXÉCUTER LE ROUND ---
        QPair<int, int> pertes = attaquer(m_attaquantActuel, m_défenseurActuel, nbChoisis);

        if (!m_modeSansCorps) {
            qDebug() << "Pertes: Att:" << pertes.first << ", Def:" << pertes.second;
        }

        // VICTOIRE ?
        if (m_défenseurActuel->getTroupes() <= 0) {
            int minTroupes = std::max(1, std::min(nbChoisis, m_attaquantActuel->getTroupes() - 1));
            int maxTroupes = std::max(1, m_attaquantActuel->getTroupes() - 1);
            if (minTroupes > maxTroupes) minTroupes = maxTroupes;

            Joueur* joueurActuel = getJoueurActuel();
            if (joueurActuel) {
                joueurActuel->demanderDeplacementConquete(m_attaquantActuel, m_défenseurActuel, minTroupes, maxTroupes);
            } else {
                nettoyerCombat();
            }
            return;
        }

        // RETRAITE FORCÉE ?
        if (m_attaquantActuel->getTroupes() <= 1) {
            if (!m_modeSansCorps) {
                emit messageJeu("L'attaque doit se retirer.");
            }
            retirerAttaque();
            return;
        }

        // --- DÉCISION DE CONTINUER ---
        bool continuer = deciderSuiteCombat();

        if (!continuer) {
            retirerAttaque();
            return;
        }

        // Préparer le prochain round
        nbChoisis = m_attaquantActuel->getTroupes() - 1;

    } // Fin while - prochain round
}



void Partie::retirerAttaque() {
    // 1. Logique de nettoyage
    nettoyerCombat();

    Joueur* joueurActuel = getJoueurActuel();
    if (!joueurActuel) return;

    if(!m_modeSansCorps){
        emit messageJeu("Fin du combat. " + joueurActuel->getNom() + " réfléchit à la suite...");
    }
    // 2.  RELANCER LA BOUCLE DE DÉCISION
    // On redemande au joueur (IA ou Humain) ce qu'il veut faire maintenant.
    // - L'IA va chercher une autre cible ou passer son tour.
    // - L'Humain va voir les boutons d'attaque réapparaître (à coder plus tard)

    joueurActuel->demanderDecisionAttaque(getCarteMonde());
}

const QList<Territoire*>& Partie::getTerritoiresPossedes(Joueur* joueur) const {
    if (!m_cacheValide) {
        // Reconstruire tout le cache
        m_cacheTerrtioires.clear();
        for (Joueur* j : m_joueurs) {
            m_cacheTerrtioires[j] = QList<Territoire*>();
        }
        for (Territoire* t : m_carteMonde) {
            Joueur* prop = t->getProprietaire();
            if (prop) {
                m_cacheTerrtioires[prop].append(t);
            }
        }
        m_cacheValide = true;
    }

    static QList<Territoire*> vide;
    if (!joueur || !m_cacheTerrtioires.contains(joueur)) return vide;
    return m_cacheTerrtioires[joueur];
}

QPair<int, int> Partie::attaquer(Territoire* attaquant, Territoire* défenseur, int nbChoisis) {

    // --- 1. VALIDATION ET DÉTERMINATION DES DÉS ---

    // --- PROTECTIONS SUPPLÉMENTAIRES ---
    if (!attaquant || !défenseur) {
        return qMakePair(0, 0);
    }

    if (attaquant->getTroupes() <= 1 || défenseur->getTroupes() <= 0) {
        return qMakePair(0, 0);
    }

    if (nbChoisis <= 0 || nbChoisis >= attaquant->getTroupes()) {
        return qMakePair(0, 0);
    }

    // Nombre de dés lancés par l'attaquant : min(Engagement, 3)
    int desAttaquant = std::min(nbChoisis, 3);
    if (desAttaquant <= 0) return qMakePair(0, 0);  // PROTECTION

    // Nombre de dés lancés par le défenseur : min(Troupes restantes, 2)
    int desDéfenseur = std::min(défenseur->getTroupes(), 2);
    if (desDéfenseur <= 0) return qMakePair(0, 0);  // PROTECTION

    // --- 2. LANCER ET TRIER LES DÉS ---

    QList<int> resultatsAttaque;
    QList<int> resultatsDéfense;

    // Lancer les dés Attaquants
    for (int i = 0; i < desAttaquant; ++i) {
        // randomBounded(6) + 1 donne un résultat entre 1 et 6
        resultatsAttaque.append(randomBounded(6) + 1);
    }

    // Lancer les dés Défenseurs
    for (int i = 0; i < desDéfenseur; ++i) {
        resultatsDéfense.append(randomBounded(6) + 1);
    }

    // Trier les dés en ordre décroissant pour comparer les meilleurs (règle Risk)
    auto triDescendant = [](QList<int>& liste) {
        int n = liste.size();
        if (n == 2) {
            if (liste[0] < liste[1]) std::swap(liste[0], liste[1]);
        } else if (n == 3) {
            if (liste[0] < liste[1]) std::swap(liste[0], liste[1]);
            if (liste[1] < liste[2]) std::swap(liste[1], liste[2]);
            if (liste[0] < liste[1]) std::swap(liste[0], liste[1]);
        }
    };

    triDescendant(resultatsAttaque);
    triDescendant(resultatsDéfense);

    // --- 3. COMPARAISON ET CALCUL DES PERTES ---

    int pertesAttaquant = 0;
    int pertesDéfenseur = 0;
    int nbComparaisons = std::min(desAttaquant, desDéfenseur);

    for (int i = 0; i < nbComparaisons; ++i) {
        if (resultatsAttaque.at(i) > resultatsDéfense.at(i)) {
            pertesDéfenseur++;
        } else {
            pertesAttaquant++; // Le défenseur gagne en cas d'égalité
        }
    }

    // --- 4. EXÉCUTION DES PERTES (Modification d'état) ---

    attaquant->retirerTroupes(pertesAttaquant);
    défenseur->retirerTroupes(pertesDéfenseur);

    if(!m_modeSansCorps){
        emit messageJeu("Round de Combat: Attaquant perd " + QString::number(pertesAttaquant) +
                    ", Défenseur perd " + QString::number(pertesDéfenseur));
    }

    // --- 5. GESTION DE LA CONQUÊTE IMMÉDIATE (Changement de propriété) ---

    if (défenseur->getTroupes() == 0) {
        // Le territoire est conquis ! Changement de propriété immédiat.
        défenseur->setProprietaire(attaquant->getProprietaire());
        invaliderCache();
        // Marquer la conquête pour l'obtention de la carte de Risque
        attaquant->getProprietaire()->setAConquisUnTerritoire(true);

        // Le déplacement des troupes et la suite du flux sont gérés par le contrôleur (continuerAttaque).
        if(!m_modeSansCorps){
            emit messageJeu(attaquant->getNom() + " a conquis " + défenseur->getNom() + " !");
        }
    }

    // Retourner les pertes pour que le contrôleur puisse les loguer.
    return qMakePair(pertesAttaquant, pertesDéfenseur);
}

bool Partie::sontConnectes(Territoire* depart, Territoire* arrivee, Joueur* joueur) const {
    if (depart == arrivee) return true;

    // Utilisation d'un ensemble pour suivre les territoires déjà visités (éviter les boucles infinies)
    QSet<Territoire*> visités;
    // Utilisation d'une file pour l'algorithme de recherche en largeur
    QQueue<Territoire*> file;

    file.enqueue(depart);
    visités.insert(depart);

    while (!file.isEmpty()) {
        Territoire* courant = file.dequeue();

        // Parcourir les voisins du territoire courant
        for (Territoire* voisin : courant->getAdjacents()) {

            // Si le voisin est la destination, le chemin est trouvé
            if (voisin == arrivee) {
                return true;
            }

            // Si le voisin appartient au joueur ET n'a pas été visité
            if (voisin->getProprietaire() == joueur && !visités.contains(voisin)) {
                visités.insert(voisin);
                file.enqueue(voisin);
            }
        }
    }

    // Le chemin n'a pas été trouvé
    return false;
}

void Partie::deplacerTroupes(Territoire* depart, Territoire* arrivee, int nombre) {
    Joueur* joueurActuel = getJoueurActuel();

    // 1. VALIDATION GÉNÉRALE
    if (!depart || !arrivee || nombre <= 0) {
        if(!m_modeSansCorps){
            qWarning() << "Déplacement: Cibles ou nombre de troupes invalides.";
        }
        return;
    }

    // 2. VALIDATION DES RÈGLES

    // a. Possession : Les deux territoires doivent appartenir au joueur
    if (depart->getProprietaire() != joueurActuel || arrivee->getProprietaire() != joueurActuel) {
        if(!m_modeSansCorps){
            qWarning() << "Déplacement: Les territoires ne sont pas tous les deux amis.";
        }
        return;
    }

    // b. Troupes : L'attaquant doit laisser au moins une troupe derrière
    if (nombre >= depart->getTroupes()) {
        if(!m_modeSansCorps){
            qWarning() << "Déplacement: Doit laisser au moins une troupe derrière.";
        }
        return;
    }

    // c. Connexion : Les territoires doivent être connectés par un chemin ami
    if (!sontConnectes(depart, arrivee, joueurActuel)) {
        if(!m_modeSansCorps){
            qWarning() << "Déplacement: Les territoires ne sont pas connectés.";
        }
        return;
    }

    // 3. EXÉCUTION DE L'ACTION

    // Retirer les troupes du départ
    depart->retirerTroupes(nombre);

    // Ajouter les troupes à l'arrivée
    arrivee->ajouterTroupes(nombre);

    if(!m_modeSansCorps){
        emit messageJeu(joueurActuel->getNom() + " a déplacé " + QString::number(nombre) +
                    " troupes de " + depart->getNom() + " à " + arrivee->getNom());
    }
}


void Partie::terminerDeplacement() {
    if(!m_modeSansCorps){
        emit messageJeu("Phase de Déplacement terminée. Passage au joueur suivant.");
    }
    m_mouvementUniqueEffectue = false;

    // Passer au joueur suivant
    finirTour();
}

void Partie::nettoyerCombat() {
    // Nettoyage de l'état du combat en cours
    m_attaquantActuel = nullptr;
    m_défenseurActuel = nullptr;
    // On pourrait émettre un signal ici pour que l'interface masque le panneau de combat.
}


void Partie::recevoirDecisionAttaque(bool continuerAttaques) {
    if (continuerAttaques) {
        // Le joueur veut lancer une autre attaque.
        // On reste en PhaseAttaque. L'UI attend le choix d'une nouvelle cible.
        emit messageJeu("Phase d'Attaque maintenue. Veuillez choisir un nouveau territoire à attaquer.");
    } else {
        // Le joueur veut passer à la phase de Déplacement (Fortification).
        emit messageJeu("Fin de la Phase d'Attaque. Transition vers la Phase de Déplacement.");

        // Démarrer la logique de Déplacement/Fortification
        changerPhase(PhaseDeplacement);
        m_mouvementUniqueEffectue = false;
        demanderDeplacement();
    }
}


void Partie::demanderDeplacement() {
    Joueur* joueurActuel = getJoueurActuel();

    // PROTECTION : joueur valide ?
    if (!joueurActuel) {
        terminerDeplacement();
        return;
    }

    // PROTECTION : joueur a encore des territoires ?
    if (getTerritoiresPossedes(joueurActuel).isEmpty()) {
        terminerDeplacement();
        return;
    }

    // 1. VÉRIFICATION DE LA CONDITION D'ARRÊT
    if (m_mouvementUniqueEffectue) {
        if(!m_modeSansCorps){
            emit messageJeu(joueurActuel->getNom() + " : Mouvement de Fortification terminé. Vous devez Finir le Tour.");
        }
        return;
    }

    // 2. DÉLÉGATION DE LA DÉCISION
    if(!m_modeSansCorps){
        qDebug() << "Déplacement: Demande de décision pour " << joueurActuel->getNom();
    }
    joueurActuel->demanderMouvementStrategique(getTerritoiresPossedes(joueurActuel));
}


void Partie::recevoirDeplacementConquete(int nombreTroupes) {

    // Les pointeurs m_attaquantActuel et m_défenseurActuel sont encore en mémoire
    Territoire* depart = m_attaquantActuel;
    Territoire* arrivee = m_défenseurActuel;

    if (depart && arrivee) {
        // 1. Exécution du déplacement final
        depart->retirerTroupes(nombreTroupes);
        arrivee->ajouterTroupes(nombreTroupes);

        // 2. Reprise du flux de jeu
        // Nettoyage de l'état du combat et demande au joueur s'il veut attaquer à nouveau.
        retirerAttaque();
    } else {
        if(!m_modeSansCorps){
            qWarning() << "Erreur: Pointeur de territoire manquant lors de la réception du déplacement de conquête.";
        }
        // On nettoie quand même
        retirerAttaque();
    }
}



void Partie::demarrerPhaseAttaque() {
    //qDebug() << ">>> demarrerPhaseAttaque ENTREE";
    Joueur* joueurActuel = getJoueurActuel();
    if (!joueurActuel) return;

    // 1. Mise à jour de l'état global du jeu
    changerPhase(PhaseAttaque);

    if(!m_modeSansCorps){
        emit messageJeu(joueurActuel->getNom() + " entre en Phase d'Attaque.");
    }

    // 2. Déclenchement de la Décision du Joueur (Polymorphisme)

    // Lancer la décision du joueur actuel :
    joueurActuel->demanderDecisionAttaque(getCarteMonde());

    // Le jeu est maintenant en pause non bloquante et attend que le joueur choisisse
    // une cible (qui appellera Partie::demarrerCombat) ou choisisse de finir la phase.
}

