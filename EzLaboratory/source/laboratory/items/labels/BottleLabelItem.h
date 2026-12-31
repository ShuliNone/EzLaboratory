#pragma once

#include "BottleLabelData.h"
#include "RenderObject/RenderObject.h"

#include <QGraphicsObject>
#include <QPixmap>
#include <QSizeF>

class BottleLabelItem : public QGraphicsObject
    , public RenderObject
{
    Q_OBJECT

public:
    explicit BottleLabelItem(QGraphicsItem* parent = nullptr);
    ~BottleLabelItem() override;

    BottleLabelData labelData() const;
    void setLabelData(const BottleLabelData& data);

    QString templatePath() const;
    void setTemplatePath(const QString& path);

    QPainterPath parentClipPath() const;
    void setParentClipPath(const QPainterPath& path);

    QSizeF logicalSize() const;
    void setLogicalSize(const QSizeF& size);

    QRectF boundingRect() const override;
    void paint(QPainter* painter,
        const QStyleOptionGraphicsItem* option,
        QWidget* widget = nullptr) override;

protected:
    void onAreaAboutToChange() override;
    void onAreaChanged() override;
    void onClipEnabledChanged(bool enabled) override;

private:
    void refreshPixmap();

    BottleLabelData m_data;
    QString m_templatePath = QStringLiteral(":/EzLaboratory/label.svg");
    QPainterPath m_parentClipPath;
    QSizeF m_logicalSize;
    QPixmap m_pixmap;
};
