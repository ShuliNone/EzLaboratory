#pragma once

#include "BottleLabelData.h"

#include <QPixmap>
#include <QSize>
#include <QString>

class BottleLabelRenderer
{
public:
    static QPixmap renderLabel(const BottleLabelData& data,
        const QSize& pixelSize,
        const QString& templatePath);
};
