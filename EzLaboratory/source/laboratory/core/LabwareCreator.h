#pragma once

#include <QJsonObject>

class LabObject;
class QGraphicsItem;

class LabwareCreator
{
public:
    LabObject* createFromJson(const QJsonObject& card,
        QGraphicsItem* parent = nullptr) const;
};
