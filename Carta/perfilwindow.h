#ifndef PERFILWINDOW_H
#define PERFILWINDOW_H

#include <QDialog>
#include <QImage>
#include "navtypes.h"

namespace Ui {
class PerfilWindow;
}

class PerfilWindow : public QDialog
{
    Q_OBJECT

public:
    explicit PerfilWindow(User *user, QWidget *parent = nullptr);
    ~PerfilWindow();

signals:
    void profileUpdated();
    void accountDeleted();

private slots:
    void on_btnSelectAvatar_clicked();
    void on_btnSave_clicked();
    void on_btnDelete_clicked();
    void on_btnCancel_clicked();

private:
    Ui::PerfilWindow *ui;
    User *m_user;
    QImage m_newAvatar;
    bool m_avatarChanged = false;

    void loadUserData();
    bool validateFields();
    QString validateEmail(const QString &email);
    QString validatePassword(const QString &password);
};

#endif // PERFILWINDOW_H
