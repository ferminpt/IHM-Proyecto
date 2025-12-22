#ifndef COMPASSTOOL_H
#define COMPASSTOOL_H

#include <QGraphicsItem>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsSceneWheelEvent>
#include <QPainter>
#include <QPointF>
#include <QPainterPath>

class QGraphicsScene;
class QGraphicsPathItem;

/**
 * @brief Herramienta de compás con patas regulables para carta náutica
 * 
 * Funcionalidades:
 * - Mover libremente por el mapa
 * - Abrir y cerrar patas (Ctrl+Rueda o arrastrar puntas)
 * - Fijar una pata y girar respecto a ella (clic derecho en pata izquierda)
 * - Pintar arcos con la pata que gira
 */
class CompassTool : public QGraphicsItem
{
public:
    explicit CompassTool(QGraphicsItem* parent = nullptr);
    
    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    
    // Apertura del compás (distancia entre puntas en píxeles)
    void setOpening(qreal pixels);
    qreal opening() const { return m_opening; }
    
    // Configurar para trazar arcos
    void setDrawColor(const QColor &color) { m_drawColor = color; }
    void setDrawWidth(qreal width) { m_drawWidth = width; }
    
    // Obtener posiciones de las puntas en coordenadas de escena
    QPointF leftTipScenePos() const;
    QPointF rightTipScenePos() const;
    
    // Modo de trazado de arco
    void setArcMode(bool enabled);
    bool isArcMode() const { return m_arcMode; }
    
    // Fijar pata para trazar arco
    void fixLeftLeg();
    void releaseFixedLeg();
    bool isLegFixed() const { return m_legFixed; }
    
protected:
    void wheelEvent(QGraphicsSceneWheelEvent *event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;
    void hoverMoveEvent(QGraphicsSceneHoverEvent *event) override;
    
private:
    void updateGeometry();
    void finishArc();
    
    // Geometría del compás (valores grandes para mejor visibilidad)
    qreal m_opening = 200.0;      // Apertura entre puntas (píxeles)
    qreal m_legLength = 300.0;    // Longitud de cada pata
    qreal m_headRadius = 25.0;    // Radio de la cabeza
    qreal m_minOpening = 60.0;    // Apertura mínima
    qreal m_maxOpening = 600.0;   // Apertura máxima
    
    // Posiciones calculadas de las puntas (coordenadas locales)
    QPointF m_leftTip;
    QPointF m_rightTip;
    QPointF m_headCenter;
    QPointF m_leftNeedlePoint;    // Punta de la aguja izquierda
    QPointF m_rightPencilPoint;   // Punta del grafito derecho
    
    // Para arrastrar la apertura
    bool m_draggingOpening = false;
    QPointF m_lastDragPos;
    
    // Modo de trazado de arco y pata fija
    bool m_arcMode = false;
    bool m_legFixed = false;
    QPointF m_fixedPoint;         // Punto fijo en coordenadas de escena
    qreal m_rotationAngle = 0.0;  // Ángulo de rotación alrededor del punto fijo
    
    // Para trazar arco
    bool m_isDrawingArc = false;
    qreal m_arcStartAngle = 0.0;
    QPainterPath m_arcPath;
    QGraphicsPathItem *m_currentArcItem = nullptr;
    
    // Configuración de dibujo
    QColor m_drawColor = Qt::red;
    qreal m_drawWidth = 3.0;
};

#endif // COMPASSTOOL_H
