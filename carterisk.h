#ifndef CARTERISK_H
#define CARTERISK_H

#include <QObject>
#include <QString>


// Déclaration anticipée
class Territoire;

class CarteRisk : public QObject
{
    Q_OBJECT
public:
    // Énumération pour les types d'unité sur les cartes
    enum TypeUnite {
        Infanterie,
        Cavalerie,
        Canon,
        Joker
    };
    Q_ENUM(TypeUnite)

    // Constructeur
    explicit CarteRisk(TypeUnite type, Territoire* territoireAssocie, QObject *parent = nullptr);

    // Getters
    TypeUnite getType() const { return m_type; }
    Territoire* getTerritoire() const { return m_territoireAssocie; }
    QString getTypeString() const; // Renvoie "Infanterie", "Cavalerie", etc.


private:
    TypeUnite m_type;
    Territoire* m_territoireAssocie; // Pointeur vers le territoire (peut être nullptr)
};

#endif
