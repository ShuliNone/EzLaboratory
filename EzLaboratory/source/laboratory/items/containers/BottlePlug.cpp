#include "BottlePlug.h"

#include "Bottle.h"

#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QLineF>
#include <QPainter>
#include <QPropertyAnimation>
#include <QStyleOptionGraphicsItem>

#include <limits>

BottlePlug::BottlePlug(const QString& objectType,
    const QString& displayName,
    const QString& pixmapPath,
    const QSizeF& objectSize,
    QGraphicsItem* parent)
    : LabObject(objectType, displayName, objectSize, parent)
    , m_tipLocalPos(objectSize.width() * 0.5, objectSize.height() * 0.7)
{
    setInteractionFlags(LabObject::MovableInteraction
        | LabObject::SelectableInteraction
        | LabObject::SceneBoundedInteraction);
    setCursor(Qt::OpenHandCursor);
    setZValue(detachedZValue());
    setPixmapPath(pixmapPath);
    setTransformOriginPoint(m_tipLocalPos);
}

BottlePlug::~BottlePlug()
{
    stopRotationAnimation();
}

QString BottlePlug::pixmapPath() const
{
    return m_pixmapPath;
}

void BottlePlug::setPixmapPath(const QString& path)
{
    if (m_pixmapPath == path) {
        return;
    }

    m_pixmapPath = path;
    m_pixmap = QPixmap(m_pixmapPath);
    update();
}

QPointF BottlePlug::tipLocalPos() const
{
    return m_tipLocalPos;
}

void BottlePlug::setTipLocalPos(const QPointF& position)
{
    if (m_tipLocalPos == position) {
        return;
    }

    m_tipLocalPos = position;
    setTransformOriginPoint(m_tipLocalPos);
    update();
}

QPointF BottlePlug::tipScenePos() const
{
    return mapToScene(m_tipLocalPos);
}

QString BottlePlug::compatibleBottleType() const
{
    return m_compatibleBottleType;
}

void BottlePlug::setCompatibleBottleType(const QString& objectType)
{
    m_compatibleBottleType = objectType;
}

bool BottlePlug::isAttached() const
{
    return m_attachedBottle != nullptr;
}

Bottle* BottlePlug::attachedBottle() const
{
    return m_attachedBottle;
}

bool BottlePlug::attachToBottle(Bottle* bottle)
{
    if (!bottle || !bottle->canAcceptPlug(this)) {
        return false;
    }

    if (m_attachedBottle == bottle && parentItem() == bottle) {
        setPos(bottle->plugLocalTopLeft(this));
        return true;
    }

    if (m_attachedBottle) {
        m_attachedBottle->clearPlugReference(this);
    }

    m_attachedBottle = bottle;
    m_attachedBottle->setPlugReference(this);

    setParentItem(bottle);
    setPos(bottle->plugLocalTopLeft(this));
    animateRotationTo(0.0);
    setSelected(false);
    setInteractionFlags(LabObject::NoInteraction);
    setAcceptedMouseButtons(Qt::LeftButton);
    setCursor(Qt::PointingHandCursor);
    setZValue(attachedZValue());

    emit attachedBottleChanged(m_attachedBottle);
    return true;
}

void BottlePlug::detachFromBottle()
{
    if (!m_attachedBottle) {
        return;
    }

    Bottle* previousBottle = m_attachedBottle;
    const QPointF scenePosBefore = mapToScene(QPointF(0.0, 0.0));

    m_attachedBottle = nullptr;
    previousBottle->clearPlugReference(this);

    setParentItem(nullptr);
    setPos(scenePosBefore);
    animateRotationTo(detachedRotation());
    setInteractionFlags(LabObject::MovableInteraction
        | LabObject::SelectableInteraction
        | LabObject::SceneBoundedInteraction);
    setCursor(Qt::OpenHandCursor);
    setZValue(detachedZValue());

    emit attachedBottleChanged(nullptr);
}

qreal BottlePlug::attachedZValue() const
{
    return 10.0;
}

qreal BottlePlug::detachedZValue() const
{
    return 100.0;
}

qreal BottlePlug::detachedRotation() const
{
    return 180.0;
}

int BottlePlug::rotationAnimationDuration() const
{
    return m_rotationAnimationDurationMs;
}

void BottlePlug::setRotationAnimationDuration(int durationMs)
{
    m_rotationAnimationDurationMs = qMax(0, durationMs);
}

void BottlePlug::mousePressEvent(QGraphicsSceneMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        if (isAttached()) {
            detachFromBottle();
        }
        setCursor(Qt::ClosedHandCursor);
    }

    LabObject::mousePressEvent(event);
}

void BottlePlug::mouseReleaseEvent(QGraphicsSceneMouseEvent* event)
{
    LabObject::mouseReleaseEvent(event);

    if (event->button() != Qt::LeftButton) {
        return;
    }

    Bottle* targetBottle = findBestSnapBottle();
    if (targetBottle) {
        attachToBottle(targetBottle);
    }

    setCursor(isAttached() ? Qt::PointingHandCursor : Qt::OpenHandCursor);
}

void BottlePlug::paint(QPainter* painter,
    const QStyleOptionGraphicsItem*,
    QWidget*)
{
    if (!painter) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    if (!m_pixmap.isNull()) {
        painter->drawPixmap(boundingRect().toAlignedRect(), m_pixmap);
    }
    else {
        painter->setPen(QPen(QColor(105, 92, 74), 1.5));
        painter->setBrush(QColor(188, 164, 126));
        painter->drawRoundedRect(boundingRect().adjusted(1.0, 1.0, -1.0, -1.0), 4.0, 4.0);
    }

    paintSelectionOutline(painter);
    painter->restore();
}

void BottlePlug::animateRotationTo(qreal targetRotation, bool animated)
{
    if (!animated || m_rotationAnimationDurationMs <= 0) {
        stopRotationAnimation();
        setRotation(targetRotation);
        return;
    }

    stopRotationAnimation();

    auto* animation = new QPropertyAnimation(this, "rotation", this);
    animation->setDuration(m_rotationAnimationDurationMs);
    animation->setStartValue(rotation());
    animation->setEndValue(targetRotation);
    animation->setEasingCurve(QEasingCurve::OutCubic);

    m_rotationAnimation = animation;
    connect(animation, &QPropertyAnimation::finished, this, [this, animation]() {
        if (m_rotationAnimation == animation) {
            m_rotationAnimation = nullptr;
        }
        animation->deleteLater();
    });
    animation->start();
}

void BottlePlug::stopRotationAnimation()
{
    if (!m_rotationAnimation) {
        return;
    }

    QPropertyAnimation* animation = m_rotationAnimation;
    m_rotationAnimation = nullptr;
    animation->stop();
    animation->deleteLater();
}

Bottle* BottlePlug::findBestSnapBottle() const
{
    if (!scene()) {
        return nullptr;
    }

    const QPointF tipPos = tipScenePos();
    Bottle* bestBottle = nullptr;
    qreal bestDistance = std::numeric_limits<qreal>::max();

    const QList<QGraphicsItem*> items = scene()->items();
    for (QGraphicsItem* item : items) {
        auto* bottle = dynamic_cast<Bottle*>(item);
        if (!bottle || !bottle->canAcceptPlug(this)) {
            continue;
        }

        const qreal distance = QLineF(tipPos, bottle->mouthScenePos()).length();
        if (distance <= bottle->snapRadius() && distance < bestDistance) {
            bestDistance = distance;
            bestBottle = bottle;
        }
    }

    return bestBottle;
}
