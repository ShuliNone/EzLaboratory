#pragma once

#include <QPainterPath>
#include <QPainter>
#include <QPointF>
#include <QRectF>

class RenderObject
{
public:
    struct Area
    {
        QRectF bounds;
        QPainterPath clipPath;
        QPainterPath collisionPath;

        bool isEmpty() const;
        QPainterPath effectiveClipPath() const;
        QPainterPath effectiveCollisionPath() const;
        QRectF visualBounds() const;
    };

    RenderObject();
    virtual ~RenderObject();

    Area area() const;
    void setArea(const Area& area);

    QRectF contentBounds() const;
    void setContentBounds(const QRectF& bounds);

    QPainterPath clipPath() const;
    void setClipPath(const QPainterPath& path);

    QPainterPath collisionPath() const;
    void setCollisionPath(const QPainterPath& path);

    bool clipEnabled() const;
    void setClipEnabled(bool enabled);

    QRectF renderBoundingRect() const;
    bool containsCollisionPoint(const QPointF& localPoint) const;
    void stepSimulation(qreal deltaSeconds);
    void applyClip(QPainter* painter) const;

protected:
    virtual void onAreaAboutToChange();
    virtual void onAreaChanged();
    virtual void onClipEnabledChanged(bool enabled);
    virtual void onSimulationStep(qreal deltaSeconds);

    virtual QPainterPath effectiveClipPath() const;
    virtual QPainterPath effectiveCollisionPath() const;

private:
    Area m_area;
    bool m_clipEnabled = true;
};
