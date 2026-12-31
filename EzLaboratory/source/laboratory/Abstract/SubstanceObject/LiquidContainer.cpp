#include "LiquidContainer.h"

LiquidContainer::LiquidContainer()
    : SubstanceObject(MatterState::Liquid)
{
}

LiquidContainer::~LiquidContainer() = default;

bool LiquidContainer::hasLiquid() const
{
    return !isEmpty();
}

QList<StoredSubstance> LiquidContainer::liquids() const
{
    return substances();
}

void LiquidContainer::setLiquids(const QList<StoredSubstance>& liquids)
{
    setSubstances(liquids);
}

void LiquidContainer::addLiquid(const StoredSubstance& liquid)
{
    addSubstance(liquid);
}

void LiquidContainer::clearLiquids()
{
    clear();
}

QStringList LiquidContainer::liquidChemicalIds() const
{
    return chemicalIds();
}

void LiquidContainer::setLiquidChemicalIds(const QStringList& chemicalIds)
{
    setChemicalIds(chemicalIds);
}

void LiquidContainer::addLiquidChemicalId(const QString& chemicalId)
{
    addChemicalId(chemicalId);
}

void LiquidContainer::onSubstanceChanged(SubstanceChange)
{
    onLiquidChanged();
}

qreal LiquidContainer::liquidAmountRatio(const QString& chemicalId) const
{
    return substanceAmountRatio(chemicalId);
}

void LiquidContainer::setLiquidAmountRatio(const QString& chemicalId, qreal ratio)
{
    setSubstanceAmountRatio(chemicalId, ratio);
}

void LiquidContainer::onLiquidChanged()
{
}
