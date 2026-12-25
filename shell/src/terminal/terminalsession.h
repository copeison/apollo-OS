// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QByteArray>
#include <QColor>
#include <QList>
#include <QObject>
#include <QString>
#include <QVector>
#include <QtQml/qqmlregistration.h>

#include <sys/types.h>
#include <vterm.h>

class QSocketNotifier;

namespace ginna {

// One cell as the view draws it: colours resolved (reverse video applied), attributes kept.
struct TerminalCell
{
    QString text;            // empty for a blank cell or the second half of a wide one
    QColor fg;
    QColor bg;               // invalid: the terminal's background
    int width = 1;
    bool bold = false;
    bool italic = false;
    bool underline = false;
    bool strike = false;
};

// A shell (or one command) on a pseudo terminal, with libvterm keeping the screen. The view
// (TerminalView) draws cell() and feeds keys back through sendText()/sendKey().
// Rows below 0 are scrollback, oldest first at -scrollbackCount().
class TerminalSession : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString title READ title NOTIFY titleChanged)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(int rows READ rows NOTIFY sizeChanged)
    Q_PROPERTY(int columns READ columns NOTIFY sizeChanged)
    Q_PROPERTY(int scrollbackCount READ scrollbackCount NOTIFY scrollbackChanged)
    Q_PROPERTY(bool altScreen READ altScreen NOTIFY altScreenChanged)

public:
    explicit TerminalSession(QObject *parent = nullptr);
    ~TerminalSession() override;

    QString title() const { return m_title; }
    bool running() const { return m_pid > 0; }
    int rows() const { return m_rows; }
    int columns() const { return m_columns; }
    int scrollbackCount() const { return int(m_scrollback.size()); }
    bool altScreen() const { return m_altScreen; }

    // the login shell when `command` is empty, else `command` run by the shell; false if the
    // pty could not be made or a program is already running
    Q_INVOKABLE bool start(const QString &command = QString());
    // stop the program (hang up, then kill)
    Q_INVOKABLE void stop();

    // typed text; ctrl/alt apply to every character
    Q_INVOKABLE void sendText(const QString &text, bool ctrl = false, bool alt = false);
    // a Qt::Key (Key_Escape, Key_Up, Key_Tab, ...); Qt::KeyboardModifiers
    Q_INVOKABLE bool sendKey(int key, int modifiers = 0);

    void resize(int rows, int columns);
    TerminalCell cell(int row, int column) const;
    bool cursorVisible() const { return m_cursorVisible; }
    int cursorRow() const { return m_cursorRow; }
    int cursorColumn() const { return m_cursorColumn; }

signals:
    void titleChanged();
    void runningChanged();
    void sizeChanged();
    void scrollbackChanged();
    void altScreenChanged();
    // the screen changed: redraw
    void contentChanged();
    void bell();
    // the program ended (exit status, or 128 + signal)
    void finished(int status);

private:
    // libvterm's screen callbacks (user data: the session)
    static int onDamage(VTermRect rect, void *user);
    static int onMoveCursor(VTermPos pos, VTermPos oldpos, int visible, void *user);
    static int onSetTermProp(VTermProp prop, VTermValue *value, void *user);
    static int onBell(void *user);
    static int onPushLine(int cols, const VTermScreenCell *cells, void *user);
    static int onPopLine(int cols, VTermScreenCell *cells, void *user);
    static int onClearScrollback(void *user);
    static void onOutput(const char *data, size_t length, void *user);

    void readPty();
    void writePty(const char *data, size_t length);
    void flushPending();
    void childGone();
    TerminalCell toCell(const VTermScreenCell &cell) const;

    VTerm *m_vterm = nullptr;
    VTermScreen *m_screen = nullptr;
    int m_rows = 24;
    int m_columns = 80;

    int m_master = -1;
    pid_t m_pid = 0;
    QSocketNotifier *m_readNotifier = nullptr;
    QSocketNotifier *m_writeNotifier = nullptr;
    QByteArray m_pending;      // output to the program the pty would not take yet

    QList<QVector<VTermScreenCell>> m_scrollback;
    QString m_title;
    QByteArray m_titleBuffer;  // TITLE arrives in fragments
    bool m_cursorVisible = true;
    int m_cursorRow = 0;
    int m_cursorColumn = 0;
    bool m_altScreen = false;
};

} // namespace ginna
