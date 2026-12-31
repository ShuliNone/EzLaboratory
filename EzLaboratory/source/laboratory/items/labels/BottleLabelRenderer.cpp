#include "BottleLabelRenderer.h"

#include <QByteArray>
#include <QFile>
#include <QPainter>
#include <QRegularExpression>
#include <QtSvg/QSvgRenderer>

namespace
{
    QByteArray buildSvgData(const QByteArray& originalSvg, const BottleLabelData& data)
    {
        QString svg = QString::fromUtf8(originalSvg);

        QStringList lines;
        if (data.layout == BottleLabelLayout::SingleCenter) {
            lines = { QString(), data.centerText.toHtmlEscaped(), QString() };
        }
        else {
            lines = { data.topText.toHtmlEscaped(), QString(), data.bottomText.toHtmlEscaped() };
        }

        QRegularExpression textNodeExpression(QStringLiteral("(<text\\b[^>]*>)(.*?)(</text>)"));
        QRegularExpressionMatchIterator matches = textNodeExpression.globalMatch(svg);

        QString result;
        qsizetype lastEnd = 0;
        int lineIndex = 0;
        while (matches.hasNext()) {
            const QRegularExpressionMatch match = matches.next();
            result += svg.mid(lastEnd, match.capturedStart() - lastEnd);

            const QString text = lineIndex < lines.size() ? lines.at(lineIndex) : match.captured(2);
            result += match.captured(1) + text + match.captured(3);

            lastEnd = match.capturedEnd();
            ++lineIndex;
        }

        result += svg.mid(lastEnd);
        return result.toUtf8();
    }
}

QPixmap BottleLabelRenderer::renderLabel(const BottleLabelData& data,
    const QSize& pixelSize,
    const QString& templatePath)
{
    QFile file(templatePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }

    QSvgRenderer renderer(buildSvgData(file.readAll(), data));
    if (!renderer.isValid()) {
        return {};
    }

    QPixmap pixmap(pixelSize);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    renderer.render(&painter);

    return pixmap;
}
