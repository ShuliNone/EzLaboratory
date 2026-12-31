#pragma once

#include <QRectF>
#include <QJsonObject>
#include <QList>
#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class Laboratory; };
QT_END_NAMESPACE
struct ExperimentDefinition;
class QEvent;
class QGraphicsScene;
class LabwareCreator;
class LabwareRegistry;

class Laboratory : public QWidget
{
    Q_OBJECT

public:
    Laboratory(QWidget* parent = nullptr);
    ~Laboratory();

    void initializeExperiment(const ExperimentDefinition& experiment);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    Ui::Laboratory* ui;

    LabwareRegistry* m_labwareRegistry = nullptr;
    LabwareCreator* m_labwareCreator = nullptr;
    int m_shapeProfileLoadGeneration = 0;

    QGraphicsScene* m_scene = nullptr;

    QRectF m_worldRect = QRectF(0, 0, 2400, 1600);

    void initLabScene();
    void updateViewAfterResize();
    void scheduleLabwareCards(const QList<QJsonObject>& cards);
    void addReadyLabwareCards(int generation, const QList<QJsonObject>& cards);
    void decreaseRemainingCount(const QString& templateId);
};
