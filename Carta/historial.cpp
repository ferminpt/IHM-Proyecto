#include "historial.h"
#include "ui_historial.h"

#include "navigation.h"
#include "navdaoexception.h"

#include <QMessageBox>
#include <QTableWidgetItem>
#include <QHeaderView>

Historial::Historial(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::historial)
{
    ui->setupUi(this);
    
    // Configurar fecha por defecto (30 días atrás)
    ui->dateEditFrom->setDate(QDate::currentDate().addDays(-30));
    
    // Configurar tabla
    ui->tableHistory->horizontalHeader()->setStretchLastSection(false);
    ui->tableHistory->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    ui->tableHistory->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    ui->tableHistory->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
}

Historial::~Historial()
{
    delete ui;
}

void Historial::loadHistory(const QString &nickName)
{
    m_currentNick = nickName;
    
    if (nickName.isEmpty()) {
        ui->tableHistory->setRowCount(0);
        ui->lblTotalSessions->setText("0");
        ui->lblTotalHits->setText("0");
        ui->lblTotalFaults->setText("0");
        ui->lblSuccessRate->setText("0%");
        return;
    }
    
    try {
        m_allSessions = Navigation::instance().dao().loadSessionsFor(nickName);
        updateDisplay();
    } catch (const NavDAOException &ex) {
        QMessageBox::critical(this, tr("Error BD"), ex.what());
    }
}

void Historial::on_btnRefresh_clicked()
{
    updateDisplay();
}

void Historial::updateDisplay()
{
    if (m_currentNick.isEmpty()) return;
    
    QDate filterDate = ui->dateEditFrom->date();
    
    // Filtrar sesiones por fecha
    QVector<Session> filteredSessions;
    for (const Session &s : m_allSessions) {
        if (s.timeStamp().date() >= filterDate) {
            filteredSessions.append(s);
        }
    }
    
    // Actualizar tabla
    ui->tableHistory->setSortingEnabled(false);
    ui->tableHistory->setRowCount(filteredSessions.size());
    
    for (int i = 0; i < filteredSessions.size(); ++i) {
        const Session &s = filteredSessions[i];
        
        // Fecha/Hora
        QTableWidgetItem *dateItem = new QTableWidgetItem(
            s.timeStamp().toString("dd/MM/yyyy hh:mm")
        );
        dateItem->setTextAlignment(Qt::AlignCenter);
        ui->tableHistory->setItem(i, 0, dateItem);
        
        // Aciertos
        QTableWidgetItem *hitsItem = new QTableWidgetItem(QString::number(s.hits()));
        hitsItem->setTextAlignment(Qt::AlignCenter);
        hitsItem->setForeground(QBrush(Qt::darkGreen));
        ui->tableHistory->setItem(i, 1, hitsItem);
        
        // Fallos
        QTableWidgetItem *faultsItem = new QTableWidgetItem(QString::number(s.faults()));
        faultsItem->setTextAlignment(Qt::AlignCenter);
        faultsItem->setForeground(QBrush(Qt::darkRed));
        ui->tableHistory->setItem(i, 2, faultsItem);
    }
    
    ui->tableHistory->setSortingEnabled(true);
    ui->tableHistory->sortItems(0, Qt::DescendingOrder); // Más recientes primero
    
    // Calcular estadísticas
    calculateStats();
}

void Historial::calculateStats()
{
    QDate filterDate = ui->dateEditFrom->date();
    
    int totalSessions = 0;
    int totalHits = 0;
    int totalFaults = 0;
    
    for (const Session &s : m_allSessions) {
        if (s.timeStamp().date() >= filterDate) {
            totalSessions++;
            totalHits += s.hits();
            totalFaults += s.faults();
        }
    }
    
    ui->lblTotalSessions->setText(QString::number(totalSessions));
    ui->lblTotalHits->setText(QString::number(totalHits));
    ui->lblTotalFaults->setText(QString::number(totalFaults));
    
    // Calcular tasa de acierto
    int totalProblems = totalHits + totalFaults;
    if (totalProblems > 0) {
        double successRate = (totalHits * 100.0) / totalProblems;
        ui->lblSuccessRate->setText(QString::number(successRate, 'f', 1) + "%");
    } else {
        ui->lblSuccessRate->setText("0%");
    }
}
