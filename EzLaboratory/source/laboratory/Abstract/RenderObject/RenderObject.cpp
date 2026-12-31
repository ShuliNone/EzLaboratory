#include "RenderObject.h"

bool RenderObject::Area::isEmpty() const
{
    return bounds.isEmpty() && clipPath.isEmpty() && collisionPath.isEmpty();
}

QPainterPath RenderObject::Area::effectiveClipPath() const
{
    if (!clipPath.isEmpty()) {
        return clipPath;
    }

    QPainterPath path;
    if (!bounds.isEmpty()) {
        path.addRect(bounds);
    }
    return path;
}

QPainterPath RenderObject::Area::effectiveCollisionPath() const
{
    if (!collisionPath.isEmpty()) {
        return collisionPath;
    }

    return effectiveClipPath();
}

QRectF RenderObject::Area::visualBounds() const
{
    QRectF rect = bounds.normalized();

    if (!clipPath.isEmpty()) {
        rect = rect.united(clipPath.controlPointRect());
    }

    if (!collisionPath.isEmpty()) {
        rect = rect.united(collisionPath.controlPointRect());
    }

    return rect.normalized();
}

RenderObject::RenderObject() = default;

RenderObject::~RenderObject() = default;

RenderObject::Area RenderObject::area() const
{
    return m_area;
}

void RenderObject::setArea(const Area& area)
{
    onAreaAboutToChange();
    m_area = area;
    onAreaChanged();
}

QRectF RenderObject::contentBounds() const
{
    return m_area.bounds;
}

void RenderObject::setContentBounds(const QRectF& bounds)
{
    Area next = m_area;
    next.bounds = bounds.normalized();
    setArea(next);
}

QPainterPath RenderObject::clipPath() const
{
    return m_area.clipPath;
}

void RenderObject::setClipPath(const QPainterPath& path)
{
    Area next = m_area;
    next.clipPath = path;
    setArea(next);
}

QPainterPath RenderObject::collisionPath() const
{
    return m_area.collisionPath;
}

void RenderObject::setCollisionPath(const QPainterPath& path)
{
    Area next = m_area;
    next.collisionPath = path;
    setArea(next);
}

bool RenderObject::clipEnabled() const
{
    return m_clipEnabled;
}

void RenderObject::setClipEnabled(bool enabled)
{
    if (m_clipEnabled == enabled) {
        return;
    }

    m_clipEnabled = enabled;
    onClipEnabledChanged(m_clipEnabled);
}

QRectF RenderObject::renderBoundingRect() const
{
    return m_area.visualBounds();
}

bool RenderObject::containsCollisionPoint(const QPointF& localPoint) const
{
    const QPainterPath path = effectiveCollisionPath();
    if (!path.isEmpty()) {
        return path.contains(localPoint);
    }

    return renderBoundingRect().contains(localPoint);
}

void RenderObject::stepSimulation(qreal deltaSeconds)
{
    if (deltaSeconds <= 0.0) {
        return;
    }

    onSimulationStep(deltaSeconds);
}

void RenderObject::applyClip(QPainter* painter) const
{
    if (!painter || !m_clipEnabled) {
        return;
    }

    const QPainterPath clip = effectiveClipPath();
    if (!clip.isEmpty()) {
        painter->setClipPath(clip, Qt::IntersectClip);
    }
}

void RenderObject::onAreaAboutToChange()
{
}

void RenderObject::onAreaChanged()
{
}

void RenderObject::onClipEnabledChanged(bool)
{
}

void RenderObject::onSimulationStep(qreal)
{
}

QPainterPath RenderObject::effectiveClipPath() const
{
    return m_area.effectiveClipPath();
}

QPainterPath RenderObject::effectiveCollisionPath() const
{
    return m_area.effectiveCollisionPath();
}
