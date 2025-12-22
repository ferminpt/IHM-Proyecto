#pragma once

#include <QDialog>
#include <QVector>
#include <QButtonGroup>

#include "navtypes.h"

namespace Ui { class ResolverProblema; }

class ResolverProblema : public QDialog
{
    Q_OBJECT
public:
    explicit ResolverProblema(const Problem &p, QWidget *parent = nullptr);
    ~ResolverProblema() override;

signals:
    void answered(bool correct);

private slots:
    void onAnswerToggled();
    void on_btnConfirm_clicked();
    void on_btnCancel_clicked();

private:
    Ui::ResolverProblema *ui = nullptr;

    Problem m_problem;
    QVector<Answer> m_shuffled;
    QButtonGroup *m_group = nullptr;

    bool m_confirmed = false;
    int  m_selectedId = -1;

    void shuffleAnswers();
    void setupUiFromProblem();
    int  correctIndex() const;
    void applyResultStyles();
};
