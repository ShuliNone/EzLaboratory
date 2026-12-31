#pragma once

#include "RenderObject/ContainerRender.h"
#include "ReactionVessel.h"

#include <QPainterPath>
#include <QPixmap>

class QGraphicsLineItem;
class LiquidItem;

class Beaker : public ReactionVessel
    , public ContainerRender
{
    Q_OBJECT

public:
    struct Capacity
    {
        qreal liquid = 1.0;
        qreal solid = 1.0;
        qreal gas = 1.0;
    };

    explicit Beaker(QGraphicsItem* parent = nullptr);
    ~Beaker() override;

    Capacity capacity() const;
    void setCapacity(const Capacity& capacity);

    qreal capacityRatio(MatterState state) const;
    void setCapacityRatio(MatterState state, qreal ratio);

    qreal totalAmountRatio(MatterState state) const;
    qreal remainingAmountRatio(MatterState state) const;
    bool canAccept(MatterState state, qreal amountRatio) const override;

    qreal addContent(MatterState state, const StoredSubstance& substance) override;
    qreal removeContent(MatterState state, const QString& chemicalId, qreal amountRatio) override;

    LiquidItem* liquidItem() const;

signals:
    void capacityChanged();

protected:
    void paint(QPainter* painter,
        const QStyleOptionGraphicsItem* option,
        QWidget* widget = nullptr) override;
    RenderObject::Area adjustedRenderArea(MatterState state,
        const RenderObject::Area& baseArea) const override;
    void onPourPreviewChanged(ContainerRender* pourer, qreal amountRatio) override;
    void onReactionVesselContentsChanged(MatterState state) override;

private:
    void configurePourGeometry();
    void syncLiquidItem();
    void setPreviewLiquidAmountRatio(qreal ratio);
    void refreshPreviewLiquidLine();
    qreal amountRatioFor(MatterState state, const QString& chemicalId) const;
    void setAmountRatioFor(MatterState state, const QString& chemicalId, qreal ratio);
    void addStateContent(MatterState state, const StoredSubstance& substance);

    Capacity m_capacity;
    QPixmap m_bodyPixmap;
    LiquidItem* m_liquidItem = nullptr;
    QGraphicsLineItem* m_previewLiquidLineItem = nullptr;
    qreal m_previewLiquidAmountRatio = 0.0;
};
