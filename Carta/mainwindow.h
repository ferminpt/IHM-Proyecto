#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsLineItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsTextItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsItemGroup>
#include <QPointF>
#include <QToolButton>
#include <QList>
#include <QMap>
#include <QLabel>

#include "tool.h"
#include "compasstool.h"
#include "navtypes.h"   // User / Session / Problem / Answer

// Forward declarations
class login;
class RegistroWindow;
class PerfilWindow;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    // Tools
    void zoomIn();
    void zoomOut();
    void setDrawLineMode(bool enabled);
    void setPencilMode(bool enabled);
    void setPointMode(bool on);
    void setArcMode(bool on);
    void setTextMode(bool on);
    void setEraserMode(bool on);
    void chooseColor();
    void choosePenWidth();
    void clearAllMarks();

    // Toolbar actions (tbNav)
    void on_actionAvatar_triggered();
    void on_actionProblems_triggered();
    void on_actionStats_triggered();
    void on_actionHelp_triggered();
    void on_actionLogout_triggered();

    // Hook: abrir resolver problema (llamado desde widget Problemas)
    void openSolveProblemDialog(int idx);

    // Hook: cuando login externo te notifique
    void onAuthenticated(const QString &nick);

    // Perfil
    void openProfileDialog();
    void onProfileUpdated();
    void onAccountDeleted();

private:
    Ui::MainWindow *ui = nullptr;

    // Map
    QGraphicsScene *scene = nullptr;
    QGraphicsView  *view  = nullptr;
    double m_scaleFactor  = 1.0;

    // Tools in scene (instrumentos de navegación)
    Tool *m_protractor = nullptr;  // Transportador de ángulos
    Tool *m_ruler = nullptr;       // Regla
    CompassTool *m_compass = nullptr;     // Compás con patas regulables
    
    // Actions for tools visibility
    QAction *m_actShowRuler = nullptr;
    QAction *m_actShowCompass = nullptr;
    QAction *m_actShowProtractor = nullptr;

    // Drawing tools common
    QColor m_penColor = Qt::red;
    int m_penWidth = 3;
    QToolButton *m_colorButton = nullptr;
    QAction *m_actCursor = nullptr;
    
    // Forma del punto (círculo, cuadrado, triángulo, cruz, rombo)
    enum PointShape { Circle, Square, Triangle, Cross, Diamond };
    PointShape m_pointShape = Circle;
    QToolButton *m_pointShapeButton = nullptr;
    void choosePointShape();
    
    // List of user-created marks for management
    QList<QGraphicsItem*> m_userMarks;

    // Line tool
    QAction *m_actDrawLine = nullptr;
    bool m_drawLineMode = false;
    QGraphicsLineItem *m_currentLineItem = nullptr;
    QGraphicsPolygonItem *m_currentArrowHead = nullptr;  // Flecha en el extremo
    QPointF m_lineStart;
    
    // Mapa para asociar líneas con sus flechas (para borrado conjunto)
    QMap<QGraphicsItem*, QGraphicsItem*> m_lineArrowMap;
    
    // Pencil/Pen tool (free drawing)
    QAction *m_actPencil = nullptr;
    bool m_pencilMode = false;
    QGraphicsPathItem *m_currentPathItem = nullptr;
    QPainterPath m_currentPath;
    
    // Point tool
    QAction *m_actPoint = nullptr;
    bool m_pointMode = false;
    
    // Proyección de puntos hacia los bordes (para verificar lat/lon)
    QAction *m_actShowProjection = nullptr;
    bool m_projectionMode = false;
    QList<QGraphicsLineItem*> m_projectionLines;  // Líneas de proyección actuales
    QGraphicsItem *m_projectedPoint = nullptr;    // Punto actualmente proyectado
    void toggleProjectionForPoint(QGraphicsItem *pointItem);
    void clearProjectionLines();
    
    // Arc tool
    QAction *m_actArc = nullptr;
    bool m_arcMode = false;
    QPointF m_arcCenter;
    bool m_arcCenterSet = false;
    
    // Text tool
    QAction *m_actText = nullptr;
    bool m_textMode = false;
    QFont m_textFont;        // Fuente para texto
    int m_textSize = 12;     // Tamaño de letra
    QToolButton *m_textFontButton = nullptr;
    void chooseTextFont();
    
    // Eraser tool
    QAction *m_actEraser = nullptr;
    bool m_eraserMode = false;
    QGraphicsItem *m_selectedItem = nullptr;
    
    // Undo/Redo
    QAction *m_actUndo = nullptr;
    QAction *m_actRedo = nullptr;
    QList<QGraphicsItem*> m_undoStack;  // Elementos eliminados (para rehacer)
    QList<QGraphicsItem*> m_redoStack;  // Elementos para restaurar
    void undo();
    void redo();
    void updateUndoRedoActions();
    
    // Barra de escala visual (solo referencia, sin cálculos automáticos)
    QGraphicsItemGroup *m_scaleBar = nullptr;
    void createScaleBar();

    // Session state
    User *m_currentUser = nullptr;
    bool  m_loggedIn = false;
    int   m_hits = 0;
    int   m_faults = 0;

private:
    void applyZoom(double factor);

    void setLoggedIn(User *u);      // u==nullptr => loggedOut
    void setToolsEnabled(bool en);  // edición sí/no (zoom/pan siempre)
    void saveSessionIfNeeded();     // guarda Session al cerrar sesión o cerrar app
    void updateAvatarIcon();        // actualiza icono con avatar del usuario
    void updateColorButton();       // actualiza icono del botón de color
    void deselectAllTools();        // desactiva todas las herramientas
    void highlightSelectedItem(QGraphicsItem *item, bool highlight);
    void showContextMenuForItem(QGraphicsItem *item, const QPoint &globalPos);
    void changeItemColor(QGraphicsItem *item);
    void changeItemWidth(QGraphicsItem *item);
    void deleteItem(QGraphicsItem *item);
    void updateArrowHead(const QPointF &start, const QPointF &end);
    QPolygonF createArrowHead(const QPointF &start, const QPointF &end, qreal size);

    void toggleDockProblems();
    void toggleDockStats();
};

#endif // MAINWINDOW_H
