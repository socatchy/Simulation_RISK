#ifndef QLEARNING_H
#define QLEARNING_H

#include <map>
#include <array>
#include <vector>
#include <string>
#include <random>
#include <QString>

// ============ ACTIONS ============

enum class ActionPlacement {
    Afrique = 0,
    Asie = 1,
    Europe = 2,
    AmeriqueDuNord = 3,
    AmeriqueDuSud = 4,
    Oceanie = 5,
    Frontiere = 6,
    Offensif = 7,
    COUNT = 8
};

enum class ActionAttaque {
    Stop = 0,
    SiAvantageFort = 1,
    SiAvantageMoyen = 2,
    SiAvantageFaible = 3,
    PourContinent = 4,
    PlusFaible = 5,
    COUNT = 6
};

// ============ ÉTATS ============

struct EtatPlacement {
    float ratioTerritoires = 0.0f;
    float ratioTroupes = 0.0f;
    std::array<float, 6> controleContinents = {0};
    std::array<float, 6> menaceParContinent = {0};

    std::vector<float> toVector() const;
    std::string discretiser() const;
};

struct EtatAttaque {
    float ratioTerritoires = 0.0f;
    float ratioTroupes = 0.0f;
    float ratioForcesMeilleurCible = 0.0f;
    float valeurStrategiqueCible = 0.0f;
    bool peutCompleterContinent = false;

    std::vector<float> toVector() const;
    std::string discretiser() const;
};

// ============ Q-TABLE ============

template<typename ActionType, int NbActions>
class QTableImpl {
private:
    std::map<std::string, std::array<float, NbActions>> m_table;
    float m_alpha;
    float m_gamma;
    float m_epsilon;
    std::mt19937 m_rng;

public:
    QTableImpl(float alpha = 0.1f, float gamma = 0.99f, float epsilon = 0.1f);

    ActionType choisirAction(const std::string& etatKey);
    void mettreAJour(const std::string& etat, ActionType action,
                     float reward, const std::string& etatSuivant);

    void setEpsilon(float eps) { m_epsilon = eps; }
    float getEpsilon() const { return m_epsilon; }

    void sauvegarder(const std::string& fichier) const;
    void charger(const std::string& fichier);

    int getNombreEtats() const;
};

// ============ AGENT RL ============

class AgentRL {
private:
    QTableImpl<ActionPlacement, 8> m_qPlacement;
    QTableImpl<ActionAttaque, 6> m_qAttaque;

    std::string m_dernierEtatPlacement;
    ActionPlacement m_derniereActionPlacement;
    std::string m_dernierEtatAttaque;
    ActionAttaque m_derniereActionAttaque;

    std::mt19937 m_rng;

public:
    AgentRL(float alpha = 0.1f, float gamma = 0.99f, float epsilon = 0.2f);

    // Décisions
    ActionPlacement choisirPlacement(const EtatPlacement& etat);
    ActionAttaque choisirAttaque(const EtatAttaque& etat);

    // Feedback
    void rewardPlacement(float reward, const EtatPlacement& nouvelEtat);
    void rewardAttaque(float reward, const EtatAttaque& nouvelEtat);
    void finPartie(float reward);  // +100 victoire, -100 défaite

    // Paramètres
    void setExploration(float epsilon);
    float getExploration() const;

    // Sauvegarde/Chargement
    void sauvegarder(const QString& fichier);
    void charger(const QString& fichier);

    // Stats
    int getNombreEtatsPlacement() const;
    int getNombreEtatsAttaque() const;
};

#endif // QLEARNING_H
