#ifndef TERRITOIRE_H
#define TERRITOIRE_H

#include <QObject>
#include <QString>
#include <QList>


// Déclarations anticipées pour éviter les dépendances circulaires
class Joueur;
class Continent;

class Territoire : public QObject
{
    Q_OBJECT
public:
    // Constructeur
    explicit Territoire(QString nom, QObject *parent = nullptr);

    // --- ACCESSEURS (GETTERS) ---
    QString getNom() const;
    int getTroupes() const;
    Joueur* getProprietaire() const;
    Continent* getContinent() const;
    const QList<Territoire*>& getAdjacents() const;

    // --- MUTATEURS (SETTERS & ACTIONS) ---
    void setProprietaire(Joueur* nouveauProprietaire);
    void setModeSansCorps(bool mode) { m_modeSansCorps = mode; }
    void setContinent(Continent* continentParent);
    void setTroupes(int nombre) { m_troupes = nombre; }

    // Méthodes pour les troupes
    void ajouterTroupes(int nombre);
    void retirerTroupes(int nombre);

    // Méthode pour la construction de la carte
    void ajouterAdjacent(Territoire* territoireAdjacent);

signals:
    // Signal émis lorsque le propriétaire du territoire change
    void proprietaireChange(Joueur* nouveauProprietaire);

    // Signal émis lorsque le nombre de troupes change
    void troupesChange(int nouveauNombreTroupes);

private:
    QString m_nom;
    int m_troupes; // Nombre d'unités sur le territoire
    Joueur* m_proprietaire; // Pointeur vers le joueur possédant ce territoire
    Continent* m_continent; // Pointeur vers le continent auquel il appartient
    QList<Territoire*> m_adjacents; // Liste des territoires voisins
    bool m_modeSansCorps = false;
};

#endif // TERRITOIRE_H
