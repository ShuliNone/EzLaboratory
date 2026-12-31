#pragma once

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QWidget>

class LabwareCard;
class QScrollArea;
class QVBoxLayout;

class LabwareSidebar : public QWidget
{
    Q_OBJECT

public:
    explicit LabwareSidebar(QWidget* parent = nullptr);

    QList<QJsonObject> cards() const;
    void setCards(const QList<QJsonObject>& cards);
    void clearCards();
    bool addCard(const QJsonObject& card);

    QJsonObject cardForTemplateId(const QString& templateId) const;
    bool canPlace(const QString& templateId) const;
    bool consumePlacement(const QString& templateId);

private:
    static QString templateIdOf(const QJsonObject& card);
    static int placementLimitOf(const QJsonObject& card);
    static int remainingPlacementsOf(const QJsonObject& card);
    static void setRemainingPlacements(QJsonObject& card, int remaining);

    int rowForTemplateId(const QString& templateId) const;
    void appendCardWidget(const QJsonObject& card);

    QList<QJsonObject> m_cards;
    QHash<QString, LabwareCard*> m_cardWidgets;
    QScrollArea* m_scrollArea = nullptr;
    QWidget* m_content = nullptr;
    QVBoxLayout* m_contentLayout = nullptr;
};
