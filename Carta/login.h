#ifndef LOGIN_H
#define LOGIN_H

#include <QDialog>

namespace Ui {
class login;
}

class login : public QDialog
{
    Q_OBJECT

public:
    explicit login(QWidget *parent = nullptr);
    ~login();
    
    QString authenticatedNick() const { return m_authenticatedNick; }

signals:
    void authenticated(const QString &nick);
    void requestRegister();

private slots:
    void on_btnLogin_clicked();
    void on_btnCancelar_clicked();
    void on_btnRegistro_clicked();

private:
    Ui::login *ui;
    QString m_authenticatedNick;
};

#endif // LOGIN_H
