#ifndef JOUEURHUMAIN_H
#define JOUEURHUMAIN_H

#include "joueur.h"
// ...
class JoueurHumain : public Joueur {
Q_OBJECT

public:

    explicit JoueurHumain(QString nom, QColor couleur, TypeJoueur type, QObject *parent = nullptr);
    void placerRenforts(int troupesDisponibles, const QList<Territoire*>& carte) override;
    void demanderMouvementStrategique(const QList<Territoire*>& territoiresPossedes) override;
    void demanderDeplacementConquete(Territoire* depart, Territoire* arrivee, int minTroupes, int maxTroupes) override;



signals:

// Signal émis pour l'interface utilisateur pour prendre des décisions
    void mouvementStrategiqueRequis(const QList<Territoire*>& territoiresPossedes);
    void decisionAttaqueRequise(const QList<Territoire*>& territoiresPossedes);
    void deplacementConqueteRequis(Territoire* depart, Territoire* arrivee, int min, int max);

};

#endif
