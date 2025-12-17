#include "problemas.h"
#include "ui_problemas.h"

#include <QListWidgetItem>
#include <QRandomGenerator>
#include <QMessageBox>

#include "navigation.h"
#include "navdaoexception.h"

Problemas::Problemas(QWidget *parent)
    : QWidget(parent),
    ui(new Ui::Problemas)
{
    ui->setupUi(this);

    showHome();
    loadProblems();   // carga m_problems y (si estás en lista) rellena
}

Problemas::~Problemas()
{
    delete ui;
}

Problem Problemas::problemAt(int index) const
{
    return m_problems.value(index); // copia (si index inválido devuelve Problem() vacío)
}

void Problemas::showHome()
{
    ui->stack->setCurrentWidget(ui->pageHome);
}

void Problemas::showList()
{
    ui->stack->setCurrentWidget(ui->pageList);
}

void Problemas::loadProblems()
{
    try {
        // si prefieres forzar recarga desde BD: Navigation::instance().reload();
        const auto &probsRef = Navigation::instance().problems(); // :contentReference[oaicite:3]{index=3}
        m_problems = probsRef; // copia local para tenerlo estable
        fillList();
    } catch (const NavDAOException &ex) {
        QMessageBox::critical(this, tr("Error BD"), ex.what());
    }
}

void Problemas::fillList()
{
    if (!ui->lwProblems) return;

    ui->lwProblems->clear();

    for (int i = 0; i < m_problems.size(); ++i) {
        const QString t = m_problems[i].text(); // :contentReference[oaicite:4]{index=4}
        QString preview = t;
        preview.replace('\n', ' ');
        if (preview.size() > 80) preview = preview.left(80) + "...";

        auto *item = new QListWidgetItem(QString("Problema %1 — %2").arg(i + 1).arg(preview));
        item->setData(Qt::UserRole, i); // guardo índice real
        ui->lwProblems->addItem(item);
    }
}

void Problemas::on_btnList_clicked()
{
    showList();
}

void Problemas::on_btnBack_clicked()
{
    showHome();
}

void Problemas::on_btnRandom_clicked()
{
    if (m_problems.isEmpty()) {
        QMessageBox::warning(this, tr("Problemas"), tr("No hay problemas cargados."));
        return;
    }

    const int idx = QRandomGenerator::global()->bounded(m_problems.size());
    emit requestSolveProblem(idx); // escenario: problema aleatorio :contentReference[oaicite:5]{index=5}
}

void Problemas::on_lwProblems_itemActivated(QListWidgetItem *item)
{
    if (!item) return;
    const int idx = item->data(Qt::UserRole).toInt();
    emit requestSolveProblem(idx); // escenario: lista completa y escoger uno :contentReference[oaicite:6]{index=6}
}
