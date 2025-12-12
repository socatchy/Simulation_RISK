#ifndef TERRITOIREITEM_H
#define TERRITOIREITEM_H

#include <QGraphicsEllipseItem>
#include <QGraphicsTextItem>
#include <QBrush>
#include <QPen>
#include <QFont>
#include "territoire.h"
#include "joueur.h"

class TerritoireItem : public QObject, public QGraphicsEllipseItem
{
    Q_OBJECT
public:
    // Constructeur : on lui passe le territoire logique (le modèle)
    TerritoireItem(Territoire* territoire, double x, double y, double rayon = 30, QObject* parent = nullptr)
        : QObject(parent), QGraphicsEllipseItem(0, 0, rayon, rayon), m_territoire(territoire)
    {
        // 1. Positionner le cercle
        setPos(x, y);
        setBrush(Qt::gray); // Couleur par défaut (neutre)
        setPen(QPen(Qt::black));

        // 2. Créer le texte pour le nombre de troupes
        m_textTroupes = new QGraphicsTextItem(QString::number(m_territoire->getTroupes()), this);
        m_textTroupes->setDefaultTextColor(Qt::white);
        m_textTroupes->setFont(QFont("Arial", 10, QFont::Bold));
        centrerTexte();

        // 3. --- CONNEXIONS MAGIQUES ---
        // C'est ici que la mise à jour graphique se fait automatiquement !

        connect(m_territoire, &Territoire::troupesChange, this, [this](int n){
            m_textTroupes->setPlainText(QString::number(n));
            centrerTexte();
        });

        connect(m_territoire, &Territoire::proprietaireChange, this, [this](Joueur* j){
            if(j) {
                // On suppose que Joueur a une méthode getCouleur() qui renvoie un QColor ou Qt::GlobalColor
                setBrush(QBrush(j->getCouleur()));
            }
        });

        // Initialisation visuelle immédiate (au cas où le jeu a déjà commencé)
        if (m_territoire->getProprietaire()) {
            setBrush(QBrush(m_territoire->getProprietaire()->getCouleur()));
        }
    }

private:
    Territoire* m_territoire;
    QGraphicsTextItem* m_textTroupes;

    void centrerTexte() {
        // Petite fonction pour bien centrer le chiffre dans le cercle
        QRectF rectCercle = this->rect();
        QRectF rectTexte = m_textTroupes->boundingRect();
        m_textTroupes->setPos(
            rectCercle.width()/2 - rectTexte.width()/2,
            rectCercle.height()/2 - rectTexte.height()/2
            );
    }
};

#endif // TERRITOIREITEM_H
