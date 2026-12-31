#pragma once

#include <QGraphicsView>

class LabwareCreator;
class QDragEnterEvent;
class QDragMoveEvent;
class QDropEvent;
class QMouseEvent;
class QPainter;

class LabSceneView : public QGraphicsView
{
    Q_OBJECT

public:
    explicit LabSceneView(QWidget* parent = nullptr);

    void setLabwareCreator(const LabwareCreator* creator);

signals:
    void labwareDropped(const QString& templateId);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void drawBackground(QPainter* painter, const QRectF& rect) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    bool m_isPanning = false;
    const LabwareCreator* m_labwareCreator = nullptr;
};
