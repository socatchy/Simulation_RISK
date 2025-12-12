// qlearning.cpp
#include "qlearning.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <QDebug>
#include <QFile>
#include <QTextStream>

// ============================================
// ETAT PLACEMENT
// ============================================

std::vector<float> EtatPlacement::toVector() const {
    std::vector<float> v = {ratioTerritoires, ratioTroupes};
    for (int i = 0; i < 6; i++) {
        v.push_back(controleContinents[i]);
        v.push_back(menaceParContinent[i]);
    }
    return v;
}

std::string EtatPlacement::discretiser() const {
    auto bucket = [](float val, int nbBuckets = 3) -> int {
        return std::min(nbBuckets - 1, std::max(0, (int)(val * nbBuckets)));
    };

    std::ostringstream oss;

    // Seulement 3 variables globales, pas par continent
    oss << bucket(ratioTerritoires);
    oss << "_" << bucket(ratioTroupes);

    // Continent le plus contrôlé (0-5)
    int meilleurContinent = 0;
    float meilleurControle = 0;
    for (int i = 0; i < 6; i++) {
        if (controleContinents[i] > meilleurControle) {
            meilleurControle = controleContinents[i];
            meilleurContinent = i;
        }
    }
    oss << "_" << meilleurContinent;
    oss << "_" << bucket(meilleurControle);

    // Menace globale (somme)
    float menaceTotale = 0;
    for (int i = 0; i < 6; i++) {
        menaceTotale += menaceParContinent[i];
    }
    oss << "_" << bucket(menaceTotale / 6.0f);

    return oss.str();
}
// ============================================
// ETAT ATTAQUE
// ============================================

std::vector<float> EtatAttaque::toVector() const {
    return {
        ratioTerritoires,
        ratioTroupes,
        ratioForcesMeilleurCible,
        valeurStrategiqueCible,
        peutCompleterContinent ? 1.0f : 0.0f
    };
}

std::string EtatAttaque::discretiser() const {
    auto bucket = [](float val, int nbBuckets = 3) -> int {
        return std::min(nbBuckets - 1, std::max(0, (int)(val * nbBuckets)));
    };

    std::ostringstream oss;
    oss << bucket(ratioTerritoires)
        << "_" << bucket(ratioForcesMeilleurCible, 4)  // 4 niveaux de ratio
        << "_" << (peutCompleterContinent ? 1 : 0);

    return oss.str();
}

// ============================================
// AGENT RL
// ============================================

AgentRL::AgentRL(float alpha, float gamma, float epsilon)
    : m_qPlacement(alpha, gamma, epsilon),
    m_qAttaque(alpha, gamma, epsilon),
    m_rng(std::random_device{}()) {
}

ActionPlacement AgentRL::choisirPlacement(const EtatPlacement& etat) {
    m_dernierEtatPlacement = etat.discretiser();
    m_derniereActionPlacement = m_qPlacement.choisirAction(m_dernierEtatPlacement);
    return m_derniereActionPlacement;
}

ActionAttaque AgentRL::choisirAttaque(const EtatAttaque& etat) {
    m_dernierEtatAttaque = etat.discretiser();
    m_derniereActionAttaque = m_qAttaque.choisirAction(m_dernierEtatAttaque);
    return m_derniereActionAttaque;
}

void AgentRL::rewardPlacement(float reward, const EtatPlacement& nouvelEtat) {
    if (m_dernierEtatPlacement.empty()) return;

    std::string nouvelEtatKey = nouvelEtat.discretiser();
    m_qPlacement.mettreAJour(m_dernierEtatPlacement, m_derniereActionPlacement,
                             reward, nouvelEtatKey);
}

void AgentRL::rewardAttaque(float reward, const EtatAttaque& nouvelEtat) {
    if (m_dernierEtatAttaque.empty()) return;

    std::string nouvelEtatKey = nouvelEtat.discretiser();
    m_qAttaque.mettreAJour(m_dernierEtatAttaque, m_derniereActionAttaque,
                           reward, nouvelEtatKey);
}

void AgentRL::finPartie(float reward) {
    // Mettre à jour les deux Q-tables avec le reward final
    // État terminal = chaîne vide
    if (!m_dernierEtatPlacement.empty()) {
        m_qPlacement.mettreAJour(m_dernierEtatPlacement, m_derniereActionPlacement,
                                 reward, "");
    }
    if (!m_dernierEtatAttaque.empty()) {
        m_qAttaque.mettreAJour(m_dernierEtatAttaque, m_derniereActionAttaque,
                               reward, "");
    }

    // Reset pour la prochaine partie
    m_dernierEtatPlacement.clear();
    m_dernierEtatAttaque.clear();
}

void AgentRL::setExploration(float epsilon) {
    m_qPlacement.setEpsilon(epsilon);
    m_qAttaque.setEpsilon(epsilon);
}

float AgentRL::getExploration() const {
    return m_qPlacement.getEpsilon();
}

void AgentRL::sauvegarder(const QString& fichier) {
    m_qPlacement.sauvegarder(fichier.toStdString() + "_placement.qtable");
    m_qAttaque.sauvegarder(fichier.toStdString() + "_attaque.qtable");
    qDebug() << "Agent sauvegardé dans" << fichier;
}

void AgentRL::charger(const QString& fichier) {
    m_qPlacement.charger(fichier.toStdString() + "_placement.qtable");
    m_qAttaque.charger(fichier.toStdString() + "_attaque.qtable");
    qDebug() << "Agent chargé depuis" << fichier;
}

int AgentRL::getNombreEtatsPlacement() const {
    return m_qPlacement.getNombreEtats();
}

int AgentRL::getNombreEtatsAttaque() const {
    return m_qAttaque.getNombreEtats();
}

// ============================================
// Q-TABLE IMPLEMENTATION (template dans .cpp car utilisé localement)
// ============================================

template<typename ActionType, int NbActions>
QTableImpl<ActionType, NbActions>::QTableImpl(float alpha, float gamma, float epsilon)
    : m_alpha(alpha), m_gamma(gamma), m_epsilon(epsilon), m_rng(std::random_device{}()) {
}

template<typename ActionType, int NbActions>
ActionType QTableImpl<ActionType, NbActions>::choisirAction(const std::string& etatKey) {
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);

    // Exploration (epsilon-greedy)
    if (dist(m_rng) < m_epsilon) {
        std::uniform_int_distribution<int> actionDist(0, NbActions - 1);
        return static_cast<ActionType>(actionDist(m_rng));
    }

    // Exploitation : choisir la meilleure action
    auto& qValues = m_table[etatKey];  // Crée l'entrée si elle n'existe pas (valeurs = 0)

    int bestAction = 0;
    float bestValue = qValues[0];

    // En cas d'égalité, choisir aléatoirement parmi les meilleures
    std::vector<int> meilleures;
    for (int i = 0; i < NbActions; i++) {
        if (qValues[i] > bestValue) {
            bestValue = qValues[i];
            meilleures.clear();
            meilleures.push_back(i);
        } else if (qValues[i] == bestValue) {
            meilleures.push_back(i);
        }
    }

    if (meilleures.size() > 1) {
        std::uniform_int_distribution<int> choix(0, meilleures.size() - 1);
        bestAction = meilleures[choix(m_rng)];
    } else {
        bestAction = meilleures[0];
    }

    return static_cast<ActionType>(bestAction);
}

template<typename ActionType, int NbActions>
void QTableImpl<ActionType, NbActions>::mettreAJour(const std::string& etat, ActionType action,
                                                    float reward, const std::string& etatSuivant) {
    int a = static_cast<int>(action);

    // Max Q(s', a') pour l'état suivant
    float maxQNext = 0.0f;
    if (!etatSuivant.empty()) {
        auto& qNext = m_table[etatSuivant];
        for (int i = 0; i < NbActions; i++) {
            maxQNext = std::max(maxQNext, qNext[i]);
        }
    }

    // Q-Learning update: Q(s,a) = Q(s,a) + α[r + γ·maxQ(s',a') - Q(s,a)]
    float& q = m_table[etat][a];
    float td_error = reward + m_gamma * maxQNext - q;
    q = q + m_alpha * td_error;
}

template<typename ActionType, int NbActions>
void QTableImpl<ActionType, NbActions>::sauvegarder(const std::string& fichier) const {
    std::ofstream file(fichier);
    if (!file.is_open()) {
        qDebug() << "Erreur: impossible d'ouvrir" << QString::fromStdString(fichier);
        return;
    }

    for (const auto& [etatKey, qValues] : m_table) {
        file << etatKey;
        for (int i = 0; i < NbActions; i++) {
            file << " " << qValues[i];
        }
        file << "\n";
    }

    file.close();
}

template<typename ActionType, int NbActions>
void QTableImpl<ActionType, NbActions>::charger(const std::string& fichier) {
    std::ifstream file(fichier);
    if (!file.is_open()) {
        qDebug() << "Fichier Q-table non trouvé, démarrage avec table vide.";
        return;
    }

    m_table.clear();
    std::string ligne;

    while (std::getline(file, ligne)) {
        std::istringstream iss(ligne);
        std::string etatKey;
        iss >> etatKey;

        std::array<float, NbActions> qValues;
        for (int i = 0; i < NbActions; i++) {
            iss >> qValues[i];
        }

        m_table[etatKey] = qValues;
    }

    file.close();
    qDebug() << "Chargé" << m_table.size() << "états depuis" << QString::fromStdString(fichier);
}

template<typename ActionType, int NbActions>
int QTableImpl<ActionType, NbActions>::getNombreEtats() const {
    return m_table.size();
}

// Instanciation explicite des templates utilisés
template class QTableImpl<ActionPlacement, 8>;
template class QTableImpl<ActionAttaque, 6>;
