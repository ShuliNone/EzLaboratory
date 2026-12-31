#include "LabwareSidebar.h"

#include "LabwareCard.h"
#include "LabwareCardJson.h"

#include <QScrollArea>
#include <QFrame>
#include <QVBoxLayout>

LabwareSidebar::LabwareSidebar(QWidget* parent)
    : QWidget(parent)
    , m_scrollArea(new QScrollArea(this))
    , m_content(new QWidget(m_scrollArea))
    , m_contentLayout(new QVBoxLayout(m_content))
{
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    setAttribute(Qt::WA_StyledBackground, true);
    m_content->setAttribute(Qt::WA_StyledBackground, true);
    m_content->setStyleSheet(QStringLiteral("background: transparent;"));

    m_contentLayout->setContentsMargins(10, 10, 10, 10);
    m_contentLayout->setSpacing(8);
    m_contentLayout->addStretch(1);

    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    m_scrollArea->setWidget(m_content);
    rootLayout->addWidget(m_scrollArea);
}

QList<QJsonObject> LabwareSidebar::cards() const
{
    return m_cards;
}

void LabwareSidebar::setCards(const QList<QJsonObject>& cards)
{
    clearCards();
    for (const QJsonObject& card : cards) {
        addCard(card);
    }
}

void LabwareSidebar::clearCards()
{
    while (QLayoutItem* item = m_contentLayout->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }

    m_cards.clear();
    m_cardWidgets.clear();
    m_contentLayout->addStretch(1);
}

bool LabwareSidebar::addCard(const QJsonObject& card)
{
    const QString templateId = templateIdOf(card);
    if (templateId.isEmpty() || rowForTemplateId(templateId) >= 0) {
        return false;
    }

    m_cards.push_back(card);
    appendCardWidget(card);
    return true;
}

QJsonObject LabwareSidebar::cardForTemplateId(const QString& templateId) const
{
    const int row = rowForTemplateId(templateId);
    return row >= 0 ? m_cards.at(row) : QJsonObject();
}

bool LabwareSidebar::canPlace(const QString& templateId) const
{
    const QJsonObject card = cardForTemplateId(templateId);
    if (card.isEmpty()) {
        return false;
    }

    const int limit = placementLimitOf(card);
    return limit <= 0 || remainingPlacementsOf(card) > 0;
}

bool LabwareSidebar::consumePlacement(const QString& templateId)
{
    const int row = rowForTemplateId(templateId);
    if (row < 0) {
        return false;
    }

    QJsonObject& card = m_cards[row];
    const int limit = placementLimitOf(card);
    if (limit <= 0) {
        return true;
    }

    const int remaining = remainingPlacementsOf(card);
    if (remaining <= 0) {
        return false;
    }

    setRemainingPlacements(card, remaining - 1);

    if (LabwareCard* widget = m_cardWidgets.value(templateIdOf(card), nullptr)) {
        widget->setCardJson(card);
    }
    return true;
}

QString LabwareSidebar::templateIdOf(const QJsonObject& card)
{
    return card.value(QString::fromLatin1(LabwareCardJson::TemplateId)).toString().trimmed();
}

int LabwareSidebar::placementLimitOf(const QJsonObject& card)
{
    return card.value(QString::fromLatin1(LabwareCardJson::PlacementLimit)).toInt(0);
}

int LabwareSidebar::remainingPlacementsOf(const QJsonObject& card)
{
    return card.value(QString::fromLatin1(LabwareCardJson::RemainingPlacements)).toInt(0);
}

void LabwareSidebar::setRemainingPlacements(QJsonObject& card, int remaining)
{
    card.insert(QString::fromLatin1(LabwareCardJson::RemainingPlacements), qMax(0, remaining));
}

int LabwareSidebar::rowForTemplateId(const QString& templateId) const
{
    const QString id = templateId.trimmed();
    for (int i = 0; i < m_cards.size(); ++i) {
        if (templateIdOf(m_cards.at(i)) == id) {
            return i;
        }
    }

    return -1;
}

void LabwareSidebar::appendCardWidget(const QJsonObject& card)
{
    auto* widget = new LabwareCard(m_content);
    widget->setCardJson(card);
    m_contentLayout->insertWidget(qMax(0, m_contentLayout->count() - 1), widget);
    m_cardWidgets.insert(templateIdOf(card), widget);
}
