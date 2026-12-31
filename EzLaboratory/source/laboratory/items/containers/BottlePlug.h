#pragma once

#include "LabObject/LabObject.h"

#include <QPixmap>

class Bottle;
class QGraphicsSceneMouseEvent;
class QPropertyAnimation;

class BottlePlug : public LabObject
{
    Q_OBJECT

public:
    explicit BottlePlug(const QString& objectType,
        const QString& displayName,
        const QString& pixmapPath,
        const QSizeF& objectSize,
        QGraphicsItem* parent = nullptr);
    ~BottlePlug() override;

    QString pixmapPath() const;
    void setPixmapPath(const QString& path);

    QPointF tipLocalPos() const;
    void setTipLocalPos(const QPointF& position);
    QPointF tipScenePos() const;

    QString compatibleBottleType() const;
    void setCompatibleBottleType(const QString& objectType);

    bool isAttached() const;
    Bottle* attachedBottle() const;
    bool attachToBottle(Bottle* bottle);
    void detachFromBottle();

    qreal attachedZValue() const;
    qreal detachedZValue() const;
    qreal detachedRotation() const;

    int rotationAnimationDuration() const;
    void setRotationAnimationDuration(int durationMs);

signals:
    void attachedBottleChanged(Bottle* bottle);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;
    void paint(QPainter* painter,
        const QStyleOptionGraphicsItem* option,
        QWidget* widget = nullptr) override;

private:
    void animateRotationTo(qreal targetRotation, bool animated = true);
    void stopRotationAnimation();
    Bottle* findBestSnapBottle() const;

    QString m_pixmapPath;
    QPixmap m_pixmap;
    QPointF m_tipLocalPos;
    QString m_compatibleBottleType;
    Bottle* m_attachedBottle = nullptr;
    int m_rotationAnimationDurationMs = 180;
    QPropertyAnimation* m_rotationAnimation = nullptr;
};
