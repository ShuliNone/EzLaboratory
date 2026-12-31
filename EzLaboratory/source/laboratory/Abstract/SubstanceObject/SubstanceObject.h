#pragma once

#include <QColor>
#include <QList>
#include <QString>
#include <QStringList>
#include <QMetaType>
#include <QtGlobal>

enum class MatterState
{
    Solid,
    Liquid,
    Gas,
};

Q_DECLARE_METATYPE(MatterState)

enum class SubstanceChange
{
    Contents,
    Amount,
    Reset,
};

Q_DECLARE_METATYPE(SubstanceChange)

struct StoredSubstance
{
    QString chemicalId;
    QString displayName;
    QColor color;
    qreal amountRatio = 1.0;
};

class SubstanceObject
{
public:
    explicit SubstanceObject(MatterState state);
    virtual ~SubstanceObject();

    MatterState matterState() const;

    bool isEmpty() const;
    int count() const;

    QList<StoredSubstance> substances() const;
    void setSubstances(const QList<StoredSubstance>& substances);
    void addSubstance(const StoredSubstance& substance);
    bool removeSubstance(const QString& chemicalId);
    void clear();

    QStringList chemicalIds() const;
    void setChemicalIds(const QStringList& chemicalIds);
    void addChemicalId(const QString& chemicalId);

    qreal substanceAmountRatio(const QString& chemicalId) const;
    void setSubstanceAmountRatio(const QString& chemicalId, qreal ratio);

protected:
    virtual void onSubstanceChanged(SubstanceChange change);

private:
    bool appendNormalizedSubstance(const StoredSubstance& substance);
    static QList<StoredSubstance> normalizedUniqueSubstances(const QList<StoredSubstance>& substances);
    static StoredSubstance substanceFromChemicalId(const QString& chemicalId);
    static StoredSubstance normalizedSubstance(const StoredSubstance& substance);

    MatterState m_state;
    QList<StoredSubstance> m_substances;
};
