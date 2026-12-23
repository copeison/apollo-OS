// SPDX-License-Identifier: GPL-2.0-only
/*
 * Raise the versions of two globals that QtWaylandCompositor 6.12 advertises too low.
 *
 * Qt creates wl_seat at version 4 and wl_data_device_manager at version 1, both hardcoded.
 * foot needs wl_seat 5 (and the clipboard needs wl_data_device_manager 3) and will not start
 * otherwise. What the higher versions add is safe with Qt's implementation on the phone:
 *  - wl_seat 5: wl_pointer.frame and the axis details after pointer events; the phone is
 *    touch-only (touch frames Qt does send), and wl_seat.release is left to client exit.
 *  - wl_data_device_manager 3: drag-and-drop actions; Qt ignores requests it does not handle.
 *
 * The executable defines wl_global_create (exported with --export-dynamic-symbol, see
 * CMakeLists.txt), so it is found before libwayland-server's when the compositor library
 * creates its globals; we raise the version and pass the call on. Remove this file when Qt
 * advertises these versions itself.
 */
#include <dlfcn.h>
#include <wayland-server-core.h>

#include <cstring>

#include <QtGlobal>

namespace {

// by name: Qt builds its own copy of the core protocol, so its wl_seat_interface is not
// libwayland-server's
struct Raise {
    const char *name;
    int version;
};

const Raise raised[] = {
    {"wl_seat", 5},
    {"wl_data_device_manager", 3},
};

using GlobalCreate = wl_global *(*)(wl_display *, const wl_interface *, int, void *,
                                    wl_global_bind_func_t);

GlobalCreate realGlobalCreate()
{
    static const auto real = reinterpret_cast<GlobalCreate>(dlsym(RTLD_NEXT, "wl_global_create"));
    return real;
}

} // namespace

extern "C" wl_global *wl_global_create(wl_display *display, const wl_interface *interface,
                                       int version, void *data, wl_global_bind_func_t bind)
{
    for (const Raise &r : raised) {
        if (std::strcmp(interface->name, r.name) == 0 && version < r.version
            && r.version <= interface->version) {
            qInfo("advertising %s version %d (Qt asked for %d)", interface->name, r.version,
                  version);
            version = r.version;
        }
    }
    return realGlobalCreate()(display, interface, version, data, bind);
}
