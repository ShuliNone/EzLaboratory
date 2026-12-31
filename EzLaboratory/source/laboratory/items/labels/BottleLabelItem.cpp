#include "BottleLabelItem.h"

#include "BottleLabelRenderer.h"

#include <QPainter>
#include <QStyleOptionGraphicsItem>

BottleLabelItem::BottleLabelItem(QGraphicsItem* parent)
    : QGraphicsObject(parent)
    , RenderObject()
{
    setAcceptedMouseButtons(Qt::NoButton);
    setFlag(QGraphicsItem::ItemIsMovable, false);
    setFlag(QGraphicsItem::ItemIsSelectable, false);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges, false);
    setZValue(2.0);
    setVisible(false);
}

BottleLabelItem::~BottleLabelItem() = default;

BottleLabelData BottleLabelItem::labelData() const
{
    return m_data;
}

void BottleLabelItem::setLabelData(const BottleLabelData& data)
{
    m_data = data;
    refreshPixmap();
}

QString BottleLabelItem::templatePath() const
{
    return m_templatePath;
}

void BottleLabelItem::setTemplatePath(const QString& path)
{
    if (m_templatePath == path) {
        return;
    }

    m_templatePath = path;
    refreshPixmap();
}

QPainterPath BottleLabelItem::parentClipPath() const
{
    return m_parentClipPath;
}

void BottleLabelItem::setParentClipPath(const QPainterPath& path)
{
    m_parentClipPath = path;
    update();
}

QSizeF BottleLabelItem::logicalSize() const
{
    return m_logicalSize;
}

void BottleLabelItem::setLogicalSize(const QSizeF& size)
{
    const QSizeF next(qMax<qreal>(0.0, size.width()), qMax<qreal>(0.0, size.height()));
    if (m_logicalSize == next) {
        return;
    }

    m_logicalSize = next;

    RenderObject::Area nextArea = area();
    nextArea.bounds = QRectF(QPointF(0.0, 0.0), m_logicalSize);
    QPainterPath clip;
    if (!nextArea.bounds.isEmpty()) {
        clip.addRect(nextArea.bounds);
    }
    nextArea.clipPath = clip;
    nextArea.collisionPath = clip;
    setArea(nextArea);
    refreshPixmap();
}

QRectF BottleLabelItem::boundingRect() const
{
    return renderBoundingRect();
}

void BottleLabelItem::paint(QPainter* painter,
    const QStyleOptionGraphicsItem*,
    QWidget*)
{
    if (!painter || m_pixmap.isNull()) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    if (!m_parentClipPath.isEmpty()) {
        painter->setClipPath(mapFromParent(m_parentClipPath), Qt::IntersectClip);
    }
    applyClip(painter);
    painter->drawPixmap(contentBounds().toAlignedRect(), m_pixmap);
    painter->restore();
}

void BottleLabelItem::onAreaAboutToChange()
{
    prepareGeometryChange();
}

void BottleLabelItem::onAreaChanged()
{
    update();
}

void BottleLabelItem::onClipEnabledChanged(bool)
{
    update();
}

void BottleLabelItem::refreshPixmap()
{
    if (m_logicalSize.isEmpty() || m_data.isEmpty()) {
        m_pixmap = QPixmap();
        setVisible(false);
        update();
        return;
    }

    const QSize pixelSize(
        qMax(1, qRound(m_logicalSize.width() * 4.0)),
        qMax(1, qRound(m_logicalSize.height() * 4.0)));
    const QPixmap rendered = BottleLabelRenderer::renderLabel(m_data, pixelSize, m_templatePath);
    if (rendered.isNull()) {
        m_pixmap = QPixmap();
        setVisible(false);
        update();
        return;
    }

    QPixmap scaledLabel = rendered.scaled(m_logicalSize.toSize(),
        Qt::IgnoreAspectRatio,
        Qt::SmoothTransformation);

    QPixmap composed(m_logicalSize.toSize());
    composed.fill(Qt::transparent);

    QPainter painter(&composed);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::white);
    painter.drawRoundedRect(QRectF(QPointF(0.0, 0.0), m_logicalSize), 4.0, 4.0);
    painter.drawPixmap(0, 0, scaledLabel);

    m_pixmap = composed;
    setVisible(true);
    update();
}
