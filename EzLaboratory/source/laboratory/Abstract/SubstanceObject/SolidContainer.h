#pragma once

#include "SubstanceObject.h"

class SolidContainer : protected SubstanceObject
{
public:
    SolidContainer();
    virtual ~SolidContainer();

    bool hasSolid() const;

    QList<StoredSubstance> solids() const;
    void setSolids(const QList<StoredSubstance>& solids);
    void addSolid(const StoredSubstance& solid);
    void clearSolids();

    QStringList solidChemicalIds() const;
    void setSolidChemicalIds(const QStringList& chemicalIds);
    void addSolidChemicalId(const QString& chemicalId);

    qreal solidAmountRatio(const QString& chemicalId) const;
    void setSolidAmountRatio(const QString& chemicalId, qreal ratio);

protected:
    void onSubstanceChanged(SubstanceChange change) override;
    virtual void onSolidChanged();
};
