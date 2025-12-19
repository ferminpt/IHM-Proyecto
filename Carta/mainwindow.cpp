#include "mainwindow.h"
#include "ui_mainwindow.h"

// navlib
#include "navigation.h"
#include "navdaoexception.h"

// Login / Registro / Perfil
#include "login.h"
#include "registrowindow.h"
#include "perfilwindow.h"

#include <QAction>
#include <QCloseEvent>
#include <QDateTime>
#include <QGraphicsPixmapItem>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QStatusBar>
#include <QToolBar>
#include <QWidget>

// ResolverProblema (si existe en tu proyecto)
#if __has_include("resolverproblema.h")
#include "resolverproblema.h"
#define HAS_RESOLVERPROBLEMA 1
#else
#define HAS_RESOLVERPROBLEMA 0
#endif

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow),
    scene(new QGraphicsScene(this))
{
    ui->setupUi(this);
    setWindowTitle("Carta Náutica");

    // ---------- Toolbars: fijas ----------
    ui->tbTools->setMovable(false);
    ui->tbTools->setFloatable(false);

    ui->tbNav->setMovable(false);
    ui->tbNav->setFloatable(false);
    ui->tbNav->setToolButtonStyle(Qt::ToolButtonIconOnly);
    
    // Insertar espaciador antes del botón logout para que quede abajo
    QWidget *spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    ui->tbNav->insertWidget(ui->actionLogout, spacer);

    // ---------- Map view desde .ui ----------
    view = ui->gvMap;
    view->setScene(scene);
    view->setDragMode(QGraphicsView::ScrollHandDrag); // pan siempre (opción A)
    view->viewport()->installEventFilter(this);

    // ---------- Cargar carta ----------
    QPixmap pm(":/resources/carta_nautica.jpg");
    auto *pixItem = scene->addPixmap(pm);
    pixItem->setZValue(0);

    // Zoom inicial (ajusta a tu gusto)
    view->scale(0.20, 0.20);
    m_scaleFactor = view->transform().m11();

    // ---------- Acciones en tbTools (las creamos por código) ----------
    QAction *actZoomIn  = ui->tbTools->addAction("+");
    QAction *actZoomOut = ui->tbTools->addAction("-");
    connect(actZoomIn,  &QAction::triggered, this, &MainWindow::zoomIn);
    connect(actZoomOut, &QAction::triggered, this, &MainWindow::zoomOut);

    m_actDrawLine = ui->tbTools->addAction(tr("Línea"));
    m_actDrawLine->setCheckable(true);
    connect(m_actDrawLine, &QAction::toggled, this, &MainWindow::setDrawLineMode);

    // ---------- Tool: transportador ----------
    m_protractor = new Tool(":/resources/icons/transportador.svg");
    scene->addItem(m_protractor);
    m_protractor->setToolSize(QSizeF(580, 380));
    m_protractor->setZValue(1000);
    m_protractor->setPos(20, 20);

    // ---------- Docks: ocultos al inicio ----------
    ui->dockProblems->hide();
    ui->dockStats->hide();

    // ---------- Conexión Problemas -> abrir resolver ----------
    // (si tu clase Problemas emite requestSolveProblem(int))
    if (ui->dockWidgetContents) {
        // Conexión “segura” aunque no tengas include aquí (por nombre de señal)
        bool ok = connect(ui->dockWidgetContents, SIGNAL(requestSolveProblem(int)),
                          this, SLOT(openSolveProblemDialog(int)));
        if (!ok) {
            // si no existe esa señal, no pasa nada; lo ajustamos cuando me confirmes el nombre
        }
    }

    // ---------- Estado inicial: sin login ----------
    setLoggedIn(nullptr);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ====================== Zoom ======================
void MainWindow::zoomIn()  { applyZoom(1.15); }
void MainWindow::zoomOut() { applyZoom(1.0 / 1.15); }

void MainWindow::applyZoom(double factor)
{
    double newScale = m_scaleFactor * factor;
    if (newScale < 0.01) factor = 0.01 / m_scaleFactor;
    else if (newScale > 1.00) factor = 1.00 / m_scaleFactor;

    view->scale(factor, factor);
    m_scaleFactor = view->transform().m11();
}

// ====================== Enable/Disable tools ======================
void MainWindow::setToolsEnabled(bool en)
{
    // edición sí/no (zoom y pan siempre)
    if (m_actDrawLine) {
        m_actDrawLine->setEnabled(en);
        if (!en) m_actDrawLine->setChecked(false);
    }
    m_drawLineMode = false;
    view->setCursor(Qt::ArrowCursor);

    if (m_protractor) {
        m_protractor->setVisible(en);
        m_protractor->setEnabled(en);
    }

    m_currentLineItem = nullptr;
}

void MainWindow::setLoggedIn(User *u)
{
    m_currentUser = u;
    m_loggedIn = (u != nullptr);

    setToolsEnabled(m_loggedIn);

    // Cuando no hay sesión, cerramos docks (para no “usar” cosas)
    if (!m_loggedIn) {
        ui->dockProblems->hide();
        ui->dockStats->hide();
        m_hits = 0;
        m_faults = 0;
        
        // Restaurar icono por defecto
        ui->actionAvatar->setIcon(QIcon(":/resources/icons/user.svg"));
        ui->actionAvatar->setToolTip(tr("Iniciar sesión o registrarse"));
        
        statusBar()->showMessage("No autenticado: puedes ver la carta, pero no editar.", 2500);
    } else {
        // Actualizar icono con avatar del usuario si tiene uno
        updateAvatarIcon();
        ui->actionAvatar->setToolTip(tr("Perfil de %1").arg(u->nickName()));
        
        statusBar()->showMessage(QString("Sesión iniciada: %1").arg(u->nickName()), 2500);
    }
}

// ====================== Guardado de sesión ======================
void MainWindow::saveSessionIfNeeded()
{
    if (!m_loggedIn || !m_currentUser) return;

    try {
        Session s(QDateTime::currentDateTime(), m_hits, m_faults);
        Navigation::instance().addSession(m_currentUser->nickName(), s);
    } catch (const NavDAOException &ex) {
        QMessageBox::critical(this, "Error BD", ex.what());
    }
}

// ====================== Avatar dinámico ======================
void MainWindow::updateAvatarIcon()
{
    if (!m_currentUser) return;
    
    const QImage &avatar = m_currentUser->avatar();
    
    if (avatar.isNull()) {
        // Sin avatar personalizado, usar el icono por defecto
        ui->actionAvatar->setIcon(QIcon(":/resources/icons/user.svg"));
        return;
    }
    
    // Crear icono circular a partir del avatar del usuario
    const int size = 48;
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Crear máscara circular
    QPainterPath path;
    path.addEllipse(0, 0, size, size);
    painter.setClipPath(path);
    
    // Escalar y dibujar el avatar
    QImage scaled = avatar.scaled(size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    
    // Centrar la imagen si es más grande
    int x = (size - scaled.width()) / 2;
    int y = (size - scaled.height()) / 2;
    painter.drawImage(x, y, scaled);
    
    painter.end();
    
    ui->actionAvatar->setIcon(QIcon(pixmap));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Si se cierra la app con sesión abierta, guardamos
    saveSessionIfNeeded();
    QMainWindow::closeEvent(event);
}

// ====================== Tool: línea ======================
void MainWindow::setDrawLineMode(bool enabled)
{
    if (enabled && !m_loggedIn) {
        if (m_actDrawLine) m_actDrawLine->setChecked(false);
        statusBar()->showMessage("Inicia sesión para usar herramientas.", 2500);
        return;
    }

    m_drawLineMode = enabled;
    view->setCursor(enabled ? Qt::CrossCursor : Qt::ArrowCursor);
}

// ====================== Event filter ======================
bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    // Opción A: sin login NO editas, pero zoom/pan sí
    if (!m_loggedIn) {
        return QMainWindow::eventFilter(obj, event);
    }

    // Dibujo de línea (solo con login)
    if (obj == view->viewport() && m_drawLineMode) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *e = static_cast<QMouseEvent*>(event);
            if (e->button() == Qt::RightButton) {
                m_lineStart = view->mapToScene(e->pos());
                m_currentLineItem = scene->addLine(QLineF(m_lineStart, m_lineStart),
                                                   QPen(Qt::red, 8));
                m_currentLineItem->setZValue(10);
                return true;
            }
        } else if (event->type() == QEvent::MouseMove) {
            auto *e = static_cast<QMouseEvent*>(event);
            if ((e->buttons() & Qt::RightButton) && m_currentLineItem) {
                m_currentLineItem->setLine(QLineF(m_lineStart, view->mapToScene(e->pos())));
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            auto *e = static_cast<QMouseEvent*>(event);
            if (e->button() == Qt::RightButton) {
                m_currentLineItem = nullptr;
                return true;
            }
        }
    }

    return QMainWindow::eventFilter(obj, event);
}

// ====================== tbNav actions ======================
void MainWindow::toggleDockProblems()
{
    const bool next = !ui->dockProblems->isVisible();
    ui->dockProblems->setVisible(next);
    if (next) ui->dockStats->hide();
}

void MainWindow::toggleDockStats()
{
    const bool next = !ui->dockStats->isVisible();
    ui->dockStats->setVisible(next);
    if (next) ui->dockProblems->hide();
}

void MainWindow::on_actionProblems_triggered()
{
    if (!m_loggedIn) {
        statusBar()->showMessage("Inicia sesión para acceder a Problemas.", 2500);
        return;
    }
    toggleDockProblems();
}

void MainWindow::on_actionStats_triggered()
{
    if (!m_loggedIn) {
        statusBar()->showMessage("Inicia sesión para ver el Historial.", 2500);
        return;
    }
    toggleDockStats();
}

void MainWindow::on_actionLogout_triggered()
{
    if (!m_loggedIn) return;

    saveSessionIfNeeded();
    setLoggedIn(nullptr);
}

void MainWindow::on_actionAvatar_triggered()
{
    if (m_loggedIn) {
        // Usuario ya autenticado -> abrir perfil
        openProfileDialog();
    } else {
        // No autenticado -> abrir login
        login *loginDlg = new login(this);
        
        // Conectar señal de autenticación exitosa
        connect(loginDlg, &login::authenticated, this, &MainWindow::onAuthenticated);
        
        // Conectar señal de solicitud de registro
        connect(loginDlg, &login::requestRegister, this, [this, loginDlg]() {
            loginDlg->close();
            loginDlg->deleteLater();
            
            RegistroWindow *regDlg = new RegistroWindow(this);
            
            // Conectar señal de registro exitoso
            connect(regDlg, &RegistroWindow::registered, this, [this](const QString &nick) {
                onAuthenticated(nick);
            });
            
            // Conectar señal de volver a login
            connect(regDlg, &RegistroWindow::requestLogin, this, [this, regDlg]() {
                regDlg->close();
                regDlg->deleteLater();
                on_actionAvatar_triggered(); // Volver a abrir login
            });
            
            regDlg->exec();
        });
        
        loginDlg->exec();
    }
}

void MainWindow::openProfileDialog()
{
    if (!m_loggedIn || !m_currentUser) return;
    
    PerfilWindow *perfilDlg = new PerfilWindow(m_currentUser, this);
    
    connect(perfilDlg, &PerfilWindow::profileUpdated, this, &MainWindow::onProfileUpdated);
    connect(perfilDlg, &PerfilWindow::accountDeleted, this, &MainWindow::onAccountDeleted);
    
    perfilDlg->exec();
}

void MainWindow::onProfileUpdated()
{
    if (m_currentUser) {
        // Actualizar avatar por si lo cambió
        updateAvatarIcon();
        statusBar()->showMessage(QString("Perfil de %1 actualizado.").arg(m_currentUser->nickName()), 2500);
    }
}

void MainWindow::onAccountDeleted()
{
    // Cuenta eliminada -> cerrar sesión sin guardar (ya no existe)
    m_currentUser = nullptr;
    m_loggedIn = false;
    m_hits = 0;
    m_faults = 0;
    
    // Restaurar icono por defecto
    ui->actionAvatar->setIcon(QIcon(":/resources/icons/user.svg"));
    ui->actionAvatar->setToolTip(tr("Iniciar sesión o registrarse"));
    
    setToolsEnabled(false);
    ui->dockProblems->hide();
    ui->dockStats->hide();
    
    statusBar()->showMessage("Cuenta eliminada. Sesión cerrada.", 2500);
}

// Este slot lo llamará tu ventana de login cuando autentique OK
void MainWindow::onAuthenticated(const QString &nick)
{
    try {
        User *u = Navigation::instance().findUser(nick);
        if (!u) {
            statusBar()->showMessage("Usuario no encontrado tras login.", 2500);
            return;
        }
        setLoggedIn(u);
    } catch (const NavDAOException &ex) {
        QMessageBox::critical(this, "Error BD", ex.what());
    }
}

// ====================== Abrir ResolverProblema ======================
void MainWindow::openSolveProblemDialog(int idx)
{
    if (!m_loggedIn) {
        statusBar()->showMessage("Inicia sesión para resolver problemas.", 2500);
        return;
    }

#if HAS_RESOLVERPROBLEMA
    try {
        const auto &probs = Navigation::instance().problems();
        if (idx < 0 || idx >= probs.size()) return;

        auto *dlg = new ResolverProblema(probs[idx], this);
        connect(dlg, &ResolverProblema::answered, this, [this](bool ok) {
            if (ok) m_hits++;
            else    m_faults++;
        });
        dlg->show(); // no modal -> puedes seguir usando la carta
    } catch (const NavDAOException &ex) {
        QMessageBox::critical(this, "Error BD", ex.what());
    }
#else
    QMessageBox::information(this, "ResolverProblema",
                             "No se encontró resolverproblema.h/.cpp en el proyecto.\n"
                             "Añádelos y recompila.");
#endif
}
