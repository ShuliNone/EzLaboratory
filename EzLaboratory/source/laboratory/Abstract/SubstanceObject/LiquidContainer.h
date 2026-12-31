#pragma once

#include "SubstanceObject.h"

class LiquidContainer : protected SubstanceObject
{
public:
    LiquidContainer();
    virtual ~LiquidContainer();

    bool hasLiquid() const;

    QList<StoredSubstance> liquids() const;
    void setLiquids(const QList<StoredSubstance>& liquids);
    void addLiquid(const StoredSubstance& liquid);
    void clearLiquids();

    QStringList liquidChemicalIds() const;
    void setLiquidChemicalIds(const QStringList& chemicalIds);
    void addLiquidChemicalId(const QString& chemicalId);

    qreal liquidAmountRatio(const QString& chemicalId) const;
    void setLiquidAmountRatio(const QString& chemicalId, qreal ratio);

protected:
    void onSubstanceChanged(SubstanceChange change) override;
    virtual void onLiquidChanged();
};
