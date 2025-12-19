#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsLineItem>
#include <QPointF>

#include "tool.h"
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

    // Toolbar actions (tbNav)
    void on_actionAvatar_triggered();
    void on_actionProblems_triggered();
    void on_actionStats_triggered();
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

    // Tools in scene
    Tool *m_protractor = nullptr;

    // Line tool
    QAction *m_actDrawLine = nullptr;
    bool m_drawLineMode = false;
    QGraphicsLineItem *m_currentLineItem = nullptr;
    QPointF m_lineStart;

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

    void toggleDockProblems();
    void toggleDockStats();
};

#endif // MAINWINDOW_H
