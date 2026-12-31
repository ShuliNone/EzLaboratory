#pragma once

#include "LabObject/LabObject.h"
#include "SubstanceObject/GasContainer.h"
#include "SubstanceObject/LiquidContainer.h"
#include "SubstanceObject/SolidContainer.h"

#include <QList>
#include <QSizeF>
#include <QStringList>

class ReactionVessel : public LabObject
    , public LiquidContainer
    , public SolidContainer
    , public GasContainer
{
    Q_OBJECT

public:
    explicit ReactionVessel(const QString& objectType,
        const QString& displayName,
        const QSizeF& objectSize,
        QGraphicsItem* parent = nullptr);
    ~ReactionVessel() override;

    bool isReactionEnabled() const;
    void setReactionEnabled(bool enabled);

    bool hasContents() const;
    bool hasContents(MatterState state) const;

    QList<StoredSubstance> contents() const;
    QList<StoredSubstance> contents(MatterState state) const;

    QStringList contentChemicalIds() const;
    QStringList contentChemicalIds(MatterState state) const;
    bool containsChemical(const QString& chemicalId) const;
    bool containsChemical(MatterState state, const QString& chemicalId) const;

    virtual bool canAccept(MatterState state, qreal amountRatio) const;
    virtual qreal addContent(MatterState state, const StoredSubstance& substance);
    virtual qreal removeContent(MatterState state, const QString& chemicalId, qreal amountRatio);

    void clearContents();

signals:
    void reactionEnabledChanged(bool enabled);
    void contentsChanged();
    void contentStateChanged(MatterState state);

protected:
    void onLiquidChanged() override;
    void onSolidChanged() override;
    void onGasChanged() override;

    virtual void onReactionVesselContentsChanged(MatterState state);
    virtual void onReactionEnabledChanged(bool enabled);

private:
    void notifyContentsChanged(MatterState state);

    bool m_reactionEnabled = true;
    bool m_suppressContentSignals = false;
};
