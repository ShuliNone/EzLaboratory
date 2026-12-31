#include "LabSceneView.h"

#include "LabObject/LabObject.h"
#include "LabwareCardJson.h"
#include "LabwareCreator.h"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QGraphicsScene>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>

namespace
{
    QString cardString(const QJsonObject& card, const char* key)
    {
        return card.value(QString::fromLatin1(key)).toString().trimmed();
    }

    bool canPlace(const QJsonObject& card)
    {
        const int limit = card.value(QString::fromLatin1(LabwareCardJson::PlacementLimit)).toInt(0);
        return limit <= 0
            || card.value(QString::fromLatin1(LabwareCardJson::RemainingPlacements)).toInt(0) > 0;
    }
}

LabSceneView::LabSceneView(QWidget* parent)
    : QGraphicsView(parent)
{
    setDragMode(QGraphicsView::NoDrag);
    setAcceptDrops(true);
    viewport()->setAcceptDrops(true);
}

void LabSceneView::setLabwareCreator(const LabwareCreator* creator)
{
    m_labwareCreator = creator;
}

void LabSceneView::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        QGraphicsItem* item = itemAt(event->pos());

        if (!item) {
            m_isPanning = true;
            setDragMode(QGraphicsView::ScrollHandDrag);

            QMouseEvent fakeEvent(
                QEvent::MouseButtonPress,
                event->position(),
                event->globalPosition(),
                Qt::LeftButton,
                Qt::LeftButton,
                event->modifiers());
            QGraphicsView::mousePressEvent(&fakeEvent);
            return;
        }
    }

    QGraphicsView::mousePressEvent(event);
}

void LabSceneView::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_isPanning && event->button() == Qt::LeftButton) {
        QMouseEvent fakeEvent(
            QEvent::MouseButtonRelease,
            event->position(),
            event->globalPosition(),
            Qt::LeftButton,
            Qt::NoButton,
            event->modifiers());
        QGraphicsView::mouseReleaseEvent(&fakeEvent);
        m_isPanning = false;
        setDragMode(QGraphicsView::NoDrag);
        return;
    }

    QGraphicsView::mouseReleaseEvent(event);
}

void LabSceneView::drawBackground(QPainter* painter, const QRectF& rect)
{
    painter->fillRect(rect, QColor(241, 241, 241));
}

void LabSceneView::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->hasFormat(LabwareCardJson::MimeType)) {
        event->acceptProposedAction();
        return;
    }

    QGraphicsView::dragEnterEvent(event);
}

void LabSceneView::dragMoveEvent(QDragMoveEvent* event)
{
    if (event->mimeData()->hasFormat(LabwareCardJson::MimeType)) {
        event->acceptProposedAction();
        return;
    }

    QGraphicsView::dragMoveEvent(event);
}

void LabSceneView::dropEvent(QDropEvent* event)
{
    if (!event->mimeData()->hasFormat(LabwareCardJson::MimeType)) {
        QGraphicsView::dropEvent(event);
        return;
    }

    if (!scene() || !m_labwareCreator) {
        event->ignore();
        return;
    }

    const QJsonDocument document = QJsonDocument::fromJson(
        event->mimeData()->data(LabwareCardJson::MimeType));
    if (!document.isObject()) {
        event->ignore();
        return;
    }

    const QJsonObject card = document.object();
    const QString templateId = cardString(card, LabwareCardJson::TemplateId);
    if (templateId.isEmpty() || !canPlace(card)) {
        event->ignore();
        return;
    }

    LabObject* newItem = m_labwareCreator->createFromJson(card);
    if (!newItem) {
        event->ignore();
        return;
    }

    newItem->setPos(mapToScene(event->position().toPoint()));
    scene()->addItem(newItem);
    viewport()->update();

    emit labwareDropped(templateId);
    event->acceptProposedAction();
}
