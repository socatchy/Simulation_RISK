#ifndef CONTINENT_H
#define CONTINENT_H

#include <QObject>
#include <QString>
#include <QList>

// Déclaration anticipée
class Territoire;
class Joueur;

class Continent : public QObject
{
    Q_OBJECT
public:
    // Constructeur
    explicit Continent(QString nom, int bonus, QObject *parent = nullptr);

    // --- ACCESSEURS (GETTERS) ---
    QString getNom() const;
    int getBonusRenforts() const;
    const QList<Territoire*>& getTerritoires() const;

    // --- MUTATEURS ---
    void ajouterTerritoire(Territoire* territoire);

    // --- LOGIQUE ---
    // Vérifie si le joueur donné possède TOUS les territoires de ce continent
    bool estControlePar(Joueur* joueur) const;

private:
    QString m_nom;
    int m_bonusRenforts; // Ex: 5 pour l'Asie, 3 pour l'Europe, etc.
    QList<Territoire*> m_territoires;
};

#endif
