#pragma once

#include <QJsonObject>
#include <QPoint>
#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class LabwareCard; }
QT_END_NAMESPACE

class LabwareCard : public QWidget
{
    Q_OBJECT

public:
    explicit LabwareCard(QWidget* parent = nullptr);
    ~LabwareCard() override;

    QJsonObject cardJson() const;
    void setCardJson(const QJsonObject& card);

    QString templateId() const;
    bool canPlace() const;

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void refreshUi();
    void refreshTitleText();
    void refreshEnabledState();
    void startDrag();

    Ui::LabwareCard* ui;
    QJsonObject m_card;
    QString m_titleText;
    QPoint m_dragStartPos;
};
