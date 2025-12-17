#pragma once

#include <QWidget>
#include <QVector>
#include "navtypes.h"

namespace Ui { class Problemas; }

class Problemas : public QWidget
{
    Q_OBJECT
public:
    explicit Problemas(QWidget *parent = nullptr);
    ~Problemas();

    Problem problemAt(int index) const;   // devuelve copia segura

signals:
    void requestSolveProblem(int index);  // para que MainWindow abra la ventana de resolver

private slots:
    void on_btnRandom_clicked();
    void on_btnList_clicked();
    void on_btnBack_clicked();
    void on_lwProblems_itemActivated(QListWidgetItem *item); // doble click o Enter

private:
    Ui::Problemas *ui;
    QVector<Problem> m_problems;

    void loadProblems();
    void fillList();
    void showHome();
    void showList();
};
