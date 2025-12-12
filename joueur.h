#ifndef JOUEUR_H
#define JOUEUR_H

#include <QObject>
#include <QString>
#include <QColor>
#include <QList>

// Déclarations anticipées
class CarteRisk;
class Territoire;
class Partie;

class Joueur : public QObject
{
    Q_OBJECT

protected:
    Partie* m_partieAssociee = nullptr;

public:
    // Énumération pour distinguer le type de joueur (HU ou IA)
    enum TypeJoueur {
        Humain,
        IA_Simple, // Une IA avec des règles heuristiques simples
        IA_AR      // L'Agent d'Apprentissage par Renforcement
    };
    Q_ENUM(TypeJoueur) // Permet d'utiliser l'énumération dans les QVariant/Qt Meta-Object System

    // Constructeur
    explicit Joueur(QString nom, QColor couleur, Joueur::TypeJoueur type, QObject *parent = nullptr);

    void setPartie(Partie* partie);

    // Gestion des cartes
    const QList<CarteRisk*>& getCartes() const;
    void ajouterCarte(CarteRisk* carte);

    // Méthode virtuelle pure
    virtual void demanderMouvementStrategique(const QList<Territoire*>& territoiresPossedes) = 0;

    virtual void placerRenforts(int troupesDisponibles, const QList<Territoire*>& carte) = 0;

    virtual void demanderDecisionAttaque(const QList<Territoire*>& carteMonde) = 0;

    virtual void choisirSuiteCombat(Territoire* attaquant, Territoire* defenseur) = 0;

    virtual void decisionRenfortsRequise(int troupesDisponibles, const QList<Territoire*>& territoiresPossedes)=0;

    virtual void demanderDeplacementConquete(Territoire* depart, Territoire* arrivee, int minTroupes, int maxTroupes)=0;


    // Méthode pour l'échange de cartes (la logique sera dans Partie)
    bool peutEchanger() const;

    // --- ACCESSEURS (GETTERS) ---
    QString getNom() const;
    QColor getCouleur() const;
    Joueur::TypeJoueur getType() const;
    bool estElimine() const;
    Partie* getPartie() const;

    bool aConquisUnTerritoire() const { return m_aConquisUnTerritoire; }
    void setAConquisUnTerritoire(bool conquis) { m_aConquisUnTerritoire = conquis; }

    // --- STATUT ---
    void setElimine(bool elimine);

signals:
    // Signal émis quand le joueur reçoit ou échange des cartes
    void cartesMisesAJour();

    // Signal émis lorsque le joueur est éliminé du jeu
    void joueurElimine(Joueur* joueur);

private:
    QString m_nom;
    QColor m_couleur;
    TypeJoueur m_type;
    bool m_estElimine;
    QList<CarteRisk*> m_cartesRisk;
    bool m_aConquisUnTerritoire = false; // Initialisé à faux pour chaque nouveau tour
    Partie* m_partie;

};

#endif
