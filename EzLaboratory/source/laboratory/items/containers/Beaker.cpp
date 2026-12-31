#include "Beaker.h"
#include "LabwareShapeProfile.h"
#include "LiquidItem.h"

#include <QGraphicsLineItem>
#include <QDebug>
#include <QPainter>
#include <QStringList>
#include <QStyleOptionGraphicsItem>

namespace
{
    constexpr const char* kBeakerPath =
        ":/EzLaboratory/images/labcontainer/beaker.png";
    constexpr qreal kLabwareScale = 1.5;

    constexpr qreal scaled(qreal value)
    {
        return value * kLabwareScale;
    }

    qreal normalizedRatio(qreal ratio)
    {
        return qBound<qreal>(0.0, ratio, 1.0);
    }

    Beaker::Capacity normalizedCapacity(Beaker::Capacity capacity)
    {
        capacity.liquid = normalizedRatio(capacity.liquid);
        capacity.solid = normalizedRatio(capacity.solid);
        capacity.gas = normalizedRatio(capacity.gas);
        return capacity;
    }

    StoredSubstance normalizedStoredSubstance(StoredSubstance substance)
    {
        substance.chemicalId = substance.chemicalId.trimmed();
        substance.displayName = substance.displayName.trimmed();
        substance.amountRatio = normalizedRatio(substance.amountRatio);
        return substance;
    }

    QString stateName(MatterState state)
    {
        switch (state) {
        case MatterState::Liquid:
            return QStringLiteral("liquid");
        case MatterState::Solid:
            return QStringLiteral("solid");
        case MatterState::Gas:
            return QStringLiteral("gas");
        }

        return QStringLiteral("unknown");
    }

    void appendContentEntries(QStringList& entries,
        MatterState state,
        const QList<StoredSubstance>& substances)
    {
        for (const StoredSubstance& substance : substances) {
            if (substance.chemicalId.trimmed().isEmpty()
                || substance.amountRatio <= 0.0) {
                continue;
            }

            const QString name = substance.displayName.trimmed().isEmpty()
                ? substance.chemicalId
                : substance.displayName;
            entries.push_back(QStringLiteral("%1:%2(%3)")
                .arg(stateName(state), name)
                .arg(substance.amountRatio, 0, 'f', 3));
        }
    }

    void logBeakerContents(const Beaker* beaker)
    {
        if (!beaker) {
            return;
        }

        QStringList entries;
        appendContentEntries(entries, MatterState::Liquid, beaker->contents(MatterState::Liquid));
        appendContentEntries(entries, MatterState::Solid, beaker->contents(MatterState::Solid));
        appendContentEntries(entries, MatterState::Gas, beaker->contents(MatterState::Gas));

        qDebug().noquote() << QStringLiteral("[Beaker] contents: %1")
            .arg(entries.isEmpty() ? QStringLiteral("(empty)") : entries.join(QStringLiteral(", ")));
    }

    QRectF beakerInnerBounds(const QSizeF& size)
    {
        return QRectF(scaled(18.0),
            scaled(36.0),
            size.width() - scaled(36.0),
            size.height() - scaled(52.0));
    }

    QPainterPath beakerInnerClipPath(const QRectF& bounds)
    {
        QPainterPath path;
        path.moveTo(bounds.left() + scaled(6.0), bounds.top());
        path.lineTo(bounds.right() + scaled(8.0), bounds.top());
        path.lineTo(bounds.right() + scaled(8.0), bounds.bottom());
        path.lineTo(bounds.left() + scaled(8.0), bounds.bottom());
        path.closeSubpath();
        return path;
    }

    LabwareShapeProfile beakerProfile()
    {
        return LabwareShapeProfileCache::profileFor(QStringLiteral("beaker"));
    }
}

Beaker::Beaker(QGraphicsItem* parent)
    : ReactionVessel(QStringLiteral("beaker"),
          QStringLiteral("Beaker"),
          beakerProfile().objectSize,
          parent)
    , ContainerRender()
    , m_bodyPixmap(QString::fromUtf8(kBeakerPath))
    , m_liquidItem(new LiquidItem(this))
    , m_previewLiquidLineItem(new QGraphicsLineItem(this))
{
    m_previewLiquidLineItem->setZValue(1000.0);
    m_previewLiquidLineItem->setVisible(false);
    m_previewLiquidLineItem->setPen(QPen(QColor(70, 110, 220), 1.5, Qt::DashLine));

    const LabwareShapeProfile profile = beakerProfile();
    setContainerCollisionPath(profile.outerCollisionPath);
    if (!profile.contentVolumePath.isEmpty()) {
        setInnerArea(profile.contentVolumePath.boundingRect(), profile.contentVolumePath);
    }
    else {
        const QRectF inner = beakerInnerBounds(objectSize());
        setInnerArea(inner, beakerInnerClipPath(inner));
    }
    configurePourGeometry();
    syncLiquidItem();
}

Beaker::~Beaker() = default;

Beaker::Capacity Beaker::capacity() const
{
    return m_capacity;
}

void Beaker::setCapacity(const Capacity& capacity)
{
    const Capacity next = normalizedCapacity(capacity);
    if (qFuzzyCompare(m_capacity.liquid + 1.0, next.liquid + 1.0)
        && qFuzzyCompare(m_capacity.solid + 1.0, next.solid + 1.0)
        && qFuzzyCompare(m_capacity.gas + 1.0, next.gas + 1.0)) {
        return;
    }

    m_capacity = next;
    emit capacityChanged();
    syncLiquidItem();
}

qreal Beaker::capacityRatio(MatterState state) const
{
    switch (state) {
    case MatterState::Liquid:
        return m_capacity.liquid;
    case MatterState::Solid:
        return m_capacity.solid;
    case MatterState::Gas:
        return m_capacity.gas;
    }

    return 0.0;
}

void Beaker::setCapacityRatio(MatterState state, qreal ratio)
{
    Capacity next = m_capacity;
    const qreal normalized = normalizedRatio(ratio);

    switch (state) {
    case MatterState::Liquid:
        next.liquid = normalized;
        break;
    case MatterState::Solid:
        next.solid = normalized;
        break;
    case MatterState::Gas:
        next.gas = normalized;
        break;
    }

    setCapacity(next);
}

qreal Beaker::totalAmountRatio(MatterState state) const
{
    qreal total = 0.0;
    for (const StoredSubstance& substance : contents(state)) {
        total += normalizedRatio(substance.amountRatio);
    }

    return qMin(total, capacityRatio(state));
}

qreal Beaker::remainingAmountRatio(MatterState state) const
{
    return qMax<qreal>(0.0, capacityRatio(state) - totalAmountRatio(state));
}

bool Beaker::canAccept(MatterState state, qreal amountRatio) const
{
    return amountRatio > 0.0 && remainingAmountRatio(state) > 0.0;
}

qreal Beaker::addContent(MatterState state, const StoredSubstance& substance)
{
    StoredSubstance next = normalizedStoredSubstance(substance);
    if (next.chemicalId.isEmpty() || next.amountRatio <= 0.0) {
        return 0.0;
    }

    const qreal accepted = qMin(next.amountRatio, remainingAmountRatio(state));
    if (accepted <= 0.0) {
        return 0.0;
    }

    const qreal currentAmount = amountRatioFor(state, next.chemicalId);
    if (contentChemicalIds(state).contains(next.chemicalId)) {
        setAmountRatioFor(state, next.chemicalId, currentAmount + accepted);
    }
    else {
        next.amountRatio = accepted;
        addStateContent(state, next);
    }

    logBeakerContents(this);
    return accepted;
}

qreal Beaker::removeContent(MatterState state,
    const QString& chemicalId,
    qreal amountRatio)
{
    const QString id = chemicalId.trimmed();
    const qreal requested = normalizedRatio(amountRatio);
    if (id.isEmpty() || requested <= 0.0) {
        return 0.0;
    }

    const qreal currentAmount = amountRatioFor(state, id);
    const qreal removed = qMin(currentAmount, requested);
    if (removed <= 0.0) {
        return 0.0;
    }

    setAmountRatioFor(state, id, currentAmount - removed);
    return removed;
}

LiquidItem* Beaker::liquidItem() const
{
    return m_liquidItem;
}

void Beaker::paint(QPainter* painter,
    const QStyleOptionGraphicsItem*,
    QWidget*)
{
    if (!painter) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    if (!m_bodyPixmap.isNull()) {
        painter->drawPixmap(boundingRect().toAlignedRect(), m_bodyPixmap);
    }
    else {
        const QRectF body = boundingRect().adjusted(
            scaled(10.0), scaled(8.0), -scaled(10.0), -scaled(6.0));
        painter->setPen(QPen(QColor(80, 100, 115, 190), 2.0));
        painter->setBrush(QColor(235, 246, 255, 42));
        painter->drawRoundedRect(body, 4.0, 4.0);
        painter->drawLine(body.topLeft(), QPointF(body.left() + scaled(10.0), body.bottom()));
        painter->drawLine(body.topRight(), QPointF(body.right() - scaled(10.0), body.bottom()));
    }

    paintSelectionOutline(painter);
    painter->restore();
}

RenderObject::Area Beaker::adjustedRenderArea(MatterState state,
    const RenderObject::Area& baseArea) const
{
    RenderObject::Area result = baseArea;
    if (state == MatterState::Gas) {
        result.bounds = result.bounds.adjusted(0.0, -scaled(8.0), 0.0, 0.0);
    }

    return result;
}

void Beaker::onReactionVesselContentsChanged(MatterState state)
{
    if (state == MatterState::Liquid) {
        syncLiquidItem();
    }
}

void Beaker::onPourPreviewChanged(ContainerRender*, qreal amountRatio)
{
    setPreviewLiquidAmountRatio(amountRatio);
}

void Beaker::configurePourGeometry()
{
    const QSizeF size = objectSize();
    const QRectF anchorReference = beakerInnerBounds(size);

    ContainerRender::PourGeometry geometry = pourGeometry();
    geometry.maxRotationDeg = 78.0;
    setPourEnabled(true);

    geometry.pourer.anchor.localRect = QRectF(
        anchorReference.left() - scaled(34.0),
        anchorReference.top() - scaled(26.0),
        scaled(34.0),
        scaled(24.0));
    geometry.pourer.detectionArea.localRect = QRectF(
        -scaled(18.0), scaled(8.0), scaled(18.0), size.height() - scaled(16.0));
    geometry.pourer.detectionArea.side = ContainerRender::PourSide::Left;

    geometry.receiver.anchor.localRect = QRectF(
        anchorReference.right() + scaled(4.0),
        anchorReference.top() - scaled(27.0),
        scaled(38.0),
        scaled(24.0));
    geometry.receiver.detectionArea.localRect = QRectF(
        size.width() - scaled(5.0), scaled(8.0), scaled(12.0), size.height() - scaled(16.0));
    geometry.receiver.detectionArea.side = ContainerRender::PourSide::Right;

    setPourGeometry(geometry);
}

void Beaker::syncLiquidItem()
{
    if (!m_liquidItem) {
        return;
    }

    const qreal capacity = capacityRatio(MatterState::Liquid);
    const qreal fill = capacity > 0.0
        ? qBound<qreal>(0.0, totalAmountRatio(MatterState::Liquid) / capacity, 1.0)
        : 0.0;

    m_liquidItem->setArea(renderArea(MatterState::Liquid));
    m_liquidItem->setSubstances(liquids());
    m_liquidItem->setFillRatio(fill);
    m_liquidItem->setVisible(fill > 0.0 && hasLiquid());
    refreshPreviewLiquidLine();
}

void Beaker::setPreviewLiquidAmountRatio(qreal ratio)
{
    const qreal next = qMin(normalizedRatio(ratio), remainingAmountRatio(MatterState::Liquid));
    if (qFuzzyCompare(m_previewLiquidAmountRatio + 1.0, next + 1.0)) {
        return;
    }

    m_previewLiquidAmountRatio = next;
    refreshPreviewLiquidLine();
}

void Beaker::refreshPreviewLiquidLine()
{
    if (!m_previewLiquidLineItem) {
        return;
    }

    const qreal capacity = capacityRatio(MatterState::Liquid);
    if (capacity <= 0.0 || m_previewLiquidAmountRatio <= 0.0) {
        m_previewLiquidLineItem->setVisible(false);
        return;
    }

    const QRectF inner = innerBounds();
    const qreal fill = qBound<qreal>(0.0,
        (totalAmountRatio(MatterState::Liquid) + m_previewLiquidAmountRatio) / capacity,
        1.0);
    const qreal y = inner.bottom() - inner.height() * fill;

    m_previewLiquidLineItem->setLine(inner.left() + scaled(4.0),
        y,
        inner.right() - scaled(4.0),
        y);
    m_previewLiquidLineItem->setVisible(true);
}

qreal Beaker::amountRatioFor(MatterState state, const QString& chemicalId) const
{
    switch (state) {
    case MatterState::Liquid:
        return liquidAmountRatio(chemicalId);
    case MatterState::Solid:
        return solidAmountRatio(chemicalId);
    case MatterState::Gas:
        return gasAmountRatio(chemicalId);
    }

    return 0.0;
}

void Beaker::setAmountRatioFor(MatterState state,
    const QString& chemicalId,
    qreal ratio)
{
    switch (state) {
    case MatterState::Liquid:
        setLiquidAmountRatio(chemicalId, ratio);
        break;
    case MatterState::Solid:
        setSolidAmountRatio(chemicalId, ratio);
        break;
    case MatterState::Gas:
        setGasAmountRatio(chemicalId, ratio);
        break;
    }
}

void Beaker::addStateContent(MatterState state, const StoredSubstance& substance)
{
    switch (state) {
    case MatterState::Liquid:
        addLiquid(substance);
        break;
    case MatterState::Solid:
        addSolid(substance);
        break;
    case MatterState::Gas:
        addGas(substance);
        break;
    }
}
