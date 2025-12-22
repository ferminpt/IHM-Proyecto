#ifndef HISTORIAL_H
#define HISTORIAL_H

#include <QWidget>
#include <QVector>
#include "navtypes.h"

namespace Ui {
class historial;
}

class Historial : public QWidget
{
    Q_OBJECT

public:
    explicit Historial(QWidget *parent = nullptr);
    ~Historial();
    
    void loadHistory(const QString &nickName);

private slots:
    void on_btnRefresh_clicked();

private:
    Ui::historial *ui;
    QString m_currentNick;
    QVector<Session> m_allSessions;
    
    void updateDisplay();
    void calculateStats();
};

#endif // HISTORIAL_H
