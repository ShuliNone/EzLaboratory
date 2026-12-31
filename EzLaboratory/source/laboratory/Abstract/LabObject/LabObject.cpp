#include "LabObject.h"

#include "RenderObject/ContainerRender.h"

#include <QGraphicsScene>
#include <QPainter>
#include <QUuid>

namespace
{
    QSizeF normalizedSize(const QSizeF& size)
    {
        return QSizeF(qMax<qreal>(0.0, size.width()), qMax<qreal>(0.0, size.height()));
    }

    qreal boundCoordinate(qreal value, qreal minimum, qreal maximum)
    {
        if (maximum < minimum) {
            return minimum;
        }

        return qBound(minimum, value, maximum);
    }
}

LabObject::LabObject(const QString& objectType,
    const QString& displayName,
    const QSizeF& objectSize,
    QGraphicsItem* parent)
    : QGraphicsObject(parent)
    , m_objectId(QUuid::createUuid().toString(QUuid::WithoutBraces))
    , m_objectType(objectType)
    , m_displayName(displayName)
    , m_objectSize(normalizedSize(objectSize))
    , m_interactionFlags(MovableInteraction | SelectableInteraction | SceneBoundedInteraction)
{
    applyInteractionFlags();
}

LabObject::~LabObject() = default;

QString LabObject::objectId() const
{
    return m_objectId;
}

void LabObject::setObjectId(const QString& id)
{
    if (m_objectId == id) {
        return;
    }

    m_objectId = id;
    emit objectIdChanged(m_objectId);
}

QString LabObject::objectType() const
{
    return m_objectType;
}

void LabObject::setObjectType(const QString& type)
{
    if (m_objectType == type) {
        return;
    }

    m_objectType = type;
    emit objectTypeChanged(m_objectType);
}

QString LabObject::displayName() const
{
    return m_displayName;
}

void LabObject::setDisplayName(const QString& name)
{
    if (m_displayName == name) {
        return;
    }

    m_displayName = name;
    emit displayNameChanged(m_displayName);
    update();
}

QSizeF LabObject::objectSize() const
{
    return m_objectSize;
}

void LabObject::setObjectSize(const QSizeF& size)
{
    const QSizeF nextSize = normalizedSize(size);
    if (m_objectSize == nextSize) {
        return;
    }

    prepareGeometryChange();
    m_objectSize = nextSize;
    emit objectSizeChanged(m_objectSize);
    update();
}

QRectF LabObject::localBounds() const
{
    return QRectF(QPointF(0.0, 0.0), m_objectSize);
}

QRectF LabObject::boundingRect() const
{
    return localBounds();
}

QPainterPath LabObject::shape() const
{
    if (const auto* container = dynamic_cast<const ContainerRender*>(this)) {
        const QPainterPath collision = container->containerCollisionPath();
        if (!collision.isEmpty()) {
            return collision;
        }
    }

    QPainterPath path;
    path.addRect(boundingRect());
    return path;
}

LabObject::InteractionFlags LabObject::interactionFlags() const
{
    return m_interactionFlags;
}

void LabObject::setInteractionFlags(InteractionFlags flags)
{
    if (m_interactionFlags == flags) {
        return;
    }

    m_interactionFlags = flags;
    applyInteractionFlags();
    emit interactionFlagsChanged(m_interactionFlags);
}

void LabObject::setInteractionEnabled(Interaction interaction, bool enabled)
{
    InteractionFlags flags = m_interactionFlags;
    flags.setFlag(interaction, enabled);
    setInteractionFlags(flags);
}

QVariant LabObject::itemChange(GraphicsItemChange change, const QVariant& value)
{
    if (change == QGraphicsItem::ItemPositionChange
        && scene()
        && !parentItem()
        && m_interactionFlags.testFlag(SceneBoundedInteraction)) {
        return boundedScenePosition(value.toPointF());
    }

    const QVariant result = QGraphicsObject::itemChange(change, value);

    if (change == QGraphicsItem::ItemPositionHasChanged
        || change == QGraphicsItem::ItemRotationHasChanged) {
        if (auto* container = dynamic_cast<ContainerRender*>(this)) {
            container->updatePourInteraction();
        }
    }

    return result;
}

void LabObject::paintSelectionOutline(QPainter* painter) const
{
    if (!painter || !isSelected()) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(QColor(255, 170, 0), 2.0, Qt::DashLine));
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(boundingRect().adjusted(1.0, 1.0, -1.0, -1.0));
    painter->restore();
}

void LabObject::applyInteractionFlags()
{
    setFlag(QGraphicsItem::ItemIsMovable, m_interactionFlags.testFlag(MovableInteraction));
    setFlag(QGraphicsItem::ItemIsSelectable, m_interactionFlags.testFlag(SelectableInteraction));
    setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);

    const bool acceptsMouse = m_interactionFlags.testFlag(MovableInteraction)
        || m_interactionFlags.testFlag(SelectableInteraction);
    setAcceptedMouseButtons(acceptsMouse ? Qt::LeftButton : Qt::NoButton);
}

QPointF LabObject::boundedScenePosition(const QPointF& position) const
{
    const QRectF sceneBounds = scene()->sceneRect();
    const QRectF objectBounds = boundingRect();

    const qreal minX = sceneBounds.left() - objectBounds.left();
    const qreal minY = sceneBounds.top() - objectBounds.top();
    const qreal maxX = sceneBounds.right() - objectBounds.right();
    const qreal maxY = sceneBounds.bottom() - objectBounds.bottom();

    return QPointF(
        boundCoordinate(position.x(), minX, maxX),
        boundCoordinate(position.y(), minY, maxY));
}
