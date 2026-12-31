#pragma once

#include <QJsonObject>
#include <QList>

struct ExperimentDefinition;
struct ExperimentLabwareInfo;

class LabwareRegistry
{
public:
    QList<QJsonObject> cardsForExperiment(const ExperimentDefinition& experiment) const;
    QJsonObject cardFromExperimentLabware(const ExperimentLabwareInfo& labware) const;
};
