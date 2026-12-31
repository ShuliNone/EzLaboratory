#include "LabwareCreator.h"

#include "Beaker.h"
#include "Bottle.h"
#include "GasBottle.h"
#include "LabObject/LabObject.h"
#include "LabwareCardJson.h"
#include "LiquidItem.h"
#include "NarrowBottle.h"
#include "WideBottle.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QColor>

namespace
{
    QString cardString(const QJsonObject& card, const char* key)
    {
        return card.value(QString::fromLatin1(key)).toString().trimmed();
    }

    bool cardBool(const QJsonObject& card, const char* key, bool fallback = false)
    {
        const QJsonValue value = card.value(QString::fromLatin1(key));
        return value.isBool() ? value.toBool() : fallback;
    }

    QJsonObject cardObject(const QJsonObject& card, const char* key)
    {
        const QJsonValue value = card.value(QString::fromLatin1(key));
        return value.isObject() ? value.toObject() : QJsonObject();
    }

    BottleLabelData bottleLabelFor(const QJsonObject& card)
    {
        const QJsonObject label = cardObject(card, LabwareCardJson::Label);

        BottleLabelData data;
        const QString layout = label.value(QString::fromLatin1(LabwareCardJson::LabelLayout))
            .toString()
            .trimmed();
        data.layout = layout == QString::fromLatin1(LabwareCardJson::LabelDoubleLine)
            ? BottleLabelLayout::DoubleLine
            : BottleLabelLayout::SingleCenter;
        data.centerText = label.value(QString::fromLatin1(LabwareCardJson::LabelCenterText))
            .toString()
            .trimmed();
        data.topText = label.value(QString::fromLatin1(LabwareCardJson::LabelTopText))
            .toString()
            .trimmed();
        data.bottomText = label.value(QString::fromLatin1(LabwareCardJson::LabelBottomText))
            .toString()
            .trimmed();
        return data;
    }

    StoredSubstance storedSubstanceFor(const QJsonObject& object)
    {
        StoredSubstance substance;
        substance.chemicalId = object.value(QString::fromLatin1(LabwareCardJson::ChemicalId))
            .toString()
            .trimmed();
        substance.displayName = object.value(QString::fromLatin1(LabwareCardJson::SubstanceDisplayName))
            .toString(substance.chemicalId)
            .trimmed();
        substance.color = QColor(object.value(QString::fromLatin1(LabwareCardJson::SubstanceColor))
                .toString()
                .trimmed());
        substance.amountRatio = qBound<qreal>(0.0,
            object.value(QString::fromLatin1(LabwareCardJson::SubstanceAmountRatio)).toDouble(1.0),
            1.0);
        return substance;
    }

    QList<StoredSubstance> substancesForState(const QJsonObject& card, const QString& state)
    {
        const QJsonArray array = card.value(QString::fromLatin1(LabwareCardJson::Substances)).toArray();
        QList<StoredSubstance> substances;
        substances.reserve(array.size());

        for (const QJsonValue& value : array) {
            if (!value.isObject()) {
                continue;
            }

            const QJsonObject object = value.toObject();
            if (object.value(QString::fromLatin1(LabwareCardJson::SubstanceState)).toString() != state) {
                continue;
            }

            StoredSubstance substance = storedSubstanceFor(object);
            if (!substance.chemicalId.isEmpty()) {
                substances.push_back(substance);
            }
        }

        return substances;
    }

    void applyCommon(LabObject* object, const QJsonObject& card)
    {
        if (!object) {
            return;
        }

        const QString displayName = cardString(card, LabwareCardJson::DisplayName);
        if (!displayName.isEmpty()) {
            object->setDisplayName(displayName);
        }
    }

    void applyBeakerContents(Beaker* beaker, const QJsonObject& card)
    {
        if (!beaker) {
            return;
        }

        for (const StoredSubstance& substance
            : substancesForState(card, QString::fromLatin1(LabwareCardJson::StateLiquid))) {
            beaker->addContent(MatterState::Liquid, substance);
        }
        for (const StoredSubstance& substance
            : substancesForState(card, QString::fromLatin1(LabwareCardJson::StateSolid))) {
            beaker->addContent(MatterState::Solid, substance);
        }
        for (const StoredSubstance& substance
            : substancesForState(card, QString::fromLatin1(LabwareCardJson::StateGas))) {
            beaker->addContent(MatterState::Gas, substance);
        }

        const QColor previewLiquidColor(cardString(card, LabwareCardJson::PreviewLiquidColor));
        if (previewLiquidColor.isValid() && beaker->liquidItem()) {
            beaker->liquidItem()->setColor(previewLiquidColor);
        }
    }

    void applyNarrowBottleContents(NarrowBottle* bottle, const QJsonObject& card)
    {
        if (!bottle) {
            return;
        }

        bottle->setLiquids(substancesForState(card, QString::fromLatin1(LabwareCardJson::StateLiquid)));

        const QColor previewLiquidColor(cardString(card, LabwareCardJson::PreviewLiquidColor));
        if (previewLiquidColor.isValid() && bottle->liquidItem()) {
            bottle->liquidItem()->setColor(previewLiquidColor);
        }
    }

    void applyBottleLabel(Bottle* bottle, const QJsonObject& card)
    {
        if (!bottle) {
            return;
        }

        bottle->setLabelData(bottleLabelFor(card));
    }
}

LabObject* LabwareCreator::createFromJson(const QJsonObject& card,
    QGraphicsItem* parent) const
{
    LabObject* object = nullptr;
    const QString objectType = cardString(card, LabwareCardJson::ObjectType);

    if (objectType == QStringLiteral("beaker")) {
        auto* beaker = new Beaker(parent);
        applyBeakerContents(beaker, card);
        object = beaker;
    }
    else if (objectType == QStringLiteral("narrow_bottle")) {
        auto* bottle = new NarrowBottle(parent);
        bottle->setInfiniteSource(cardBool(card, LabwareCardJson::InfiniteSource, true));
        applyNarrowBottleContents(bottle, card);
        applyBottleLabel(bottle, card);
        object = bottle;
    }
    else if (objectType == QStringLiteral("wide_bottle")) {
        auto* bottle = new WideBottle(parent);
        bottle->setInfiniteSource(cardBool(card, LabwareCardJson::InfiniteSource, true));
        bottle->setSolids(substancesForState(card, QString::fromLatin1(LabwareCardJson::StateSolid)));
        bottle->setLiquids(substancesForState(card, QString::fromLatin1(LabwareCardJson::StateLiquid)));
        applyBottleLabel(bottle, card);
        object = bottle;
    }
    else if (objectType == QStringLiteral("gas_bottle")) {
        auto* bottle = new GasBottle(parent);
        bottle->setInfiniteSource(cardBool(card, LabwareCardJson::InfiniteSource, true));
        bottle->setGases(substancesForState(card, QString::fromLatin1(LabwareCardJson::StateGas)));
        applyBottleLabel(bottle, card);
        object = bottle;
    }

    applyCommon(object, card);
    return object;
}
