// SPDX-License-Identifier: GPL-2.0-only
#include "terminal/terminalview.h"

#include "terminal/terminalsession.h"

#include <QFontMetricsF>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QPainter>

#include <cmath>

namespace ginna {

namespace {

const QColor background(0, 0, 0);

// characters a monospace font may not have: drawn one cell at a time, so a fallback font's
// different advance cannot push the rest of the row out of the grid
bool drawnAlone(const QString &text, int width)
{
    if (width != 1)
        return true;
    for (const QChar c : text) {
        if (c.unicode() >= 0x0250)
            return true;
    }
    return false;
}

} // namespace

TerminalView::TerminalView(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setFlag(ItemAcceptsInputMethod, true);
    setAcceptedMouseButtons(Qt::NoButton);   // touch is the QML's (scrolling, focus)
    setFillColor(background);
    setOpaquePainting(true);
    setRenderTarget(QQuickPaintedItem::FramebufferObject);

    m_font.setFamilies({QStringLiteral("Cascadia Mono"), QStringLiteral("Cascadia Code"),
                        QStringLiteral("monospace")});
    m_font.setStyleHint(QFont::Monospace);
    m_font.setFixedPitch(true);
    m_font.setKerning(false);
    m_font.setPixelSize(12);
    setFontPixelSize(12);

    m_repaint.setSingleShot(true);
    m_repaint.setInterval(16);
    connect(&m_repaint, &QTimer::timeout, this, [this] { update(); });
    // the cursor is a block with focus, an outline without
    connect(this, &QQuickItem::activeFocusChanged, this, [this] { update(); });
}

void TerminalView::setSession(TerminalSession *session)
{
    if (session == m_session)
        return;
    if (m_session)
        disconnect(m_session, nullptr, this, nullptr);
    m_session = session;
    if (m_session) {
        connect(m_session, &TerminalSession::contentChanged, this, &TerminalView::scheduleUpdate);
        connect(m_session, &TerminalSession::scrollbackChanged, this, [this] {
            // a new line went into the scrollback while looking back: keep the same lines in view
            if (m_scrollOffset > 0)
                setScrollOffset(m_scrollOffset);
        });
        connect(m_session, &TerminalSession::altScreenChanged, this, [this] { setScrollOffset(0); });
        updateSize();
    }
    m_scrollOffset = 0;
    emit scrollOffsetChanged();
    emit sessionChanged();
    update();
}

void TerminalView::setFontPixelSize(int size)
{
    size = qBound(6, size, 40);
    if (size == m_font.pixelSize() && m_cellHeight > 0 && m_boldFont.pixelSize() == size)
        return;
    m_font.setPixelSize(size);
    m_boldFont = m_font;
    m_boldFont.setBold(true);
    const QFontMetricsF metrics(m_font);
    m_cellWidth = metrics.horizontalAdvance(QLatin1Char('M'));
    m_cellHeight = std::ceil(metrics.height());
    m_ascent = metrics.ascent();
    emit fontChanged();
    updateSize();
    update();
}

void TerminalView::setScrollOffset(int lines)
{
    const int max = m_session && !m_session->altScreen() ? m_session->scrollbackCount() : 0;
    lines = qBound(0, lines, max);
    if (lines == m_scrollOffset)
        return;
    m_scrollOffset = lines;
    emit scrollOffsetChanged();
    update();
}

void TerminalView::setCtrlLatched(bool on)
{
    if (on == m_ctrlLatched)
        return;
    m_ctrlLatched = on;
    emit latchesChanged();
}

void TerminalView::setAltLatched(bool on)
{
    if (on == m_altLatched)
        return;
    m_altLatched = on;
    emit latchesChanged();
}

void TerminalView::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size())
        updateSize();
}

void TerminalView::updateSize()
{
    if (!m_session || width() <= 0 || height() <= 0)
        return;
    m_session->resize(int(height() / m_cellHeight), int(width() / m_cellWidth));
}

void TerminalView::scheduleUpdate()
{
    if (!m_repaint.isActive())
        m_repaint.start();
}

void TerminalView::typed()
{
    setScrollOffset(0);
    setCtrlLatched(false);
    setAltLatched(false);
}

void TerminalView::pressKey(int key)
{
    if (!m_session)
        return;
    Qt::KeyboardModifiers mods;
    if (m_ctrlLatched)
        mods |= Qt::ControlModifier;
    if (m_altLatched)
        mods |= Qt::AltModifier;
    m_session->sendKey(key, int(mods));
    typed();
}

void TerminalView::typeText(const QString &text)
{
    if (!m_session)
        return;
    m_session->sendText(text, m_ctrlLatched, m_altLatched);
    typed();
}

void TerminalView::keyPressEvent(QKeyEvent *event)
{
    if (!m_session) {
        event->ignore();
        return;
    }
    Qt::KeyboardModifiers mods = event->modifiers() & (Qt::ShiftModifier | Qt::ControlModifier
                                                       | Qt::AltModifier);
    if (m_ctrlLatched)
        mods |= Qt::ControlModifier;
    if (m_altLatched)
        mods |= Qt::AltModifier;

    const int key = event->key();
    if (m_session->sendKey(key, int(mods))) {
        typed();
        event->accept();
        return;
    }
    QString text = event->text();
    // Ctrl+letter from a hardware keyboard comes as a control character: send the letter
    if ((mods & Qt::ControlModifier) && key >= Qt::Key_A && key <= Qt::Key_Z)
        text = QChar(QLatin1Char(char('a' + (key - Qt::Key_A))));
    if (text.isEmpty() || (text.size() == 1 && text.at(0).unicode() < 0x20
                           && !(mods & Qt::ControlModifier))) {
        event->ignore();
        return;
    }
    m_session->sendText(text, mods & Qt::ControlModifier, mods & Qt::AltModifier);
    typed();
    event->accept();
}

void TerminalView::inputMethodEvent(QInputMethodEvent *event)
{
    // no preedit is shown (prediction is off); only committed text counts
    if (m_session && !event->commitString().isEmpty()) {
        m_session->sendText(event->commitString(), m_ctrlLatched, m_altLatched);
        typed();
    }
    event->accept();
}

QVariant TerminalView::inputMethodQuery(Qt::InputMethodQuery query) const
{
    switch (query) {
    case Qt::ImEnabled:
        return true;
    case Qt::ImHints:
        return int(Qt::ImhNoPredictiveText | Qt::ImhNoAutoUppercase | Qt::ImhPreferLowercase
                   | Qt::ImhNoTextHandles);
    case Qt::ImCursorRectangle:
        if (m_session)
            return QRectF(m_session->cursorColumn() * m_cellWidth,
                          (m_session->cursorRow() + m_scrollOffset) * m_cellHeight, m_cellWidth,
                          m_cellHeight);
        return QRectF();
    case Qt::ImSurroundingText:
    case Qt::ImCurrentSelection:
    case Qt::ImTextBeforeCursor:
    case Qt::ImTextAfterCursor:
        return QString();
    case Qt::ImCursorPosition:
    case Qt::ImAnchorPosition:
        return 0;
    case Qt::ImFont:
        return m_font;
    default:
        return QQuickPaintedItem::inputMethodQuery(query);
    }
}

void TerminalView::paint(QPainter *painter)
{
    if (!m_session)
        return;
    const int rows = m_session->rows();
    const int columns = m_session->columns();
    painter->setRenderHint(QPainter::TextAntialiasing, true);

    for (int r = 0; r < rows; ++r) {
        const int source = r - m_scrollOffset;
        const qreal y = r * m_cellHeight;
        // backgrounds first, so a glyph that overhangs its cell is not cut by the next one
        QVector<TerminalCell> cells;
        cells.reserve(columns);
        for (int c = 0; c < columns; ++c)
            cells.append(m_session->cell(source, c));
        for (int c = 0; c < columns;) {
            const QColor bg = cells.at(c).bg;
            int end = c + 1;
            while (end < columns && cells.at(end).bg == bg)
                ++end;
            if (bg.isValid())
                painter->fillRect(QRectF(c * m_cellWidth, y, (end - c) * m_cellWidth, m_cellHeight), bg);
            c = end;
        }
        // text in runs of the same look
        for (int c = 0; c < columns;) {
            const TerminalCell &first = cells.at(c);
            if (first.text.isEmpty() || first.text == QLatin1String(" ")) {
                ++c;
                continue;
            }
            QString run = first.text;
            int end = c + qMax(1, first.width);
            if (!drawnAlone(first.text, first.width)) {
                while (end < columns) {
                    const TerminalCell &next = cells.at(end);
                    if (next.fg != first.fg || next.bold != first.bold
                        || next.italic != first.italic || next.underline != first.underline
                        || next.strike != first.strike || drawnAlone(next.text, next.width))
                        break;
                    run += next.text.isEmpty() ? QStringLiteral(" ") : next.text;
                    ++end;
                }
            }
            QFont font = first.bold ? m_boldFont : m_font;
            font.setItalic(first.italic);
            font.setUnderline(first.underline);
            font.setStrikeOut(first.strike);
            painter->setFont(font);
            painter->setPen(first.fg);
            painter->drawText(QPointF(c * m_cellWidth, y + m_ascent), run);
            c = end;
        }
    }

    // the cursor: a block in the text's colour, its character drawn over it in the background's
    const int cursorRow = m_session->cursorRow() + m_scrollOffset;
    if (m_session->running() && m_session->cursorVisible() && cursorRow < rows) {
        const TerminalCell cell = m_session->cell(m_session->cursorRow(), m_session->cursorColumn());
        const QRectF rect(m_session->cursorColumn() * m_cellWidth, cursorRow * m_cellHeight,
                          m_cellWidth * qMax(1, cell.width), m_cellHeight);
        if (hasActiveFocus()) {
            painter->fillRect(rect, cell.fg);
            if (!cell.text.isEmpty()) {
                painter->setFont(cell.bold ? m_boldFont : m_font);
                painter->setPen(cell.bg.isValid() ? cell.bg : background);
                painter->drawText(QPointF(rect.x(), rect.y() + m_ascent), cell.text);
            }
        } else {
            painter->setPen(QPen(cell.fg, 1));
            painter->drawRect(rect.adjusted(0.5, 0.5, -0.5, -0.5));
        }
    }
}

} // namespace ginna
