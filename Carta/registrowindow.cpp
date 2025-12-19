#include "registrowindow.h"
#include "ui_registrowindow.h"

#include "navigation.h"
#include "navdaoexception.h"

#include <QFileDialog>
#include <QMessageBox>
#include <QRegularExpression>

RegistroWindow::RegistroWindow(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::RegistroWindow)
{
    ui->setupUi(this);
    setWindowTitle(tr("Registro de Usuario"));
    
    // Configurar fecha máxima (debe tener al menos 16 años)
    ui->dateEditNacimiento->setMaximumDate(QDate::currentDate().addYears(-16));
    ui->dateEditNacimiento->setDate(QDate::currentDate().addYears(-18));
    
    // Foco inicial
    ui->lineEditEmail->setFocus();
}

RegistroWindow::~RegistroWindow()
{
    delete ui;
}

void RegistroWindow::on_btnSelectAvatar_clicked()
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
    
    m_avatar = img.scaled(128, 128, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    
    // Mostrar preview
    QPixmap pix = QPixmap::fromImage(m_avatar).scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    ui->lblAvatarPreview->setPixmap(pix);
}

QString RegistroWindow::validateNickname(const QString &nick)
{
    if (nick.isEmpty()) {
        return tr("El nombre de usuario no puede estar vacío.");
    }
    
    if (nick.length() < 6 || nick.length() > 15) {
        return tr("El nombre de usuario debe tener entre 6 y 15 caracteres.");
    }
    
    // Solo letras, números y guión bajo
    QRegularExpression nickRegex("^[a-zA-Z0-9_]+$");
    if (!nickRegex.match(nick).hasMatch()) {
        return tr("El nombre de usuario solo puede contener letras, números y guión bajo.");
    }
    
    // Verificar que no exista
    if (Navigation::instance().findUser(nick) != nullptr) {
        return tr("Este nombre de usuario ya está registrado.");
    }
    
    return QString();
}

QString RegistroWindow::validateEmail(const QString &email)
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

QString RegistroWindow::validatePassword(const QString &password)
{
    if (password.isEmpty()) {
        return tr("La contraseña no puede estar vacía.");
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
    
    if (!hasUpper) {
        return tr("La contraseña debe contener al menos una letra mayúscula.");
    }
    if (!hasLower) {
        return tr("La contraseña debe contener al menos una letra minúscula.");
    }
    if (!hasDigit) {
        return tr("La contraseña debe contener al menos un número.");
    }
    if (!hasSpecial) {
        return tr("La contraseña debe contener al menos un carácter especial (!@#$%...).");
    }
    
    return QString();
}

bool RegistroWindow::validateFields()
{
    QString error;
    
    // Validar email
    error = validateEmail(ui->lineEditEmail->text().trimmed());
    if (!error.isEmpty()) {
        QMessageBox::warning(this, tr("Error de validación"), error);
        ui->lineEditEmail->setFocus();
        return false;
    }
    
    // Validar nickname
    error = validateNickname(ui->lineEditUsuario->text().trimmed());
    if (!error.isEmpty()) {
        QMessageBox::warning(this, tr("Error de validación"), error);
        ui->lineEditUsuario->setFocus();
        return false;
    }
    
    // Validar contraseña
    error = validatePassword(ui->lineEditPassword->text());
    if (!error.isEmpty()) {
        QMessageBox::warning(this, tr("Error de validación"), error);
        ui->lineEditPassword->setFocus();
        return false;
    }
    
    // Validar confirmación de contraseña
    if (ui->lineEditPassword->text() != ui->lineEditPasswordConfirm->text()) {
        QMessageBox::warning(this, tr("Error de validación"), 
            tr("Las contraseñas no coinciden."));
        ui->lineEditPasswordConfirm->setFocus();
        return false;
    }
    
    // Validar fecha de nacimiento
    QDate birthdate = ui->dateEditNacimiento->date();
    QDate minDate = QDate::currentDate().addYears(-16);
    if (birthdate > minDate) {
        QMessageBox::warning(this, tr("Error de validación"), 
            tr("Debes tener al menos 16 años para registrarte."));
        ui->dateEditNacimiento->setFocus();
        return false;
    }
    
    // Avatar es opcional, pero recomendado
    if (m_avatar.isNull()) {
        QMessageBox::StandardButton reply = QMessageBox::question(this,
            tr("Avatar no seleccionado"),
            tr("No has seleccionado un avatar. ¿Deseas continuar sin avatar?"),
            QMessageBox::Yes | QMessageBox::No);
        if (reply == QMessageBox::No) {
            return false;
        }
    }
    
    return true;
}

void RegistroWindow::on_btnRegistrar_clicked()
{
    if (!validateFields()) return;
    
    try {
        User newUser(
            ui->lineEditUsuario->text().trimmed(),
            ui->lineEditEmail->text().trimmed(),
            ui->lineEditPassword->text(),
            m_avatar,
            ui->dateEditNacimiento->date()
        );
        
        Navigation::instance().addUser(newUser);
        
        m_registeredNick = newUser.nickName();
        
        QMessageBox::information(this, tr("Registro exitoso"),
            tr("¡Bienvenido %1!\n\nTu cuenta ha sido creada correctamente. "
               "Ahora puedes iniciar sesión.").arg(m_registeredNick));
        
        emit registered(m_registeredNick);
        accept();
        
    } catch (const NavDAOException &ex) {
        QMessageBox::critical(this, tr("Error de registro"), ex.what());
    }
}

void RegistroWindow::on_btnCancelar_clicked()
{
    reject();
}

void RegistroWindow::on_btnLogin_clicked()
{
    emit requestLogin();
    reject(); // Cerrar registro para abrir login
}
