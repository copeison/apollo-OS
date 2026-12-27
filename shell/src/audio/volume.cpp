// SPDX-License-Identifier: GPL-2.0-only
#include "audio/volume.h"

#include <QMetaObject>

#include <pulse/pulseaudio.h>

#include <cmath>

namespace ginna {

namespace {

constexpr int reconnectMs = 3000;
constexpr int stepSize = 5;

int toLevel(const pa_cvolume &volume)
{
    return int(std::lround(100.0 * pa_cvolume_max(&volume) / PA_VOLUME_NORM));
}

QString outputOf(const pa_sink_info *info)
{
    // a Bluetooth sink (bluez_output.<address>.<profile>) has no port that says so
    if (const char *api = pa_proplist_gets(info->proplist, PA_PROP_DEVICE_API);
        api && qstrcmp(api, "bluez5") == 0)
        return QStringLiteral("bluetooth");
    if (qstrncmp(info->name, "bluez_output.", 13) == 0)
        return QStringLiteral("bluetooth");
    if (!info->active_port)
        return {};
    // UCM ports are named after the profile's devices ("[Out] Speaker")
    const QString port = QString::fromUtf8(info->active_port->name).toLower();
    for (const char *name : {"headphones", "earpiece", "speaker"}) {
        if (port.contains(QLatin1String(name)))
            return QString::fromLatin1(name);
    }
    return {};
}

// RAII for the PulseAudio thread lock
struct Lock
{
    explicit Lock(pa_threaded_mainloop *loop) : loop(loop) { pa_threaded_mainloop_lock(loop); }
    ~Lock() { pa_threaded_mainloop_unlock(loop); }
    pa_threaded_mainloop *loop;
};

} // namespace

Volume::Volume(QObject *parent) : QObject(parent)
{
    m_loop = pa_threaded_mainloop_new();
    pa_threaded_mainloop_start(m_loop);
    m_reconnect.setSingleShot(true);
    m_reconnect.setInterval(reconnectMs);
    connect(&m_reconnect, &QTimer::timeout, this, &Volume::connectToServer);
    connectToServer();
}

Volume::~Volume()
{
    disconnectFromServer();
    pa_threaded_mainloop_stop(m_loop);
    pa_threaded_mainloop_free(m_loop);
}

void Volume::connectToServer()
{
    Lock lock(m_loop);
    if (m_context)
        return;
    pa_proplist *props = pa_proplist_new();
    pa_proplist_sets(props, PA_PROP_APPLICATION_NAME, "apollo-shell");
    pa_proplist_sets(props, PA_PROP_APPLICATION_ID, "apollo-shell");
    m_context = pa_context_new_with_proplist(pa_threaded_mainloop_get_api(m_loop), "apollo-shell",
                                             props);
    pa_proplist_free(props);
    pa_context_set_state_callback(m_context, &Volume::contextState, this);
    pa_context_set_subscribe_callback(
        m_context,
        [](pa_context *c, pa_subscription_event_type_t t, uint32_t i, void *self) {
            Volume::subscribed(c, int(t), i, self);
        },
        this);
    if (pa_context_connect(m_context, nullptr, PA_CONTEXT_NOFAIL, nullptr) < 0) {
        pa_context_unref(m_context);
        m_context = nullptr;
        QMetaObject::invokeMethod(&m_reconnect, qOverload<>(&QTimer::start), Qt::QueuedConnection);
    }
}

void Volume::disconnectFromServer()
{
    Lock lock(m_loop);
    if (!m_context)
        return;
    pa_context_set_state_callback(m_context, nullptr, nullptr);
    pa_context_set_subscribe_callback(m_context, nullptr, nullptr);
    pa_context_disconnect(m_context);
    pa_context_unref(m_context);
    m_context = nullptr;
}

void Volume::contextState(pa_context *context, void *self)
{
    auto *v = static_cast<Volume *>(self);
    switch (pa_context_get_state(context)) {
    case PA_CONTEXT_READY:
        pa_operation_unref(pa_context_subscribe(
            context, pa_subscription_mask_t(PA_SUBSCRIPTION_MASK_SINK | PA_SUBSCRIPTION_MASK_SERVER),
            nullptr, nullptr));
        v->requestSink();
        break;
    case PA_CONTEXT_FAILED:
    case PA_CONTEXT_TERMINATED:
        // PipeWire went away: start over from the Qt thread
        QMetaObject::invokeMethod(v, [v] {
            v->disconnectFromServer();
            v->update(false, v->m_level, v->m_muted, {}, {});
            v->m_reconnect.start();
        }, Qt::QueuedConnection);
        break;
    default:
        break;
    }
}

void Volume::subscribed(pa_context *, int, unsigned, void *self)
{
    static_cast<Volume *>(self)->requestSink();
}

void Volume::requestSink()
{
    pa_operation_unref(pa_context_get_server_info(m_context, &Volume::serverInfo, this));
}

void Volume::serverInfo(pa_context *context, const pa_server_info *info, void *self)
{
    auto *v = static_cast<Volume *>(self);
    if (!info || !info->default_sink_name) {
        QMetaObject::invokeMethod(v, [v] { v->update(false, v->m_level, v->m_muted, {}, {}); },
                                  Qt::QueuedConnection);
        return;
    }
    v->m_sink = info->default_sink_name;
    pa_operation_unref(
        pa_context_get_sink_info_by_name(context, info->default_sink_name, &Volume::sinkInfo, v));
}

void Volume::sinkInfo(pa_context *context, const pa_sink_info *info, int eol, void *self)
{
    auto *v = static_cast<Volume *>(self);
    if (eol || !info)
        return;
    v->m_channels = info->volume.channels;
    const int level = toLevel(info->volume);
    const bool muted = info->mute;
    const QString output = outputOf(info);
    const QString outputName = QString::fromUtf8(info->description);
    // a level asked for before the sink was known
    if (v->m_pending >= 0) {
        pa_cvolume volume;
        pa_cvolume_set(&volume, v->m_channels, pa_volume_t(v->m_pending * PA_VOLUME_NORM / 100));
        pa_operation_unref(pa_context_set_sink_volume_by_name(context, info->name, &volume,
                                                              nullptr, nullptr));
        v->m_pending = -1;
    }
    QMetaObject::invokeMethod(v, [v, level, muted, output, outputName] {
            v->update(true, level, muted, output, outputName);
        },
        Qt::QueuedConnection);
}

void Volume::update(bool available, int level, bool muted, const QString &output,
                    const QString &outputName)
{
    if (available == m_available && level == m_level && muted == m_muted && output == m_output
        && outputName == m_outputName)
        return;
    m_available = available;
    m_level = level;
    m_muted = muted;
    m_output = output;
    m_outputName = outputName;
    emit changed();
}

void Volume::setLevel(int level)
{
    level = qBound(0, level, 100);
    Lock lock(m_loop);
    if (!m_context || pa_context_get_state(m_context) != PA_CONTEXT_READY || m_sink.isEmpty()) {
        m_pending = level;
        return;
    }
    pa_cvolume volume;
    pa_cvolume_set(&volume, m_channels, pa_volume_t(level * PA_VOLUME_NORM / 100));
    pa_operation_unref(pa_context_set_sink_volume_by_name(m_context, m_sink.constData(), &volume,
                                                          nullptr, nullptr));
    // show it at once; the sink's change event confirms it
    QMetaObject::invokeMethod(
        this, [this, level] { update(m_available, level, m_muted, m_output, m_outputName); },
        Qt::QueuedConnection);
}

void Volume::setMuted(bool muted)
{
    Lock lock(m_loop);
    if (!m_context || pa_context_get_state(m_context) != PA_CONTEXT_READY || m_sink.isEmpty())
        return;
    pa_operation_unref(pa_context_set_sink_mute_by_name(m_context, m_sink.constData(), muted,
                                                        nullptr, nullptr));
    QMetaObject::invokeMethod(
        this, [this, muted] { update(m_available, m_level, muted, m_output, m_outputName); },
        Qt::QueuedConnection);
}

void Volume::step(int direction)
{
    if (direction > 0 && m_muted)
        setMuted(false);
    // round to the step grid, so levels set by apps line up again
    const int base = int(std::lround(double(m_level) / stepSize)) * stepSize;
    setLevel(base + (direction > 0 ? stepSize : -stepSize));
}

} // namespace ginna
