#include "ReactionVessel.h"

namespace
{
    qreal normalizedRatio(qreal ratio)
    {
        return qBound<qreal>(0.0, ratio, 1.0);
    }

    QString trimmedChemicalId(const QString& chemicalId)
    {
        return chemicalId.trimmed();
    }

    void appendUnique(QStringList& target, const QStringList& values)
    {
        for (const QString& value : values) {
            if (!value.isEmpty() && !target.contains(value)) {
                target.push_back(value);
            }
        }
    }

    qreal amountRatioFor(const ReactionVessel* vessel,
        MatterState state,
        const QString& chemicalId)
    {
        if (!vessel) {
            return 0.0;
        }

        switch (state) {
        case MatterState::Liquid:
            return vessel->liquidAmountRatio(chemicalId);
        case MatterState::Solid:
            return vessel->solidAmountRatio(chemicalId);
        case MatterState::Gas:
            return vessel->gasAmountRatio(chemicalId);
        }

        return 0.0;
    }

    void setAmountRatioFor(ReactionVessel* vessel,
        MatterState state,
        const QString& chemicalId,
        qreal ratio)
    {
        if (!vessel) {
            return;
        }

        switch (state) {
        case MatterState::Liquid:
            vessel->setLiquidAmountRatio(chemicalId, ratio);
            break;
        case MatterState::Solid:
            vessel->setSolidAmountRatio(chemicalId, ratio);
            break;
        case MatterState::Gas:
            vessel->setGasAmountRatio(chemicalId, ratio);
            break;
        }
    }

    void addStateContent(ReactionVessel* vessel,
        MatterState state,
        const StoredSubstance& substance)
    {
        if (!vessel) {
            return;
        }

        switch (state) {
        case MatterState::Liquid:
            vessel->addLiquid(substance);
            break;
        case MatterState::Solid:
            vessel->addSolid(substance);
            break;
        case MatterState::Gas:
            vessel->addGas(substance);
            break;
        }
    }
}

ReactionVessel::ReactionVessel(const QString& objectType,
    const QString& displayName,
    const QSizeF& objectSize,
    QGraphicsItem* parent)
    : LabObject(objectType, displayName, objectSize, parent)
{
}

ReactionVessel::~ReactionVessel() = default;

bool ReactionVessel::isReactionEnabled() const
{
    return m_reactionEnabled;
}

void ReactionVessel::setReactionEnabled(bool enabled)
{
    if (m_reactionEnabled == enabled) {
        return;
    }

    m_reactionEnabled = enabled;
    onReactionEnabledChanged(m_reactionEnabled);
    emit reactionEnabledChanged(m_reactionEnabled);
}

bool ReactionVessel::hasContents() const
{
    return hasLiquid() || hasSolid() || hasGas();
}

bool ReactionVessel::hasContents(MatterState state) const
{
    switch (state) {
    case MatterState::Liquid:
        return hasLiquid();
    case MatterState::Solid:
        return hasSolid();
    case MatterState::Gas:
        return hasGas();
    }

    return false;
}

QList<StoredSubstance> ReactionVessel::contents() const
{
    QList<StoredSubstance> result;
    result.reserve(liquids().size() + solids().size() + gases().size());
    result.append(liquids());
    result.append(solids());
    result.append(gases());
    return result;
}

QList<StoredSubstance> ReactionVessel::contents(MatterState state) const
{
    switch (state) {
    case MatterState::Liquid:
        return liquids();
    case MatterState::Solid:
        return solids();
    case MatterState::Gas:
        return gases();
    }

    return {};
}

QStringList ReactionVessel::contentChemicalIds() const
{
    QStringList ids;
    appendUnique(ids, liquidChemicalIds());
    appendUnique(ids, solidChemicalIds());
    appendUnique(ids, gasChemicalIds());
    return ids;
}

QStringList ReactionVessel::contentChemicalIds(MatterState state) const
{
    switch (state) {
    case MatterState::Liquid:
        return liquidChemicalIds();
    case MatterState::Solid:
        return solidChemicalIds();
    case MatterState::Gas:
        return gasChemicalIds();
    }

    return {};
}

bool ReactionVessel::containsChemical(const QString& chemicalId) const
{
    const QString id = trimmedChemicalId(chemicalId);
    return !id.isEmpty() && contentChemicalIds().contains(id);
}

bool ReactionVessel::containsChemical(MatterState state, const QString& chemicalId) const
{
    const QString id = trimmedChemicalId(chemicalId);
    return !id.isEmpty() && contentChemicalIds(state).contains(id);
}

bool ReactionVessel::canAccept(MatterState, qreal amountRatio) const
{
    return normalizedRatio(amountRatio) > 0.0;
}

qreal ReactionVessel::addContent(MatterState state, const StoredSubstance& substance)
{
    StoredSubstance next = substance;
    next.chemicalId = next.chemicalId.trimmed();
    next.displayName = next.displayName.trimmed();
    next.amountRatio = normalizedRatio(next.amountRatio);

    if (next.chemicalId.isEmpty() || next.amountRatio <= 0.0 || !canAccept(state, next.amountRatio)) {
        return 0.0;
    }

    if (contentChemicalIds(state).contains(next.chemicalId)) {
        const qreal currentAmount = amountRatioFor(this, state, next.chemicalId);
        const qreal accepted = qMin(next.amountRatio, qMax<qreal>(0.0, 1.0 - currentAmount));
        if (accepted <= 0.0) {
            return 0.0;
        }

        setAmountRatioFor(this, state, next.chemicalId, currentAmount + accepted);
        return accepted;
    }

    addStateContent(this, state, next);
    return next.amountRatio;
}

qreal ReactionVessel::removeContent(MatterState state,
    const QString& chemicalId,
    qreal amountRatio)
{
    const QString id = trimmedChemicalId(chemicalId);
    const qreal requested = normalizedRatio(amountRatio);
    if (id.isEmpty() || requested <= 0.0) {
        return 0.0;
    }

    const qreal currentAmount = amountRatioFor(this, state, id);
    const qreal removed = qMin(currentAmount, requested);
    if (removed <= 0.0) {
        return 0.0;
    }

    setAmountRatioFor(this, state, id, currentAmount - removed);
    return removed;
}

void ReactionVessel::clearContents()
{
    if (!hasContents()) {
        return;
    }

    m_suppressContentSignals = true;
    clearLiquids();
    clearSolids();
    clearGases();
    m_suppressContentSignals = false;

    onReactionVesselContentsChanged(MatterState::Liquid);
    onReactionVesselContentsChanged(MatterState::Solid);
    onReactionVesselContentsChanged(MatterState::Gas);
    emit contentsChanged();
}

void ReactionVessel::onLiquidChanged()
{
    notifyContentsChanged(MatterState::Liquid);
}

void ReactionVessel::onSolidChanged()
{
    notifyContentsChanged(MatterState::Solid);
}

void ReactionVessel::onGasChanged()
{
    notifyContentsChanged(MatterState::Gas);
}

void ReactionVessel::onReactionVesselContentsChanged(MatterState)
{
}

void ReactionVessel::onReactionEnabledChanged(bool)
{
}

void ReactionVessel::notifyContentsChanged(MatterState state)
{
    if (m_suppressContentSignals) {
        return;
    }

    onReactionVesselContentsChanged(state);
    emit contentStateChanged(state);
    emit contentsChanged();
}
