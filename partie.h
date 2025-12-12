#ifndef PARTIE_H
#define PARTIE_H

#include <QObject>
#include <QList>
#include <QMap>
#include <QPair>

// Déclarations anticipées
class Joueur;
class Territoire;
class Continent;
class CarteRisk;

class Partie : public QObject
{
    Q_OBJECT
public:
    // Les trois phases principales du jeu de Risk
    enum PhaseJeu {
        PhaseRenforts,
        PhaseAttaque,
        PhaseDeplacement
    };
    Q_ENUM(PhaseJeu)

    explicit Partie(QObject *parent = nullptr);
    ~Partie();

    // --- INITIALISATION ---
    void initialiserNouvellePartie(QList<Joueur*> joueurs);
    void creerCarteMonde(); // Configuration des Territoires et Continents
    //void creerPiocheCartes();
    void distribuerTerritoires(QList<Joueur*> joueurs);
    void demarrerPlacementInitial();

    // --- CONTRÔLE DU JEU ---
    void demarrerTour();
    void finirTour();
    void changerPhase(PhaseJeu nouvellePhase);
    void demarrerPhaseAttaque();
    void setModeSansCorps(bool sanscorps);
    bool deciderSuiteCombat();

    // --- LOGIQUE DES ACTIONS ---
    int calculerRenforts(Joueur* joueur) const;
    void placerTroupes(Territoire* territoire, int nombre);

    // Combat: on a besoin que l'attaquant puisse choisir de se retirer après chaque résultat (retraite)
    void demarrerCombat(Territoire* attaquant, Territoire* défenseur, int TroupesEngagees);
    QPair<int, int> attaquer(Territoire* attaquant, Territoire* defenseur, int troupesAttaque);

    // Déplacement
    void deplacerTroupes(Territoire* depart, Territoire* arrivee, int nombre);

    // Cartes
    void echangerCartes(Joueur* joueur, const QList<CarteRisk*>& cartesAEchanger);
    void piocherCarte(Joueur* joueur);

    const QList<Territoire*>& getTerritoiresPossedes(Joueur* joueur) const;
    void invaliderCache() { m_cacheValide = false; }

    // --- ACCESSEURS (GETTERS) ---
    const QList<Territoire*>& getCarteMonde() const;
    const QList<Continent*>& getListeContinents() const;
    PhaseJeu getPhaseActuelle() const;
    Joueur* getJoueurActuel() const;
    bool getModeSansCorps() const { return m_modeSansCorps; }

    const QList<Joueur*>& getListeJoueurs() const;
    void clearJoueurs() { m_joueurs.clear(); }

public slots :
    void recevoirPlacement(Territoire* cible, int nombreTroupes);
    // Appelé par l'UI si le joueur choisit d'attaquer à nouveau.
    void continuerAttaque(int nbChoisis);
    // Appelé par l'UI si le joueur choisit de se retirer.
    void retirerAttaque();
    void terminerDeplacement();
    void recevoirDecisionAttaque(bool continuerAttaques);
    void demanderDeplacement();
    void recevoirDeplacementConquete(int nombreTroupes);

signals:
    // Signaux pour notifier l'interface (MainWindow) des changements majeurs
    void phaseChangee(Partie::PhaseJeu nouvellePhase);
    void tourChange(Joueur* nouveauJoueur);
    void partieTerminee(Joueur* gagnant);
    void messageJeu(const QString& message); // Pour les messages de log
    // Émis après un round de combat pour demander la prochaine action à l'utilisateur.
    void decisionCombatRequise(Territoire* attaquant, Territoire* defenseur, int maxDesDisponibles);
    void demandeDecisionPhaseAttaque();
    void demandeDeplacementConquete(Territoire* depart, Territoire* arrivee, int minTroupes, int maxTroupes);

private:
    QList<Joueur*> m_joueurs;
    QList<Territoire*> m_carteMonde;
    QList<Continent*> m_continents;
    QList<CarteRisk*> m_pioche; // Le paquet de cartes non distribuées
    QList<CarteRisk*> m_defausse; // Les cartes utilisées lors des échanges
    QMap<Joueur*, int> m_troupesInitialesRestantes;
    Territoire* m_attaquantActuel = nullptr;
    Territoire* m_défenseurActuel = nullptr;
    bool m_mouvementUniqueEffectue = false;
    void nettoyerCombat();
    void reinitialiserTerritoires();
    mutable QMap<Joueur*, QList<Territoire*>> m_cacheTerrtioires;
    mutable bool m_cacheValide = false;

    int m_tourActuel;
    int m_indexJoueurActuel;
    PhaseJeu m_phaseActuelle;
    int m_valeurEchangeCartes; // Gère la valeur des échanges de cartes (4, 6, 8, 10, ...)
    bool m_modeSansCorps;
    // Fonctions d'aide
    bool estAdjacente(Territoire* t1, Territoire* t2) const;
    bool sontConnectes(Territoire* depart, Territoire* arrivee, Joueur* joueur) const;
};

#endif // PARTIE_H
