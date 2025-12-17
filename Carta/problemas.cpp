#include "problemas.h"
#include "ui_problemas.h"

Problemas::Problemas(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Problemas)
{
    ui->setupUi(this);
}

Problemas::~Problemas()
{
    delete ui;
}
