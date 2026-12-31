#include "LabwareRegistry.h"

#include "ExperimentParser.h"
#include "LabwareCardJson.h"

#include <QJsonArray>

namespace
{
    QString iconPathFor(const QString& bodyType)
    {
        if (bodyType == QStringLiteral("beaker")) {
            return QStringLiteral(":/EzLaboratory/images/labcontainer/beaker.png");
        }
        if (bodyType == QStringLiteral("narrow_bottle")) {
            return QStringLiteral(":/EzLaboratory/images/labcontainer/narrow-neck_bottle/bottle.png");
        }
        if (bodyType == QStringLiteral("wide_bottle")
            || bodyType == QStringLiteral("gas_bottle")) {
            return QStringLiteral(":/EzLaboratory/images/labcontainer/wide-mouth_bottle/bottle.png");
        }

        return {};
    }

    QString cardLabelLayout(ExperimentLabelLayout layout)
    {
        if (layout == ExperimentLabelLayout::DoubleLine) {
            return QString::fromLatin1(LabwareCardJson::LabelDoubleLine);
        }

        return QString::fromLatin1(LabwareCardJson::LabelSingleCenter);
    }

    QString cardMatterState(ExperimentMatterState state)
    {
        switch (state) {
        case ExperimentMatterState::Solid:
            return QString::fromLatin1(LabwareCardJson::StateSolid);
        case ExperimentMatterState::Gas:
            return QString::fromLatin1(LabwareCardJson::StateGas);
        case ExperimentMatterState::Liquid:
        case ExperimentMatterState::Unknown:
            return QString::fromLatin1(LabwareCardJson::StateLiquid);
        }

        return QString::fromLatin1(LabwareCardJson::StateLiquid);
    }

    QJsonObject substanceJsonFor(const ExperimentSubstanceInfo& substanceInfo)
    {
        const QString chemicalId = substanceInfo.chemicalId.trimmed();
        const QString displayName = substanceInfo.displayName.trimmed().isEmpty()
            ? chemicalId
            : substanceInfo.displayName.trimmed();

        QJsonObject substance;
        substance.insert(QString::fromLatin1(LabwareCardJson::ChemicalId), chemicalId);
        substance.insert(QString::fromLatin1(LabwareCardJson::SubstanceDisplayName), displayName);
        substance.insert(QString::fromLatin1(LabwareCardJson::SubstanceState),
            cardMatterState(substanceInfo.state));
        substance.insert(QString::fromLatin1(LabwareCardJson::SubstanceAmountRatio), 1.0);
        if (substanceInfo.color.isValid()) {
            substance.insert(QString::fromLatin1(LabwareCardJson::SubstanceColor),
                substanceInfo.color.name(QColor::HexArgb));
        }
        return substance;
    }
}

QList<QJsonObject> LabwareRegistry::cardsForExperiment(
    const ExperimentDefinition& experiment) const
{
    QList<QJsonObject> cards;
    cards.reserve(experiment.labwares.size());

    for (const ExperimentLabwareInfo& labware : experiment.labwares) {
        cards.push_back(cardFromExperimentLabware(labware));
    }

    return cards;
}

QJsonObject LabwareRegistry::cardFromExperimentLabware(
    const ExperimentLabwareInfo& labware) const
{
    const int placementLimit = qMax(0, labware.limit);
    const QString displayName = labware.name.isEmpty()
        ? labware.bodyType
        : labware.name;

    QJsonObject label;
    label.insert(QString::fromLatin1(LabwareCardJson::LabelLayout),
        cardLabelLayout(labware.label.layoutType));
    label.insert(QString::fromLatin1(LabwareCardJson::LabelCenterText),
        labware.label.centerText);
    label.insert(QString::fromLatin1(LabwareCardJson::LabelTopText),
        labware.label.topText);
    label.insert(QString::fromLatin1(LabwareCardJson::LabelBottomText),
        labware.label.bottomText);

    QJsonArray chemicalIds;
    QJsonArray substances;
    QString previewLiquidColor;

    for (const ExperimentSubstanceInfo& substanceInfo : labware.substances) {
        const QString chemicalId = substanceInfo.chemicalId.trimmed();
        if (!chemicalId.isEmpty()) {
            chemicalIds.push_back(chemicalId);
        }
        substances.push_back(substanceJsonFor(substanceInfo));

        if (substanceInfo.state == ExperimentMatterState::Liquid
            && substanceInfo.color.isValid()
            && previewLiquidColor.isEmpty()) {
            previewLiquidColor = substanceInfo.color.name(QColor::HexArgb);
        }
    }

    QJsonObject card;
    card.insert(QString::fromLatin1(LabwareCardJson::TemplateId), labware.id);
    card.insert(QString::fromLatin1(LabwareCardJson::ObjectType), labware.bodyType);
    card.insert(QString::fromLatin1(LabwareCardJson::ShapeProfileId), labware.bodyType);
    card.insert(QString::fromLatin1(LabwareCardJson::DisplayName), displayName);
    card.insert(QString::fromLatin1(LabwareCardJson::IconPath), iconPathFor(labware.bodyType));
    card.insert(QString::fromLatin1(LabwareCardJson::PlacementLimit), placementLimit);
    card.insert(QString::fromLatin1(LabwareCardJson::RemainingPlacements), placementLimit);
    card.insert(QString::fromLatin1(LabwareCardJson::InfiniteSource),
        labware.bodyType.endsWith(QStringLiteral("_bottle")));
    card.insert(QString::fromLatin1(LabwareCardJson::Label), label);
    card.insert(QString::fromLatin1(LabwareCardJson::ChemicalIds), chemicalIds);
    card.insert(QString::fromLatin1(LabwareCardJson::Substances), substances);
    if (!previewLiquidColor.isEmpty()) {
        card.insert(QString::fromLatin1(LabwareCardJson::PreviewLiquidColor),
            previewLiquidColor);
    }

    return card;
}
