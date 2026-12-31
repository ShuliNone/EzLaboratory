#include "ContainerRender.h"

#include "ReactionVessel.h"
#include "SubstanceObject/LiquidContainer.h"

#include <QGraphicsObject>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QCursor>
#include <QLineF>
#include <QPainter>

#include <functional>
#include <limits>

namespace
{
    qreal nonNegative(qreal value)
    {
        return qMax<qreal>(0.0, value);
    }

    qreal normalizedRatio(qreal value)
    {
        return qBound<qreal>(0.0, value, 1.0);
    }

    qreal liquidTransferAmountForPourRatio(qreal ratio)
    {
        return qMin<qreal>(0.5, 0.5 * normalizedRatio(ratio));
    }

    qreal totalAmount(const QList<StoredSubstance>& substances)
    {
        qreal total = 0.0;
        for (const StoredSubstance& substance : substances) {
            total += normalizedRatio(substance.amountRatio);
        }

        return total;
    }

    ContainerRender::PourAnchor normalizedAnchor(ContainerRender::PourAnchor anchor)
    {
        anchor.localRect = anchor.localRect.normalized();
        return anchor;
    }

    ContainerRender::PourDetectionArea normalizedDetectionArea(
        ContainerRender::PourDetectionArea area)
    {
        area.localRect = area.localRect.normalized();
        return area;
    }

    ContainerRender::PourEndpoint normalizedEndpoint(ContainerRender::PourEndpoint endpoint)
    {
        endpoint.anchor = normalizedAnchor(endpoint.anchor);
        endpoint.detectionArea = normalizedDetectionArea(endpoint.detectionArea);
        return endpoint;
    }

    ContainerRender::PourGeometry normalizedGeometry(ContainerRender::PourGeometry geometry)
    {
        geometry.pourer = normalizedEndpoint(geometry.pourer);
        geometry.receiver = normalizedEndpoint(geometry.receiver);
        geometry.maxRotationDeg = nonNegative(geometry.maxRotationDeg);
        return geometry;
    }

    ContainerRender::PourEndpoint& endpointForRole(ContainerRender::PourGeometry& geometry,
        ContainerRender::PourRole role)
    {
        if (role == ContainerRender::PourRole::Pourer) {
            return geometry.pourer;
        }

        return geometry.receiver;
    }

    const ContainerRender::PourEndpoint& endpointForRole(
        const ContainerRender::PourGeometry& geometry,
        ContainerRender::PourRole role)
    {
        if (role == ContainerRender::PourRole::Pourer) {
            return geometry.pourer;
        }

        return geometry.receiver;
    }

    const QGraphicsItem* graphicsItemFor(const ContainerRender* render)
    {
        return dynamic_cast<const QGraphicsItem*>(render);
    }

    QGraphicsItem* graphicsItemFor(ContainerRender* render)
    {
        return dynamic_cast<QGraphicsItem*>(render);
    }

    QGraphicsObject* graphicsObjectFor(ContainerRender* render)
    {
        return dynamic_cast<QGraphicsObject*>(render);
    }

    ContainerRender* containerRenderFor(QGraphicsItem* item)
    {
        return dynamic_cast<ContainerRender*>(item);
    }

    ContainerRender* containerRenderForItemOrParent(QGraphicsItem* item)
    {
        for (QGraphicsItem* current = item; current; current = current->parentItem()) {
            if (ContainerRender* render = containerRenderFor(current)) {
                return render;
            }
        }

        return nullptr;
    }

    bool endpointEnabled(const ContainerRender::PourEndpoint& endpoint)
    {
        return endpoint.anchor.enabled
            && endpoint.detectionArea.enabled
            && !endpoint.anchor.localRect.isEmpty()
            && !endpoint.detectionArea.localRect.isEmpty();
    }

    class PourHandleItem : public QGraphicsObject
    {
    public:
        using DragCallback = std::function<void()>;
        using RatioCallback = std::function<void(qreal)>;

        explicit PourHandleItem(QGraphicsItem* parent = nullptr)
            : QGraphicsObject(parent)
        {
            setAcceptedMouseButtons(Qt::LeftButton);
            setCursor(Qt::OpenHandCursor);
            setZValue(10000.0);
        }

        QRectF boundingRect() const override
        {
            const qreal topLocal = m_trackTopY - pos().y();
            const qreal bottomLocal = m_trackBottomY - pos().y();
            const QRectF handleRect(-m_size * 0.5, -m_size * 0.5, m_size, m_size);
            const QRectF trackRect(-2.0, topLocal, 4.0, bottomLocal - topLocal);
            return handleRect.united(trackRect).adjusted(-2.0, -2.0, 2.0, 2.0);
        }

        void paint(QPainter* painter,
            const QStyleOptionGraphicsItem*,
            QWidget*) override
        {
            if (!painter) {
                return;
            }

            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);

            if (m_trackVisible) {
                const qreal topLocal = m_trackTopY - pos().y();
                const qreal bottomLocal = m_trackBottomY - pos().y();
                painter->setPen(QPen(QColor(120, 120, 120), 1.5, Qt::DashLine));
                painter->drawLine(QPointF(0.0, topLocal), QPointF(0.0, bottomLocal));
            }

            const QRectF handleRect(-m_size * 0.5, -m_size * 0.5, m_size, m_size);
            painter->setPen(QPen(QColor(70, 70, 70), 1.5));
            painter->setBrush(QBrush(QColor(250, 250, 250)));
            painter->drawEllipse(handleRect);

            QPainterPath mark;
            mark.moveTo(-3.0, -4.0);
            mark.lineTo(4.0, 0.0);
            mark.lineTo(-3.0, 4.0);
            painter->setPen(Qt::NoPen);
            painter->setBrush(QBrush(QColor(70, 70, 70)));
            painter->drawPath(mark);

            painter->restore();
        }

        void setTrackGeometry(qreal x, qreal topY, qreal bottomY)
        {
            prepareGeometryChange();
            m_trackX = x;
            m_trackTopY = qMin(topY, bottomY);
            m_trackBottomY = qMax(topY, bottomY);
            updatePosFromRatio();
        }

        void setRatio(qreal ratio)
        {
            m_ratio = qBound<qreal>(0.0, ratio, 1.0);
            updatePosFromRatio();
            update();
        }

        qreal ratio() const
        {
            return m_ratio;
        }

        void setTrackVisible(bool visible)
        {
            if (m_trackVisible == visible) {
                return;
            }

            prepareGeometryChange();
            m_trackVisible = visible;
            update();
        }

        DragCallback onDragStarted;
        DragCallback onDragFinished;
        RatioCallback onRatioChanged;

    protected:
        void mousePressEvent(QGraphicsSceneMouseEvent* event) override
        {
            setCursor(Qt::ClosedHandCursor);
            if (onDragStarted) {
                onDragStarted();
            }
            event->accept();
        }

        void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override
        {
            const qreal clampedY = qBound(m_trackTopY, event->scenePos().y(), m_trackBottomY);
            const qreal height = m_trackBottomY - m_trackTopY;
            qreal nextRatio = 0.0;
            if (height > 1e-6) {
                nextRatio = (m_trackBottomY - clampedY) / height;
            }

            setRatio(nextRatio);
            if (onRatioChanged) {
                onRatioChanged(m_ratio);
            }
            event->accept();
        }

        void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override
        {
            setCursor(Qt::OpenHandCursor);
            if (onDragFinished) {
                onDragFinished();
            }
            event->accept();
        }

    private:
        void updatePosFromRatio()
        {
            const qreal y = m_trackBottomY - (m_trackBottomY - m_trackTopY) * m_ratio;
            setPos(m_trackX, y);
        }

        qreal m_trackX = 0.0;
        qreal m_trackTopY = 0.0;
        qreal m_trackBottomY = 0.0;
        qreal m_ratio = 0.0;
        qreal m_size = 18.0;
        bool m_trackVisible = false;
    };

    PourHandleItem* pourHandleFor(QGraphicsObject* object)
    {
        return dynamic_cast<PourHandleItem*>(object);
    }
}

ContainerRender::ContainerRender()
    : m_pourGeometry(defaultPourGeometry(QRectF()))
{
}

ContainerRender::~ContainerRender()
{
    if (m_pourHandleItem) {
        delete m_pourHandleItem.data();
    }
}

QPainterPath ContainerRender::containerCollisionPath() const
{
    return m_containerCollisionPath;
}

void ContainerRender::setContainerCollisionPath(const QPainterPath& path)
{
    m_containerCollisionPath = path;
}

QRectF ContainerRender::innerBounds() const
{
    return m_innerBounds;
}

QPainterPath ContainerRender::innerClipPath() const
{
    if (!m_innerClipPath.isEmpty()) {
        return m_innerClipPath;
    }

    return defaultInnerClipPath();
}

RenderObject::Area ContainerRender::renderArea(MatterState state) const
{
    RenderObject::Area result = area();
    if (result.isEmpty()) {
        result.bounds = innerBounds();
        result.clipPath = innerClipPath();
        result.collisionPath = result.clipPath;
    }

    return adjustedRenderArea(state, result);
}

bool ContainerRender::pourEnabled() const
{
    return m_pourEnabled;
}

void ContainerRender::setPourEnabled(bool enabled)
{
    if (m_pourEnabled == enabled) {
        return;
    }

    m_pourEnabled = enabled;
    if (!m_pourEnabled) {
        detachPour();
    }
}

bool ContainerRender::pourAttached() const
{
    return attachedPourReceiver() != nullptr;
}

ContainerRender* ContainerRender::attachedPourReceiver() const
{
    return containerRenderFor(m_attachedPourReceiverItem.data());
}

bool ContainerRender::hasAttachedPourer() const
{
    return attachedPourer() != nullptr;
}

ContainerRender* ContainerRender::attachedPourer() const
{
    return containerRenderFor(m_attachedPourerItem.data());
}

qreal ContainerRender::pourRatio() const
{
    return m_pourRatio;
}

void ContainerRender::setPourRatio(qreal ratio)
{
    const qreal nextRatio = qBound<qreal>(0.0, ratio, 1.0);
    if (qFuzzyCompare(m_pourRatio + 1.0, nextRatio + 1.0)) {
        return;
    }

    m_pourRatio = nextRatio;
    if (pourAttached()) {
        applyPourAttachmentTransform();
    }
}

void ContainerRender::detachPour()
{
    if (ContainerRender* pourer = attachedPourer()) {
        pourer->detachPour();
        return;
    }

    if (!pourAttached() && qFuzzyIsNull(m_pourRatio)) {
        m_attachedPourerItem.clear();
        hidePourHandle();
        return;
    }

    ContainerRender* receiver = attachedPourReceiver();
    if (receiver && receiver->attachedPourer() == this) {
        receiver->onPourPreviewChanged(this, 0.0);
        receiver->m_attachedPourerItem.clear();
        receiver->hidePourHandle();
    }

    m_attachedPourReceiverItem.clear();
    m_attachedPourerItem.clear();
    m_pourRatio = 0.0;
    onPourAttachmentChanged(false);

    QGraphicsItem* item = graphicsItemFor(this);
    if (!item) {
        m_hasSavedPourZValue = false;
        return;
    }

    m_updatingPourTransform = true;
    item->setRotation(0.0);
    if (m_hasSavedPourZValue) {
        item->setZValue(m_savedPourZValue);
    }
    m_updatingPourTransform = false;
    m_hasSavedPourZValue = false;
    hidePourHandle();
}

void ContainerRender::updatePourInteraction()
{
    if (m_updatingPourTransform) {
        return;
    }

    if (!m_pourEnabled) {
        detachPour();
        return;
    }

    if (ContainerRender* pourer = attachedPourer()) {
        if (!canKeepPourerAttached(pourer)) {
            pourer->detachPour();
            return;
        }

        if (isItemUserGrabbed()) {
            pourer->detachPour();
            return;
        }

        refreshPourHandleGeometry();
        pourer->applyPourAttachmentTransform();
        return;
    }

    if (pourAttached()) {
        ContainerRender* receiver = attachedPourReceiver();
        if (!receiver
            || receiver->attachedPourer() != this
            || !receiver->canKeepPourerAttached(this)) {
            detachPour();
            return;
        }

        if (isItemUserGrabbed()) {
            const QRectF sourceAnchor = pourAnchorSceneRect(PourRole::Pourer);
            const QRectF receiverAnchor = receiver->pourAnchorSceneRect(PourRole::Receiver);
            const QRectF receiverDetection = receiver->pourDetectionAreaSceneRect(PourRole::Receiver);
            if (!sourceAnchor.intersects(receiverDetection)
                && !sourceAnchor.intersects(receiverAnchor)) {
                detachPour();
                return;
            }
        }

        applyPourAttachmentTransform();
        return;
    }

    if (isItemUserGrabbed()) {
        if (ContainerRender* receiver = findBestPourReceiverForDraggedPourer()) {
            receiver->attachPourer(this);
        }
        return;
    }

    if (ContainerRender* pourer = findDraggedPourerForReceiver()) {
        attachPourer(pourer);
    }
}

ContainerRender::PourGeometry ContainerRender::pourGeometry() const
{
    return m_pourGeometry;
}

void ContainerRender::setPourGeometry(const PourGeometry& geometry)
{
    m_pourGeometry = normalizedGeometry(geometry);
}

ContainerRender::PourEndpoint ContainerRender::pourEndpoint(PourRole role) const
{
    return endpointForRole(m_pourGeometry, role);
}

void ContainerRender::setPourEndpoint(PourRole role, const PourEndpoint& endpoint)
{
    endpointForRole(m_pourGeometry, role) = normalizedEndpoint(endpoint);
}

ContainerRender::PourAnchor ContainerRender::pourAnchor(PourRole role) const
{
    return pourEndpoint(role).anchor;
}

void ContainerRender::setPourAnchor(PourRole role, const PourAnchor& anchor)
{
    endpointForRole(m_pourGeometry, role).anchor = normalizedAnchor(anchor);
}

QPointF ContainerRender::pourAnchorScenePos(PourRole role) const
{
    const QPointF localCenter = pourAnchor(role).localRect.center();
    if (const QGraphicsItem* item = graphicsItemFor(this)) {
        return item->mapToScene(localCenter);
    }

    return localCenter;
}

QRectF ContainerRender::pourAnchorSceneRect(PourRole role) const
{
    const QRectF localRect = pourAnchor(role).localRect;
    if (const QGraphicsItem* item = graphicsItemFor(this)) {
        return item->mapRectToScene(localRect);
    }

    return localRect;
}

ContainerRender::PourDetectionArea ContainerRender::pourDetectionArea(PourRole role) const
{
    return pourEndpoint(role).detectionArea;
}

void ContainerRender::setPourDetectionArea(PourRole role, const PourDetectionArea& area)
{
    endpointForRole(m_pourGeometry, role).detectionArea = normalizedDetectionArea(area);
}

QRectF ContainerRender::pourDetectionAreaSceneRect(PourRole role) const
{
    const QRectF localRect = pourDetectionArea(role).localRect;
    if (const QGraphicsItem* item = graphicsItemFor(this)) {
        return item->mapRectToScene(localRect);
    }

    return localRect;
}

qreal ContainerRender::maxPourRotationDeg() const
{
    return m_pourGeometry.maxRotationDeg;
}

void ContainerRender::setMaxPourRotationDeg(qreal degrees)
{
    m_pourGeometry.maxRotationDeg = nonNegative(degrees);
}

void ContainerRender::setInnerBounds(const QRectF& bounds)
{
    m_innerBounds = bounds.normalized();
    refreshRenderArea();
}

void ContainerRender::setInnerClipPath(const QPainterPath& path)
{
    m_innerClipPath = path;
    refreshRenderArea();
}

void ContainerRender::setInnerArea(const QRectF& bounds, const QPainterPath& clipPath)
{
    m_innerBounds = bounds.normalized();
    m_innerClipPath = clipPath;
    refreshRenderArea();
}

void ContainerRender::refreshRenderArea()
{
    RenderObject::Area containerArea;
    containerArea.bounds = innerBounds();
    containerArea.clipPath = innerClipPath();
    containerArea.collisionPath = containerArea.clipPath;
    setArea(containerArea);

    if (!m_innerBounds.isEmpty()
        && m_pourGeometry.pourer.anchor.localRect.isEmpty()
        && m_pourGeometry.receiver.anchor.localRect.isEmpty()) {
        m_pourGeometry = defaultPourGeometry(m_innerBounds);
    }
}

QPainterPath ContainerRender::defaultInnerClipPath() const
{
    QPainterPath path;
    if (!m_innerBounds.isEmpty()) {
        path.addRect(m_innerBounds);
    }
    return path;
}

RenderObject::Area ContainerRender::adjustedRenderArea(MatterState,
    const RenderObject::Area& baseArea) const
{
    return baseArea;
}

bool ContainerRender::isInfinitePourSource() const
{
    return false;
}

void ContainerRender::onPourAttachmentChanged(bool)
{
}

void ContainerRender::onPourPreviewChanged(ContainerRender*, qreal)
{
}

ContainerRender::PourGeometry ContainerRender::defaultPourGeometry(const QRectF& bounds)
{
    const QRectF normalized = bounds.normalized();
    const qreal width = nonNegative(normalized.width());
    const qreal height = nonNegative(normalized.height());
    const qreal zoneHeight = qMax<qreal>(height, 24.0);
    const qreal zoneWidth = qBound<qreal>(12.0, width * 0.18, 32.0);
    const QSizeF anchorSize(qBound<qreal>(18.0, width * 0.24, 40.0),
        qBound<qreal>(16.0, height * 0.16, 30.0));
    const qreal anchorY = normalized.top();

    PourGeometry geometry;
    geometry.pourer.anchor.localRect = QRectF(
        normalized.left() - anchorSize.width(),
        anchorY - anchorSize.height() * 0.5,
        anchorSize.width(),
        anchorSize.height());
    geometry.pourer.detectionArea.localRect = QRectF(
        normalized.left() - zoneWidth,
        normalized.top(),
        zoneWidth,
        zoneHeight);
    geometry.pourer.detectionArea.side = PourSide::Left;

    geometry.receiver.anchor.localRect = QRectF(
        normalized.right(),
        anchorY - anchorSize.height() * 0.5,
        anchorSize.width(),
        anchorSize.height());
    geometry.receiver.detectionArea.localRect = QRectF(
        normalized.right(),
        normalized.top(),
        zoneWidth,
        zoneHeight);
    geometry.receiver.detectionArea.side = PourSide::Right;

    return normalizedGeometry(geometry);
}

ContainerRender* ContainerRender::findBestPourReceiverForDraggedPourer() const
{
    const QGraphicsItem* item = graphicsItemFor(this);
    if (!item || !item->scene()) {
        return nullptr;
    }

    if (!isItemUserGrabbed()) {
        return nullptr;
    }

    ContainerRender* bestReceiver = nullptr;
    qreal bestScore = std::numeric_limits<qreal>::max();

    const QList<QGraphicsItem*> items = item->scene()->items();
    for (QGraphicsItem* sceneItem : items) {
        if (sceneItem == item) {
            continue;
        }

        ContainerRender* receiver = containerRenderFor(sceneItem);
        if (!receiver || !receiver->canAttachPourer(this)) {
            continue;
        }

        const qreal score = receiver->pourAttachmentScore(this);
        if (score < bestScore) {
            bestScore = score;
            bestReceiver = receiver;
        }
    }

    return bestReceiver;
}

ContainerRender* ContainerRender::findDraggedPourerForReceiver() const
{
    const QGraphicsItem* item = graphicsItemFor(this);
    if (!item || !item->scene()) {
        return nullptr;
    }

    QGraphicsItem* grabbedItem = item->scene()->mouseGrabberItem();
    ContainerRender* pourer = containerRenderForItemOrParent(grabbedItem);
    if (canAttachPourer(pourer)) {
        return pourer;
    }

    return nullptr;
}

bool ContainerRender::canAttachPourer(const ContainerRender* pourer) const
{
    if (!pourer || pourer == this || !m_pourEnabled || !pourer->m_pourEnabled) {
        return false;
    }

    if (pourAttached() || pourer->hasAttachedPourer()) {
        return false;
    }

    if (hasAttachedPourer() && attachedPourer() != pourer) {
        return false;
    }

    if (pourer->pourAttached() && pourer->attachedPourReceiver() != this) {
        return false;
    }

    if (!pourer->isItemUserGrabbed()) {
        return false;
    }

    return canKeepPourerAttached(pourer);
}

bool ContainerRender::canKeepPourerAttached(const ContainerRender* pourer) const
{
    if (!pourer || pourer == this || !m_pourEnabled || !pourer->m_pourEnabled) {
        return false;
    }

    const PourEndpoint receiverEndpoint = pourEndpoint(PourRole::Receiver);
    const PourEndpoint pourerEndpoint = pourer->pourEndpoint(PourRole::Pourer);
    if (!endpointEnabled(receiverEndpoint) || !endpointEnabled(pourerEndpoint)) {
        return false;
    }

    const QRectF pourerAnchor = pourer->pourAnchorSceneRect(PourRole::Pourer);
    const QRectF receiverAnchor = pourAnchorSceneRect(PourRole::Receiver);
    const QRectF receiverDetection = pourDetectionAreaSceneRect(PourRole::Receiver);
    if (pourerAnchor.isEmpty() || receiverAnchor.isEmpty() || receiverDetection.isEmpty()) {
        return false;
    }

    const QRectF relaxedReceiverAnchor = receiverAnchor.adjusted(-2.0, -2.0, 2.0, 2.0);
    return pourerAnchor.intersects(receiverDetection)
        || pourerAnchor.intersects(relaxedReceiverAnchor);
}

qreal ContainerRender::pourAttachmentScore(const ContainerRender* pourer) const
{
    if (!pourer) {
        return std::numeric_limits<qreal>::max();
    }

    return QLineF(pourer->pourAnchorSceneRect(PourRole::Pourer).center(),
        pourAnchorSceneRect(PourRole::Receiver).center()).length();
}

void ContainerRender::attachPourer(ContainerRender* pourer)
{
    if (!canAttachPourer(pourer)) {
        return;
    }

    QGraphicsItem* pourerItem = graphicsItemFor(pourer);
    QGraphicsObject* pourerObject = graphicsObjectFor(pourer);
    QGraphicsObject* receiverObject = graphicsObjectFor(this);
    if (!pourerItem || !pourerObject || !receiverObject) {
        return;
    }

    if (!pourer->m_hasSavedPourZValue) {
        pourer->m_savedPourZValue = pourerItem->zValue();
        pourer->m_hasSavedPourZValue = true;
    }

    m_attachedPourerItem = pourerObject;
    pourer->m_attachedPourReceiverItem = receiverObject;
    pourer->m_pourRatio = 0.0;
    pourer->onPourAttachmentChanged(true);

    ensurePourHandle();
    refreshPourHandleGeometry();
    if (auto* handle = pourHandleFor(m_pourHandleItem.data())) {
        handle->setRatio(0.0);
        handle->setTrackVisible(false);
        handle->show();
    }

    pourer->applyPourAttachmentTransform();
}

void ContainerRender::applyPourAttachmentTransform()
{
    ContainerRender* receiver = attachedPourReceiver();
    QGraphicsItem* item = graphicsItemFor(this);
    QGraphicsItem* receiverItem = graphicsItemFor(receiver);
    if (!receiver || !item || !receiverItem) {
        detachPour();
        return;
    }

    const QPointF pivotLocal = pourAnchor(PourRole::Pourer).localRect.center();
    const QPointF targetScene = receiver->pourAnchorScenePos(PourRole::Receiver);
    const qreal direction = receiver->pourDetectionArea(PourRole::Receiver).side == PourSide::Right
        ? -1.0
        : 1.0;
    const qreal angle = direction * maxPourRotationDeg() * m_pourRatio;

    m_updatingPourTransform = true;
    item->setTransformOriginPoint(pivotLocal);
    item->setPos(targetScene - pivotLocal);
    item->setRotation(angle);
    item->setZValue(qMax(item->zValue(), receiverItem->zValue() + 10.0));
    m_updatingPourTransform = false;

    receiver->refreshPourHandleGeometry();
}

void ContainerRender::refreshPourHandleGeometry()
{
    if (!hasAttachedPourer()) {
        hidePourHandle();
        return;
    }

    ensurePourHandle();
    auto* handle = pourHandleFor(m_pourHandleItem.data());
    QGraphicsItem* item = graphicsItemFor(this);
    if (!handle || !item || !item->scene()) {
        return;
    }

    if (!handle->scene()) {
        item->scene()->addItem(handle);
    }

    const QRectF sceneBounds = item->sceneBoundingRect();
    const QPointF anchor = pourAnchorScenePos(PourRole::Receiver);
    const qreal sideSign = pourDetectionArea(PourRole::Receiver).side == PourSide::Right
        ? 1.0
        : -1.0;
    const qreal sideOffset = qMax<qreal>(48.0, sceneBounds.width() * 0.42);
    const qreal x = anchor.x() + sideSign * sideOffset;
    const qreal topY = anchor.y() + 6.0;
    qreal bottomY = sceneBounds.bottom() - 18.0;
    if (bottomY < topY + 36.0) {
        bottomY = topY + 36.0;
    }

    handle->setTrackGeometry(x, topY, bottomY);
    handle->setZValue(10000.0);
    handle->show();
}

void ContainerRender::ensurePourHandle()
{
    if (m_pourHandleItem) {
        return;
    }

    auto* handle = new PourHandleItem();
    handle->onDragStarted = [this]() {
        beginPourHandleDrag();
    };
    handle->onRatioChanged = [this](qreal ratio) {
        changePourHandleRatio(ratio);
    };
    handle->onDragFinished = [this]() {
        finishPourHandleDrag();
    };
    handle->hide();
    m_pourHandleItem = handle;
}

void ContainerRender::hidePourHandle()
{
    auto* handle = pourHandleFor(m_pourHandleItem.data());
    if (!handle) {
        return;
    }

    handle->setRatio(0.0);
    handle->setTrackVisible(false);
    handle->hide();
}

void ContainerRender::beginPourHandleDrag()
{
    auto* handle = pourHandleFor(m_pourHandleItem.data());
    if (handle && hasAttachedPourer()) {
        handle->setTrackVisible(true);
    }
}

void ContainerRender::changePourHandleRatio(qreal ratio)
{
    if (ContainerRender* pourer = attachedPourer()) {
        pourer->setPourRatio(ratio);
        onPourPreviewChanged(pourer, previewLiquidTransferFrom(pourer, ratio));
    }
}

void ContainerRender::finishPourHandleDrag()
{
    if (ContainerRender* pourer = attachedPourer()) {
        commitLiquidTransferFrom(pourer, pourer->pourRatio());
        pourer->setPourRatio(0.0);
        onPourPreviewChanged(pourer, 0.0);
    }

    if (auto* handle = pourHandleFor(m_pourHandleItem.data())) {
        handle->setRatio(0.0);
        handle->setTrackVisible(false);
    }
}

qreal ContainerRender::previewLiquidTransferFrom(const ContainerRender* pourer, qreal pourRatio) const
{
    if (!pourer || pourer == this) {
        return 0.0;
    }

    auto* source = dynamic_cast<const LiquidContainer*>(pourer);
    auto* receiver = dynamic_cast<const ReactionVessel*>(this);
    if (!source || !receiver || !source->hasLiquid()) {
        return 0.0;
    }

    const qreal sourceTotal = totalAmount(source->liquids());
    if (sourceTotal <= 0.0) {
        return 0.0;
    }

    qreal totalRequest = liquidTransferAmountForPourRatio(pourRatio);
    if (!pourer->isInfinitePourSource()) {
        totalRequest = qMin(totalRequest, sourceTotal);
    }

    if (totalRequest <= 0.0 || !receiver->canAccept(MatterState::Liquid, totalRequest)) {
        return 0.0;
    }

    return totalRequest;
}

qreal ContainerRender::commitLiquidTransferFrom(ContainerRender* pourer, qreal pourRatio)
{
    if (!pourer || pourer == this) {
        return 0.0;
    }

    auto* source = dynamic_cast<LiquidContainer*>(pourer);
    auto* receiver = dynamic_cast<ReactionVessel*>(this);
    if (!source || !receiver || !source->hasLiquid()) {
        return 0.0;
    }

    const QList<StoredSubstance> sourceLiquids = source->liquids();
    const qreal sourceTotal = totalAmount(sourceLiquids);
    if (sourceTotal <= 0.0) {
        return 0.0;
    }

    const bool infiniteSource = pourer->isInfinitePourSource();
    qreal totalRequest = liquidTransferAmountForPourRatio(pourRatio);
    if (!infiniteSource) {
        totalRequest = qMin(totalRequest, sourceTotal);
    }

    if (totalRequest <= 0.0 || !receiver->canAccept(MatterState::Liquid, totalRequest)) {
        return 0.0;
    }

    qreal totalAccepted = 0.0;
    for (const StoredSubstance& liquid : sourceLiquids) {
        const qreal sourceAmount = normalizedRatio(liquid.amountRatio);
        if (sourceAmount <= 0.0) {
            continue;
        }

        StoredSubstance poured = liquid;
        const qreal requestedAmount = totalRequest * (sourceAmount / sourceTotal);
        poured.amountRatio = infiniteSource
            ? requestedAmount
            : qMin(requestedAmount, sourceAmount);
        if (poured.amountRatio <= 0.0) {
            continue;
        }

        const qreal accepted = receiver->addContent(MatterState::Liquid, poured);
        if (accepted <= 0.0) {
            continue;
        }

        totalAccepted += accepted;
        if (!infiniteSource) {
            source->setLiquidAmountRatio(liquid.chemicalId,
                source->liquidAmountRatio(liquid.chemicalId) - accepted);
        }
    }

    return totalAccepted;
}

bool ContainerRender::isItemUserGrabbed() const
{
    const QGraphicsItem* item = graphicsItemFor(this);
    if (!item || !item->scene()) {
        return false;
    }

    for (QGraphicsItem* grabbed = item->scene()->mouseGrabberItem();
         grabbed;
         grabbed = grabbed->parentItem()) {
        if (grabbed == item) {
            return true;
        }
    }

    return false;
}
