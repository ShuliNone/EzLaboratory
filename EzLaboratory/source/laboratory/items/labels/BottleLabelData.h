#pragma once

#include <QString>

enum class BottleLabelLayout
{
    SingleCenter,
    DoubleLine,
};

struct BottleLabelData
{
    BottleLabelLayout layout = BottleLabelLayout::SingleCenter;
    QString centerText;
    QString topText;
    QString bottomText;

    bool isEmpty() const
    {
        return centerText.trimmed().isEmpty()
            && topText.trimmed().isEmpty()
            && bottomText.trimmed().isEmpty();
    }
};
