#pragma once

#include "RenderObject.h"
#include "SubstanceObject/SubstanceObject.h"

#include <QPointer>

class QGraphicsObject;

class ContainerRender : public RenderObject
{
public:
    enum class PourRole
    {
        Pourer,
        Receiver,
    };

    enum class PourSide
    {
        Left,
        Right,
    };

    struct PourAnchor
    {
        QRectF localRect;
        bool enabled = true;
    };

    struct PourDetectionArea
    {
        QRectF localRect;
        PourSide side = PourSide::Left;
        bool enabled = true;
    };

    struct PourEndpoint
    {
        PourAnchor anchor;
        PourDetectionArea detectionArea;
    };

    struct PourGeometry
    {
        PourEndpoint pourer;
        PourEndpoint receiver;
        qreal maxRotationDeg = 78.0;
    };

    ContainerRender();
    ~ContainerRender() override;

    QPainterPath containerCollisionPath() const;
    void setContainerCollisionPath(const QPainterPath& path);

    QRectF innerBounds() const;
    QPainterPath innerClipPath() const;
    RenderObject::Area renderArea(MatterState state) const;

    bool pourEnabled() const;
    void setPourEnabled(bool enabled);
    bool pourAttached() const;
    ContainerRender* attachedPourReceiver() const;
    bool hasAttachedPourer() const;
    ContainerRender* attachedPourer() const;

    qreal pourRatio() const;
    void setPourRatio(qreal ratio);
    void detachPour();
    void updatePourInteraction();

    PourGeometry pourGeometry() const;
    void setPourGeometry(const PourGeometry& geometry);

    PourEndpoint pourEndpoint(PourRole role) const;
    void setPourEndpoint(PourRole role, const PourEndpoint& endpoint);

    PourAnchor pourAnchor(PourRole role) const;
    void setPourAnchor(PourRole role, const PourAnchor& anchor);
    QPointF pourAnchorScenePos(PourRole role) const;
    QRectF pourAnchorSceneRect(PourRole role) const;

    PourDetectionArea pourDetectionArea(PourRole role) const;
    void setPourDetectionArea(PourRole role, const PourDetectionArea& area);
    QRectF pourDetectionAreaSceneRect(PourRole role) const;

    qreal maxPourRotationDeg() const;
    void setMaxPourRotationDeg(qreal degrees);

protected:
    void setInnerBounds(const QRectF& bounds);
    void setInnerClipPath(const QPainterPath& path);
    void setInnerArea(const QRectF& bounds, const QPainterPath& clipPath = QPainterPath());
    void refreshRenderArea();

    virtual QPainterPath defaultInnerClipPath() const;
    virtual RenderObject::Area adjustedRenderArea(MatterState state,
        const RenderObject::Area& baseArea) const;
    virtual bool isInfinitePourSource() const;
    virtual void onPourAttachmentChanged(bool attached);
    virtual void onPourPreviewChanged(ContainerRender* pourer, qreal amountRatio);

private:
    static PourGeometry defaultPourGeometry(const QRectF& bounds);
    ContainerRender* findBestPourReceiverForDraggedPourer() const;
    ContainerRender* findDraggedPourerForReceiver() const;
    bool canAttachPourer(const ContainerRender* pourer) const;
    bool canKeepPourerAttached(const ContainerRender* pourer) const;
    qreal pourAttachmentScore(const ContainerRender* pourer) const;
    void attachPourer(ContainerRender* pourer);
    void applyPourAttachmentTransform();
    void refreshPourHandleGeometry();
    void ensurePourHandle();
    void hidePourHandle();
    void beginPourHandleDrag();
    void changePourHandleRatio(qreal ratio);
    void finishPourHandleDrag();
    qreal previewLiquidTransferFrom(const ContainerRender* pourer, qreal pourRatio) const;
    qreal commitLiquidTransferFrom(ContainerRender* pourer, qreal pourRatio);
    bool isItemUserGrabbed() const;

    QRectF m_innerBounds;
    QPainterPath m_innerClipPath;
    bool m_pourEnabled = false;
    PourGeometry m_pourGeometry;
    QPointer<QGraphicsObject> m_attachedPourReceiverItem;
    QPointer<QGraphicsObject> m_attachedPourerItem;
    QPointer<QGraphicsObject> m_pourHandleItem;
    QPainterPath m_containerCollisionPath;
    qreal m_pourRatio = 0.0;
    qreal m_savedPourZValue = 0.0;
    bool m_hasSavedPourZValue = false;
    bool m_updatingPourTransform = false;
};
