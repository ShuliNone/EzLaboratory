#pragma once

#include "SubstanceObject.h"

class GasContainer : protected SubstanceObject
{
public:
    GasContainer();
    virtual ~GasContainer();

    bool hasGas() const;

    QList<StoredSubstance> gases() const;
    void setGases(const QList<StoredSubstance>& gases);
    void addGas(const StoredSubstance& gas);
    void clearGases();

    QStringList gasChemicalIds() const;
    void setGasChemicalIds(const QStringList& chemicalIds);
    void addGasChemicalId(const QString& chemicalId);

    qreal gasAmountRatio(const QString& chemicalId) const;
    void setGasAmountRatio(const QString& chemicalId, qreal ratio);

protected:
    void onSubstanceChanged(SubstanceChange change) override;
    virtual void onGasChanged();
};
