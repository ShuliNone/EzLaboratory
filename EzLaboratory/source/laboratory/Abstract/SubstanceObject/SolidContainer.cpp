#include "SolidContainer.h"

SolidContainer::SolidContainer()
    : SubstanceObject(MatterState::Solid)
{
}

SolidContainer::~SolidContainer() = default;

bool SolidContainer::hasSolid() const
{
    return !isEmpty();
}

QList<StoredSubstance> SolidContainer::solids() const
{
    return substances();
}

void SolidContainer::setSolids(const QList<StoredSubstance>& solids)
{
    setSubstances(solids);
}

void SolidContainer::addSolid(const StoredSubstance& solid)
{
    addSubstance(solid);
}

void SolidContainer::clearSolids()
{
    clear();
}

QStringList SolidContainer::solidChemicalIds() const
{
    return chemicalIds();
}

void SolidContainer::setSolidChemicalIds(const QStringList& chemicalIds)
{
    setChemicalIds(chemicalIds);
}

void SolidContainer::addSolidChemicalId(const QString& chemicalId)
{
    addChemicalId(chemicalId);
}

void SolidContainer::onSubstanceChanged(SubstanceChange)
{
    onSolidChanged();
}

qreal SolidContainer::solidAmountRatio(const QString& chemicalId) const
{
    return substanceAmountRatio(chemicalId);
}

void SolidContainer::setSolidAmountRatio(const QString& chemicalId, qreal ratio)
{
    setSubstanceAmountRatio(chemicalId, ratio);
}

void SolidContainer::onSolidChanged()
{
}
