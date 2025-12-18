#include "problemas.h"
#include "ui_problemas.h"

#include <QListWidgetItem>
#include <QMessageBox>
#include <QRandomGenerator>

#include "navigation.h"
#include "navdaoexception.h"

Problemas::Problemas(QWidget *parent)
    : QWidget(parent),
    ui(new Ui::Form)
{
    ui->setupUi(this);

    // Conexiones (si no usas auto-connect por nombre)
    connect(ui->btnRandom, &QToolButton::clicked,
            this, &Problemas::on_btnRandom_clicked);

    connect(ui->lwProblems, &QListWidget::itemActivated,
            this, &Problemas::on_lwProblems_itemActivated);

    loadProblems();
}

Problemas::~Problemas()
{
    delete ui;
}

void Problemas::loadProblems()
{
    try {
        // Copia local de problemas
        m_problems = Navigation::instance().problems();
        fillList();
    } catch (const NavDAOException &ex) {
        QMessageBox::critical(this, tr("Error BD"), ex.what());
    }
}

void Problemas::fillList()
{
    ui->lwProblems->clear();

    for (int i = 0; i < m_problems.size(); ++i) {
        QString preview = m_problems[i].text();
        preview.replace('\n', ' ');
        if (preview.size() > 80) preview = preview.left(80) + "...";

        auto *item = new QListWidgetItem(
            tr("Ejercicio %1: %2").arg(i + 1).arg(preview)
            );

        item->setData(Qt::UserRole, i); // guardo índice real
        ui->lwProblems->addItem(item);
    }
}

void Problemas::on_btnRandom_clicked()
{
    if (m_problems.isEmpty()) {
        QMessageBox::warning(this, tr("Problemas"), tr("No hay problemas cargados."));
        return;
    }

    const int idx = QRandomGenerator::global()->bounded(m_problems.size());
    emit requestSolveProblem(idx);
}

void Problemas::on_lwProblems_itemActivated(QListWidgetItem *item)
{
    if (!item) return;
    const int idx = item->data(Qt::UserRole).toInt();
    emit requestSolveProblem(idx);
}
