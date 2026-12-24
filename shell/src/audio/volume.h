// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

struct pa_context;
struct pa_threaded_mainloop;
struct pa_sink_info;
struct pa_server_info;

namespace ginna {

// The output volume: the default sink of PipeWire (through its PulseAudio API, pipewire-pulse),
// followed live, so changes made by apps show too. Reconnects when PipeWire (re)starts.
// QML: the Volume singleton (import Ginna.Shell).
class Volume : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    // 0..100
    Q_PROPERTY(int level READ level WRITE setLevel NOTIFY changed)
    Q_PROPERTY(bool muted READ isMuted WRITE setMuted NOTIFY changed)
    // what plays the sound: "speaker", "headphones", "earpiece", "bluetooth" or ""
    // (from the sink's port, or its API for Bluetooth)
    Q_PROPERTY(QString output READ output NOTIFY changed)
    // the sink's own name, e.g. the Bluetooth device's
    Q_PROPERTY(QString outputName READ outputName NOTIFY changed)

public:
    explicit Volume(QObject *parent = nullptr);
    ~Volume() override;

    bool isAvailable() const { return m_available; }
    int level() const { return m_level; }
    void setLevel(int level);
    bool isMuted() const { return m_muted; }
    void setMuted(bool muted);
    QString output() const { return m_output; }
    QString outputName() const { return m_outputName; }

    // one volume key step (QML: Volume.step(+1) / step(-1)); unmutes when going up
    Q_INVOKABLE void step(int direction);

signals:
    void changed();

private:
    // run on the PulseAudio thread
    static void contextState(pa_context *context, void *self);
    static void subscribed(pa_context *context, int facility, unsigned index, void *self);
    static void serverInfo(pa_context *context, const pa_server_info *info, void *self);
    static void sinkInfo(pa_context *context, const pa_sink_info *info, int eol, void *self);
    void requestSink();

    void connectToServer();
    void disconnectFromServer();
    // on the Qt thread: what the PulseAudio thread found
    void update(bool available, int level, bool muted, const QString &output,
                const QString &outputName);

    pa_threaded_mainloop *m_loop = nullptr;
    pa_context *m_context = nullptr;
    QTimer m_reconnect;

    bool m_available = false;
    int m_level = 0;
    bool m_muted = false;
    QString m_output;
    QString m_outputName;
    QByteArray m_sink;    // the default sink's name (PulseAudio thread)
    int m_channels = 2;   // its channel count (PulseAudio thread)
    int m_pending = -1;   // a level set before the sink was known
};

} // namespace ginna
