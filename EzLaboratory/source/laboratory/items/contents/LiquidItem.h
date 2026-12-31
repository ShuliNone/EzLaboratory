#pragma once

#include "RenderObject/RenderObject.h"
#include "SubstanceObject/SubstanceObject.h"

#include <QColor>
#include <QGraphicsObject>
#include <QPointF>

class QTimer;

class LiquidItem : public QGraphicsObject
    , public RenderObject
    , public SubstanceObject
{
    Q_OBJECT

public:
    explicit LiquidItem(QGraphicsItem* parent = nullptr);
    ~LiquidItem() override;

    QRectF boundingRect() const override;
    void paint(QPainter* painter,
        const QStyleOptionGraphicsItem* option,
        QWidget* widget = nullptr) override;

    qreal fillRatio() const;
    void setFillRatio(qreal ratio);

    QColor color() const;
    void setColor(const QColor& color);

    bool waveEnabled() const;
    void setWaveEnabled(bool enabled);

protected:
    void onAreaAboutToChange() override;
    void onAreaChanged() override;
    void onClipEnabledChanged(bool enabled) override;
    void onSimulationStep(qreal deltaSeconds) override;
    void onSubstanceChanged(SubstanceChange change) override;
    QPainterPath effectiveCollisionPath() const override;

private:
    QPainterPath buildLiquidPath() const;
    void refreshColorFromSubstances();

    QColor m_color = QColor(80, 140, 255, 140);
    qreal m_fillRatio = 0.0;
    bool m_waveEnabled = true;
    qreal m_wavePhase = 0.0;
    qreal m_waveVelocity = 0.0;
    qreal m_waveAmplitude = 0.0;
    qreal m_surfaceTilt = 0.0;
    qreal m_lastParentRotation = 0.0;
    QPointF m_lastParentScenePos;
    bool m_hasLastParentScenePos = false;
    QTimer* m_timer = nullptr;
};
