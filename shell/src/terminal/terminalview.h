// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QFont>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace ginna {

class TerminalSession;

// Draws a TerminalSession's screen in a monospace font and sends it the keys typed on the
// on-screen keyboard (text through the input method, Backspace/Enter as key events). Its size
// sets the terminal's rows and columns. scrollOffset > 0 looks back into the scrollback.
class TerminalView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(ginna::TerminalSession *session READ session WRITE setSession NOTIFY sessionChanged)
    Q_PROPERTY(int fontPixelSize READ fontPixelSize WRITE setFontPixelSize NOTIFY fontChanged)
    Q_PROPERTY(qreal cellWidth READ cellWidth NOTIFY fontChanged)
    Q_PROPERTY(qreal cellHeight READ cellHeight NOTIFY fontChanged)
    Q_PROPERTY(int scrollOffset READ scrollOffset WRITE setScrollOffset NOTIFY scrollOffsetChanged)
    // the next typed character goes with Ctrl / Alt (the app's extra key row), then they let go
    Q_PROPERTY(bool ctrlLatched READ ctrlLatched WRITE setCtrlLatched NOTIFY latchesChanged)
    Q_PROPERTY(bool altLatched READ altLatched WRITE setAltLatched NOTIFY latchesChanged)

public:
    explicit TerminalView(QQuickItem *parent = nullptr);

    TerminalSession *session() const { return m_session; }
    void setSession(TerminalSession *session);
    int fontPixelSize() const { return m_font.pixelSize(); }
    void setFontPixelSize(int size);
    qreal cellWidth() const { return m_cellWidth; }
    qreal cellHeight() const { return m_cellHeight; }
    int scrollOffset() const { return m_scrollOffset; }
    void setScrollOffset(int lines);
    bool ctrlLatched() const { return m_ctrlLatched; }
    void setCtrlLatched(bool on);
    bool altLatched() const { return m_altLatched; }
    void setAltLatched(bool on);

    // a key from the extra key row (Qt::Key), with the latches applied
    Q_INVOKABLE void pressKey(int key);
    // text from the extra key row, with the latches applied
    Q_INVOKABLE void typeText(const QString &text);

    void paint(QPainter *painter) override;
    QVariant inputMethodQuery(Qt::InputMethodQuery query) const override;

signals:
    void sessionChanged();
    void fontChanged();
    void scrollOffsetChanged();
    void latchesChanged();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void inputMethodEvent(QInputMethodEvent *event) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    void updateSize();
    void scheduleUpdate();
    void typed();     // input went to the program: back to the bottom, latches off

    QPointer<TerminalSession> m_session;
    QFont m_font;
    QFont m_boldFont;
    qreal m_cellWidth = 8;
    qreal m_cellHeight = 16;
    qreal m_ascent = 12;
    int m_scrollOffset = 0;
    bool m_ctrlLatched = false;
    bool m_altLatched = false;
    QTimer m_repaint;   // a burst of output is one repaint
};

} // namespace ginna
