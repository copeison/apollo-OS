// SPDX-License-Identifier: GPL-2.0-only
/*
 * ginna-shell: the Windows Phone style shell of the ginna distro.
 *
 * The shell is the Wayland compositor (QtWayland.Compositor, in QML). This host only does what
 * QML cannot: list the installed applications (.desktop files) and launch them as clients of
 * the compositor. The QML is loaded from disk (GINNA_SHELL_QML, default
 * /usr/share/ginna-shell/qml) so the UI can be changed without rebuilding.
 *
 *   ginna-shell            compositor on the phone (eglfs/KMS)
 *   ginna-shell --preview  UI only, in a 360x760 window (desktop development; no compositor)
 */
#include <QAbstractListModel>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>
#include <QUrl>

struct AppEntry {
	QString id;	/* desktop file id, e.g. foot.desktop */
	QString name;
	QString exec;
	QString icon;	/* resolved file path or empty */
	bool terminal = false;
};

/* resolve an Icon= value to a file: absolute path, hicolor theme, pixmaps */
static QString resolveIcon(const QString &icon)
{
	if (icon.isEmpty())
		return {};
	if (QFileInfo(icon).isAbsolute())
		return QFileInfo::exists(icon) ? icon : QString();

	static const char *sizes[] = { "scalable", "512x512", "256x256", "128x128", "96x96",
				       "64x64", "48x48", "32x32" };
	const QStringList dataDirs =
		QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
	for (const QString &dir : dataDirs) {
		for (const char *size : sizes) {
			for (const char *ext : { ".svg", ".png" }) {
				QString p = QStringLiteral("%1/icons/hicolor/%2/apps/%3%4")
						    .arg(dir, QLatin1String(size), icon, QLatin1String(ext));
				if (QFileInfo::exists(p))
					return p;
			}
		}
	}
	for (const char *ext : { ".svg", ".png", ".xpm" }) {
		QString p = QStringLiteral("/usr/share/pixmaps/%1%2").arg(icon, QLatin1String(ext));
		if (QFileInfo::exists(p))
			return p;
	}
	return {};
}

/* the [Desktop Entry] group of a .desktop file; false if it should not be listed */
static bool parseDesktopFile(const QString &path, AppEntry *e)
{
	QFile f(path);
	if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
		return false;
	QTextStream in(&f);
	bool inEntry = false, hidden = false;
	QString type, icon;
	while (!in.atEnd()) {
		const QString line = in.readLine().trimmed();
		if (line.startsWith(QLatin1Char('['))) {
			inEntry = line == QLatin1String("[Desktop Entry]");
			continue;
		}
		if (!inEntry || line.startsWith(QLatin1Char('#')))
			continue;
		const int eq = line.indexOf(QLatin1Char('='));
		if (eq < 0)
			continue;
		const QString key = line.left(eq).trimmed(), value = line.mid(eq + 1).trimmed();
		if (key == QLatin1String("Name"))
			e->name = value;
		else if (key == QLatin1String("Exec"))
			e->exec = value;
		else if (key == QLatin1String("Icon"))
			icon = value;
		else if (key == QLatin1String("Type"))
			type = value;
		else if (key == QLatin1String("Terminal"))
			e->terminal = value == QLatin1String("true");
		else if ((key == QLatin1String("NoDisplay") || key == QLatin1String("Hidden")) &&
			 value == QLatin1String("true"))
			hidden = true;
	}
	if (hidden || type != QLatin1String("Application") || e->name.isEmpty() || e->exec.isEmpty())
		return false;

	/* drop field codes (%f %F %u %U %i %c %k); %% is a literal % */
	static const QRegularExpression codes(QStringLiteral("%[fFuUdDnNickvm]"));
	e->exec.replace(codes, QString()).replace(QLatin1String("%%"), QLatin1String("%"));
	e->exec = e->exec.simplified();
	e->icon = resolveIcon(icon);
	return true;
}

class AppModel : public QAbstractListModel
{
	Q_OBJECT
	Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
	enum Roles { IdRole = Qt::UserRole + 1, NameRole, ExecRole, IconRole, TerminalRole };

	explicit AppModel(QObject *parent = nullptr) : QAbstractListModel(parent) { reload(); }

	int rowCount(const QModelIndex &parent = {}) const override
	{
		return parent.isValid() ? 0 : int(m_apps.size());
	}
	int count() const { return int(m_apps.size()); }

	QVariant data(const QModelIndex &index, int role) const override
	{
		if (!index.isValid() || index.row() >= m_apps.size())
			return {};
		const AppEntry &a = m_apps.at(index.row());
		switch (role) {
		case IdRole: return a.id;
		case NameRole: return a.name;
		case ExecRole: return a.exec;
		case IconRole: return a.icon.isEmpty() ? QString() : QUrl::fromLocalFile(a.icon).toString();
		case TerminalRole: return a.terminal;
		}
		return {};
	}

	QHash<int, QByteArray> roleNames() const override
	{
		return { { IdRole, "appId" }, { NameRole, "name" }, { ExecRole, "exec" },
			 { IconRole, "icon" }, { TerminalRole, "terminal" } };
	}

	/* one app as a JS object (for the Start screen's pinned tiles) */
	Q_INVOKABLE QVariantMap get(const QString &id) const
	{
		for (const AppEntry &a : m_apps)
			if (a.id == id)
				return { { "appId", a.id }, { "name", a.name }, { "exec", a.exec },
					 { "icon", a.icon.isEmpty() ? QString()
								    : QUrl::fromLocalFile(a.icon).toString() },
					 { "terminal", a.terminal } };
		return {};
	}

	Q_INVOKABLE void reload()
	{
		beginResetModel();
		m_apps.clear();
		QSet<QString> seen;
		/* earlier data dirs (user's) override later ones (system) */
		const QStringList dirs =
			QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
		for (const QString &dir : dirs) {
			QDirIterator it(dir, { QStringLiteral("*.desktop") }, QDir::Files,
					QDirIterator::Subdirectories);
			while (it.hasNext()) {
				const QString path = it.next();
				QString id = QDir(dir).relativeFilePath(path);
				id.replace(QLatin1Char('/'), QLatin1Char('-'));
				if (seen.contains(id))
					continue;
				seen.insert(id);
				AppEntry e;
				e.id = id;
				if (parseDesktopFile(path, &e))
					m_apps.append(e);
			}
		}
		std::sort(m_apps.begin(), m_apps.end(), [](const AppEntry &a, const AppEntry &b) {
			return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
		});
		endResetModel();
		emit countChanged();
	}

signals:
	void countChanged();

private:
	QList<AppEntry> m_apps;
};

class Launcher : public QObject
{
	Q_OBJECT
	Q_PROPERTY(QString waylandDisplay MEMBER m_display NOTIFY waylandDisplayChanged)
public:
	using QObject::QObject;

	/* start an app as a client of our compositor; terminal apps run in foot */
	Q_INVOKABLE bool launch(const QString &exec, bool terminal = false)
	{
		QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
		for (const char *v : { "QT_QPA_PLATFORM", "QT_QPA_EGLFS_INTEGRATION",
				       "QT_QPA_EGLFS_ALWAYS_SET_MODE", "QT_SCALE_FACTOR",
				       "QT_QPA_EGLFS_PHYSICAL_WIDTH", "QT_QPA_EGLFS_PHYSICAL_HEIGHT",
				       "GINNA_SHELL_QML" })
			env.remove(QLatin1String(v));
		if (!m_display.isEmpty())
			env.insert(QStringLiteral("WAYLAND_DISPLAY"), m_display);
		env.insert(QStringLiteral("XDG_SESSION_TYPE"), QStringLiteral("wayland"));
		env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("wayland"));
		env.insert(QStringLiteral("GDK_BACKEND"), QStringLiteral("wayland"));

		QProcess p;
		p.setProcessEnvironment(env);
		p.setProgram(QStringLiteral("/bin/sh"));
		p.setArguments({ QStringLiteral("-c"),
				 terminal ? QStringLiteral("exec foot ") + exec
					  : QStringLiteral("exec ") + exec });
		p.setWorkingDirectory(QDir::homePath());
		qint64 pid = 0;
		const bool ok = p.startDetached(&pid);
		qInfo("launch %s: %s (pid %lld)", qPrintable(exec), ok ? "ok" : "failed", pid);
		return ok;
	}

signals:
	void waylandDisplayChanged();

private:
	QString m_display;
};

int main(int argc, char **argv)
{
	const bool preview = argc > 1 && QByteArray(argv[1]) == "--preview";

	/* the status bar reads /sys (wlan0 state) through XMLHttpRequest */
	qputenv("QML_XHR_ALLOW_FILE_READ", "1");

	if (!preview) {
		/* the phone: straight on KMS, 720x1520 panel at 2x (360x760 logical) */
		qputenv("QT_QPA_PLATFORM", qgetenv("QT_QPA_PLATFORM").isEmpty() ? "eglfs"
										: qgetenv("QT_QPA_PLATFORM"));
		if (qgetenv("QT_QPA_EGLFS_INTEGRATION").isEmpty())
			qputenv("QT_QPA_EGLFS_INTEGRATION", "eglfs_kms");
		if (qgetenv("QT_SCALE_FACTOR").isEmpty())
			qputenv("QT_SCALE_FACTOR", "2");
	}

	QGuiApplication app(argc, argv);
	app.setApplicationName(QStringLiteral("ginna-shell"));
	app.setOrganizationName(QStringLiteral("ginna"));

	/* fonts shipped next to the QML (preview on a desktop without Selawik installed) */
	const QString qmlDir = qEnvironmentVariable("GINNA_SHELL_QML",
						    QStringLiteral("/usr/share/ginna-shell/qml"));
	QDirIterator fonts(qmlDir + QStringLiteral("/../fonts"), { QStringLiteral("*.ttf") });
	while (fonts.hasNext())
		QFontDatabase::addApplicationFont(fonts.next());

	AppModel apps;
	Launcher launcher;

	QQmlApplicationEngine engine;
	engine.rootContext()->setContextProperty(QStringLiteral("apps"), &apps);
	engine.rootContext()->setContextProperty(QStringLiteral("launcher"), &launcher);
	engine.rootContext()->setContextProperty(QStringLiteral("previewMode"), preview);
	/* preview: save a PNG of the window after start-up and quit (UI checks without a display) */
	engine.rootContext()->setContextProperty(QStringLiteral("snapshotPath"),
						 qEnvironmentVariable("GINNA_SHELL_SNAPSHOT"));
	QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
			 [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
	engine.load(QUrl::fromLocalFile(qmlDir + (preview ? QStringLiteral("/Preview.qml")
							  : QStringLiteral("/Main.qml"))));
	return app.exec();
}

#include "main.moc"
