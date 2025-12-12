#ifndef JOUEURIA_H
#define JOUEURIA_H

#include "joueur.h"
#include "qlearning.h"

class JoueurIA : public Joueur {
    Q_OBJECT

private:
    // Agent RL (nullptr = IA classique heuristique)
    AgentRL* m_agent = nullptr;
    bool m_modeRL = false;

    bool conqueteCompleteContinent(Territoire* cible, const QList<Territoire*>& carteMonde);
    int calculerBonusContinent(Territoire* territoire);

    // Méthodes internes pour extraire l'état
    EtatPlacement extraireEtatPlacement(const QList<Territoire*>& carte);
    EtatAttaque extraireEtatAttaque(const QList<Territoire*>& carte);

    // Convertir action RL -> décision concrète
    Territoire* actionPlacementVersTeritoire(ActionPlacement action,
                                             const QList<Territoire*>& mesTerritoires);
    QPair<Territoire*, Territoire*> trouverMeilleureAttaque(ActionAttaque action,
                                                              const QList<Territoire*>& carte);

public:
    explicit JoueurIA(QString nom, QColor couleur, TypeJoueur type, QObject *parent = nullptr);

    // Activer le mode RL
    void setAgentRL(AgentRL* agent) { m_agent = agent; m_modeRL = true; }
    AgentRL* getAgent() { return m_agent; }
    bool estModeRL() const { return m_modeRL; }



    // Implémentations existantes (à modifier pour utiliser RL)
    void placerRenforts(int troupesDisponibles, const QList<Territoire*>& carte) override;
    void demanderMouvementStrategique(const QList<Territoire*>& territoiresPossedes) override;
    void decisionRenfortsRequise(int troupesDisponibles, const QList<Territoire*>& territoiresPossedes) override;
    void demanderDecisionAttaque(const QList<Territoire*>& carteMonde) override;
    void choisirSuiteCombat(Territoire* attaquant, Territoire* defenseur) override;
    void demanderDeplacementConquete(Territoire* depart, Territoire* arrivee, int minTroupes, int maxTroupes) override;
    bool deciderContinuerCombat(Territoire* attaquant, Territoire* defenseur);
};

#endif // JOUEURIA_H
