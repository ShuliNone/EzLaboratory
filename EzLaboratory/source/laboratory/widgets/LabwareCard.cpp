#include "LabwareCard.h"

#include "LabwareCardJson.h"
#include "ui_LabwareCard.h"

#include <QApplication>
#include <QDrag>
#include <QFontMetrics>
#include <QJsonDocument>
#include <QLabel>
#include <QMimeData>
#include <QMouseEvent>
#include <QPixmap>
#include <QStyle>

namespace
{
    QString cardString(const QJsonObject& card, const char* key)
    {
        return card.value(QString::fromLatin1(key)).toString().trimmed();
    }

    int cardInt(const QJsonObject& card, const char* key)
    {
        return card.value(QString::fromLatin1(key)).toInt(0);
    }

    QString statusText(const QJsonObject& card)
    {
        const int limit = cardInt(card, LabwareCardJson::PlacementLimit);
        if (limit <= 0) {
            return QStringLiteral("数量不限");
        }

        return QStringLiteral("剩余 %1 / %2")
            .arg(cardInt(card, LabwareCardJson::RemainingPlacements))
            .arg(limit);
    }
}

LabwareCard::LabwareCard(QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::LabwareCard())
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);
    setCursor(Qt::OpenHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setStyleSheet(QStringLiteral(
        "QWidget#LabwareCard {"
        "    background: #FFFFFF;"
        "    border: 1px solid #CAD8E0;"
        "    border-radius: 8px;"
        "}"
        "QWidget#LabwareCard:hover {"
        "    border-color: #8FA5B3;"
        "    background: #FBFDFE;"
        "}"
        "QWidget#LabwareCard:disabled {"
        "    background: #F2F4F5;"
        "    border-color: #E1E5E8;"
        "}"
        "QLabel#titleLabel {"
        "    color: #142231;"
        "    font-size: 13px;"
        "    font-weight: 700;"
        "}"
        "QLabel#statusLabel {"
        "    color: #667785;"
        "    font-size: 11px;"
        "}"
    ));
    ui->titleLabel->setToolTip(QString());
}

LabwareCard::~LabwareCard()
{
    delete ui;
}

QJsonObject LabwareCard::cardJson() const
{
    return m_card;
}

void LabwareCard::setCardJson(const QJsonObject& card)
{
    m_card = card;
    refreshUi();
    refreshEnabledState();
}

QString LabwareCard::templateId() const
{
    return cardString(m_card, LabwareCardJson::TemplateId);
}

bool LabwareCard::canPlace() const
{
    const int limit = cardInt(m_card, LabwareCardJson::PlacementLimit);
    return limit <= 0 || cardInt(m_card, LabwareCardJson::RemainingPlacements) > 0;
}

void LabwareCard::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragStartPos = event->pos();
        setCursor(Qt::ClosedHandCursor);
    }

    QWidget::mousePressEvent(event);
}

void LabwareCard::mouseMoveEvent(QMouseEvent* event)
{
    if (!(event->buttons() & Qt::LeftButton) || !canPlace()) {
        QWidget::mouseMoveEvent(event);
        return;
    }

    if ((event->pos() - m_dragStartPos).manhattanLength() < QApplication::startDragDistance()) {
        QWidget::mouseMoveEvent(event);
        return;
    }

    startDrag();
}

void LabwareCard::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    refreshTitleText();
}

void LabwareCard::refreshUi()
{
    m_titleText = cardString(m_card, LabwareCardJson::DisplayName).isEmpty()
        ? cardString(m_card, LabwareCardJson::ObjectType)
        : cardString(m_card, LabwareCardJson::DisplayName);
    refreshTitleText();
    ui->statusLabel->setText(statusText(m_card));

    const QPixmap icon(cardString(m_card, LabwareCardJson::IconPath));
    ui->iconLabel->setPixmap(icon.isNull()
        ? QPixmap()
        : icon.scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void LabwareCard::refreshTitleText()
{
    if (!ui || !ui->titleLabel) {
        return;
    }

    const QFontMetrics metrics(ui->titleLabel->font());
    const int width = qMax(24, ui->titleLabel->width());
    ui->titleLabel->setText(metrics.elidedText(m_titleText, Qt::ElideRight, width));
    ui->titleLabel->setToolTip(m_titleText);
}

void LabwareCard::refreshEnabledState()
{
    setEnabled(canPlace());
    style()->unpolish(this);
    style()->polish(this);
}

void LabwareCard::startDrag()
{
    auto* mimeData = new QMimeData();
    mimeData->setData(LabwareCardJson::MimeType,
        QJsonDocument(m_card).toJson(QJsonDocument::Compact));

    auto* drag = new QDrag(this);
    drag->setMimeData(mimeData);

    const QPixmap icon = ui->iconLabel->pixmap();
    if (!icon.isNull()) {
        drag->setPixmap(icon.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    setCursor(Qt::OpenHandCursor);
    drag->exec(Qt::CopyAction);
}
