#include "ui/GlyphIcon.h"

#include <QFont>
#include <QGuiApplication>
#include <QIconEngine>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>
#include <QRawFont>
#include <QTransform>

#include "terminal/TerminalWidget.h"

namespace {

constexpr int kOutlinePixelSize = 256;   ///< the size the glyph's outline is read at
constexpr qreal kFill = 0.80;            ///< the glyph's longer side, as a part of the icon's shorter side

/// The glyph's outline moved to the origin and scaled so its longer side is 1; empty when the
/// icon font is missing or has no glyph for `codePoint`.
QPainterPath unitOutline(char32_t codePoint)
{
    const QString family = TerminalWidget::iconFontFamily();
    if (family.isEmpty()) {
        return {};
    }
    QFont font(family);
    font.setStyleStrategy(QFont::NoFontMerging);
    font.setPixelSize(kOutlinePixelSize);
    const QRawFont raw = QRawFont::fromFont(font);
    if (!raw.isValid() || !raw.supportsCharacter(static_cast<uint>(codePoint))) {
        return {};
    }
    const QList<quint32> indexes = raw.glyphIndexesForString(QString::fromUcs4(&codePoint, 1));
    if (indexes.size() != 1 || indexes.constFirst() == 0) {
        return {};
    }
    const QPainterPath outline = raw.pathForGlyph(indexes.constFirst());
    const QRectF box = outline.boundingRect();
    const qreal longer = qMax(box.width(), box.height());
    if (longer <= 0) {
        return {};
    }
    QTransform unit;
    unit.scale(1.0 / longer, 1.0 / longer);
    unit.translate(-box.x(), -box.y());
    return unit.map(outline);
}

class GlyphIconEngine : public QIconEngine
{
public:
    explicit GlyphIconEngine(const QPainterPath& outline)
        : m_outline(outline)
    {
    }

    void paint(QPainter* painter, const QRect& rect, QIcon::Mode mode, QIcon::State state) override
    {
        Q_UNUSED(state);
        const QPalette palette = QGuiApplication::palette();
        const QColor color = palette.color(mode == QIcon::Disabled ? QPalette::Disabled : QPalette::Active,
                                           QPalette::WindowText);
        const qreal side = kFill * qMin(rect.width(), rect.height());
        const QRectF box = m_outline.boundingRect();
        const QPointF centre = QRectF(rect).center();
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->translate(centre.x() - side * box.width() / 2.0, centre.y() - side * box.height() / 2.0);
        painter->scale(side, side);
        painter->fillPath(m_outline, color);
        painter->restore();
    }

    QPixmap pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) override
    {
        QPixmap pixmap(size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        paint(&painter, QRect(QPoint(0, 0), size), mode, state);
        return pixmap;
    }

    QIconEngine* clone() const override { return new GlyphIconEngine(m_outline); }

private:
    QPainterPath m_outline;
};

} // namespace

namespace GlyphIcon {

QIcon make(char32_t codePoint)
{
    const QPainterPath outline = unitOutline(codePoint);
    return outline.isEmpty() ? QIcon() : QIcon(new GlyphIconEngine(outline));
}

} // namespace GlyphIcon
