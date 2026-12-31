#include "GasContainer.h"

GasContainer::GasContainer()
    : SubstanceObject(MatterState::Gas)
{
}

GasContainer::~GasContainer() = default;

bool GasContainer::hasGas() const
{
    return !isEmpty();
}

QList<StoredSubstance> GasContainer::gases() const
{
    return substances();
}

void GasContainer::setGases(const QList<StoredSubstance>& gases)
{
    setSubstances(gases);
}

void GasContainer::addGas(const StoredSubstance& gas)
{
    addSubstance(gas);
}

void GasContainer::clearGases()
{
    clear();
}

QStringList GasContainer::gasChemicalIds() const
{
    return chemicalIds();
}

void GasContainer::setGasChemicalIds(const QStringList& chemicalIds)
{
    setChemicalIds(chemicalIds);
}

void GasContainer::addGasChemicalId(const QString& chemicalId)
{
    addChemicalId(chemicalId);
}

void GasContainer::onSubstanceChanged(SubstanceChange)
{
    onGasChanged();
}

qreal GasContainer::gasAmountRatio(const QString& chemicalId) const
{
    return substanceAmountRatio(chemicalId);
}

void GasContainer::setGasAmountRatio(const QString& chemicalId, qreal ratio)
{
    setSubstanceAmountRatio(chemicalId, ratio);
}

void GasContainer::onGasChanged()
{
}
