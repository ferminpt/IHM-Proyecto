#ifndef REGISTROWINDOW_H
#define REGISTROWINDOW_H

#include <QDialog>

namespace Ui {
class RegistroWindow;
}

class RegistroWindow : public QDialog
{
    Q_OBJECT

public:
    explicit RegistroWindow(QWidget *parent = nullptr);
    ~RegistroWindow();

private:
    Ui::RegistroWindow *ui;
};

#endif // REGISTROWINDOW_H
