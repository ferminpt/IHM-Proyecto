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
#include <QColorDialog>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QFontDialog>
#include <QFrame>
#include <QGraphicsEllipseItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsPathItem>
#include <QGraphicsPolygonItem>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QPolygonF>
#include <QPushButton>
#include <QScrollArea>
#include <QStatusBar>
#include <QTextBrowser>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>
#include <cmath>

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
    ui->tbTools->setIconSize(QSize(20, 20));
    ui->tbTools->setStyleSheet(R"(
        QToolBar {
            spacing: 4px;
            padding: 2px;
        }
        QToolBar::separator {
            background-color: #00bcd4;
            width: 2px;
            margin: 4px 6px;
        }
        QToolButton {
            padding: 4px;
            margin: 1px;
            border-radius: 4px;
        }
        QToolButton:hover {
            background-color: rgba(255, 255, 255, 0.1);
        }
        QToolButton:checked {
            background-color: rgba(0, 188, 212, 0.3);
            border: 1px solid #00bcd4;
        }
    )");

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
    // Botón de cursor (selección/navegación)
    m_actCursor = ui->tbTools->addAction(QIcon(":/resources/icons/cursor.svg"), "");
    m_actCursor->setToolTip(tr("Cursor normal (navegar)"));
    m_actCursor->setCheckable(true);
    m_actCursor->setChecked(true);
    connect(m_actCursor, &QAction::toggled, this, [this](bool on) {
        if (on) {
            deselectAllTools();
        }
    });
    
    ui->tbTools->addSeparator();
    
    QAction *actZoomIn  = ui->tbTools->addAction(QIcon(":/resources/icons/zoom_in.svg"), "");
    actZoomIn->setToolTip(tr("Acercar"));
    QAction *actZoomOut = ui->tbTools->addAction(QIcon(":/resources/icons/zoom_out.svg"), "");
    actZoomOut->setToolTip(tr("Alejar"));
    connect(actZoomIn,  &QAction::triggered, this, &MainWindow::zoomIn);
    connect(actZoomOut, &QAction::triggered, this, &MainWindow::zoomOut);
    
    ui->tbTools->addSeparator();
    
    // Undo / Redo
    m_actUndo = ui->tbTools->addAction(QIcon(":/resources/icons/undo.svg"), "");
    m_actUndo->setToolTip(tr("Deshacer (Ctrl+Z)"));
    m_actUndo->setShortcut(QKeySequence::Undo);
    m_actUndo->setEnabled(false);
    connect(m_actUndo, &QAction::triggered, this, &MainWindow::undo);
    
    m_actRedo = ui->tbTools->addAction(QIcon(":/resources/icons/redo.svg"), "");
    m_actRedo->setToolTip(tr("Rehacer (Ctrl+Y)"));
    m_actRedo->setShortcut(QKeySequence::Redo);
    m_actRedo->setEnabled(false);
    connect(m_actRedo, &QAction::triggered, this, &MainWindow::redo);
    
    ui->tbTools->addSeparator();

    // 3.1 Punto
    m_actPoint = ui->tbTools->addAction(QIcon(":/resources/icons/point.svg"), "");
    m_actPoint->setToolTip(tr("Marcar punto"));
    m_actPoint->setCheckable(true);
    connect(m_actPoint, &QAction::toggled, this, &MainWindow::setPointMode);
    
    // 3.2 Línea
    m_actDrawLine = ui->tbTools->addAction(QIcon(":/resources/icons/line.svg"), "");
    m_actDrawLine->setToolTip(tr("Trazar línea"));
    m_actDrawLine->setCheckable(true);
    connect(m_actDrawLine, &QAction::toggled, this, &MainWindow::setDrawLineMode);
    
    // 3.3 Arco (compás) - Unificado: muestra compás y dibuja arcos
    m_actArc = ui->tbTools->addAction(QIcon(":/resources/icons/compass_icon.svg"), "");
    m_actArc->setToolTip(tr("Compás (trazar arcos)"));
    m_actArc->setCheckable(true);
    connect(m_actArc, &QAction::toggled, this, &MainWindow::setArcMode);
    
    // Dibujo libre (lápiz)
    m_actPencil = ui->tbTools->addAction(QIcon(":/resources/icons/pencil.svg"), "");
    m_actPencil->setToolTip(tr("Dibujo libre (lápiz)"));
    m_actPencil->setCheckable(true);
    connect(m_actPencil, &QAction::toggled, this, &MainWindow::setPencilMode);
    
    // 3.4 Texto
    m_actText = ui->tbTools->addAction(QIcon(":/resources/icons/text.svg"), "");
    m_actText->setToolTip(tr("Anotar texto"));
    m_actText->setCheckable(true);
    connect(m_actText, &QAction::toggled, this, &MainWindow::setTextMode);
    
    ui->tbTools->addSeparator();
    
    // 3.5/3.6 Goma (eliminar marcas al hacer clic)
    m_actEraser = ui->tbTools->addAction(QIcon(":/resources/icons/eraser.svg"), "");
    m_actEraser->setToolTip(tr("Borrar marca (clic sobre la marca para eliminarla)"));
    m_actEraser->setCheckable(true);
    connect(m_actEraser, &QAction::toggled, this, &MainWindow::setEraserMode);
    
    // 3.7 Limpiar carta
    QAction *actClear = ui->tbTools->addAction(QIcon(":/resources/icons/clear.svg"), "");
    actClear->setToolTip(tr("Limpiar todas las marcas"));
    connect(actClear, &QAction::triggered, this, &MainWindow::clearAllMarks);
    
    ui->tbTools->addSeparator();
    
    // Botón de color (muestra el color actual visualmente)
    m_colorButton = new QToolButton(this);
    m_colorButton->setToolTip(tr("Color de dibujo (clic para cambiar)"));
    m_colorButton->setFixedSize(28, 28);
    updateColorButton();
    connect(m_colorButton, &QToolButton::clicked, this, &MainWindow::chooseColor);
    ui->tbTools->addWidget(m_colorButton);
    
    // Botón de grosor
    QToolButton *widthBtn = new QToolButton(this);
    widthBtn->setIcon(QIcon(":/resources/icons/width.svg"));
    widthBtn->setToolTip(tr("Grosor de trazo (clic para cambiar)"));
    connect(widthBtn, &QToolButton::clicked, this, &MainWindow::choosePenWidth);
    ui->tbTools->addWidget(widthBtn);
    
    // Botón de forma de punto
    m_pointShapeButton = new QToolButton(this);
    m_pointShapeButton->setIcon(QIcon(":/resources/icons/point.svg"));
    m_pointShapeButton->setToolTip(tr("Forma del punto (clic para cambiar)"));
    connect(m_pointShapeButton, &QToolButton::clicked, this, &MainWindow::choosePointShape);
    ui->tbTools->addWidget(m_pointShapeButton);
    
    // Botón de fuente de texto
    m_textFontButton = new QToolButton(this);
    m_textFontButton->setIcon(QIcon(":/resources/icons/text.svg"));
    m_textFontButton->setToolTip(tr("Fuente y tamaño de texto (clic para cambiar)"));
    connect(m_textFontButton, &QToolButton::clicked, this, &MainWindow::chooseTextFont);
    ui->tbTools->addWidget(m_textFontButton);
    
    ui->tbTools->addSeparator();
    
    // ---------- Herramientas de navegación (regla, compás, transportador) ----------
    m_actShowRuler = ui->tbTools->addAction(QIcon(":/resources/icons/ruler_icon.svg"), "");
    m_actShowRuler->setToolTip(tr("Mostrar/ocultar regla"));
    m_actShowRuler->setCheckable(true);
    connect(m_actShowRuler, &QAction::toggled, this, [this](bool on) {
        if (m_ruler) m_ruler->setVisible(on);
    });
    
    m_actShowCompass = ui->tbTools->addAction(QIcon(":/resources/icons/compass_icon.svg"), "");
    m_actShowCompass->setToolTip(tr("Mostrar/ocultar compás\nCtrl+Rueda: ajustar apertura\nShift+Rueda: rotar\nArrastrar puntas: ajustar apertura"));
    m_actShowCompass->setCheckable(true);
    connect(m_actShowCompass, &QAction::toggled, this, [this](bool on) {
        if (m_compass) {
            m_compass->setVisible(on);
            m_compass->setDrawColor(m_penColor);
            m_compass->setDrawWidth(m_penWidth);
        }
    });
    
    m_actShowProtractor = ui->tbTools->addAction(QIcon(":/resources/icons/protractor_icon.svg"), "");
    m_actShowProtractor->setToolTip(tr("Mostrar/ocultar transportador"));
    m_actShowProtractor->setCheckable(true);
    connect(m_actShowProtractor, &QAction::toggled, this, [this](bool on) {
        if (m_protractor) m_protractor->setVisible(on);
    });
    
    // Proyección de puntos (mostrar líneas hacia los bordes)
    m_actShowProjection = ui->tbTools->addAction(QIcon(":/resources/icons/projection.svg"), "");
    m_actShowProjection->setToolTip(tr("Proyectar punto a escalas\nClic en un punto para mostrar/ocultar líneas de proyección hacia los bordes"));
    m_actShowProjection->setCheckable(true);
    connect(m_actShowProjection, &QAction::toggled, this, [this](bool on) {
        m_projectionMode = on;
        if (!on) {
            clearProjectionLines();
        }
        statusBar()->showMessage(on ? tr("Clic en un punto para ver su proyección hacia los bordes de la carta") : "", 4000);
    });
    
    ui->tbTools->addSeparator();
    


    // ---------- Tools: regla, compás, transportador ----------
    // Regla
    m_ruler = new Tool(":/resources/icons/ruler2.svg");
    scene->addItem(m_ruler);
    m_ruler->setToolSize(QSizeF(600, 80));
    m_ruler->setZValue(1000);
    m_ruler->setPos(100, 200);
    m_ruler->setVisible(false);  // Oculta por defecto
    
    // Compás con patas regulables
    m_compass = new CompassTool();
    scene->addItem(m_compass);
    m_compass->setZValue(1001);
    m_compass->setPos(400, 300);
    m_compass->setVisible(false);  // Oculto por defecto

    // Transportador
    m_protractor = new Tool(":/resources/icons/transportador.svg");
    scene->addItem(m_protractor);
    m_protractor->setToolSize(QSizeF(580, 380));
    m_protractor->setZValue(1002);
    m_protractor->setPos(20, 20);
    m_protractor->setVisible(false);  // Oculto por defecto (solo se muestra al activar)

    // ---------- Crear barra de escala visual ----------
    createScaleBar();
    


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
    QList<QAction*> toolActions = {m_actDrawLine, m_actPencil, m_actPoint, m_actArc, m_actText, m_actEraser,
                                   m_actShowRuler, m_actShowCompass, m_actShowProtractor};
    for (QAction *act : toolActions) {
        if (act) {
            act->setEnabled(en);
            if (!en) act->setChecked(false);
        }
    }
    
    m_drawLineMode = false;
    m_pencilMode = false;
    m_pointMode = false;
    m_arcMode = false;
    m_textMode = false;
    m_eraserMode = false;
    m_arcCenterSet = false;
    view->setCursor(Qt::ArrowCursor);

    // Ocultar herramientas de navegación si se desactiva
    if (m_protractor) {
        m_protractor->setVisible(false);
        m_protractor->setEnabled(en);
    }
    if (m_ruler) {
        m_ruler->setVisible(false);
        m_ruler->setEnabled(en);
    }
    if (m_compass) {
        m_compass->setVisible(false);
        m_compass->setEnabled(en);
    }

    m_currentLineItem = nullptr;
    m_currentPathItem = nullptr;
    m_selectedItem = nullptr;
}

void MainWindow::deselectAllTools()
{
    // Bloquear señales para evitar recursión
    QList<QAction*> toolActions = {m_actDrawLine, m_actPencil, m_actPoint, m_actArc, m_actText, m_actEraser};
    for (QAction *act : toolActions) {
        if (act) {
            act->blockSignals(true);
            act->setChecked(false);
            act->blockSignals(false);
        }
    }
    m_drawLineMode = false;
    m_pencilMode = false;
    m_pointMode = false;
    m_arcMode = false;
    m_textMode = false;
    m_eraserMode = false;
    m_arcCenterSet = false;
    view->setCursor(Qt::ArrowCursor);
    
    // Ocultar compás cuando se desactiva el modo arco
    if (m_compass) {
        m_compass->setVisible(false);
    }
    
    // Marcar cursor como activo
    if (m_actCursor) {
        m_actCursor->blockSignals(true);
        m_actCursor->setChecked(true);
        m_actCursor->blockSignals(false);
    }
    
    // Deseleccionar item si hay uno
    if (m_selectedItem) {
        highlightSelectedItem(m_selectedItem, false);
        m_selectedItem = nullptr;
    }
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
                // Limpiar historial
        if (ui->dockWidgetContents_2) {
            ui->dockWidgetContents_2->loadHistory("");
        }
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
    if (next) {
        ui->dockProblems->hide();
        
        // Cargar historial del usuario actual
        if (m_currentUser && ui->dockWidgetContents_2) {
            ui->dockWidgetContents_2->loadHistory(m_currentUser->nickName());
        }
    }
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

void MainWindow::on_actionHelp_triggered()
{
    QString helpText = tr(
        "<h2 style='color: #00bcd4;'>Ayuda - Carta Náutica</h2>"
        
        "<h3>🖱️ Navegación</h3>"
        "<ul>"
        "<li><b>Arrastrar:</b> Mueve el mapa</li>"
        "<li><b>Rueda del ratón:</b> Zoom</li>"
        "<li><b>Zoom +/-:</b> Acercar/alejar la vista</li>"
        "</ul>"
        
        "<h3>✏️ Herramientas de Dibujo</h3>"
        "<ul>"
        "<li><b>Cursor:</b> Modo navegación normal</li>"
        "<li><b>Punto:</b> Marca puntos en la carta (clic en el mapa)</li>"
        "<li><b>Línea:</b> Dibuja líneas rectas con flecha (arrastra desde inicio a fin)</li>"
        "<li><b>Lápiz:</b> Dibujo libre a mano alzada</li>"
        "<li><b>Arco:</b> Usa el compás para trazar arcos<br/>"
        "  &nbsp;&nbsp;1. Ajusta apertura (Ctrl+Rueda o arrastra puntas)<br/>"
        "  &nbsp;&nbsp;2. Clic en punta izquierda para fijar<br/>"
        "  &nbsp;&nbsp;3. Arrastra para pintar el arco</li>"
        "<li><b>Texto:</b> Añade texto en la posición del clic</li>"
        "<li><b>Borrador:</b> Elimina elementos (clic en el elemento)</li>"
        "</ul>"
        
        "<h3>🎨 Configuración de Dibujo</h3>"
        "<ul>"
        "<li><b>Color:</b> Cambia el color de dibujo</li>"
        "<li><b>Grosor:</b> Ajusta el ancho del trazo</li>"
        "<li><b>Forma punto:</b> Elige entre círculo, cuadrado, triángulo, cruz o rombo</li>"
        "<li><b>Fuente:</b> Configura la tipografía del texto</li>"
        "</ul>"
        
        "<h3>📐 Instrumentos de Navegación</h3>"
        "<ul>"
        "<li><b>Regla:</b> Medir distancias en la carta (arrastrar para mover)</li>"
        "<li><b>Compás:</b> Trazar arcos y medir distancias<br/>"
        "  &nbsp;&nbsp;• Ctrl+Rueda: ajustar apertura<br/>"
        "  &nbsp;&nbsp;• Arrastrar puntas: ajustar apertura<br/>"
        "  &nbsp;&nbsp;• Clic izq. en punta izquierda: fijar/liberar</li>"
        "<li><b>Transportador:</b> Medir ángulos (arrastrar para mover y rotar)</li>"
        "</ul>"
        
        "<h3>📍 Proyección de Puntos</h3>"
        "<ul>"
        "<li><b>Proyectar:</b> Muestra líneas de proyección hacia los bordes de la carta<br/>"
        "  &nbsp;&nbsp;1. Activa el botón de proyección<br/>"
        "  &nbsp;&nbsp;2. Clic en un punto marcado<br/>"
        "  &nbsp;&nbsp;3. Se muestran líneas hacia las escalas de lat/lon<br/>"
        "  &nbsp;&nbsp;4. Clic de nuevo para ocultar</li>"
        "</ul>"
        
        "<h3>↩️ Deshacer/Rehacer</h3>"
        "<ul>"
        "<li><b>Deshacer (Ctrl+Z):</b> Revierte la última acción</li>"
        "<li><b>Rehacer (Ctrl+Y):</b> Restaura la acción deshecha</li>"
        "<li><b>Limpiar todo:</b> Elimina todas las marcas</li>"
        "</ul>"
        
        "<h3>📊 Barra de Navegación (lateral)</h3>"
        "<ul>"
        "<li><b>Avatar:</b> Iniciar sesión o ver perfil</li>"
        "<li><b>Problemas:</b> Ver y resolver ejercicios de navegación</li>"
        "<li><b>Estadísticas:</b> Ver aciertos y fallos</li>"
        "<li><b>Cerrar sesión:</b> Salir de la cuenta actual</li>"
        "</ul>"
        
        "<hr>"
        "<p style='color: gray;'>Versión 1.0 - Carta Náutica Interactiva</p>"
    );
    
    // Crear diálogo con scroll para contenido largo
    QDialog *helpDialog = new QDialog(this);
    helpDialog->setWindowTitle(tr("Ayuda - Carta Náutica"));
    helpDialog->setAttribute(Qt::WA_DeleteOnClose);
    helpDialog->setMinimumSize(500, 400);
    helpDialog->resize(550, 500);
    
    QVBoxLayout *layout = new QVBoxLayout(helpDialog);
    
    // Usar QTextBrowser para contenido HTML con scroll automático
    QTextBrowser *textBrowser = new QTextBrowser(helpDialog);
    textBrowser->setHtml(helpText);
    textBrowser->setOpenExternalLinks(false);
    textBrowser->setStyleSheet(
        "QTextBrowser {"
        "  background-color: #2b2b2b;"
        "  color: #ffffff;"
        "  border: none;"
        "  padding: 10px;"
        "}"
    );
    
    layout->addWidget(textBrowser);
    
    // Botón de cerrar
    QPushButton *btnClose = new QPushButton(tr("Cerrar"), helpDialog);
    btnClose->setFixedWidth(100);
    connect(btnClose, &QPushButton::clicked, helpDialog, &QDialog::accept);
    
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    btnLayout->addWidget(btnClose);
    btnLayout->addStretch();
    layout->addLayout(btnLayout);
    
    helpDialog->exec();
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

// ====================== Drawing Tools ======================
void MainWindow::setDrawLineMode(bool on)
{
    if (on) {
        deselectAllTools();
        // Desmarcar cursor
        if (m_actCursor) {
            m_actCursor->blockSignals(true);
            m_actCursor->setChecked(false);
            m_actCursor->blockSignals(false);
        }
    } else {
        // Al deseleccionar, activar cursor
        if (m_actCursor) {
            m_actCursor->blockSignals(true);
            m_actCursor->setChecked(true);
            m_actCursor->blockSignals(false);
        }
    }
    m_drawLineMode = on;
    if (on && m_actDrawLine) {
        m_actDrawLine->blockSignals(true);
        m_actDrawLine->setChecked(true);
        m_actDrawLine->blockSignals(false);
    }
    view->setCursor(on ? Qt::CrossCursor : Qt::ArrowCursor);
    m_currentLineItem = nullptr;
    m_currentArrowHead = nullptr;
}

void MainWindow::setPencilMode(bool on)
{
    if (on) {
        deselectAllTools();
        if (m_actCursor) {
            m_actCursor->blockSignals(true);
            m_actCursor->setChecked(false);
            m_actCursor->blockSignals(false);
        }
    } else {
        // Al deseleccionar, activar cursor
        if (m_actCursor) {
            m_actCursor->blockSignals(true);
            m_actCursor->setChecked(true);
            m_actCursor->blockSignals(false);
        }
    }
    m_pencilMode = on;
    if (on && m_actPencil) {
        m_actPencil->blockSignals(true);
        m_actPencil->setChecked(true);
        m_actPencil->blockSignals(false);
    }
    view->setCursor(on ? Qt::CrossCursor : Qt::ArrowCursor);
    m_currentPathItem = nullptr;
}

void MainWindow::setPointMode(bool on)
{
    if (on) {
        deselectAllTools();
        if (m_actCursor) {
            m_actCursor->blockSignals(true);
            m_actCursor->setChecked(false);
            m_actCursor->blockSignals(false);
        }
    } else {
        // Al deseleccionar, activar cursor
        if (m_actCursor) {
            m_actCursor->blockSignals(true);
            m_actCursor->setChecked(true);
            m_actCursor->blockSignals(false);
        }
    }
    m_pointMode = on;
    if (on && m_actPoint) {
        m_actPoint->blockSignals(true);
        m_actPoint->setChecked(true);
        m_actPoint->blockSignals(false);
    }
    view->setCursor(on ? Qt::CrossCursor : Qt::ArrowCursor);
}

void MainWindow::setArcMode(bool on)
{
    if (on) {
        deselectAllTools();
        if (m_actCursor) {
            m_actCursor->blockSignals(true);
            m_actCursor->setChecked(false);
            m_actCursor->blockSignals(false);
        }
    } else {
        // Al deseleccionar, activar cursor
        if (m_actCursor) {
            m_actCursor->blockSignals(true);
            m_actCursor->setChecked(true);
            m_actCursor->blockSignals(false);
        }
    }
    m_arcMode = on;
    m_arcCenterSet = false;
    if (on && m_actArc) {
        m_actArc->blockSignals(true);
        m_actArc->setChecked(true);
        m_actArc->blockSignals(false);
        statusBar()->showMessage(tr("Compás: 1) Ajustar apertura (Ctrl+Rueda o arrastrar puntas) 2) Clic en punta izquierda para fijar 3) Arrastrar para pintar arco"), 6000);
        // Mostrar el compás cuando se activa el modo arco y sincronizar la acción
        if (m_compass) {
            m_compass->setVisible(true);
            m_compass->setArcMode(true);
            m_compass->setDrawColor(m_penColor);
            m_compass->setDrawWidth(m_penWidth);
        }
        // Sincronizar la acción de mostrar compás
        if (m_actShowCompass) {
            m_actShowCompass->blockSignals(true);
            m_actShowCompass->setChecked(true);
            m_actShowCompass->blockSignals(false);
        }
    } else {
        // Ocultar compás al desactivar
        if (m_compass) {
            m_compass->setVisible(false);
            m_compass->setArcMode(false);
        }
    }
    view->setCursor(on ? Qt::ArrowCursor : Qt::ArrowCursor);
}

void MainWindow::setTextMode(bool on)
{
    if (on) {
        deselectAllTools();
        if (m_actCursor) {
            m_actCursor->blockSignals(true);
            m_actCursor->setChecked(false);
            m_actCursor->blockSignals(false);
        }
    } else {
        // Al deseleccionar, activar cursor
        if (m_actCursor) {
            m_actCursor->blockSignals(true);
            m_actCursor->setChecked(true);
            m_actCursor->blockSignals(false);
        }
    }
    m_textMode = on;
    if (on && m_actText) {
        m_actText->blockSignals(true);
        m_actText->setChecked(true);
        m_actText->blockSignals(false);
        statusBar()->showMessage(tr("Texto: Clic en la posición donde desea escribir"), 3000);
    }
    view->setCursor(on ? Qt::IBeamCursor : Qt::ArrowCursor);
}

void MainWindow::setEraserMode(bool on)
{
    if (on) {
        deselectAllTools();
        if (m_actCursor) {
            m_actCursor->blockSignals(true);
            m_actCursor->setChecked(false);
            m_actCursor->blockSignals(false);
        }
    } else {
        // Al deseleccionar, activar cursor
        if (m_actCursor) {
            m_actCursor->blockSignals(true);
            m_actCursor->setChecked(true);
            m_actCursor->blockSignals(false);
        }
    }
    m_eraserMode = on;
    if (on && m_actEraser) {
        m_actEraser->blockSignals(true);
        m_actEraser->setChecked(true);
        m_actEraser->blockSignals(false);
        statusBar()->showMessage(tr("Goma: Haga clic sobre una marca para eliminarla."), 4000);
    }
    view->setCursor(on ? Qt::CrossCursor : Qt::ArrowCursor);
    
    // Deseleccionar item anterior
    if (!on && m_selectedItem) {
        highlightSelectedItem(m_selectedItem, false);
        m_selectedItem = nullptr;
    }
}

void MainWindow::clearAllMarks()
{
    if (m_userMarks.isEmpty()) {
        statusBar()->showMessage(tr("No hay marcas para limpiar"), 2000);
        return;
    }
    
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, tr("Limpiar carta"),
        tr("¿Desea eliminar todas las marcas de la carta?"),
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        for (QGraphicsItem *item : m_userMarks) {
            scene->removeItem(item);
            delete item;
        }
        m_userMarks.clear();
        m_selectedItem = nullptr;
        statusBar()->showMessage(tr("Carta limpiada"), 2000);
    }
}

void MainWindow::highlightSelectedItem(QGraphicsItem *item, bool highlight)
{
    if (!item) return;
    
    // Aplicar efecto visual de selección
    if (highlight) {
        item->setOpacity(0.7);
    } else {
        item->setOpacity(1.0);
    }
}

void MainWindow::showContextMenuForItem(QGraphicsItem *item, const QPoint &globalPos)
{
    if (!item || !m_userMarks.contains(item)) return;
    
    // Obtener el color actual del elemento
    QColor currentColor = m_penColor;
    QString type = item->data(0).toString();
    
    if (type == "point" || type == "arc") {
        QGraphicsEllipseItem *ellipse = qgraphicsitem_cast<QGraphicsEllipseItem*>(item);
        if (ellipse) currentColor = ellipse->pen().color();
        else {
            // Puede ser un punto con otra forma (polígono, rectángulo, path)
            QGraphicsPolygonItem *poly = qgraphicsitem_cast<QGraphicsPolygonItem*>(item);
            if (poly) currentColor = poly->pen().color();
            else {
                QGraphicsRectItem *rect = qgraphicsitem_cast<QGraphicsRectItem*>(item);
                if (rect) currentColor = rect->pen().color();
                else {
                    QGraphicsPathItem *path = qgraphicsitem_cast<QGraphicsPathItem*>(item);
                    if (path) currentColor = path->pen().color();
                }
            }
        }
    } else if (type == "line") {
        QGraphicsLineItem *line = qgraphicsitem_cast<QGraphicsLineItem*>(item);
        if (line) currentColor = line->pen().color();
    } else if (type == "pencil") {
        QGraphicsPathItem *path = qgraphicsitem_cast<QGraphicsPathItem*>(item);
        if (path) currentColor = path->pen().color();
    } else if (type == "text") {
        QGraphicsTextItem *text = qgraphicsitem_cast<QGraphicsTextItem*>(item);
        if (text) currentColor = text->defaultTextColor();
    } else if (type == "arrow") {
        QGraphicsPolygonItem *arrow = qgraphicsitem_cast<QGraphicsPolygonItem*>(item);
        if (arrow) currentColor = arrow->pen().color();
    }
    
    // Crear icono con el color actual
    QPixmap colorPix(16, 16);
    colorPix.fill(currentColor);
    
    QMenu menu(this);
    
    QAction *actColor = menu.addAction(QIcon(colorPix), tr("Cambiar color..."));
    QAction *actWidth = menu.addAction(QIcon(":/resources/icons/width.svg"), tr("Cambiar grosor..."));
    menu.addSeparator();
    QAction *actDelete = menu.addAction(QIcon(":/resources/icons/eraser.svg"), tr("Eliminar marca"));
    
    QAction *selected = menu.exec(globalPos);
    
    if (selected == actColor) {
        changeItemColor(item);
    } else if (selected == actWidth) {
        changeItemWidth(item);
    } else if (selected == actDelete) {
        deleteItem(item);
    }
}

void MainWindow::changeItemColor(QGraphicsItem *item)
{
    if (!item) return;
    
    QColor newColor = QColorDialog::getColor(m_penColor, this, tr("Seleccionar nuevo color"));
    if (!newColor.isValid()) return;
    
    QString type = item->data(0).toString();
    
    if (type == "point" || type == "arc") {
        QGraphicsEllipseItem *ellipse = qgraphicsitem_cast<QGraphicsEllipseItem*>(item);
        if (ellipse) {
            QPen pen = ellipse->pen();
            pen.setColor(newColor);
            ellipse->setPen(pen);
            if (type == "point") {
                ellipse->setBrush(QBrush(newColor));
            }
        }
    } else if (type == "line") {
        QGraphicsLineItem *line = qgraphicsitem_cast<QGraphicsLineItem*>(item);
        if (line) {
            QPen pen = line->pen();
            pen.setColor(newColor);
            line->setPen(pen);
        }
    } else if (type == "arrow") {
        QGraphicsPolygonItem *arrow = qgraphicsitem_cast<QGraphicsPolygonItem*>(item);
        if (arrow) {
            arrow->setPen(QPen(newColor, 1));
            arrow->setBrush(QBrush(newColor));
        }
    } else if (type == "pencil") {
        QGraphicsPathItem *path = qgraphicsitem_cast<QGraphicsPathItem*>(item);
        if (path) {
            QPen pen = path->pen();
            pen.setColor(newColor);
            path->setPen(pen);
        }
    } else if (type == "text") {
        QGraphicsTextItem *text = qgraphicsitem_cast<QGraphicsTextItem*>(item);
        if (text) {
            text->setDefaultTextColor(newColor);
        }
    }
    
    statusBar()->showMessage(tr("Color de marca cambiado"), 2000);
}

void MainWindow::changeItemWidth(QGraphicsItem *item)
{
    if (!item) return;
    
    QString type = item->data(0).toString();
    
    // El texto no tiene grosor, solo tamaño de fuente
    if (type == "text") {
        QGraphicsTextItem *text = qgraphicsitem_cast<QGraphicsTextItem*>(item);
        if (text) {
            bool ok;
            int fontSize = QInputDialog::getInt(this, tr("Tamaño de fuente"),
                                                tr("Tamaño (8-72):"),
                                                text->font().pointSize(), 8, 72, 1, &ok);
            if (ok) {
                QFont font = text->font();
                font.setPointSize(fontSize);
                text->setFont(font);
                statusBar()->showMessage(tr("Tamaño de texto cambiado"), 2000);
            }
        }
        return;
    }
    
    bool ok;
    int width = QInputDialog::getInt(this, tr("Cambiar grosor"),
                                     tr("Grosor (1-20 píxeles):"),
                                     m_penWidth, 1, 20, 1, &ok);
    if (!ok) return;
    
    if (type == "point") {
        QGraphicsEllipseItem *ellipse = qgraphicsitem_cast<QGraphicsEllipseItem*>(item);
        if (ellipse) {
            // Para punto, el grosor afecta el diámetro
            QRectF rect = ellipse->rect();
            QPointF center = rect.center();
            qreal newDiameter = width * 2.0;
            ellipse->setRect(center.x() - newDiameter/2, center.y() - newDiameter/2,
                             newDiameter, newDiameter);
        }
    } else if (type == "arc") {
        QGraphicsEllipseItem *ellipse = qgraphicsitem_cast<QGraphicsEllipseItem*>(item);
        if (ellipse) {
            QPen pen = ellipse->pen();
            pen.setWidth(width);
            ellipse->setPen(pen);
        }
    } else if (type == "line") {
        QGraphicsLineItem *line = qgraphicsitem_cast<QGraphicsLineItem*>(item);
        if (line) {
            QPen pen = line->pen();
            pen.setWidth(width);
            line->setPen(pen);
        }
    } else if (type == "pencil") {
        QGraphicsPathItem *path = qgraphicsitem_cast<QGraphicsPathItem*>(item);
        if (path) {
            QPen pen = path->pen();
            pen.setWidth(width);
            path->setPen(pen);
        }
    }
    
    statusBar()->showMessage(tr("Grosor de marca cambiado"), 2000);
}

void MainWindow::deleteItem(QGraphicsItem *item)
{
    if (!item) return;
    
    // Verificar si hay un elemento asociado (línea-flecha)
    QGraphicsItem *associated = nullptr;
    if (m_lineArrowMap.contains(item)) {
        associated = m_lineArrowMap.value(item);
        m_lineArrowMap.remove(item);
        if (associated) {
            m_lineArrowMap.remove(associated);
        }
    }
    
    // Borrar el elemento principal
    m_userMarks.removeOne(item);
    scene->removeItem(item);
    delete item;
    
    // Borrar el elemento asociado (flecha o línea)
    if (associated) {
        m_userMarks.removeOne(associated);
        scene->removeItem(associated);
        delete associated;
    }
    
    if (m_selectedItem == item || m_selectedItem == associated) {
        m_selectedItem = nullptr;
    }
    
    // Limpiar redo stack y actualizar botones
    qDeleteAll(m_redoStack);
    m_redoStack.clear();
    updateUndoRedoActions();
    
    statusBar()->showMessage(tr("Marca eliminada"), 2000);
}

void MainWindow::undo()
{
    if (m_userMarks.isEmpty()) return;
    
    // Obtener el último elemento
    QGraphicsItem *item = m_userMarks.takeLast();
    
    // Verificar si hay elemento asociado (flecha de línea)
    QGraphicsItem *associated = nullptr;
    if (m_lineArrowMap.contains(item)) {
        associated = m_lineArrowMap.value(item);
        if (associated) {
            m_userMarks.removeOne(associated);
            scene->removeItem(associated);
            m_redoStack.append(associated);
        }
    }
    
    // Ocultar el elemento (no borrar, para poder rehacer)
    scene->removeItem(item);
    m_redoStack.append(item);
    
    updateUndoRedoActions();
    statusBar()->showMessage(tr("Deshacer: marca removida"), 2000);
}

void MainWindow::redo()
{
    if (m_redoStack.isEmpty()) return;
    
    // Restaurar el último elemento deshecho
    QGraphicsItem *item = m_redoStack.takeLast();
    scene->addItem(item);
    m_userMarks.append(item);
    
    // Verificar si hay flecha asociada que también restaurar
    if (!m_redoStack.isEmpty()) {
        QGraphicsItem *possibleArrow = m_redoStack.last();
        if (m_lineArrowMap.contains(item) && m_lineArrowMap.value(item) == possibleArrow) {
            m_redoStack.takeLast();
            scene->addItem(possibleArrow);
            m_userMarks.append(possibleArrow);
        }
    }
    
    updateUndoRedoActions();
    statusBar()->showMessage(tr("Rehacer: marca restaurada"), 2000);
}

void MainWindow::updateUndoRedoActions()
{
    if (m_actUndo) m_actUndo->setEnabled(!m_userMarks.isEmpty());
    if (m_actRedo) m_actRedo->setEnabled(!m_redoStack.isEmpty());
}

// ====================== Proyección de Puntos ======================
void MainWindow::clearProjectionLines()
{
    for (QGraphicsLineItem *line : m_projectionLines) {
        scene->removeItem(line);
        delete line;
    }
    m_projectionLines.clear();
    m_projectedPoint = nullptr;
}

void MainWindow::toggleProjectionForPoint(QGraphicsItem *pointItem)
{
    if (!pointItem) return;
    
    // Si ya está proyectado este punto, ocultar las líneas
    if (m_projectedPoint == pointItem) {
        clearProjectionLines();
        return;
    }
    
    // Limpiar proyecciones anteriores
    clearProjectionLines();
    m_projectedPoint = pointItem;
    
    // Obtener el centro del punto
    QPointF center = pointItem->boundingRect().center();
    QPointF sceneCenter = pointItem->mapToScene(center);
    
    // Obtener los límites de la carta (escena)
    QRectF sceneRect = scene->sceneRect();
    if (sceneRect.isEmpty()) {
        sceneRect = scene->itemsBoundingRect();
    }
    
    // Estilo de las líneas de proyección (punteada, color cyan)
    QPen projPen(QColor(0, 188, 212), 2, Qt::DashLine);
    projPen.setDashPattern(QVector<qreal>() << 10 << 5);
    
    // Línea horizontal hacia la izquierda (borde oeste - escala de latitud)
    QGraphicsLineItem *lineLeft = scene->addLine(
        sceneCenter.x(), sceneCenter.y(),
        sceneRect.left(), sceneCenter.y(),
        projPen
    );
    lineLeft->setZValue(999);
    m_projectionLines.append(lineLeft);
    
    // Línea horizontal hacia la derecha (borde este)
    QGraphicsLineItem *lineRight = scene->addLine(
        sceneCenter.x(), sceneCenter.y(),
        sceneRect.right(), sceneCenter.y(),
        projPen
    );
    lineRight->setZValue(999);
    m_projectionLines.append(lineRight);
    
    // Línea vertical hacia arriba (borde norte - escala de longitud)
    QGraphicsLineItem *lineUp = scene->addLine(
        sceneCenter.x(), sceneCenter.y(),
        sceneCenter.x(), sceneRect.top(),
        projPen
    );
    lineUp->setZValue(999);
    m_projectionLines.append(lineUp);
    
    // Línea vertical hacia abajo (borde sur)
    QGraphicsLineItem *lineDown = scene->addLine(
        sceneCenter.x(), sceneCenter.y(),
        sceneCenter.x(), sceneRect.bottom(),
        projPen
    );
    lineDown->setZValue(999);
    m_projectionLines.append(lineDown);
    
    // Crear marcadores en los puntos de intersección con los bordes
    qreal markerSize = 15;
    QPen markerPen(QColor(255, 87, 34), 3);  // Naranja para los marcadores
    
    // Marcador izquierdo (triángulo apuntando hacia el borde)
    QGraphicsLineItem *markerL1 = scene->addLine(
        sceneRect.left(), sceneCenter.y() - markerSize,
        sceneRect.left(), sceneCenter.y() + markerSize,
        markerPen
    );
    markerL1->setZValue(999);
    m_projectionLines.append(markerL1);
    
    // Marcador derecho
    QGraphicsLineItem *markerR1 = scene->addLine(
        sceneRect.right(), sceneCenter.y() - markerSize,
        sceneRect.right(), sceneCenter.y() + markerSize,
        markerPen
    );
    markerR1->setZValue(999);
    m_projectionLines.append(markerR1);
    
    // Marcador superior
    QGraphicsLineItem *markerU1 = scene->addLine(
        sceneCenter.x() - markerSize, sceneRect.top(),
        sceneCenter.x() + markerSize, sceneRect.top(),
        markerPen
    );
    markerU1->setZValue(999);
    m_projectionLines.append(markerU1);
    
    // Marcador inferior
    QGraphicsLineItem *markerD1 = scene->addLine(
        sceneCenter.x() - markerSize, sceneRect.bottom(),
        sceneCenter.x() + markerSize, sceneRect.bottom(),
        markerPen
    );
    markerD1->setZValue(999);
    m_projectionLines.append(markerD1);
    
    statusBar()->showMessage(tr("Proyección mostrada. Clic en el mismo punto para ocultar."), 4000);
}

// ====================== Escala y Medición ======================
void MainWindow::createScaleBar()
{
    // Crear grupo para la barra de escala
    m_scaleBar = new QGraphicsItemGroup();
    
    // Posición en la esquina superior izquierda de la carta (visible desde el inicio)
    // La barra de escala mostrará 5 km
    qreal barWidth = 500;   // 500 píxeles para 5 km (100 px = 1 km)
    qreal barHeight = 25;
    qreal x = 100;
    qreal y = 100;  // Cerca del borde superior
    
    // Fondo de la barra (semi-transparente blanco)
    QGraphicsRectItem *bg = new QGraphicsRectItem(x - 15, y - 30, barWidth + 80, barHeight + 60);
    bg->setBrush(QBrush(QColor(255, 255, 255, 230)));
    bg->setPen(QPen(Qt::darkGray, 2));
    m_scaleBar->addToGroup(bg);
    
    // Título de la escala
    QFont titleFont;
    titleFont.setPointSize(14);
    titleFont.setBold(true);
    QGraphicsTextItem *title = new QGraphicsTextItem("ESCALA");
    title->setFont(titleFont);
    title->setPos(x + barWidth/2 - 40, y - 28);
    m_scaleBar->addToGroup(title);
    
    // Barra principal dividida en secciones (alternando colores)
    for (int i = 0; i < 5; i++) {
        QGraphicsRectItem *section = new QGraphicsRectItem(
            x + i * (barWidth / 5), y, barWidth / 5, barHeight);
        section->setPen(QPen(Qt::black, 2));
        section->setBrush((i % 2 == 0) ? QBrush(Qt::black) : QBrush(Qt::white));
        m_scaleBar->addToGroup(section);
    }
    
    // Línea de borde superior e inferior
    QGraphicsLineItem *topLine = new QGraphicsLineItem(x, y - 5, x + barWidth, y - 5);
    topLine->setPen(QPen(Qt::black, 1));
    m_scaleBar->addToGroup(topLine);
    
    // Marcas verticales en cada subdivisión
    for (int i = 0; i <= 5; i++) {
        QGraphicsLineItem *tick = new QGraphicsLineItem(
            x + i * (barWidth / 5), y - 5,
            x + i * (barWidth / 5), y + barHeight + 5);
        tick->setPen(QPen(Qt::black, 2));
        m_scaleBar->addToGroup(tick);
    }
    
    // Marcas numéricas (más grandes)
    QFont font;
    font.setPointSize(12);
    font.setBold(true);
    
    for (int i = 0; i <= 5; i++) {
        QGraphicsTextItem *label = new QGraphicsTextItem(QString::number(i));
        label->setFont(font);
        label->setPos(x + i * (barWidth / 5) - 8, y + barHeight + 2);
        m_scaleBar->addToGroup(label);
    }
    
    // Etiqueta "km" al final
    QGraphicsTextItem *kmLabel = new QGraphicsTextItem("km");
    kmLabel->setFont(font);
    kmLabel->setPos(x + barWidth + 10, y + barHeight/2 - 10);
    m_scaleBar->addToGroup(kmLabel);
    
    m_scaleBar->setZValue(500);  // Por encima de la carta pero debajo de herramientas
    scene->addItem(m_scaleBar);
}



QPolygonF MainWindow::createArrowHead(const QPointF &start, const QPointF &end, qreal size)
{
    QLineF line(end, start);
    double angle = std::atan2(-line.dy(), line.dx());
    
    qreal arrowSize = size;
    
    QPointF arrowP1 = end + QPointF(sin(angle + M_PI / 3) * arrowSize,
                                     cos(angle + M_PI / 3) * arrowSize);
    QPointF arrowP2 = end + QPointF(sin(angle + M_PI - M_PI / 3) * arrowSize,
                                     cos(angle + M_PI - M_PI / 3) * arrowSize);
    
    QPolygonF arrowHead;
    arrowHead << end << arrowP1 << arrowP2;
    return arrowHead;
}

void MainWindow::updateArrowHead(const QPointF &start, const QPointF &end)
{
    if (!m_currentArrowHead) {
        m_currentArrowHead = scene->addPolygon(QPolygonF(), 
                                                QPen(m_penColor, 1),
                                                QBrush(m_penColor));
        m_currentArrowHead->setZValue(100);
    }
    
    qreal arrowSize = m_penWidth * 3.0;
    m_currentArrowHead->setPolygon(createArrowHead(start, end, arrowSize));
    m_currentArrowHead->setPen(QPen(m_penColor, 1));
    m_currentArrowHead->setBrush(QBrush(m_penColor));
}

void MainWindow::chooseColor()
{
    QColor newColor = QColorDialog::getColor(m_penColor, this, tr("Seleccionar color de dibujo"));
    if (newColor.isValid()) {
        m_penColor = newColor;
        updateColorButton();
        statusBar()->showMessage(tr("Color de dibujo cambiado"), 2000);
    }
}

void MainWindow::choosePenWidth()
{
    bool ok = false;
    int width = QInputDialog::getInt(this, tr("Seleccionar grosor"),
                                     tr("Grosor (1-20 píxeles):"),
                                     m_penWidth, 1, 20, 1, &ok);
    if (ok) {
        m_penWidth = width;
    }
}

void MainWindow::choosePointShape()
{
    QStringList shapes;
    shapes << tr("Círculo") << tr("Cuadrado") << tr("Triángulo") << tr("Cruz") << tr("Rombo");
    
    bool ok = false;
    QString choice = QInputDialog::getItem(this, tr("Forma del punto"),
                                           tr("Selecciona la forma:"),
                                           shapes, static_cast<int>(m_pointShape), false, &ok);
    if (ok) {
        int idx = shapes.indexOf(choice);
        if (idx >= 0) {
            m_pointShape = static_cast<PointShape>(idx);
            statusBar()->showMessage(tr("Forma de punto: %1").arg(choice), 2000);
        }
    }
}

void MainWindow::chooseTextFont()
{
    bool ok = false;
    QFont currentFont = m_textFont;
    currentFont.setPointSize(m_textSize);
    
    QFont font = QFontDialog::getFont(&ok, currentFont, this, tr("Seleccionar fuente de texto"));
    if (ok) {
        m_textFont = font;
        m_textSize = font.pointSize();
        statusBar()->showMessage(tr("Fuente: %1, Tamaño: %2").arg(font.family()).arg(m_textSize), 2000);
    }
}

void MainWindow::updateColorButton()
{
    if (!m_colorButton) return;
    
    // Crear un icono que muestre el color actual con un borde
    QPixmap pix(24, 24);
    pix.fill(Qt::transparent);
    
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    
    // Borde exterior gris claro
    p.setPen(QPen(QColor(150, 150, 150), 1));
    p.setBrush(m_penColor);
    p.drawRoundedRect(2, 2, 20, 20, 3, 3);
    
    p.end();
    
    m_colorButton->setIcon(QIcon(pix));
    m_colorButton->setIconSize(QSize(24, 24));
}

// ====================== Event Filter ======================
bool MainWindow::eventFilter(QObject *obj, QEvent *ev)
{
    if (obj != view->viewport()) 
        return QMainWindow::eventFilter(obj, ev);

    // Handle right-click for context menu on any mark (when not in drawing mode)
    if (ev->type() == QEvent::MouseButtonPress) {
        QMouseEvent *me = static_cast<QMouseEvent*>(ev);
        if (me->button() == Qt::RightButton) {
            QPointF scenePos = view->mapToScene(me->pos());
            
            // Buscar si hay una marca del usuario bajo el cursor
            QList<QGraphicsItem*> items = scene->items(scenePos);
            for (QGraphicsItem *item : items) {
                if (m_userMarks.contains(item)) {
                    showContextMenuForItem(item, me->globalPosition().toPoint());
                    return true;
                }
            }
        }
    }

    if (ev->type() != QEvent::MouseButtonPress && 
        ev->type() != QEvent::MouseMove && 
        ev->type() != QEvent::MouseButtonRelease)
        return QMainWindow::eventFilter(obj, ev);

    QMouseEvent *me = static_cast<QMouseEvent*>(ev);
    QPointF scenePos = view->mapToScene(me->pos());

    // Modo de proyección: detectar clic en puntos para mostrar líneas de proyección
    if (m_projectionMode && ev->type() == QEvent::MouseButtonPress && me->button() == Qt::LeftButton) {
        QList<QGraphicsItem*> items = scene->items(scenePos);
        for (QGraphicsItem *item : items) {
            // Verificar si es un punto del usuario
            if (m_userMarks.contains(item) && item->data(0).toString() == "point") {
                toggleProjectionForPoint(item);
                return true;
            }
        }
    }

    // 3.1 Point mode
    if (m_pointMode) {
        if (ev->type() == QEvent::MouseButtonPress && me->button() == Qt::LeftButton) {
            qreal size = m_penWidth * 2.0;
            QGraphicsItem *pointItem = nullptr;
            
            switch (m_pointShape) {
            case Circle: {
                QGraphicsEllipseItem *circle = scene->addEllipse(
                    scenePos.x() - size/2, scenePos.y() - size/2,
                    size, size,
                    QPen(m_penColor, 1),
                    QBrush(m_penColor)
                );
                pointItem = circle;
                break;
            }
            case Square: {
                QGraphicsRectItem *square = scene->addRect(
                    scenePos.x() - size/2, scenePos.y() - size/2,
                    size, size,
                    QPen(m_penColor, 1),
                    QBrush(m_penColor)
                );
                pointItem = square;
                break;
            }
            case Triangle: {
                QPolygonF triangle;
                triangle << QPointF(scenePos.x(), scenePos.y() - size/2)
                         << QPointF(scenePos.x() - size/2, scenePos.y() + size/2)
                         << QPointF(scenePos.x() + size/2, scenePos.y() + size/2);
                QGraphicsPolygonItem *tri = scene->addPolygon(triangle, QPen(m_penColor, 1), QBrush(m_penColor));
                pointItem = tri;
                break;
            }
            case Cross: {
                // Cruz: dos líneas perpendiculares
                QPainterPath crossPath;
                crossPath.moveTo(scenePos.x() - size/2, scenePos.y());
                crossPath.lineTo(scenePos.x() + size/2, scenePos.y());
                crossPath.moveTo(scenePos.x(), scenePos.y() - size/2);
                crossPath.lineTo(scenePos.x(), scenePos.y() + size/2);
                QGraphicsPathItem *cross = scene->addPath(crossPath, QPen(m_penColor, m_penWidth, Qt::SolidLine, Qt::RoundCap));
                pointItem = cross;
                break;
            }
            case Diamond: {
                QPolygonF diamond;
                diamond << QPointF(scenePos.x(), scenePos.y() - size/2)
                        << QPointF(scenePos.x() + size/2, scenePos.y())
                        << QPointF(scenePos.x(), scenePos.y() + size/2)
                        << QPointF(scenePos.x() - size/2, scenePos.y());
                QGraphicsPolygonItem *diam = scene->addPolygon(diamond, QPen(m_penColor, 1), QBrush(m_penColor));
                pointItem = diam;
                break;
            }
            }
            
            if (pointItem) {
                pointItem->setZValue(100);
                pointItem->setData(0, "point");  // Tag for identification
                m_userMarks.append(pointItem);
                // Limpiar redo y actualizar botones
                qDeleteAll(m_redoStack);
                m_redoStack.clear();
                updateUndoRedoActions();
            }
            return true;
        }
        return false;
    }

    // 3.2 Line mode (straight lines with arrow)
    if (m_drawLineMode) {
        if (ev->type() == QEvent::MouseButtonPress && me->button() == Qt::LeftButton) {
            m_lineStart = scenePos;
            m_currentLineItem = scene->addLine(QLineF(m_lineStart, m_lineStart),
                                               QPen(m_penColor, m_penWidth, 
                                                    Qt::SolidLine, Qt::RoundCap));
            m_currentLineItem->setZValue(100);
            m_currentLineItem->setData(0, "line");
            // Crear flecha inicial
            m_currentArrowHead = nullptr;
            updateArrowHead(m_lineStart, scenePos);
            return true;
        }
        else if (ev->type() == QEvent::MouseMove && (me->buttons() & Qt::LeftButton)) {
            if (m_currentLineItem) {
                m_currentLineItem->setLine(QLineF(m_lineStart, scenePos));
                updateArrowHead(m_lineStart, scenePos);
            }
            return true;
        }
        else if (ev->type() == QEvent::MouseButtonRelease && me->button() == Qt::LeftButton) {
            if (m_currentLineItem) {
                m_userMarks.append(m_currentLineItem);
                // Añadir la flecha a las marcas y asociarla con la línea
                if (m_currentArrowHead) {
                    m_currentArrowHead->setData(0, "arrow");
                    m_userMarks.append(m_currentArrowHead);
                    // Asociar línea <-> flecha para borrado conjunto
                    m_lineArrowMap[m_currentLineItem] = m_currentArrowHead;
                    m_lineArrowMap[m_currentArrowHead] = m_currentLineItem;
                }
                // Limpiar redo y actualizar botones
                qDeleteAll(m_redoStack);
                m_redoStack.clear();
                updateUndoRedoActions();
            }
            m_currentLineItem = nullptr;
            m_currentArrowHead = nullptr;
            return true;
        }
        return false;
    }

    // 3.3 Arc mode (compás) - El arco se pinta usando el compás, no arrastrando en la escena
    // La lógica de pintado está en CompassTool
    if (m_arcMode) {
        // No hacer nada aquí, el compás maneja el pintado
        return false;
    }

    // Pencil mode (free drawing)
    if (m_pencilMode) {
        if (ev->type() == QEvent::MouseButtonPress && me->button() == Qt::LeftButton) {
            m_currentPath = QPainterPath();
            m_currentPath.moveTo(scenePos);
            
            m_currentPathItem = scene->addPath(m_currentPath, 
                                               QPen(m_penColor, m_penWidth, 
                                                    Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            m_currentPathItem->setZValue(100);
            m_currentPathItem->setData(0, "pencil");
            return true;
        }
        else if (ev->type() == QEvent::MouseMove && (me->buttons() & Qt::LeftButton)) {
            if (m_currentPathItem) {
                m_currentPath.lineTo(scenePos);
                m_currentPathItem->setPath(m_currentPath);
            }
            return true;
        }
        else if (ev->type() == QEvent::MouseButtonRelease && me->button() == Qt::LeftButton) {
            if (m_currentPathItem) {
                m_userMarks.append(m_currentPathItem);
                // Limpiar redo y actualizar botones
                qDeleteAll(m_redoStack);
                m_redoStack.clear();
                updateUndoRedoActions();
            }
            m_currentPathItem = nullptr;
            return true;
        }
        return false;
    }

    // 3.4 Text mode
    if (m_textMode) {
        if (ev->type() == QEvent::MouseButtonPress && me->button() == Qt::LeftButton) {
            bool ok;
            QString text = QInputDialog::getText(this, tr("Anotar texto"),
                                                 tr("Escriba el texto:"), QLineEdit::Normal,
                                                 "", &ok);
            if (ok && !text.isEmpty()) {
                QGraphicsTextItem *textItem = scene->addText(text);
                textItem->setPos(scenePos);
                textItem->setDefaultTextColor(m_penColor);
                // Usar la fuente y tamaño configurados
                QFont font = m_textFont;
                font.setPointSize(m_textSize);
                textItem->setFont(font);
                textItem->setZValue(100);
                textItem->setData(0, "text");
                m_userMarks.append(textItem);
                // Limpiar redo y actualizar botones
                qDeleteAll(m_redoStack);
                m_redoStack.clear();
                updateUndoRedoActions();
            }
            return true;
        }
        return false;
    }

    // Goma de borrar - elimina directamente al hacer clic
    if (m_eraserMode) {
        if (ev->type() == QEvent::MouseButtonPress && me->button() == Qt::LeftButton) {
            // Buscar item bajo el cursor (solo de las marcas del usuario)
            QList<QGraphicsItem*> items = scene->items(scenePos);
            for (QGraphicsItem *item : items) {
                if (m_userMarks.contains(item)) {
                    deleteItem(item);
                    break;
                }
            }
            return true;
        }
        return false;
    }

    return QMainWindow::eventFilter(obj, ev);
}
