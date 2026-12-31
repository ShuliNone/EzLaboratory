#pragma once

#include "BottleLabelData.h"
#include "LabObject/LabObject.h"
#include "RenderObject/ContainerRender.h"

#include <QPainterPath>
#include <QPixmap>

class BottleLabelItem;
class BottlePlug;

class Bottle : public LabObject
    , public ContainerRender
{
    Q_OBJECT

public:
    explicit Bottle(const QString& objectType,
        const QString& displayName,
        const QString& bodyPixmapPath,
        const QString& plugPixmapPath,
        const QSizeF& objectSize,
        const QSizeF& plugSize,
        QGraphicsItem* parent = nullptr);
    ~Bottle() override;

    QString bodyPixmapPath() const;
    void setBodyPixmapPath(const QString& path);

    BottleLabelData labelData() const;
    void setLabelData(const BottleLabelData& data);
    QPointF labelOffset() const;
    void setLabelOffset(const QPointF& offset);

    BottlePlug* plug() const;
    bool hasPlug() const;
    bool isPlugged() const;
    void setPlugged(bool plugged);

    bool canAcceptPlug(const BottlePlug* plug) const;
    void setPlugReference(BottlePlug* plug);
    void clearPlugReference(BottlePlug* plug);
    QPointF plugLocalTopLeft(const BottlePlug* plug) const;

    bool isInfiniteSource() const;
    void setInfiniteSource(bool infinite);

    QPointF mouthLocalPos() const;
    QPointF mouthScenePos() const;
    qreal snapRadius() const;
    QString plugCompatibilityType() const;

signals:
    void pluggedChanged(bool plugged);
    void infiniteSourceChanged(bool infinite);

protected:
    void paint(QPainter* painter,
        const QStyleOptionGraphicsItem* option,
        QWidget* widget = nullptr) override;

    void setMouthLocalPos(const QPointF& position);
    void setSnapRadius(qreal radius);
    void setInnerBounds(const QRectF& bounds);
    void setInnerClipPath(const QPainterPath& path);
    void setPlugTipLocalPos(const QPointF& position);
    void setPlugCompatibilityType(const QString& objectType);
    void setLabelGeometry(const QPointF& localPos, const QSizeF& logicalSize);
    void setLabelTemplatePath(const QString& templatePath);
    void setShapeProfile(const QPainterPath& outerCollisionPath,
        const QPainterPath& contentVolumePath);
    QPainterPath inferredContentVolumePath() const;
    void refreshGeometry();
    bool isInfinitePourSource() const override;
    void onPourAttachmentChanged(bool attached) override;

private:
    void refreshLabelGeometry();
    void refreshPlugGeometry();
    void refreshPourGeometry();
    void refreshPourEnabled();

    QString m_bodyPixmapPath;
    QPixmap m_bodyPixmap;
    BottleLabelItem* m_labelItem = nullptr;
    BottleLabelData m_labelData;
    QPointF m_labelLocalPos;
    QPointF m_labelOffset;
    QSizeF m_labelLogicalSize;
    BottlePlug* m_plug = nullptr;
    QPainterPath m_inferredContentVolumePath;
    bool m_infiniteSource = true;
    QPointF m_mouthLocalPos;
    qreal m_snapRadius = 32.0;
    QString m_plugCompatibilityType;
};
