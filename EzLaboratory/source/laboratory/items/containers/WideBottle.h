#pragma once

#include "Bottle.h"
#include "SubstanceObject/LiquidContainer.h"
#include "SubstanceObject/SolidContainer.h"

class WideBottle : public Bottle
    , public SolidContainer
    , public LiquidContainer
{
public:
    explicit WideBottle(QGraphicsItem* parent = nullptr);
    ~WideBottle() override;
};
