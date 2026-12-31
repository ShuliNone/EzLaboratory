#pragma once

#include "Bottle.h"
#include "SubstanceObject/LiquidContainer.h"

class LiquidItem;

class NarrowBottle : public Bottle
    , public LiquidContainer
{
public:
    explicit NarrowBottle(QGraphicsItem* parent = nullptr);
    ~NarrowBottle() override;

    LiquidItem* liquidItem() const;

protected:
    void onLiquidChanged() override;

private:
    void syncLiquidItem();

    LiquidItem* m_liquidItem = nullptr;
};
