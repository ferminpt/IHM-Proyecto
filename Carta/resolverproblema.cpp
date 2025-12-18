#include "resolverproblema.h"
#include "ui_resolverproblema.h"

#include <algorithm>
#include <random>

#include <QRandomGenerator>
#include <QRadioButton>

ResolverProblema::ResolverProblema(const Problem &p, QWidget *parent)
    : QDialog(parent),
    ui(new Ui::ResolverProblema),
    m_problem(p)
{
    ui->setupUi(this);

    setWindowTitle("Resolver problema");
    setModal(false);                    // no modal: puedes seguir usando la carta
    setAttribute(Qt::WA_DeleteOnClose); // se destruye al cerrar

    // Grupo de radios
    m_group = new QButtonGroup(this);
    m_group->setExclusive(true);
    m_group->addButton(ui->rb0, 0);
    m_group->addButton(ui->rb1, 1);
    m_group->addButton(ui->rb2, 2);
    m_group->addButton(ui->rb3, 3);

    connect(ui->rb0, &QRadioButton::toggled, this, &ResolverProblema::onAnswerToggled);
    connect(ui->rb1, &QRadioButton::toggled, this, &ResolverProblema::onAnswerToggled);
    connect(ui->rb2, &QRadioButton::toggled, this, &ResolverProblema::onAnswerToggled);
    connect(ui->rb3, &QRadioButton::toggled, this, &ResolverProblema::onAnswerToggled);

    connect(ui->btnConfirm, &QPushButton::clicked, this, &ResolverProblema::on_btnConfirm_clicked);
    connect(ui->btnCancel,  &QPushButton::clicked, this, &ResolverProblema::on_btnCancel_clicked);

    ui->btnConfirm->setEnabled(false);
    ui->lblFeedback->clear();

    shuffleAnswers();       // barajar antes de mostrar
    setupUiFromProblem();
}

ResolverProblema::~ResolverProblema()
{
    delete ui;
}

void ResolverProblema::shuffleAnswers()
{
    m_shuffled = m_problem.answers();
    std::mt19937 rng(QRandomGenerator::global()->generate());
    std::shuffle(m_shuffled.begin(), m_shuffled.end(), rng);
}

void ResolverProblema::setupUiFromProblem()
{
    ui->lblStatement->setText(m_problem.text());

    ui->rb0->setText(m_shuffled.value(0).text());
    ui->rb1->setText(m_shuffled.value(1).text());
    ui->rb2->setText(m_shuffled.value(2).text());
    ui->rb3->setText(m_shuffled.value(3).text());

    ui->rb0->setChecked(false);
    ui->rb1->setChecked(false);
    ui->rb2->setChecked(false);
    ui->rb3->setChecked(false);

    ui->rb0->setStyleSheet("");
    ui->rb1->setStyleSheet("");
    ui->rb2->setStyleSheet("");
    ui->rb3->setStyleSheet("");

    ui->gbAnswer->setEnabled(true);
}

void ResolverProblema::onAnswerToggled()
{
    if (m_confirmed) return;

    m_selectedId = m_group->checkedId();
    ui->btnConfirm->setEnabled(m_selectedId != -1);
}

int ResolverProblema::correctIndex() const
{
    for (int i = 0; i < m_shuffled.size(); ++i) {
        if (m_shuffled[i].validity()) return i;
    }
    return -1;
}

void ResolverProblema::on_btnConfirm_clicked()
{
    if (m_confirmed) return;
    if (m_selectedId < 0 || m_selectedId >= m_shuffled.size()) return;

    m_confirmed = true;

    const bool ok = m_shuffled[m_selectedId].validity();
    emit answered(ok);

    ui->btnConfirm->setEnabled(false);
    ui->gbAnswer->setEnabled(false); // bloquear cambios

    ui->lblFeedback->setText(ok ? "Correcta" : "Incorrecta");
    applyResultStyles();

    ui->btnCancel->setText("Cerrar");
}

void ResolverProblema::applyResultStyles()
{
    const int ci = correctIndex();

    auto style = [](QRadioButton *rb, const QString &css){
        rb->setStyleSheet(css);
    };

    style(ui->rb0, "");
    style(ui->rb1, "");
    style(ui->rb2, "");
    style(ui->rb3, "");

    // correcta en verde
    if (ci == 0) style(ui->rb0, "font-weight:600; color:#1b7f3a;");
    if (ci == 1) style(ui->rb1, "font-weight:600; color:#1b7f3a;");
    if (ci == 2) style(ui->rb2, "font-weight:600; color:#1b7f3a;");
    if (ci == 3) style(ui->rb3, "font-weight:600; color:#1b7f3a;");

    // seleccionada incorrecta en rojo
    if (m_selectedId != ci) {
        if (m_selectedId == 0) style(ui->rb0, "font-weight:600; color:#b3261e;");
        if (m_selectedId == 1) style(ui->rb1, "font-weight:600; color:#b3261e;");
        if (m_selectedId == 2) style(ui->rb2, "font-weight:600; color:#b3261e;");
        if (m_selectedId == 3) style(ui->rb3, "font-weight:600; color:#b3261e;");
    }
}

void ResolverProblema::on_btnCancel_clicked()
{
    close();
}
