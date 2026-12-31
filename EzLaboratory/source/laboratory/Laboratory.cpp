#include "Laboratory.h"

#include "ExperimentParser.h"
#include "LabwareCardJson.h"
#include "LabwareCreator.h"
#include "LabwareRegistry.h"
#include "LabwareShapeProfile.h"
#include "scene/LabSceneView.h"
#include "ui_Laboratory.h"

#include <QEvent>
#include <QGraphicsScene>
#include <QHash>
#include <QMetaObject>
#include <QPointer>
#include <QScrollBar>
#include <QStringList>
#include <QThreadPool>
#include <QTimer>

namespace
{
    QString shapeProfileIdOf(const QJsonObject& card)
    {
        const QString objectType = card.value(QString::fromLatin1(LabwareCardJson::ObjectType))
            .toString()
            .trimmed();
        return card.value(QString::fromLatin1(LabwareCardJson::ShapeProfileId))
            .toString(objectType)
            .trimmed();
    }
}

Laboratory::Laboratory(QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::Laboratory())
    , m_labwareRegistry(new LabwareRegistry())
    , m_labwareCreator(new LabwareCreator())
{
    ui->setupUi(this);

    initLabScene();

    QTimer::singleShot(0, this, [this]() {
        updateViewAfterResize();
        });
}

Laboratory::~Laboratory()
{
    delete m_labwareCreator;
    delete m_labwareRegistry;
    delete ui;
}

void Laboratory::initializeExperiment(const ExperimentDefinition& experiment)
{
    setWindowTitle(experiment.card.title.isEmpty()
        ? QStringLiteral("EzLaboratory")
        : experiment.card.title);

    const QList<QJsonObject> cards = m_labwareRegistry->cardsForExperiment(experiment);
    ui->labwareSidebar->clearCards();
    scheduleLabwareCards(cards);

    if (m_scene) {
        m_scene->clear();
        m_scene->setSceneRect(m_worldRect);
    }
}

void Laboratory::initLabScene()
{
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(m_worldRect);

    ui->graphicsViewLab->setScene(m_scene);
    ui->graphicsViewLab->setLabwareCreator(m_labwareCreator);
    connect(ui->graphicsViewLab, &LabSceneView::labwareDropped,
        this, &Laboratory::decreaseRemainingCount);

    ui->graphicsViewLab->setRenderHint(QPainter::Antialiasing, true);
    ui->graphicsViewLab->setViewportUpdateMode(QGraphicsView::BoundingRectViewportUpdate);
    ui->graphicsViewLab->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->graphicsViewLab->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->graphicsViewLab->viewport()->installEventFilter(this);
}

bool Laboratory::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == ui->graphicsViewLab->viewport() && event->type() == QEvent::Resize) {
        updateViewAfterResize();
    }
    return QWidget::eventFilter(watched, event);
}

void Laboratory::updateViewAfterResize()
{
    if (!ui || !ui->graphicsViewLab || !m_scene)
        return;

    m_scene->setSceneRect(m_worldRect);

    QScrollBar* hBar = ui->graphicsViewLab->horizontalScrollBar();
    QScrollBar* vBar = ui->graphicsViewLab->verticalScrollBar();

    if (hBar) {
        hBar->setValue(qBound(hBar->minimum(), hBar->value(), hBar->maximum()));
    }
    if (vBar) {
        vBar->setValue(qBound(vBar->minimum(), vBar->value(), vBar->maximum()));
    }
}

void Laboratory::scheduleLabwareCards(const QList<QJsonObject>& cards)
{
    const int generation = ++m_shapeProfileLoadGeneration;

    QHash<QString, QList<QJsonObject>> cardsByProfile;
    QStringList profileOrder;
    for (const QJsonObject& card : cards) {
        const QString profileId = shapeProfileIdOf(card);
        if (profileId.isEmpty()) {
            continue;
        }

        if (!cardsByProfile.contains(profileId)) {
            profileOrder.push_back(profileId);
        }
        cardsByProfile[profileId].push_back(card);
    }

    const QPointer<Laboratory> self(this);
    for (const QString& profileId : profileOrder) {
        const QList<QJsonObject> readyCards = cardsByProfile.value(profileId);
        if (LabwareShapeProfileCache::isCached(profileId)) {
            addReadyLabwareCards(generation, readyCards);
            continue;
        }

        QThreadPool::globalInstance()->start([self, generation, profileId, readyCards]() {
            LabwareShapeProfileCache::profileFor(profileId);

            if (!self) {
                return;
            }

            QMetaObject::invokeMethod(self.data(), [self, generation, readyCards]() {
                if (!self) {
                    return;
                }

                self->addReadyLabwareCards(generation, readyCards);
            }, Qt::QueuedConnection);
        });
    }
}

void Laboratory::addReadyLabwareCards(int generation, const QList<QJsonObject>& cards)
{
    if (generation != m_shapeProfileLoadGeneration || !ui || !ui->labwareSidebar) {
        return;
    }

    for (const QJsonObject& card : cards) {
        ui->labwareSidebar->addCard(card);
    }
}

void Laboratory::decreaseRemainingCount(const QString& templateId)
{
    ui->labwareSidebar->consumePlacement(templateId);
}

