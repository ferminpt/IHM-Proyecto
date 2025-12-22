#include "perfilwindow.h"
#include "ui_perfilwindow.h"

#include "navigation.h"
#include "navdaoexception.h"

#include <QFileDialog>
#include <QMessageBox>
#include <QRegularExpression>

PerfilWindow::PerfilWindow(User *user, QWidget *parent)
    : QDialog(parent),
      ui(new Ui::PerfilWindow),
      m_user(user)
{
    ui->setupUi(this);
    setWindowTitle("Mi Perfil");
    
    loadUserData();
}

PerfilWindow::~PerfilWindow()
{
    delete ui;
}

void PerfilWindow::loadUserData()
{
    if (!m_user) return;
    
    ui->lblNickname->setText(m_user->nickName());
    ui->lineEditEmail->setText(m_user->email());
    ui->lineEditPassword->clear();
    ui->lineEditPasswordConfirm->clear();
    ui->dateEditNacimiento->setDate(m_user->birthdate());
    
    // Mostrar avatar actual
    if (!m_user->avatar().isNull()) {
        QPixmap pix = QPixmap::fromImage(m_user->avatar()).scaled(80, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        ui->lblAvatar->setPixmap(pix);
    }
}

void PerfilWindow::on_btnSelectAvatar_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this,
        tr("Seleccionar Avatar"), "",
        tr("Imágenes (*.png *.jpg *.jpeg *.bmp)"));
    
    if (fileName.isEmpty()) return;
    
    QImage img(fileName);
    if (img.isNull()) {
        QMessageBox::warning(this, tr("Error"), tr("No se pudo cargar la imagen."));
        return;
    }
    
    m_newAvatar = img.scaled(128, 128, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_avatarChanged = true;
    
    QPixmap pix = QPixmap::fromImage(m_newAvatar).scaled(80, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    ui->lblAvatar->setPixmap(pix);
}

QString PerfilWindow::validateEmail(const QString &email)
{
    if (email.isEmpty()) {
        return tr("El email no puede estar vacío.");
    }
    
    QRegularExpression emailRegex(R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
    if (!emailRegex.match(email).hasMatch()) {
        return tr("El formato del email no es válido.");
    }
    
    return QString();
}

QString PerfilWindow::validatePassword(const QString &password)
{
    if (password.isEmpty()) {
        return QString(); // Contraseña vacía = no cambiar
    }
    
    if (password.length() < 8 || password.length() > 20) {
        return tr("La contraseña debe tener entre 8 y 20 caracteres.");
    }
    
    bool hasUpper = false, hasLower = false, hasDigit = false, hasSpecial = false;
    for (const QChar &c : password) {
        if (c.isUpper()) hasUpper = true;
        else if (c.isLower()) hasLower = true;
        else if (c.isDigit()) hasDigit = true;
        else hasSpecial = true;
    }
    
    if (!hasUpper || !hasLower || !hasDigit || !hasSpecial) {
        return tr("La contraseña debe contener mayúsculas, minúsculas, números y caracteres especiales.");
    }
    
    return QString();
}

bool PerfilWindow::validateFields()
{
    QString error;
    
    // Validar email
    error = validateEmail(ui->lineEditEmail->text().trimmed());
    if (!error.isEmpty()) {
        QMessageBox::warning(this, tr("Error de validación"), error);
        ui->lineEditEmail->setFocus();
        return false;
    }
    
    // Validar contraseña (solo si se quiere cambiar)
    QString pass = ui->lineEditPassword->text();
    if (!pass.isEmpty()) {
        error = validatePassword(pass);
        if (!error.isEmpty()) {
            QMessageBox::warning(this, tr("Error de validación"), error);
            ui->lineEditPassword->setFocus();
            return false;
        }
        
        if (pass != ui->lineEditPasswordConfirm->text()) {
            QMessageBox::warning(this, tr("Error de validación"), tr("Las contraseñas no coinciden."));
            ui->lineEditPasswordConfirm->setFocus();
            return false;
        }
    }
    
    // Validar fecha de nacimiento (mayor de 16 años)
    QDate birthdate = ui->dateEditNacimiento->date();
    QDate minDate = QDate::currentDate().addYears(-16);
    if (birthdate > minDate) {
        QMessageBox::warning(this, tr("Error de validación"), 
            tr("Debes tener al menos 16 años para usar la aplicación."));
        ui->dateEditNacimiento->setFocus();
        return false;
    }
    
    return true;
}

void PerfilWindow::on_btnSave_clicked()
{
    if (!validateFields()) return;
    
    try {
        // Actualizar datos del usuario
        m_user->setEmail(ui->lineEditEmail->text().trimmed());
        m_user->setBirthdate(ui->dateEditNacimiento->date());
        
        if (!ui->lineEditPassword->text().isEmpty()) {
            m_user->setPassword(ui->lineEditPassword->text());
        }
        
        if (m_avatarChanged) {
            m_user->setAvatar(m_newAvatar);
        }
        
        // Guardar en BD
        Navigation::instance().updateUser(*m_user);
        
        QMessageBox::information(this, tr("Perfil actualizado"), 
            tr("Los cambios se han guardado correctamente."));
        
        emit profileUpdated();
        accept();
        
    } catch (const NavDAOException &ex) {
        QMessageBox::critical(this, tr("Error"), ex.what());
    }
}

void PerfilWindow::on_btnDelete_clicked()
{
    QMessageBox::StandardButton reply = QMessageBox::question(this,
        tr("Confirmar eliminación"),
        tr("¿Estás seguro de que quieres eliminar tu cuenta?\n\n"
           "Esta acción no se puede deshacer y perderás todo tu historial."),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    
    if (reply != QMessageBox::Yes) return;
    
    // Segunda confirmación
    reply = QMessageBox::warning(this,
        tr("Última confirmación"),
        tr("ADVERTENCIA: Se eliminará permanentemente la cuenta '%1'.\n\n"
           "¿Confirmas la eliminación?").arg(m_user->nickName()),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    
    if (reply != QMessageBox::Yes) return;
    
    try {
        Navigation::instance().removeUser(m_user->nickName());
        
        QMessageBox::information(this, tr("Cuenta eliminada"), 
            tr("Tu cuenta ha sido eliminada correctamente."));
        
        emit accountDeleted();
        accept();
        
    } catch (const NavDAOException &ex) {
        QMessageBox::critical(this, tr("Error"), ex.what());
    }
}

void PerfilWindow::on_btnCancel_clicked()
{
    reject();
}
