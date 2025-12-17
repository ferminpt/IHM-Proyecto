#include "mainwindow.h"
#include "ui_mainwindow.h"

// navlib
#include "navigation.h"
#include "navdaoexception.h"

#include <QAction>
#include <QCloseEvent>
#include <QDateTime>
#include <QGraphicsPixmapItem>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPen>
#include <QStatusBar>
#include <QToolBar>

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
    // ui->tbNav->setIconSize(QSize(40,40)); // opcional si quieres forzar tamaño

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
        statusBar()->showMessage("No autenticado: puedes ver la carta, pero no editar.", 2500);
    } else {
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
    // Aquí abriremos tu login.ui / registrowindow.ui.
    // Como no tengo todavía la “API” exacta de tus clases Login/Registro,
    // dejo un hook general: cuando login sea OK, llama a onAuthenticated(nick).

    QMessageBox::information(
        this,
        "Login",
        "Hook listo.\n\n"
        "Cuando tengas tu ventana login.ui, al autenticar correctamente llama:\n"
        "MainWindow::onAuthenticated(nick)\n"
        "o emite una señal authenticated(QString)."
        );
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
