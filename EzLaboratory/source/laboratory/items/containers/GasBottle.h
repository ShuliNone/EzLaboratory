#pragma once

#include "Bottle.h"
#include "SubstanceObject/GasContainer.h"

class GasItem;

class GasBottle : public Bottle
    , public GasContainer
{
public:
    explicit GasBottle(QGraphicsItem* parent = nullptr);
    ~GasBottle() override;

    GasItem* gasItem() const;

protected:
    void onGasChanged() override;

private:
    void syncGasItem();

    GasItem* m_gasItem = nullptr;
};
