#ifndef PROBLEMAS_H
#define PROBLEMAS_H

#include <QDialog>

namespace Ui {
class Problemas;
}

class Problemas : public QDialog
{
    Q_OBJECT

public:
    explicit Problemas(QWidget *parent = nullptr);
    ~Problemas();

private:
    Ui::Problemas *ui;
};

#endif // PROBLEMAS_H
