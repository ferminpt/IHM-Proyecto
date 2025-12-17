#include "registrowindow.h"
#include "ui_registrowindow.h"

RegistroWindow::RegistroWindow(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::RegistroWindow)
{
    ui->setupUi(this);
}

RegistroWindow::~RegistroWindow()
{
    delete ui;
}
