#ifndef HISTORIAL_H
#define HISTORIAL_H

#include <QDialog>

namespace Ui {
class historial;
}

class historial : public QDialog
{
    Q_OBJECT

public:
    explicit historial(QWidget *parent = nullptr);
    ~historial();

private:
    Ui::historial *ui;
};

#endif // HISTORIAL_H
