// SPDX-License-Identifier: GPL-2.0-only
#include "terminal/terminalsession.h"

#include "launcher/launcher.h"

#include <QCoreApplication>
#include <QDir>
#include <QProcessEnvironment>
#include <QSocketNotifier>
#include <QTimer>

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <pty.h>
#include <pwd.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace ginna {

namespace {

constexpr int maxScrollback = 2000;

// the colours of the Windows Phone dark theme: white on black
const VTermColor defaultForeground = [] {
    VTermColor c;
    vterm_color_rgb(&c, 0xff, 0xff, 0xff);
    return c;
}();
const VTermColor defaultBackground = [] {
    VTermColor c;
    vterm_color_rgb(&c, 0x00, 0x00, 0x00);
    return c;
}();

QString loginShell()
{
    if (const passwd *pw = getpwuid(getuid()); pw && pw->pw_shell && *pw->pw_shell)
        return QString::fromLocal8Bit(pw->pw_shell);
    return QStringLiteral("/bin/sh");
}

VTermScreenCell blankCell()
{
    VTermScreenCell cell;
    std::memset(&cell, 0, sizeof cell);
    cell.width = 1;
    cell.fg = defaultForeground;
    cell.fg.type |= VTERM_COLOR_DEFAULT_FG;
    cell.bg = defaultBackground;
    cell.bg.type |= VTERM_COLOR_DEFAULT_BG;
    return cell;
}

// reap a child that was hung up on, without blocking the shell
void reapLater(pid_t pid)
{
    if (waitpid(pid, nullptr, WNOHANG) == pid)
        return;
    QTimer::singleShot(1000, QCoreApplication::instance(), [pid] {
        if (waitpid(pid, nullptr, WNOHANG) == pid)
            return;
        ::kill(pid, SIGKILL);
        waitpid(pid, nullptr, 0);
    });
}

} // namespace

TerminalSession::TerminalSession(QObject *parent) : QObject(parent)
{
    m_vterm = vterm_new(m_rows, m_columns);
    vterm_set_utf8(m_vterm, 1);
    vterm_output_set_callback(m_vterm, &TerminalSession::onOutput, this);

    m_screen = vterm_obtain_screen(m_vterm);
    static const VTermScreenCallbacks callbacks = [] {
        VTermScreenCallbacks cb;
        std::memset(&cb, 0, sizeof cb);
        cb.damage = &TerminalSession::onDamage;
        cb.movecursor = &TerminalSession::onMoveCursor;
        cb.settermprop = &TerminalSession::onSetTermProp;
        cb.bell = &TerminalSession::onBell;
        cb.sb_pushline = &TerminalSession::onPushLine;
        cb.sb_popline = &TerminalSession::onPopLine;
        cb.sb_clear = &TerminalSession::onClearScrollback;
        return cb;
    }();
    vterm_screen_set_callbacks(m_screen, &callbacks, this);
    vterm_screen_enable_altscreen(m_screen, 1);
    vterm_screen_set_damage_merge(m_screen, VTERM_DAMAGE_SCROLL);
    vterm_screen_set_default_colors(m_screen, &defaultForeground, &defaultBackground);
    vterm_state_set_bold_highbright(vterm_obtain_state(m_vterm), 1);
    vterm_screen_reset(m_screen, 1);
}

TerminalSession::~TerminalSession()
{
    stop();
    vterm_free(m_vterm);
}

bool TerminalSession::start(const QString &command)
{
    if (m_pid > 0)
        return false;

    // everything the child needs, made before fork (only async-signal-safe calls after it)
    const QString shell = loginShell();
    const QByteArray shellPath = shell.toLocal8Bit();
    QList<QByteArray> args;
    if (command.isEmpty())   // a login shell: argv[0] starting with '-'
        args = {"-" + shellPath.mid(shellPath.lastIndexOf('/') + 1)};
    else
        args = {shellPath, QByteArrayLiteral("-lc"), command.toLocal8Bit()};

    QProcessEnvironment env = Launcher::clientEnvironment();
    env.insert(QStringLiteral("TERM"), QStringLiteral("xterm-256color"));
    env.insert(QStringLiteral("COLORTERM"), QStringLiteral("truecolor"));
    env.remove(QStringLiteral("COLUMNS"));
    env.remove(QStringLiteral("LINES"));
    QList<QByteArray> envStrings;
    for (const QString &key : env.keys())
        envStrings.append((key + QLatin1Char('=') + env.value(key)).toLocal8Bit());

    std::vector<char *> argv;
    for (QByteArray &a : args)
        argv.push_back(a.data());
    argv.push_back(nullptr);
    std::vector<char *> envp;
    for (QByteArray &e : envStrings)
        envp.push_back(e.data());
    envp.push_back(nullptr);
    const QByteArray home = QDir::homePath().toLocal8Bit();

    winsize size {};
    size.ws_row = static_cast<unsigned short>(m_rows);
    size.ws_col = static_cast<unsigned short>(m_columns);

    int master = -1;
    const pid_t pid = forkpty(&master, nullptr, nullptr, &size);
    if (pid < 0) {
        qWarning("terminal: forkpty: %s", std::strerror(errno));
        return false;
    }
    if (pid == 0) {
        // the child: the shell's signal dispositions must not carry over
        sigset_t none;
        sigemptyset(&none);
        sigprocmask(SIG_SETMASK, &none, nullptr);
        for (int sig : {SIGINT, SIGQUIT, SIGTERM, SIGHUP, SIGPIPE, SIGCHLD, SIGTSTP, SIGTTIN, SIGTTOU})
            signal(sig, SIG_DFL);
        if (chdir(home.constData()) != 0)
            (void)chdir("/");
        execve(shellPath.constData(), argv.data(), envp.data());
        _exit(127);
    }

    fcntl(master, F_SETFL, fcntl(master, F_GETFL) | O_NONBLOCK);
    fcntl(master, F_SETFD, FD_CLOEXEC);
    m_master = master;
    m_pid = pid;
    m_readNotifier = new QSocketNotifier(master, QSocketNotifier::Read, this);
    connect(m_readNotifier, &QSocketNotifier::activated, this, &TerminalSession::readPty);
    m_writeNotifier = new QSocketNotifier(master, QSocketNotifier::Write, this);
    m_writeNotifier->setEnabled(false);
    connect(m_writeNotifier, &QSocketNotifier::activated, this, &TerminalSession::flushPending);
    emit runningChanged();
    return true;
}

void TerminalSession::stop()
{
    if (m_pid <= 0)
        return;
    const pid_t pid = m_pid;
    ::kill(pid, SIGHUP);
    delete m_readNotifier;
    delete m_writeNotifier;
    m_readNotifier = m_writeNotifier = nullptr;
    ::close(m_master);   // hangs up the rest of the session
    m_master = -1;
    m_pid = 0;
    m_pending.clear();
    reapLater(pid);
    emit runningChanged();
}

void TerminalSession::readPty()
{
    char buffer[16384];
    for (int i = 0; i < 8; ++i) {   // let the shell breathe between big bursts
        const ssize_t n = ::read(m_master, buffer, sizeof buffer);
        if (n > 0) {
            vterm_input_write(m_vterm, buffer, size_t(n));
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EINTR))
            break;
        // EIO (or end of file): every process on the terminal has closed it
        vterm_screen_flush_damage(m_screen);
        childGone();
        return;
    }
    vterm_screen_flush_damage(m_screen);
}

void TerminalSession::childGone()
{
    const pid_t pid = m_pid;
    delete m_readNotifier;
    delete m_writeNotifier;
    m_readNotifier = m_writeNotifier = nullptr;
    ::close(m_master);
    m_master = -1;
    m_pid = 0;
    m_pending.clear();

    int status = 0;
    int result = 0;
    // it has closed the terminal, so it is exiting; give it a moment
    for (int i = 0; i < 50 && (result = waitpid(pid, &status, WNOHANG)) == 0; ++i)
        usleep(2000);
    int code = -1;
    if (result == pid)
        code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
    else
        reapLater(pid);
    emit runningChanged();
    emit finished(code);
}

void TerminalSession::writePty(const char *data, size_t length)
{
    if (m_master < 0)
        return;
    if (!m_pending.isEmpty()) {
        m_pending.append(data, qsizetype(length));
        return;
    }
    while (length > 0) {
        const ssize_t n = ::write(m_master, data, length);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN) {
                m_pending.append(data, qsizetype(length));
                m_writeNotifier->setEnabled(true);
            }
            return;
        }
        data += n;
        length -= size_t(n);
    }
}

void TerminalSession::flushPending()
{
    const QByteArray pending = std::exchange(m_pending, QByteArray());
    m_writeNotifier->setEnabled(false);
    writePty(pending.constData(), size_t(pending.size()));
}

void TerminalSession::sendText(const QString &text, bool ctrl, bool alt)
{
    int mod = VTERM_MOD_NONE;
    if (ctrl)
        mod |= VTERM_MOD_CTRL;
    if (alt)
        mod |= VTERM_MOD_ALT;
    for (const char32_t c : text.toUcs4()) {
        if (c == '\n' || c == '\r')
            vterm_keyboard_key(m_vterm, VTERM_KEY_ENTER, VTermModifier(mod));
        else if (c == '\t')
            vterm_keyboard_key(m_vterm, VTERM_KEY_TAB, VTermModifier(mod));
        else
            vterm_keyboard_unichar(m_vterm, uint32_t(c), VTermModifier(mod));
    }
}

bool TerminalSession::sendKey(int key, int modifiers)
{
    int mod = VTERM_MOD_NONE;
    if (modifiers & Qt::ShiftModifier)
        mod |= VTERM_MOD_SHIFT;
    if (modifiers & Qt::AltModifier)
        mod |= VTERM_MOD_ALT;
    if (modifiers & Qt::ControlModifier)
        mod |= VTERM_MOD_CTRL;

    VTermKey vkey = VTERM_KEY_NONE;
    switch (key) {
    case Qt::Key_Return:
    case Qt::Key_Enter: vkey = VTERM_KEY_ENTER; break;
    case Qt::Key_Tab: vkey = VTERM_KEY_TAB; break;
    case Qt::Key_Backtab: vkey = VTERM_KEY_TAB; mod |= VTERM_MOD_SHIFT; break;
    case Qt::Key_Backspace: vkey = VTERM_KEY_BACKSPACE; break;
    case Qt::Key_Escape: vkey = VTERM_KEY_ESCAPE; break;
    case Qt::Key_Up: vkey = VTERM_KEY_UP; break;
    case Qt::Key_Down: vkey = VTERM_KEY_DOWN; break;
    case Qt::Key_Left: vkey = VTERM_KEY_LEFT; break;
    case Qt::Key_Right: vkey = VTERM_KEY_RIGHT; break;
    case Qt::Key_Insert: vkey = VTERM_KEY_INS; break;
    case Qt::Key_Delete: vkey = VTERM_KEY_DEL; break;
    case Qt::Key_Home: vkey = VTERM_KEY_HOME; break;
    case Qt::Key_End: vkey = VTERM_KEY_END; break;
    case Qt::Key_PageUp: vkey = VTERM_KEY_PAGEUP; break;
    case Qt::Key_PageDown: vkey = VTERM_KEY_PAGEDOWN; break;
    default:
        if (key >= Qt::Key_F1 && key <= Qt::Key_F35)
            vkey = VTermKey(VTERM_KEY_FUNCTION(key - Qt::Key_F1 + 1));
        break;
    }
    if (vkey == VTERM_KEY_NONE)
        return false;
    vterm_keyboard_key(m_vterm, vkey, VTermModifier(mod));
    return true;
}

void TerminalSession::resize(int rows, int columns)
{
    rows = qMax(rows, 2);
    columns = qMax(columns, 10);
    if (rows == m_rows && columns == m_columns)
        return;
    m_rows = rows;
    m_columns = columns;
    vterm_set_size(m_vterm, rows, columns);
    vterm_screen_flush_damage(m_screen);
    if (m_master >= 0) {
        winsize size {};
        size.ws_row = static_cast<unsigned short>(rows);
        size.ws_col = static_cast<unsigned short>(columns);
        ioctl(m_master, TIOCSWINSZ, &size);
    }
    emit sizeChanged();
    emit contentChanged();
}

TerminalCell TerminalSession::toCell(const VTermScreenCell &cell) const
{
    TerminalCell out;
    out.width = cell.width;
    for (int i = 0; i < VTERM_MAX_CHARS_PER_CELL && cell.chars[i]; ++i) {
        const char32_t c = cell.chars[i];
        out.text += QString::fromUcs4(&c, 1);
    }

    VTermColor fg = cell.fg;
    VTermColor bg = cell.bg;
    const bool defaultBg = VTERM_COLOR_IS_DEFAULT_BG(&bg);
    vterm_screen_convert_color_to_rgb(m_screen, &fg);
    vterm_screen_convert_color_to_rgb(m_screen, &bg);
    QColor qfg(fg.rgb.red, fg.rgb.green, fg.rgb.blue);
    QColor qbg = defaultBg ? QColor() : QColor(bg.rgb.red, bg.rgb.green, bg.rgb.blue);
    if (cell.attrs.reverse) {
        const QColor back = qbg.isValid() ? qbg : QColor(defaultBackground.rgb.red,
                                                        defaultBackground.rgb.green,
                                                        defaultBackground.rgb.blue);
        qbg = qfg;
        qfg = back;
    }
    if (cell.attrs.conceal)
        out.text.clear();
    out.fg = qfg;
    out.bg = qbg;
    out.bold = cell.attrs.bold;
    out.italic = cell.attrs.italic;
    out.underline = cell.attrs.underline != 0;
    out.strike = cell.attrs.strike;
    return out;
}

TerminalCell TerminalSession::cell(int row, int column) const
{
    if (row < 0) {
        const int index = int(m_scrollback.size()) + row;
        if (index < 0)
            return toCell(blankCell());
        const QVector<VTermScreenCell> &line = m_scrollback.at(index);
        return toCell(column < line.size() ? line.at(column) : blankCell());
    }
    VTermScreenCell cell;
    if (!vterm_screen_get_cell(m_screen, VTermPos{row, column}, &cell))
        return toCell(blankCell());
    return toCell(cell);
}

// ---- libvterm callbacks ----

int TerminalSession::onDamage(VTermRect, void *user)
{
    emit static_cast<TerminalSession *>(user)->contentChanged();
    return 1;
}

int TerminalSession::onMoveCursor(VTermPos pos, VTermPos, int visible, void *user)
{
    auto *self = static_cast<TerminalSession *>(user);
    self->m_cursorRow = pos.row;
    self->m_cursorColumn = pos.col;
    self->m_cursorVisible = visible;
    emit self->contentChanged();
    return 1;
}

int TerminalSession::onSetTermProp(VTermProp prop, VTermValue *value, void *user)
{
    auto *self = static_cast<TerminalSession *>(user);
    switch (prop) {
    case VTERM_PROP_CURSORVISIBLE:
        self->m_cursorVisible = value->boolean;
        emit self->contentChanged();
        break;
    case VTERM_PROP_ALTSCREEN:
        if (self->m_altScreen != bool(value->boolean)) {
            self->m_altScreen = value->boolean;
            emit self->altScreenChanged();
        }
        break;
    case VTERM_PROP_TITLE:
        if (value->string.initial)
            self->m_titleBuffer.clear();
        self->m_titleBuffer.append(value->string.str, qsizetype(value->string.len));
        if (value->string.final) {
            const QString title = QString::fromUtf8(self->m_titleBuffer);
            self->m_titleBuffer.clear();
            if (title != self->m_title) {
                self->m_title = title;
                emit self->titleChanged();
            }
        }
        break;
    default:
        break;
    }
    return 1;
}

int TerminalSession::onBell(void *user)
{
    emit static_cast<TerminalSession *>(user)->bell();
    return 1;
}

int TerminalSession::onPushLine(int cols, const VTermScreenCell *cells, void *user)
{
    auto *self = static_cast<TerminalSession *>(user);
    // trailing blanks are not kept
    int used = cols;
    while (used > 0 && !cells[used - 1].chars[0] && VTERM_COLOR_IS_DEFAULT_BG(&cells[used - 1].bg))
        --used;
    self->m_scrollback.append(QVector<VTermScreenCell>(cells, cells + used));
    if (self->m_scrollback.size() > maxScrollback)
        self->m_scrollback.removeFirst();
    emit self->scrollbackChanged();
    return 1;
}

int TerminalSession::onPopLine(int cols, VTermScreenCell *cells, void *user)
{
    auto *self = static_cast<TerminalSession *>(user);
    if (self->m_scrollback.isEmpty())
        return 0;
    const QVector<VTermScreenCell> line = self->m_scrollback.takeLast();
    for (int i = 0; i < cols; ++i)
        cells[i] = i < line.size() ? line.at(i) : blankCell();
    emit self->scrollbackChanged();
    return 1;
}

int TerminalSession::onClearScrollback(void *user)
{
    auto *self = static_cast<TerminalSession *>(user);
    self->m_scrollback.clear();
    emit self->scrollbackChanged();
    return 1;
}

void TerminalSession::onOutput(const char *data, size_t length, void *user)
{
    static_cast<TerminalSession *>(user)->writePty(data, length);
}

} // namespace ginna
