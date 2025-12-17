#include "resolverproblema.h"
#include "ui_resolverproblema.h"

#include <algorithm>
#include <random>

#include <QRandomGenerator>

ResolverProblema::ResolverProblema(const Problem &p, QWidget *parent)
    : QDialog(parent),
    ui(new Ui::ResolverProblema),
    m_problem(p)
{
    ui->setupUi(this);

    setWindowTitle("Resolver problema");
    setModal(false);                        // clave: no bloquea la carta
    setAttribute(Qt::WA_DeleteOnClose);     // se autodestruye al cerrar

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

    ui->btnConfirm->setEnabled(false);
    ui->lblFeedback->clear();

    shuffleAnswers();       // requisito: barajar antes de mostrar :contentReference[oaicite:3]{index=3}
    setupUiFromProblem();
}

ResolverProblema::~ResolverProblema()
{
    delete ui;
}

void ResolverProblema::shuffleAnswers()
{
    m_shuffled = m_problem.answers();  // :contentReference[oaicite:4]{index=4}
    std::mt19937 rng(QRandomGenerator::global()->generate());
    std::shuffle(m_shuffled.begin(), m_shuffled.end(), rng);
}

void ResolverProblema::setupUiFromProblem()
{
    ui->lblStatement->setText(m_problem.text()); // :contentReference[oaicite:5]{index=5}

    // Asumimos 4 respuestas
    ui->rb0->setText(m_shuffled.value(0).text());
    ui->rb1->setText(m_shuffled.value(1).text());
    ui->rb2->setText(m_shuffled.value(2).text());
    ui->rb3->setText(m_shuffled.value(3).text());

    // Reset estilos por si reusas en el futuro
    ui->rb0->setStyleSheet("");
    ui->rb1->setStyleSheet("");
    ui->rb2->setStyleSheet("");
    ui->rb3->setStyleSheet("");

    ui->gbAnswers->setEnabled(true);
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
        if (m_shuffled[i].validity()) return i;  // :contentReference[oaicite:6]{index=6}
    }
    return -1;
}

void ResolverProblema::on_btnConfirm_clicked()
{
    if (m_confirmed) return;
    if (m_selectedId < 0 || m_selectedId >= m_shuffled.size()) return;

    m_confirmed = true;

    const bool ok = m_shuffled[m_selectedId].validity(); // :contentReference[oaicite:7]{index=7}
    emit answered(ok);

    ui->btnConfirm->setEnabled(false);
    ui->gbAnswers->setEnabled(false); // ya no puede cambiar selección

    // Feedback + estilos
    ui->lblFeedback->setText(ok ? "✅ Correcta" : "❌ Incorrecta");
    applyResultStyles();

    // Si quieres que el botón Cancelar pase a ser “Cerrar”
    ui->btnCancel->setText("Cerrar");
}

void ResolverProblema::applyResultStyles()
{
    const int ci = correctIndex();

    auto style = [](QRadioButton *rb, const QString &css){
        rb->setStyleSheet(css);
    };

    // Reset primero
    style(ui->rb0, "");
    style(ui->rb1, "");
    style(ui->rb2, "");
    style(ui->rb3, "");

    // Marca la correcta en verde
    if (ci == 0) style(ui->rb0, "font-weight:600; color: #1b7f3a;");
    if (ci == 1) style(ui->rb1, "font-weight:600; color: #1b7f3a;");
    if (ci == 2) style(ui->rb2, "font-weight:600; color: #1b7f3a;");
    if (ci == 3) style(ui->rb3, "font-weight:600; color: #1b7f3a;");

    // Si la seleccionada es incorrecta, márcala en rojo
    if (m_selectedId != ci) {
        if (m_selectedId == 0) style(ui->rb0, "font-weight:600; color: #b3261e;");
        if (m_selectedId == 1) style(ui->rb1, "font-weight:600; color: #b3261e;");
        if (m_selectedId == 2) style(ui->rb2, "font-weight:600; color: #b3261e;");
        if (m_selectedId == 3) style(ui->rb3, "font-weight:600; color: #b3261e;");
    }
}

void ResolverProblema::on_btnCancel_clicked()
{
    close(); // antes de confirmar: cancelar; después: cerrar
}
