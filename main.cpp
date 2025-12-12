#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QTimer>
#include <QVector>
#include <QString>
#include <QEventLoop>
#include <QThread>
#include <QFile>
#include <QTextStream>

// Bibliothèques pour le Multithreading
#include <atomic>
#include <vector>
#include <chrono>

#include "mainwindow.h"
#include "partie.h"
#include "joueur.h"
#include "joueurIA.h"
#include "joueurHumain.h"
#include "qlearning.h"

// --- VARIABLES GLOBALES ATOMIQUES (Compteurs sans verrous) ---
std::atomic<int> g_victoiresJ1(0);
std::atomic<int> g_victoiresJ2(0);
std::atomic<int> g_victoiresJ3(0);
std::atomic<int> g_partiesJouees(0);

// --- CLASSE WORKER THREAD (Mode -e, IA classique) ---
class WorkerThread : public QThread {
public:
    WorkerThread(int quota) : m_quota(quota) {}

protected:
    void run() override {
        Partie* jeu = new Partie();
        jeu->setModeSansCorps(true);

        JoueurIA* j1 = new JoueurIA("J1", Qt::red, Joueur::IA_Simple, nullptr);
        JoueurIA* j2 = new JoueurIA("J2", Qt::blue, Joueur::IA_Simple, nullptr);
        JoueurIA* j3 = new JoueurIA("J3", Qt::green, Joueur::IA_Simple, nullptr);

        j1->setPartie(jeu);
        j2->setPartie(jeu);
        j3->setPartie(jeu);

        QList<Joueur*> joueurs;
        joueurs << j1 << j2 << j3;

        for (int i = 0; i < m_quota; ++i) {
            Joueur* gagnantPartie = nullptr;

            auto conn = QObject::connect(jeu, &Partie::partieTerminee, jeu,
                                         [&gagnantPartie](Joueur* gagnant) {
                                             gagnantPartie = gagnant;
                                         }, Qt::DirectConnection);

            jeu->initialiserNouvellePartie(joueurs);

            if (gagnantPartie == j1) g_victoiresJ1++;
            else if (gagnantPartie == j2) g_victoiresJ2++;
            else if (gagnantPartie == j3) g_victoiresJ3++;

            QObject::disconnect(conn);
            g_partiesJouees++;
        }

        jeu->clearJoueurs();
        delete j1;
        delete j2;
        delete j3;
        delete jeu;
    }

private:
    int m_quota;
};

// --- CLASSE WORKER THREAD Q-LEARNING (Mode -q) ---
class WorkerThreadQL : public QThread {
public:
    WorkerThreadQL(int quota, AgentRL* agent)
        : m_quota(quota), m_agent(agent) {}

protected:
    void run() override {
        Partie* jeu = new Partie();
        jeu->setModeSansCorps(true);

        // J1 = Agent RL, J2 et J3 = IA classique
        JoueurIA* j1 = new JoueurIA("Agent_RL", Qt::red, Joueur::IA_Simple, nullptr);
        JoueurIA* j2 = new JoueurIA("IA_2", Qt::blue, Joueur::IA_Simple, nullptr);
        JoueurIA* j3 = new JoueurIA("IA_3", Qt::green, Joueur::IA_Simple, nullptr);

        // Activer le mode RL pour J1 seulement
        j1->setAgentRL(m_agent);

        j1->setPartie(jeu);
        j2->setPartie(jeu);
        j3->setPartie(jeu);

        QList<Joueur*> joueurs;
        joueurs << j1 << j2 << j3;

        for (int i = 0; i < m_quota; ++i) {
            Joueur* gagnantPartie = nullptr;

            auto conn = QObject::connect(jeu, &Partie::partieTerminee, jeu,
                                         [&gagnantPartie](Joueur* gagnant) {
                                             gagnantPartie = gagnant;
                                         }, Qt::DirectConnection);

            jeu->initialiserNouvellePartie(joueurs);

            // Reward final pour l'agent RL
            if (gagnantPartie == j1) {
                m_agent->finPartie(100.0f);  // Victoire !
                g_victoiresJ1++;
            } else {
                m_agent->finPartie(-100.0f); // Défaite
                if (gagnantPartie == j2) g_victoiresJ2++;
                else if (gagnantPartie == j3) g_victoiresJ3++;
            }

            QObject::disconnect(conn);
            g_partiesJouees++;

            // Diminuer l'exploration progressivement (epsilon decay)
            if (i % 100 == 0 && i > 0) {
                float currentEps = m_agent->getExploration();
                if (currentEps > 0.05f) {
                    m_agent->setExploration(currentEps * 0.99f);
                }
            }
        }

        jeu->clearJoueurs();
        delete j1;
        delete j2;
        delete j3;
        delete jeu;
    }

private:
    int m_quota;
    AgentRL* m_agent;
};


void genererGraphiqueHTML(const QVector<float>& winRates, const QString& fichier) {
    QFile file(fichier + "_courbe.html");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qDebug() << "Impossible de créer le fichier HTML";
        return;
    }

    QTextStream out(&file);

    // Construire les données JSON
    QString labels = "[";
    QString data = "[";
    for (int i = 0; i < winRates.size(); i++) {
        labels += QString::number((i + 1) * 100);
        data += QString::number(winRates[i], 'f', 1);
        if (i < winRates.size() - 1) {
            labels += ",";
            data += ",";
        }
    }
    labels += "]";
    data += "]";

    out << R"(<!DOCTYPE html>
<html>
<head>
    <title>Q-Learning Training - Win Rate</title>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; background: #1a1a2e; color: #eee; }
        .container { max-width: 900px; margin: 0 auto; }
        h1 { text-align: center; color: #00d4ff; }
        .stats { display: flex; justify-content: space-around; margin: 20px 0; }
        .stat-box { background: #16213e; padding: 15px 25px; border-radius: 10px; text-align: center; }
        .stat-value { font-size: 24px; font-weight: bold; color: #00d4ff; }
        .stat-label { font-size: 12px; color: #888; }
        canvas { background: #16213e; border-radius: 10px; padding: 10px; }
    </style>
</head>
<body>
    <div class="container">
        <h1>🎮 Q-Learning Training - Risk AI</h1>
        <div class="stats">
            <div class="stat-box">
                <div class="stat-value">)" << winRates.size() * 100 << R"(</div>
                <div class="stat-label">Parties jouées</div>
            </div>
            <div class="stat-box">
                <div class="stat-value">)" << QString::number(winRates.last(), 'f', 1) << R"(%</div>
                <div class="stat-label">Win Rate Final</div>
            </div>
            <div class="stat-box">
                <div class="stat-value">)" << QString::number(winRates.first(), 'f', 1) << R"(%</div>
                <div class="stat-label">Win Rate Initial</div>
            </div>
        </div>
        <canvas id="chart"></canvas>
    </div>
    <script>
        const ctx = document.getElementById('chart').getContext('2d');
        new Chart(ctx, {
            type: 'line',
            data: {
                labels: )" << labels << R"(,
                datasets: [{
                    label: 'Win Rate (%)',
                    data: )" << data << R"(,
                    borderColor: '#00d4ff',
                    backgroundColor: 'rgba(0, 212, 255, 0.1)',
                    fill: true,
                    tension: 0.3,
                    pointRadius: 2,
                    pointHoverRadius: 6
                }, {
                    label: 'Baseline (33%)',
                    data: Array()" << winRates.size() << R"().fill(33.33),
                    borderColor: '#ff6b6b',
                    borderDash: [5, 5],
                    pointRadius: 0,
                    fill: false
                }]
            },
            options: {
                responsive: true,
                plugins: {
                    title: {
                        display: true,
                        text: 'Évolution du Win Rate pendant l\'entraînement',
                        color: '#eee',
                        font: { size: 16 }
                    },
                    legend: { labels: { color: '#eee' } }
                },
                scales: {
                    x: {
                        title: { display: true, text: 'Parties jouées', color: '#eee' },
                        ticks: { color: '#888' },
                        grid: { color: '#333' }
                    },
                    y: {
                        title: { display: true, text: 'Win Rate (%)', color: '#eee' },
                        ticks: { color: '#888' },
                        grid: { color: '#333' },
                        min: 0,
                        max: 100
                    }
                }
            }
        });
    </script>
</body>
</html>)";

    file.close();
    qDebug() << "Graphique sauvegardé:" << fichier + "_courbe.html";
}



// --- MAIN ---
int main(int argc, char *argv[])
{
    bool modeSansCorps = false;
    bool modeEntrainement = false;
    bool modeQLearning = false;
    int nombreDeParties = 1000;
    QString fichierAgent = "agent_risk";

    // Analyse des arguments
    for(int i = 1; i < argc; i++) {
        QString arg = argv[i];
        if(arg == "--sanscorps" || arg == "-s") {
            modeSansCorps = true;
        }
        else if(arg == "--entrainement" || arg == "-e") {
            modeEntrainement = true;
            if(i + 1 < argc) {
                bool ok;
                int val = QString(argv[i+1]).toInt(&ok);
                if(ok && val > 0) {
                    nombreDeParties = val;
                    i++;
                }
            }
        }
        else if(arg == "--qlearning" || arg == "-q") {
            modeQLearning = true;
            if(i + 1 < argc) {
                bool ok;
                int val = QString(argv[i+1]).toInt(&ok);
                if(ok && val > 0) {
                    nombreDeParties = val;
                    i++;
                }
            }
        }
        else if(arg == "--load" || arg == "-l") {
            if(i + 1 < argc) {
                fichierAgent = QString(argv[i+1]);
                i++;
            }
        }
    }

    // ================== MODE Q-LEARNING ==================
    if (modeQLearning) {
        QCoreApplication app(argc, argv);

        qDebug() << "=== ENTRAINEMENT Q-LEARNING ===";
        qDebug() << "Objectif :" << nombreDeParties << "parties";

        // Créer l'agent RL (partagé par tous les threads)
        AgentRL agent(0.1f, 0.99f, 0.3f);  // alpha, gamma, epsilon

        // Essayer de charger un agent existant
        QFile testFile(fichierAgent + "_placement.qtable");
        if (testFile.exists()) {
            agent.charger(fichierAgent);
            qDebug() << "Agent chargé depuis" << fichierAgent;
        } else {
            qDebug() << "Nouvel agent créé (epsilon=0.3)";
        }

        // Pour Q-learning, on utilise UN SEUL thread pour éviter les conflits sur l'agent
        // (La Q-table n'est pas thread-safe)
        qDebug() << "Mode mono-thread (Q-table non thread-safe)";

        auto start = std::chrono::high_resolution_clock::now();

        // Variables pour tracking des stats par epoch
        int epochSize = std::min(1000, nombreDeParties / 10);
        if (epochSize < 100) epochSize = 100;

        QVector<float> historiqueWinRate;
        int victoiresWindow = 0;
        int partiesWindow = 0;
        int windowSize = 100;

        Partie* jeu = new Partie();
        jeu->setModeSansCorps(true);

        JoueurIA* j1 = new JoueurIA("Agent_RL", Qt::red, Joueur::IA_Simple, nullptr);
        JoueurIA* j2 = new JoueurIA("IA_2", Qt::blue, Joueur::IA_Simple, nullptr);
        JoueurIA* j3 = new JoueurIA("IA_3", Qt::green, Joueur::IA_Simple, nullptr);

        j1->setAgentRL(&agent);
        j1->setPartie(jeu);
        j2->setPartie(jeu);
        j3->setPartie(jeu);

        QList<Joueur*> joueurs;
        joueurs << j1 << j2 << j3;

        for (int i = 0; i < nombreDeParties; ++i) {
            Joueur* gagnantPartie = nullptr;

            auto conn = QObject::connect(jeu, &Partie::partieTerminee, jeu,
                                         [&gagnantPartie](Joueur* gagnant) {
                                             gagnantPartie = gagnant;
                                         }, Qt::DirectConnection);

            jeu->initialiserNouvellePartie(joueurs);

            // Reward final
            if (gagnantPartie == j1) {
                agent.finPartie(100.0f);
                g_victoiresJ1++;
                victoiresWindow++;
            } else {
                agent.finPartie(-100.0f);
                if (gagnantPartie == j2) g_victoiresJ2++;
                else if (gagnantPartie == j3) g_victoiresJ3++;
            }

            QObject::disconnect(conn);
            g_partiesJouees++;
            partiesWindow++;

            // Enregistrer le winrate toutes les 100 parties
            if (partiesWindow >= windowSize) {
                float winRate = (float)victoiresWindow / partiesWindow * 100.0f;
                historiqueWinRate.append(winRate);

                // Affichage
                if (historiqueWinRate.size() % 10 == 0 || g_partiesJouees == nombreDeParties) {
                    qDebug() << "Parties:" << g_partiesJouees << "/" << nombreDeParties
                             << "| WinRate:" << QString::number(winRate, 'f', 1) << "%"
                             << "| Epsilon:" << QString::number(agent.getExploration(), 'f', 3);
                }

                victoiresWindow = 0;
                partiesWindow = 0;
            }

            if (i % 100 == 0 && i > 0) {
                float progression = (float)i / nombreDeParties;  // 0.0 à 1.0
                float epsilonInitial = 0.3f;
                float epsilonFinal = 0.05f;

                // Decay linéaire jusqu'à 80% des parties, puis constant
                if (progression < 0.8f) {
                    float newEpsilon = epsilonInitial - (epsilonInitial - epsilonFinal) * (progression / 0.8f);
                    agent.setExploration(newEpsilon);
                } else {
                    agent.setExploration(epsilonFinal);
                }
            }

            // Sauvegarde périodique
            if (i % 5000 == 0 && i > 0) {
                agent.sauvegarder(fichierAgent);
            }
        }


        auto end = std::chrono::high_resolution_clock::now();
        double secondes = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count() / 1000.0;

        // Sauvegarde finale
        agent.sauvegarder(fichierAgent);

        qDebug() << "\n=== RESULTATS FINAUX Q-LEARNING ===";
        qDebug() << "Temps total :" << secondes << "s";
        qDebug() << "Vitesse     :" << (int)(nombreDeParties / secondes) << "parties/sec";
        qDebug() << "Agent_RL    :" << g_victoiresJ1.load() << "(" << (g_victoiresJ1.load()*100.0/nombreDeParties) << "%)";
        qDebug() << "IA_2        :" << g_victoiresJ2.load() << "(" << (g_victoiresJ2.load()*100.0/nombreDeParties) << "%)";
        qDebug() << "IA_3        :" << g_victoiresJ3.load() << "(" << (g_victoiresJ3.load()*100.0/nombreDeParties) << "%)";
        qDebug() << "Etats découverts (placement):" << agent.getNombreEtatsPlacement();
        qDebug() << "Etats découverts (attaque)  :" << agent.getNombreEtatsAttaque();
        qDebug() << "Agent sauvegardé dans:" << fichierAgent;

        // Afficher évolution du win rate
        if (!historiqueWinRate.isEmpty()) {
            qDebug() << "\n=== EVOLUTION WIN RATE ===";
            QString evolution = "";
            for (int i = 0; i < historiqueWinRate.size(); i++) {
                evolution += QString::number(historiqueWinRate[i], 'f', 1) + "% ";
                if ((i + 1) % 10 == 0) {
                    qDebug() << evolution;
                    evolution = "";
                }
            }
            if (!evolution.isEmpty()) {
                qDebug() << evolution;
            }
        }

        if (!historiqueWinRate.isEmpty()) {
            genererGraphiqueHTML(historiqueWinRate, fichierAgent);
        }

        jeu->clearJoueurs();
        delete j1;
        delete j2;
        delete j3;
        delete jeu;

        return 0;
    }

    // ================== MODE CLASSIQUE MULTITHREAD (IA classique multi-thread) ==================
    if (modeEntrainement) {
        QCoreApplication app(argc, argv);

        int nbThreads = QThread::idealThreadCount();
        if (nbThreads <= 0) nbThreads = 4;

        qDebug() << "=== ENTRAINEMENT IA CLASSIQUE ===";
        qDebug() << "Objectif :" << nombreDeParties << "parties";
        qDebug() << "Threads  :" << nbThreads;

        int partiesParThread = nombreDeParties / nbThreads;
        int reste = nombreDeParties % nbThreads;

        auto start = std::chrono::high_resolution_clock::now();

        std::vector<WorkerThread*> threads;
        for(int i = 0; i < nbThreads; ++i) {
            int quota = partiesParThread + (i == 0 ? reste : 0);
            WorkerThread* worker = new WorkerThread(quota);
            threads.push_back(worker);
            worker->start();
        }

        int lastReported = 0;
        while (g_partiesJouees < nombreDeParties) {
            app.processEvents();
            QThread::msleep(500);

            int current = g_partiesJouees.load();
            if (current - lastReported >= nombreDeParties / 20 || current == nombreDeParties) {
                qDebug() << "Progress:" << current << "/" << nombreDeParties
                         << "(" << (current * 100 / nombreDeParties) << "%)";
                lastReported = current;
            }

            if (current == nombreDeParties) break;
        }

        for(auto* worker : threads) {
            worker->wait();
            delete worker;
        }

        auto end = std::chrono::high_resolution_clock::now();
        double secondes = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count() / 1000.0;

        qDebug() << "\n--- RESULTATS FINAUX ---";
        qDebug() << "Temps total :" << secondes << "s";
        qDebug() << "Vitesse     :" << (int)(nombreDeParties / secondes) << "parties/sec";
        qDebug() << "J1 :" << g_victoiresJ1.load() << "(" << (g_victoiresJ1.load()*100.0/nombreDeParties) << "%)";
        qDebug() << "J2 :" << g_victoiresJ2.load() << "(" << (g_victoiresJ2.load()*100.0/nombreDeParties) << "%)";
        qDebug() << "J3 :" << g_victoiresJ3.load() << "(" << (g_victoiresJ3.load()*100.0/nombreDeParties) << "%)";

        int total = g_victoiresJ1 + g_victoiresJ2 + g_victoiresJ3;
        qDebug() << "Total victoires:" << total << "(devrait être" << nombreDeParties << ")";

        return 0;
    }

    // ================== MODE SANS CORPS ==================
    else if (modeSansCorps) {
        QCoreApplication app(argc, argv);
        auto start = std::chrono::high_resolution_clock::now();

        Partie jeu;
        jeu.setModeSansCorps(true);

        JoueurIA* j1 = new JoueurIA("J1", Qt::red, Joueur::IA_Simple, &jeu);
        JoueurIA* j2 = new JoueurIA("J2", Qt::blue, Joueur::IA_Simple, &jeu);
        JoueurIA* j3 = new JoueurIA("J3", Qt::green, Joueur::IA_Simple, &jeu);

        j1->setPartie(&jeu);
        j2->setPartie(&jeu);
        j3->setPartie(&jeu);

        QList<Joueur*> joueurs;
        joueurs.append(j1); joueurs.append(j2); joueurs.append(j3);

        QObject::connect(&jeu, &Partie::partieTerminee, [&app, start](Joueur* gagnant){
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
            qDebug() << "VICTOIRE SINGLE :" << gagnant->getNom();
            qDebug() << "Temps:" << duration.count() << "ms.";
            app.quit();
        });

        QTimer::singleShot(0, &jeu, [&](){
            jeu.initialiserNouvellePartie(joueurs);
        });

        return app.exec();
    }

    // ================== MODE GRAPHIQUE ==================
    else {
        QApplication a(argc, argv);

        Partie jeu;
        Joueur* j1 = new JoueurIA("J1", Qt::red, Joueur::IA_Simple, &jeu);
        Joueur* j2 = new JoueurIA("J2", Qt::blue, Joueur::IA_Simple, &jeu);
        Joueur* j3 = new JoueurIA("J3", Qt::green, Joueur::IA_Simple, &jeu);

        j1->setPartie(&jeu);
        j2->setPartie(&jeu);
        j3->setPartie(&jeu);

        QList<Joueur*> joueurs;
        joueurs.append(j1); joueurs.append(j2); joueurs.append(j3);

        MainWindow w(&jeu);
        w.show();

        QObject::connect(&jeu, &Partie::messageJeu, [](const QString& msg){ qDebug() << "JEU:" << msg; });

        QTimer::singleShot(1000, [&jeu, &joueurs, &w](){
            jeu.initialiserNouvellePartie(joueurs);
            w.initialiserCarteGraphique();
        });

        return a.exec();
    }
}


