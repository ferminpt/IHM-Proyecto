#include "login.h"
#include "ui_login.h"

#include "navigation.h"
#include "navdaoexception.h"

#include <QMessageBox>

login::login(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::login)
{
    ui->setupUi(this);
    setWindowTitle(tr("Iniciar Sesión"));
    
    // Foco inicial en usuario
    ui->lineEditUsuario->setFocus();
}

login::~login()
{
    delete ui;
}

void login::on_btnLogin_clicked()
{
    QString nick = ui->lineEditUsuario->text().trimmed();
    QString pass = ui->lineEditPassword->text();
    
    if (nick.isEmpty()) {
        QMessageBox::warning(this, tr("Error"), tr("Introduce tu nombre de usuario."));
        ui->lineEditUsuario->setFocus();
        return;
    }
    
    if (pass.isEmpty()) {
        QMessageBox::warning(this, tr("Error"), tr("Introduce tu contraseña."));
        ui->lineEditPassword->setFocus();
        return;
    }
    
    try {
        User *user = Navigation::instance().authenticate(nick, pass);
        
        if (user) {
            m_authenticatedNick = nick;
            emit authenticated(nick);
            accept();
        } else {
            QMessageBox::warning(this, tr("Error de autenticación"),
                tr("Usuario o contraseña incorrectos."));
            ui->lineEditPassword->clear();
            ui->lineEditPassword->setFocus();
        }
        
    } catch (const NavDAOException &ex) {
        QMessageBox::critical(this, tr("Error de base de datos"), ex.what());
    }
}

void login::on_btnCancelar_clicked()
{
    reject();
}

void login::on_btnRegistro_clicked()
{
    emit requestRegister();
    reject(); // Cerrar login para abrir registro
}
