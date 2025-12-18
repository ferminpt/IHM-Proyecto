#pragma once
#include <QWidget>
#include <QVector>
#include "navtypes.h"

class QListWidgetItem;   // <-- IMPORTANTE (evita el error)

namespace Ui { class Form; }

class Problemas : public QWidget
{
    Q_OBJECT
public:
    explicit Problemas(QWidget *parent=nullptr);
    ~Problemas();

signals:
    void requestSolveProblem(int idx);

private slots:
    void on_btnRandom_clicked();
    void on_lwProblems_itemActivated(QListWidgetItem *item);

private:
    Ui::Form *ui;
    QVector<Problem> m_problems;

    void loadProblems();
    void fillList();
};
