#ifndef REGISTROWINDOW_H
#define REGISTROWINDOW_H

#include <QDialog>
#include <QImage>

namespace Ui {
class RegistroWindow;
}

class RegistroWindow : public QDialog
{
    Q_OBJECT

public:
    explicit RegistroWindow(QWidget *parent = nullptr);
    ~RegistroWindow();
    
    QString registeredNick() const { return m_registeredNick; }

signals:
    void registered(const QString &nick);
    void requestLogin();

private slots:
    void on_btnRegistrar_clicked();
    void on_btnCancelar_clicked();
    void on_btnLogin_clicked();
    void on_btnSelectAvatar_clicked();

private:
    Ui::RegistroWindow *ui;
    QString m_registeredNick;
    QImage m_avatar;
    
    bool validateFields();
    QString validateNickname(const QString &nick);
    QString validateEmail(const QString &email);
    QString validatePassword(const QString &password);
};

#endif // REGISTROWINDOW_H
