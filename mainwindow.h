#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QMap>
#include <QPointF>
#include "partie.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(Partie* partie, QWidget *parent = nullptr);
    ~MainWindow();

    // Fonction pour placer les jetons sur la carte
    void initialiserCarteGraphique();

private:
    Partie* m_partie;
    QGraphicsScene* m_scene;
    QGraphicsView* m_view;
};

#endif // MAINWINDOW_H
