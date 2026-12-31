#pragma once

#include "RenderObject/RenderObject.h"
#include "SubstanceObject/SubstanceObject.h"

#include <QColor>
#include <QGraphicsObject>

class GasItem : public QGraphicsObject
    , public RenderObject
    , public SubstanceObject
{
    Q_OBJECT

public:
    explicit GasItem(QGraphicsItem* parent = nullptr);
    ~GasItem() override;

    QRectF boundingRect() const override;
    void paint(QPainter* painter,
        const QStyleOptionGraphicsItem* option,
        QWidget* widget = nullptr) override;

    QColor color() const;
    void setColor(const QColor& color);

protected:
    void onAreaAboutToChange() override;
    void onAreaChanged() override;
    void onClipEnabledChanged(bool enabled) override;
    void onSimulationStep(qreal deltaSeconds) override;
    void onSubstanceChanged(SubstanceChange change) override;

private:
    qreal densityRatio() const;
    QColor displayColor() const;
    QPainterPath gasBodyPath() const;
    void refreshColorFromSubstances();

    QColor m_color = QColor(205, 225, 245, 120);
};
