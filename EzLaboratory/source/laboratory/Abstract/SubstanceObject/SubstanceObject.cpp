#include "SubstanceObject.h"

#include <QtGlobal>

#include <utility>

namespace
{
    qreal normalizedRatio(qreal ratio)
    {
        return qBound<qreal>(0.0, ratio, 1.0);
    }

    bool sameSubstanceList(const QList<StoredSubstance>& left,
        const QList<StoredSubstance>& right)
    {
        if (left.size() != right.size()) {
            return false;
        }

        for (int i = 0; i < left.size(); ++i) {
            const StoredSubstance& a = left.at(i);
            const StoredSubstance& b = right.at(i);
            if (a.chemicalId != b.chemicalId
                || a.displayName != b.displayName
                || a.color != b.color
                || !qFuzzyCompare(a.amountRatio + 1.0, b.amountRatio + 1.0)) {
                return false;
            }
        }

        return true;
    }
}

SubstanceObject::SubstanceObject(MatterState state)
    : m_state(state)
{
}

SubstanceObject::~SubstanceObject() = default;

MatterState SubstanceObject::matterState() const
{
    return m_state;
}

bool SubstanceObject::isEmpty() const
{
    return m_substances.isEmpty();
}

int SubstanceObject::count() const
{
    return m_substances.count();
}

QList<StoredSubstance> SubstanceObject::substances() const
{
    return m_substances;
}

void SubstanceObject::setSubstances(const QList<StoredSubstance>& substances)
{
    const QList<StoredSubstance> normalized = normalizedUniqueSubstances(substances);
    if (sameSubstanceList(m_substances, normalized)) {
        return;
    }

    m_substances = normalized;
    onSubstanceChanged(SubstanceChange::Contents);
}

void SubstanceObject::addSubstance(const StoredSubstance& substance)
{
    if (appendNormalizedSubstance(substance)) {
        onSubstanceChanged(SubstanceChange::Contents);
    }
}

bool SubstanceObject::removeSubstance(const QString& chemicalId)
{
    const QString id = chemicalId.trimmed();
    if (id.isEmpty()) {
        return false;
    }

    for (int i = 0; i < m_substances.size(); ++i) {
        if (m_substances.at(i).chemicalId != id) {
            continue;
        }

        m_substances.removeAt(i);
        onSubstanceChanged(SubstanceChange::Contents);
        return true;
    }

    return false;
}

void SubstanceObject::clear()
{
    if (m_substances.isEmpty()) {
        return;
    }

    m_substances.clear();
    onSubstanceChanged(SubstanceChange::Reset);
}

QStringList SubstanceObject::chemicalIds() const
{
    QStringList ids;
    ids.reserve(m_substances.size());

    for (const StoredSubstance& substance : m_substances) {
        ids.push_back(substance.chemicalId);
    }

    return ids;
}

void SubstanceObject::setChemicalIds(const QStringList& chemicalIds)
{
    QList<StoredSubstance> substances;
    substances.reserve(chemicalIds.size());

    for (const QString& chemicalId : chemicalIds) {
        substances.push_back(substanceFromChemicalId(chemicalId));
    }

    setSubstances(substances);
}

void SubstanceObject::addChemicalId(const QString& chemicalId)
{
    addSubstance(substanceFromChemicalId(chemicalId));
}

qreal SubstanceObject::substanceAmountRatio(const QString& chemicalId) const
{
    const QString id = chemicalId.trimmed();
    if (id.isEmpty()) {
        return 0.0;
    }

    for (const StoredSubstance& substance : m_substances) {
        if (substance.chemicalId == id) {
            return substance.amountRatio;
        }
    }

    return 0.0;
}

void SubstanceObject::setSubstanceAmountRatio(const QString& chemicalId, qreal ratio)
{
    const QString id = chemicalId.trimmed();
    if (id.isEmpty()) {
        return;
    }

    const qreal normalized = normalizedRatio(ratio);
    if (normalized <= 0.0) {
        removeSubstance(id);
        return;
    }

    for (StoredSubstance& substance : m_substances) {
        if (substance.chemicalId != id) {
            continue;
        }

        if (qFuzzyCompare(substance.amountRatio + 1.0, normalized + 1.0)) {
            return;
        }

        substance.amountRatio = normalized;
        onSubstanceChanged(SubstanceChange::Amount);
        return;
    }

    StoredSubstance substance;
    substance.chemicalId = id;
    substance.amountRatio = normalized;
    m_substances.push_back(substance);
    onSubstanceChanged(SubstanceChange::Contents);
}

void SubstanceObject::onSubstanceChanged(SubstanceChange)
{
}

bool SubstanceObject::appendNormalizedSubstance(const StoredSubstance& substance)
{
    const StoredSubstance normalized = normalizedSubstance(substance);
    if (normalized.chemicalId.isEmpty()) {
        return false;
    }

    for (const StoredSubstance& existing : std::as_const(m_substances)) {
        if (existing.chemicalId == normalized.chemicalId) {
            return false;
        }
    }

    m_substances.push_back(normalized);
    return true;
}

QList<StoredSubstance> SubstanceObject::normalizedUniqueSubstances(
    const QList<StoredSubstance>& substances)
{
    QList<StoredSubstance> result;
    result.reserve(substances.size());

    for (const StoredSubstance& substance : substances) {
        const StoredSubstance normalized = normalizedSubstance(substance);
        if (normalized.chemicalId.isEmpty()) {
            continue;
        }

        bool exists = false;
        for (const StoredSubstance& existing : std::as_const(result)) {
            if (existing.chemicalId == normalized.chemicalId) {
                exists = true;
                break;
            }
        }

        if (!exists) {
            result.push_back(normalized);
        }
    }

    return result;
}

StoredSubstance SubstanceObject::substanceFromChemicalId(const QString& chemicalId)
{
    StoredSubstance substance;
    substance.chemicalId = chemicalId.trimmed();
    return substance;
}

StoredSubstance SubstanceObject::normalizedSubstance(const StoredSubstance& substance)
{
    StoredSubstance normalized = substance;
    normalized.chemicalId = normalized.chemicalId.trimmed();
    normalized.displayName = normalized.displayName.trimmed();
    normalized.amountRatio = normalizedRatio(normalized.amountRatio);
    return normalized;
}
