#include "compasstool.h"

#include <QtMath>
#include <QApplication>
#include <QGraphicsScene>
#include <QGraphicsPathItem>
#include <QPainterPath>
#include <QCursor>

CompassTool::CompassTool(QGraphicsItem* parent)
    : QGraphicsItem(parent)
{
    setFlags(QGraphicsItem::ItemIsMovable
             | QGraphicsItem::ItemIsSelectable
             | QGraphicsItem::ItemSendsGeometryChanges);
    
    setAcceptHoverEvents(true);
    setCursor(Qt::OpenHandCursor);
    
    // Tamaño grande para mejor visibilidad y manejo
    m_legLength = 300.0;  // Patas largas
    m_headRadius = 25.0;  // Cabeza grande
    m_opening = 200.0;    // Apertura amplia
    
    // Establecer el punto de transformación en la punta izquierda
    updateGeometry();
}

void CompassTool::updateGeometry()
{
    m_headCenter = QPointF(0, 0);
    
    qreal halfOpening = m_opening / 2.0;
    qreal tipY = qSqrt(qMax(0.0, m_legLength * m_legLength - halfOpening * halfOpening));
    
    m_leftTip = QPointF(-halfOpening, tipY);
    m_rightTip = QPointF(halfOpening, tipY);
    
    // Punto de la aguja izquierda (donde se fija para rotar)
    m_leftNeedlePoint = m_leftTip + QPointF(0, 35);
    // Punto del grafito derecho (donde pinta)
    m_rightPencilPoint = m_rightTip + QPointF(0, 45);
    
    prepareGeometryChange();
}

QRectF CompassTool::boundingRect() const
{
    qreal margin = 50;
    qreal halfOpening = m_opening / 2.0 + margin;
    qreal height = m_legLength + m_headRadius + margin + 50;
    
    return QRectF(-halfOpening, -m_headRadius - margin, 
                  m_opening + 2 * margin, height + margin);
}

void CompassTool::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);
    
    painter->setRenderHint(QPainter::Antialiasing);
    
    QColor metalDark(80, 80, 80);
    QColor metalMid(120, 120, 120);
    QColor metalLight(160, 160, 160);
    QColor metalHighlight(200, 200, 200);
    
    // === Cabeza/pivote del compás ===
    QRadialGradient headGrad(0, 0, m_headRadius);
    headGrad.setColorAt(0, metalHighlight);
    headGrad.setColorAt(0.7, metalMid);
    headGrad.setColorAt(1, metalDark);
    
    painter->setPen(QPen(metalDark, 2));
    painter->setBrush(headGrad);
    painter->drawEllipse(QPointF(0, 0), m_headRadius, m_headRadius);
    
    painter->setBrush(metalLight);
    painter->drawEllipse(QPointF(0, 0), m_headRadius * 0.5, m_headRadius * 0.5);
    
    // === Tornillo de ajuste ===
    painter->setBrush(metalMid);
    painter->setPen(QPen(metalDark, 1));
    painter->drawRoundedRect(QRectF(-8, m_headRadius, 16, 12), 2, 2);
    painter->setPen(QPen(metalDark, 2));
    painter->drawLine(QPointF(-4, m_headRadius + 6), QPointF(4, m_headRadius + 6));
    
    // === Pata izquierda (punta fija) ===
    QPen legPen(metalDark, 8, Qt::SolidLine, Qt::RoundCap);
    painter->setPen(legPen);
    painter->drawLine(QPointF(0, m_headRadius), m_leftTip);
    
    legPen.setColor(metalMid);
    legPen.setWidth(5);
    painter->setPen(legPen);
    painter->drawLine(QPointF(0, m_headRadius), m_leftTip);
    
    // Punta metálica izquierda (aguja)
    QPolygonF leftNeedle;
    leftNeedle << m_leftTip
               << QPointF(m_leftTip.x() - 5, m_leftTip.y() + 35)
               << QPointF(m_leftTip.x() + 5, m_leftTip.y() + 35);
    painter->setPen(QPen(Qt::black, 1));
    painter->setBrush(QColor(60, 60, 60));
    painter->drawPolygon(leftNeedle);
    
    painter->setPen(QPen(metalLight, 2));
    painter->drawLine(m_leftTip + QPointF(0, 15), m_leftTip + QPointF(0, 35));
    
    // === Pata derecha (punta de dibujo) ===
    legPen.setColor(metalDark);
    legPen.setWidth(8);
    painter->setPen(legPen);
    painter->drawLine(QPointF(0, m_headRadius), m_rightTip);
    
    legPen.setColor(metalMid);
    legPen.setWidth(5);
    painter->setPen(legPen);
    painter->drawLine(QPointF(0, m_headRadius), m_rightTip);
    
    // Portaminas/grafito derecho
    painter->setPen(QPen(Qt::black, 1));
    painter->setBrush(QColor(40, 40, 40));
    painter->drawRoundedRect(QRectF(m_rightTip.x() - 6, m_rightTip.y(), 12, 30), 2, 2);
    
    QPolygonF rightTipPoly;
    rightTipPoly << QPointF(m_rightTip.x(), m_rightTip.y() + 45)
                 << QPointF(m_rightTip.x() - 4, m_rightTip.y() + 30)
                 << QPointF(m_rightTip.x() + 4, m_rightTip.y() + 30);
    painter->setBrush(QColor(60, 60, 60));
    painter->drawPolygon(rightTipPoly);
    
    // === Indicador de apertura ===
    painter->setPen(QPen(QColor(100, 100, 100, 150), 1, Qt::DashLine));
    painter->drawLine(m_leftTip + QPointF(0, 40), m_rightTip + QPointF(0, 40));
    
    QString openingText = QString::number(qRound(m_opening)) + " px";
    painter->setPen(QPen(QColor(80, 80, 80), 1));
    QFont font;
    font.setPointSize(9);
    painter->setFont(font);
    QRectF textRect(m_leftTip.x(), m_leftTip.y() + 42, m_opening, 15);
    painter->drawText(textRect, Qt::AlignCenter, openingText);
    
    // === Indicador de pata fija ===
    if (m_legFixed) {
        // Círculo rojo alrededor de la punta fija
        painter->setPen(QPen(Qt::red, 3));
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(m_leftTip + QPointF(0, 35), 12, 12);
        
        // Etiqueta FIJO
        painter->setPen(QPen(Qt::red, 1));
        font.setPointSize(10);
        font.setBold(true);
        painter->setFont(font);
        painter->drawText(m_leftTip + QPointF(-18, 60), "FIJO");
    } else if (m_arcMode) {
        // Instrucción para fijar
        painter->setPen(QPen(QColor(0, 100, 200), 1));
        font.setPointSize(8);
        font.setBold(false);
        painter->setFont(font);
        painter->drawText(m_leftTip + QPointF(-35, 55), "Clic para fijar");
    }
    
    // === Indicador de selección ===
    if (isSelected()) {
        painter->setPen(QPen(QColor(0, 120, 215), 2, Qt::DashLine));
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(boundingRect().adjusted(5, 5, -5, -5));
    }
}

void CompassTool::setOpening(qreal pixels)
{
    m_opening = qBound(m_minOpening, pixels, m_maxOpening);
    updateGeometry();
    update();
}

void CompassTool::setArcMode(bool enabled)
{
    m_arcMode = enabled;
    if (!enabled) {
        releaseFixedLeg();
    }
    update();
}

void CompassTool::fixLeftLeg()
{
    if (!scene()) return;
    
    m_legFixed = true;
    
    // Establecer el punto de transformación en la punta de la aguja izquierda
    setTransformOriginPoint(m_leftNeedlePoint);
    
    // Guardar la posición de la punta izquierda en coordenadas de escena
    m_fixedPoint = mapToScene(m_leftNeedlePoint);
    
    // Ángulo inicial
    m_rotationAngle = rotation();
    m_arcStartAngle = m_rotationAngle;
    m_isDrawingArc = true;
    
    // Posición inicial de la punta derecha para el arco
    QPointF rightTipScene = mapToScene(m_rightPencilPoint);
    
    // Crear el path del arco
    m_arcPath = QPainterPath();
    m_arcPath.moveTo(rightTipScene);
    
    // Crear el item gráfico para el arco
    m_currentArcItem = new QGraphicsPathItem();
    m_currentArcItem->setPen(QPen(m_drawColor, m_drawWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    m_currentArcItem->setZValue(100);
    scene()->addItem(m_currentArcItem);
    
    // Deshabilitar movimiento libre
    setFlag(QGraphicsItem::ItemIsMovable, false);
    
    update();
}

void CompassTool::releaseFixedLeg()
{
    if (m_isDrawingArc) {
        finishArc();
    }
    
    m_legFixed = false;
    m_isDrawingArc = false;
    m_currentArcItem = nullptr;
    
    // Rehabilitar movimiento libre
    setFlag(QGraphicsItem::ItemIsMovable, true);
    
    update();
}

void CompassTool::finishArc()
{
    // El arco ya está en la escena, solo lo dejamos ahí
    if (m_currentArcItem && m_arcPath.elementCount() > 1) {
        m_currentArcItem->setData(0, "arc");
    } else if (m_currentArcItem) {
        // Si no hay suficientes puntos, eliminar
        scene()->removeItem(m_currentArcItem);
        delete m_currentArcItem;
    }
    m_currentArcItem = nullptr;
}

QPointF CompassTool::leftTipScenePos() const
{
    return mapToScene(m_leftTip + QPointF(0, 35));
}

QPointF CompassTool::rightTipScenePos() const
{
    return mapToScene(m_rightTip + QPointF(0, 45));
}

void CompassTool::wheelEvent(QGraphicsSceneWheelEvent *event)
{
    const int delta = event->delta();
    if (delta == 0) {
        event->ignore();
        return;
    }
    
    if (QApplication::keyboardModifiers() & Qt::ControlModifier) {
        // Ctrl+rueda = ajustar apertura
        qreal deltaOpening = delta / 10.0;
        setOpening(m_opening + deltaOpening);
        event->accept();
        return;
    }
    
    if (m_legFixed) {
        // Rueda = rotar alrededor del punto fijo (ya establecido con setTransformOriginPoint)
        qreal deltaAngle = delta / 30.0;
        qreal newAngle = rotation() + deltaAngle;
        setRotation(newAngle);
        
        // Añadir punto al arco usando mapToScene para obtener la posición real
        if (m_currentArcItem) {
            QPointF rightTipScene = mapToScene(m_rightPencilPoint);
            m_arcPath.lineTo(rightTipScene);
            m_currentArcItem->setPath(m_arcPath);
        }
        
        event->accept();
        return;
    }
    
    event->ignore();
}

void CompassTool::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QPointF localPos = event->pos();
        
        // Verificar si clic en punta izquierda (para fijar/liberar)
        qreal distToLeft = QLineF(localPos, m_leftTip + QPointF(0, 35)).length();
        if (distToLeft < 40 && m_arcMode) {
            if (m_legFixed) {
                releaseFixedLeg();
            } else {
                fixLeftLeg();
            }
            event->accept();
            return;
        }
        
        // Verificar si clic en puntas para arrastrar apertura
        qreal distToRight = QLineF(localPos, m_rightTip + QPointF(0, 45)).length();
        if ((distToRight < 40 || distToLeft < 40) && !m_legFixed) {
            m_draggingOpening = true;
            m_lastDragPos = event->scenePos();
            setCursor(Qt::SizeHorCursor);
            event->accept();
            return;
        }
        
        setCursor(Qt::ClosedHandCursor);
    }
    else if (event->button() == Qt::RightButton && m_legFixed) {
        // Clic derecho para liberar pata fija
        releaseFixedLeg();
        event->accept();
        return;
    }
    
    QGraphicsItem::mousePressEvent(event);
}

void CompassTool::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
    if (m_draggingOpening) {
        QPointF delta = event->scenePos() - m_lastDragPos;
        setOpening(m_opening + delta.x());
        m_lastDragPos = event->scenePos();
        event->accept();
        return;
    }
    
    if (m_legFixed && (event->buttons() & Qt::LeftButton)) {
        // Cuando la pata está fija, rotar alrededor de ella
        QPointF mouseScenePos = event->scenePos();
        
        // Calcular el ángulo desde el punto fijo hasta el ratón
        QPointF diff = mouseScenePos - m_fixedPoint;
        qreal newAngle = qRadiansToDegrees(qAtan2(diff.x(), diff.y())) - 90;
        
        // Aplicar rotación (el punto de origen ya está configurado en la punta izquierda)
        setRotation(newAngle);
        
        // Añadir punto al arco usando la punta derecha
        if (m_currentArcItem) {
            QPointF rightTipScene = mapToScene(m_rightPencilPoint);
            m_arcPath.lineTo(rightTipScene);
            m_currentArcItem->setPath(m_arcPath);
        }
        
        event->accept();
        return;
    }
    
    QGraphicsItem::mouseMoveEvent(event);
}

void CompassTool::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    if (m_draggingOpening) {
        m_draggingOpening = false;
        setCursor(Qt::OpenHandCursor);
        event->accept();
        return;
    }
    
    setCursor(Qt::OpenHandCursor);
    QGraphicsItem::mouseReleaseEvent(event);
}

void CompassTool::hoverMoveEvent(QGraphicsSceneHoverEvent *event)
{
    QPointF localPos = event->pos();
    
    qreal distToRight = QLineF(localPos, m_rightTip + QPointF(0, 45)).length();
    qreal distToLeft = QLineF(localPos, m_leftTip + QPointF(0, 35)).length();
    
    if (distToLeft < 40 && m_arcMode) {
        setCursor(Qt::PointingHandCursor);
    } else if (distToRight < 40 || distToLeft < 40) {
        setCursor(Qt::SizeHorCursor);
    } else if (m_legFixed) {
        setCursor(Qt::CrossCursor);
    } else {
        setCursor(Qt::OpenHandCursor);
    }
    
    QGraphicsItem::hoverMoveEvent(event);
}
