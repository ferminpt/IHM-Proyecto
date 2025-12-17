#include "historial.h"
#include "ui_historial.h"

historial::historial(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::historial)
{
    ui->setupUi(this);
}

historial::~historial()
{
    delete ui;
}
