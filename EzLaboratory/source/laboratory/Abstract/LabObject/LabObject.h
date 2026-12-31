#pragma once

#include <QFlags>
#include <QGraphicsObject>
#include <QPainterPath>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QVariant>

class QPainter;

class LabObject : public QGraphicsObject
{
    Q_OBJECT

public:
    enum Interaction
    {
        NoInteraction = 0x0,
        MovableInteraction = 0x1,
        SelectableInteraction = 0x2,
        SceneBoundedInteraction = 0x4,
    };
    Q_DECLARE_FLAGS(InteractionFlags, Interaction)

    explicit LabObject(const QString& objectType,
        const QString& displayName,
        const QSizeF& objectSize,
        QGraphicsItem* parent = nullptr);
    ~LabObject() override;

    QString objectId() const;
    void setObjectId(const QString& id);

    QString objectType() const;
    void setObjectType(const QString& type);

    QString displayName() const;
    void setDisplayName(const QString& name);

    QSizeF objectSize() const;
    void setObjectSize(const QSizeF& size);

    QRectF localBounds() const;
    QRectF boundingRect() const override;
    QPainterPath shape() const override;

    InteractionFlags interactionFlags() const;
    void setInteractionFlags(InteractionFlags flags);
    void setInteractionEnabled(Interaction interaction, bool enabled);

signals:
    void objectIdChanged(const QString& id);
    void objectTypeChanged(const QString& type);
    void displayNameChanged(const QString& name);
    void objectSizeChanged(const QSizeF& size);
    void interactionFlagsChanged(LabObject::InteractionFlags flags);

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;
    void paintSelectionOutline(QPainter* painter) const;

private:
    void applyInteractionFlags();
    QPointF boundedScenePosition(const QPointF& position) const;

    QString m_objectId;
    QString m_objectType;
    QString m_displayName;
    QSizeF m_objectSize;
    InteractionFlags m_interactionFlags;
};

Q_DECLARE_OPERATORS_FOR_FLAGS(LabObject::InteractionFlags)
