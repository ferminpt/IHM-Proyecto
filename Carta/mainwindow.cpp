#include "mainwindow.h"
#include "ui_mainwindow.h"

// Includes de la librería
#include "navigation.h"
#include "navdaoexception.h"
#include "navtypes.h"

#include <QMessageBox>
#include <QDate>
#include <QDateTime>
#include <QGraphicsPixmapItem>
#include <QAction>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QPen>
#include <QApplication>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , scene(new QGraphicsScene(this))
    , view(new QGraphicsView(this))
{
    ui->setupUi(this);

    setWindowTitle("Carta Náutica");
    view->setScene(scene);
    setCentralWidget(view);

    // --- CARGA DE RECURSOS ---
    QPixmap pm(":/resources/carta_nautica.jpg");
    // Verificación de seguridad por si la imagen falla
    if (pm.isNull()) {
        qDebug() << "ERROR: No se pudo cargar carta_nautica.jpg desde resources";
    }

    QGraphicsPixmapItem *item = scene->addPixmap(pm);
    item->setZValue(0);

    // Ajustes de vista
    view->scale(0.20, 0.20);
    m_scaleFactor = 0.20;
    view->setDragMode(QGraphicsView::ScrollHandDrag);
    view->viewport()->installEventFilter(this);

    // --- TOOLBAR ---
    QAction *actZoomIn = ui->toolBar->addAction("+");
    QAction *actZoomOut = ui->toolBar->addAction("-");
    connect(actZoomIn, &QAction::triggered, this, &MainWindow::zoomIn);
    connect(actZoomOut, &QAction::triggered, this, &MainWindow::zoomOut);

    m_actDrawLine = ui->toolBar->addAction(tr("Línea"));
    m_actDrawLine->setCheckable(true);
    connect(m_actDrawLine, &QAction::toggled, this, &MainWindow::setDrawLineMode);

    // --- HERRAMIENTAS (Regla/Transportador) ---
    m_protractor = new Tool(":/resources/icons/transportador.svg");
    scene->addItem(m_protractor);
    m_protractor->setToolSize(QSizeF(580, 380));
    m_protractor->setZValue(1000);
    m_protractor->setPos(20, 20);

    // Inicializar visualización de BD (si hay datos)
    // refreshView();
}

// --- Métodos de Zoom y Herramientas (Sin cambios) ---
void MainWindow::zoomIn() { applyZoom(1.15); }
void MainWindow::zoomOut() { applyZoom(1.0 / 1.15); }
void MainWindow::applyZoom(double factor) {
    double newScale = m_scaleFactor * factor;
    if (newScale < 0.01) factor = 0.01 / m_scaleFactor;
    else if (newScale > 1) factor = 1 / m_scaleFactor;
    view->scale(factor, factor);
    m_scaleFactor = view->transform().m11();
}
void MainWindow::setDrawLineMode(bool enabled) {
    m_drawLineMode = enabled;
    view->setCursor(enabled ? Qt::CrossCursor : Qt::ArrowCursor);
}
bool MainWindow::eventFilter(QObject *obj, QEvent *event) {
    if (obj == view->viewport() && m_drawLineMode) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *e = static_cast<QMouseEvent*>(event);
            if (e->button() == Qt::RightButton) {
                m_lineStart = view->mapToScene(e->pos());
                m_currentLineItem = scene->addLine(QLineF(m_lineStart, m_lineStart), QPen(Qt::red, 8));
                m_currentLineItem->setZValue(10);
                return true;
            }
        } else if (event->type() == QEvent::MouseMove) {
            auto *e = static_cast<QMouseEvent*>(event);
            if (e->buttons() & Qt::RightButton && m_currentLineItem) {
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

MainWindow::~MainWindow()
{
    delete ui;
}

// ==========================================
// LÓGICA DE BASE DE DATOS (CORREGIDA)
// ==========================================

void MainWindow::refreshView()
{
    // Verificamos que el widget textEdit exista en el UI
    if (!ui->textEdit) return;

    ui->textEdit->clear();

    try {
        Navigation &nav = Navigation::instance();

        ui->textEdit->append("<b>--- USUARIOS REGISTRADOS ---</b>");

        const auto &users = nav.users();

        for (auto it = users.constBegin(); it != users.constEnd(); ++it) {
            const User &u = it.value();

            // CORREGIDO: Usamos los métodos getter correctos según navtypes.h
            // nickName(), email(), birthdate() devuelven tipos de Qt, no std::string
            QString linea = QString("User: %1 | Email: %2 | Nacimiento: %3 | Sesiones: %4")
                                .arg(u.nickName())
                                .arg(u.email())
                                .arg(u.birthdate().toString("dd/MM/yyyy"))
                                .arg(u.sessions().size());

            ui->textEdit->append(linea);
        }

        ui->textEdit->append("\n<b>--- PROBLEMAS DISPONIBLES ---</b>");
        const auto &problems = nav.problems();
        for (const Problem &p : problems) {
            ui->textEdit->append(" - " + p.text());
        }

    } catch (const NavDAOException &ex) {
        QMessageBox::critical(this, tr("Error BD"), ex.what());
    }
}

void MainWindow::on_reloadButton_clicked()
{
    refreshView();
}

void MainWindow::on_addDummyUserButton_clicked()
{
    try {
        Navigation &nav = Navigation::instance();

        QString userToSearch = "alumno";

        // CORREGIDO: findUser devuelve un puntero (User*) o nullptr
        if (nav.findUser(userToSearch) == nullptr) {

            // CORREGIDO: Constructor de User según navtypes.h
            // User(nick, email, pass, avatar, fecha)
            User u("alumno",
                   "alumno@example.com",
                   "1234",
                   QImage(), // Avatar vacío
                   QDate(2000, 1, 1));

            nav.addUser(u);
            ui->textEdit->append("<i>Usuario 'alumno' creado.</i>");
        } else {
            ui->textEdit->append("<i>El usuario 'alumno' ya existía.</i>");
        }

        // CORREGIDO: Creación de Sesión
        // La clase Session en navtypes.h NO tiene setters.
        // Hay que pasar los datos en el constructor: Session(Date, Hits, Faults)
        Session s(QDateTime::currentDateTime(), 10, 2);

        nav.addSession("alumno", s);

        ui->textEdit->append("<i>Sesión añadida a 'alumno'.</i>");

        refreshView();

    } catch (const NavDAOException &ex) {
        QMessageBox::critical(this, tr("Error BD"),
                              tr("Error al escribir datos: %1").arg(ex.what()));
    }
}
