#include "mainwindow.h"
#include "territoireItem.h"
#include <QDebug>

MainWindow::MainWindow(Partie* partie, QWidget *parent)
    : QMainWindow(parent), m_partie(partie)
{
    // 1. Configuration de la fenêtre et de la vue
    this->setWindowTitle("Risk - Simulation & Visualisation");
    this->resize(1200, 800);

    m_scene = new QGraphicsScene(this);
    m_view = new QGraphicsView(m_scene);

    // Active l'antialiasing pour des cercles plus jolis
    m_view->setRenderHint(QPainter::Antialiasing);

    setCentralWidget(m_view);

    // 2. Chargement de l'image de fond
    // L'image doit être dans le dossier de build
    QPixmap imageCarte("risk_map.jpg");

    if (imageCarte.isNull()) {
        qWarning() << "ERREUR : Impossible de charger risk_map.jpg !";
        // Fond de secours gris
        m_scene->setSceneRect(0, 0, 1000, 650);
        m_scene->setBackgroundBrush(Qt::darkGray);
    } else {
        // Ajout de l'image à la scène
        m_scene->addPixmap(imageCarte);
        m_scene->setSceneRect(imageCarte.rect());
    }

}

MainWindow::~MainWindow()
{
    // Rien à faire ici pour l'instant, Qt gère la mémoire automatiquement
    // grâce au système de parenté
}

void MainWindow::initialiserCarteGraphique() {
    // Coordonnées calibrées à la main pour l'image (800x550 pixels)
    QMap<QString, QPointF> pos;

    // --- AMÉRIQUE DU NORD ---
    pos["Alaska"] = QPointF(45, 100);
    pos["Territoires du Nord Ouest"] = QPointF(125, 80);
    pos["Groenland"] = QPointF(300, 45);
    pos["Alberta"] = QPointF(108, 132);
    pos["Ontario"] = QPointF(190, 135);
    pos["Quebec"] = QPointF(245, 130);
    pos["Ouest USA"] = QPointF(135, 190);
    pos["Est USA"] = QPointF(190, 200);
    pos["Amerique Centrale"] = QPointF(160, 245);

    // --- AMÉRIQUE DU SUD ---
    pos["Venezuela"] = QPointF(185, 290);
    pos["Perou"] = QPointF(190, 360);
    pos["Bresil"] = QPointF(245, 340);
    pos["Argentine"] = QPointF(200, 440);

    // --- EUROPE ---
    // Repositionnement précis : remontée vers le haut et recentrage
    pos["Islande"] = QPointF(305, 90);
    pos["Scandinavie"] = QPointF(365, 80);
    pos["Grande Bretagne"] = QPointF(300, 145);
    pos["Europe du Nord"] = QPointF(360, 145);
    pos["Europe de l'Ouest"] = QPointF(345, 200);
    pos["Europe du Sud"] = QPointF(375, 195);
    pos["Ukraine"] = QPointF(435, 130);

    // --- AFRIQUE ---
    pos["Afrique du Nord"] = QPointF(350, 280);
    pos["Egypte"] = QPointF(415, 260);
    pos["Afrique de l'Est"] = QPointF(440, 325);
    pos["Congo"] = QPointF(400, 365);
    pos["Afrique du Sud"] = QPointF(395, 420);
    pos["Madagascar"] = QPointF(460, 420);

    // --- ASIE ---
    // Repositionnement individuel pour éviter le tassement
    pos["Oural"] = QPointF(510, 100);
    pos["Siberie"] = QPointF(580, 90);
    pos["Yakoutie"] = QPointF(660, 80);
    pos["Kamtchatka"] = QPointF(740, 80);
    pos["Tchita"] = QPointF(625, 130); // Irkutsk
    pos["Mongolie"] = QPointF(660, 170);
    pos["Japon"] = QPointF(720, 190);
    pos["Afghanistan"] = QPointF(510, 200);
    pos["Moyen Orient"] = QPointF(470, 250);
    pos["Inde"] = QPointF(550, 270);
    pos["Chine"] = QPointF(600, 220);
    pos["Siam"] = QPointF(610, 300);

    // --- AUSTRALIE ---
    pos["Indonésie"] = QPointF(620, 360);
    pos["Nouvelle Guinée"] = QPointF(700, 350);
    pos["Australie Occidentale"] = QPointF(640, 430);
    pos["Australie Orientale"] = QPointF(710, 420);

    // --- CRÉATION DES ITEMS ---
    const QList<Territoire*>& territoires = m_partie->getCarteMonde();

    for (Territoire* t : territoires) {
        if (pos.contains(t->getNom())) {
            QPointF p = pos[t->getNom()];
            // On centre le cercle (qui fait 30x30) en retirant 15px
            TerritoireItem* item = new TerritoireItem(t, p.x() - 15, p.y() - 15, 30);

            // Z-Value à 10 pour être sûr qu'ils sont au dessus de la carte
            item->setZValue(10);

            m_scene->addItem(item);
        } else {
            qWarning() << "Coordonnée manquante pour :" << t->getNom();
            // Placement de secours en haut à gauche pour repérer les erreurs
            TerritoireItem* item = new TerritoireItem(t, 0, 0, 30);
            item->setZValue(10);
            m_scene->addItem(item);
        }
    }
}
