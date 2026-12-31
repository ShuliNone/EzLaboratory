#include "Bottle.h"
#include "BottleLabelItem.h"
#include "BottlePlug.h"

#include <QPainter>
#include <QStyleOptionGraphicsItem>

namespace
{
    constexpr qreal kLabwareScale = 1.5;

    constexpr qreal scaled(qreal value)
    {
        return value * kLabwareScale;
    }
}

Bottle::Bottle(const QString& objectType,
    const QString& displayName,
    const QString& bodyPixmapPath,
    const QString& plugPixmapPath,
    const QSizeF& objectSize,
    const QSizeF& plugSize,
    QGraphicsItem* parent)
    : LabObject(objectType, displayName, objectSize, parent)
    , ContainerRender()
    , m_mouthLocalPos(objectSize.width() * 0.5, objectSize.height() * 0.1)
    , m_plugCompatibilityType(objectType)
{
    setInnerBounds(QRectF(objectSize.width() * 0.1,
        objectSize.height() * 0.42,
        objectSize.width() * 0.8,
        objectSize.height() * 0.5));
    setBodyPixmapPath(bodyPixmapPath);
    m_labelItem = new BottleLabelItem(this);
    auto* plug = new BottlePlug(objectType + QStringLiteral("_plug"),
        displayName + QStringLiteral(" Plug"),
        plugPixmapPath,
        plugSize,
        nullptr);
    plug->setCompatibleBottleType(m_plugCompatibilityType);
    plug->attachToBottle(this);
    refreshGeometry();
}

Bottle::~Bottle() = default;

QString Bottle::bodyPixmapPath() const
{
    return m_bodyPixmapPath;
}

void Bottle::setBodyPixmapPath(const QString& path)
{
    if (m_bodyPixmapPath == path) {
        return;
    }

    m_bodyPixmapPath = path;
    m_bodyPixmap = QPixmap(m_bodyPixmapPath);
    update();
}

BottleLabelData Bottle::labelData() const
{
    return m_labelData;
}

void Bottle::setLabelData(const BottleLabelData& data)
{
    m_labelData = data;
    if (m_labelItem) {
        m_labelItem->setLabelData(m_labelData);
        refreshLabelGeometry();
    }
}

QPointF Bottle::labelOffset() const
{
    return m_labelOffset;
}

void Bottle::setLabelOffset(const QPointF& offset)
{
    if (m_labelOffset == offset) {
        return;
    }

    m_labelOffset = offset;
    refreshLabelGeometry();
}

BottlePlug* Bottle::plug() const
{
    return m_plug;
}

bool Bottle::hasPlug() const
{
    return m_plug != nullptr;
}

bool Bottle::isPlugged() const
{
    return hasPlug();
}

void Bottle::setPlugged(bool plugged)
{
    if (plugged == hasPlug()) {
        return;
    }

    if (!plugged && m_plug) {
        m_plug->detachFromBottle();
    }
}

bool Bottle::canAcceptPlug(const BottlePlug* plug) const
{
    if (!plug) {
        return false;
    }

    if (m_plug && m_plug != plug) {
        return false;
    }

    return plug->compatibleBottleType() == m_plugCompatibilityType;
}

void Bottle::setPlugReference(BottlePlug* plug)
{
    if (m_plug == plug) {
        return;
    }

    const bool wasPlugged = hasPlug();
    m_plug = plug;

    if (wasPlugged != hasPlug()) {
        emit pluggedChanged(hasPlug());
    }
    refreshPourEnabled();
}

void Bottle::clearPlugReference(BottlePlug* plug)
{
    if (m_plug != plug) {
        return;
    }

    m_plug = nullptr;
    refreshPourEnabled();
    emit pluggedChanged(false);
}

QPointF Bottle::plugLocalTopLeft(const BottlePlug* plug) const
{
    if (!plug) {
        return {};
    }

    return m_mouthLocalPos - plug->tipLocalPos();
}

bool Bottle::isInfiniteSource() const
{
    return m_infiniteSource;
}

void Bottle::setInfiniteSource(bool infinite)
{
    if (m_infiniteSource == infinite) {
        return;
    }

    m_infiniteSource = infinite;
    emit infiniteSourceChanged(m_infiniteSource);
}

QPointF Bottle::mouthLocalPos() const
{
    return m_mouthLocalPos;
}

QPointF Bottle::mouthScenePos() const
{
    return mapToScene(m_mouthLocalPos);
}

qreal Bottle::snapRadius() const
{
    return m_snapRadius;
}

QString Bottle::plugCompatibilityType() const
{
    return m_plugCompatibilityType;
}

void Bottle::paint(QPainter* painter,
    const QStyleOptionGraphicsItem*,
    QWidget*)
{
    if (!painter) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    if (!m_bodyPixmap.isNull()) {
        painter->drawPixmap(boundingRect().toAlignedRect(), m_bodyPixmap);
    }
    else {
        painter->setPen(QPen(QColor(84, 105, 120, 190), 1.8));
        painter->setBrush(QColor(235, 246, 255, 38));
        painter->drawRoundedRect(boundingRect().adjusted(1.0, 1.0, -1.0, -1.0), 6.0, 6.0);
    }

    paintSelectionOutline(painter);
    painter->restore();
}

void Bottle::setMouthLocalPos(const QPointF& position)
{
    if (m_mouthLocalPos == position) {
        return;
    }

    m_mouthLocalPos = position;
    refreshPlugGeometry();
    refreshPourGeometry();
}

void Bottle::setSnapRadius(qreal radius)
{
    m_snapRadius = qMax<qreal>(0.0, radius);
}

void Bottle::setInnerBounds(const QRectF& bounds)
{
    ContainerRender::setInnerBounds(bounds);
}

void Bottle::setInnerClipPath(const QPainterPath& path)
{
    ContainerRender::setInnerClipPath(path);
}

void Bottle::setPlugTipLocalPos(const QPointF& position)
{
    if (m_plug) {
        m_plug->setTipLocalPos(position);
        refreshPlugGeometry();
    }
}

void Bottle::setPlugCompatibilityType(const QString& objectType)
{
    if (m_plugCompatibilityType == objectType) {
        return;
    }

    m_plugCompatibilityType = objectType;
    if (m_plug) {
        m_plug->setCompatibleBottleType(m_plugCompatibilityType);
    }
}

void Bottle::setLabelGeometry(const QPointF& localPos, const QSizeF& logicalSize)
{
    m_labelLocalPos = localPos;
    m_labelLogicalSize = QSizeF(qMax<qreal>(0.0, logicalSize.width()),
        qMax<qreal>(0.0, logicalSize.height()));
    refreshLabelGeometry();
}

void Bottle::setLabelTemplatePath(const QString& templatePath)
{
    if (m_labelItem) {
        m_labelItem->setTemplatePath(templatePath);
    }
}

void Bottle::setShapeProfile(const QPainterPath& outerCollisionPath,
    const QPainterPath& contentVolumePath)
{
    setContainerCollisionPath(outerCollisionPath);
    m_inferredContentVolumePath = contentVolumePath;
    refreshLabelGeometry();
}

QPainterPath Bottle::inferredContentVolumePath() const
{
    return m_inferredContentVolumePath;
}

void Bottle::refreshGeometry()
{
    refreshRenderArea();
    refreshLabelGeometry();
    refreshPlugGeometry();
    refreshPourGeometry();
    refreshPourEnabled();
}

bool Bottle::isInfinitePourSource() const
{
    return isInfiniteSource();
}

void Bottle::onPourAttachmentChanged(bool attached)
{
    setLabelOffset(attached ? QPointF(scaled(50.0), 0.0) : QPointF());
}

void Bottle::refreshLabelGeometry()
{
    if (!m_labelItem) {
        return;
    }

    m_labelItem->setPos(m_labelLocalPos + m_labelOffset);
    m_labelItem->setLogicalSize(m_labelLogicalSize);
    QPainterPath clip = containerCollisionPath();
    if (clip.isEmpty()) {
        clip.addRect(boundingRect());
    }
    m_labelItem->setParentClipPath(clip);
}

void Bottle::refreshPlugGeometry()
{
    if (!m_plug) {
        return;
    }

    m_plug->setPos(plugLocalTopLeft(m_plug));
}

void Bottle::refreshPourGeometry()
{
    const QSizeF size = objectSize();
    const QSizeF anchorSize(
        qBound<qreal>(scaled(24.0), size.width() * 0.42, scaled(44.0)),
        qBound<qreal>(scaled(18.0), size.height() * 0.12, scaled(28.0)));
    const QRectF mouthRect(
        m_mouthLocalPos.x() - anchorSize.width() * 0.5,
        m_mouthLocalPos.y() - anchorSize.height() * 0.5,
        anchorSize.width(),
        anchorSize.height());

    ContainerRender::PourGeometry geometry = pourGeometry();
    geometry.maxRotationDeg = 78.0;
    geometry.pourer.anchor.localRect = mouthRect;
    geometry.pourer.detectionArea.localRect = QRectF(
        mouthRect.left() - anchorSize.width() * 0.5,
        qMax<qreal>(0.0, mouthRect.top() - anchorSize.height()),
        anchorSize.width() * 2.0,
        anchorSize.height() * 3.0);
    geometry.pourer.detectionArea.side = ContainerRender::PourSide::Left;

    geometry.receiver.anchor.localRect = mouthRect;
    geometry.receiver.anchor.enabled = false;
    geometry.receiver.detectionArea.localRect = geometry.pourer.detectionArea.localRect;
    geometry.receiver.detectionArea.side = ContainerRender::PourSide::Right;
    geometry.receiver.detectionArea.enabled = false;
    setPourGeometry(geometry);
}

void Bottle::refreshPourEnabled()
{
    setPourEnabled(!hasPlug());
}
