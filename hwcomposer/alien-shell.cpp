/*
 * Copyright © 2026 The Waydroid for Sailfish OS contributors.
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice (including the
 * next paragraph) shall be included in all copies or substantial
 * portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT.  IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS
 * BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
 * ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "alien-shell.h"

#include "wayland-hwc.h"

#include <algorithm>
#include <vector>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <mutex>

#include <cutils/properties.h>
#include <sys/system_properties.h>
#include <log/log.h>
#include <wayland-client.h>

#include "alien-manager-client-protocol.h"

// Between an app leaving the screen and Android showing its home
static constexpr int64_t ALIEN_HOME_DELAY_NS = 400 * 1000 * 1000;

static int64_t
monotonic_ns()
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return static_cast<int64_t>(now.tv_sec) * 1000000000 + now.tv_nsec;
}

// The Android task of a window; "0" and "none" are not tasks
static bool
window_task_id(const struct window *window, uint32_t *taskID)
{
    const char *id = window->taskID.c_str();
    char *end = nullptr;
    errno = 0;
    unsigned long value = std::strtoul(id, &end, 10);
    if (errno || end == id || *end || value == 0 || value > UINT32_MAX)
        return false;
    *taskID = static_cast<uint32_t>(value);
    return true;
}

static void
alien_manager_handle_ping(void *, struct alien_manager *manager, uint32_t serial)
{
    alien_manager_pong(manager, serial);
}

static const struct alien_manager_listener alien_manager_listener = {
    alien_manager_handle_ping,
};

static void
alien_client_handle_oom_score(void *data, struct alien_client *, int32_t score)
{
    auto ref = static_cast<struct alien_client_ref *>(data);
    ref->oom_score = score;
}

static const struct alien_client_listener alien_client_listener = {
    alien_client_handle_oom_score,
};

static void
alien_surface_handle_configure(void *data, struct alien_surface *surface,
                               uint32_t width, uint32_t height,
                               struct wl_array *states, uint32_t serial)
{
    auto window = static_cast<struct window *>(data);

    bool hidden = false;
    bool cover = false;
    const auto *state = static_cast<const uint32_t *>(states->data);
    for (size_t i = 0; i < states->size / sizeof(uint32_t); i++) {
        if (state[i] == ALIEN_SURFACE_STATE_HIDDEN)
            hidden = true;
        else if (state[i] == ALIEN_SURFACE_STATE_COVER)
            cover = true;
    }
    struct display *display = window->display;
    bool was_shown = window->configured && !window->alien_hidden && !window->alien_cover;
    window->alien_hidden = hidden;
    window->alien_cover = cover;
    window->alien_serial = serial;

    // The app on screen left it (minimized to the app switcher, covered by
    // another app, the lock screen): as on a phone, Android shows its home,
    // so the app's activities pause and stop and it loses focus. Its window
    // stays with its last frame (a window the compositor hides or shows as
    // a cover is not closed when Android's home comes up, multi-window.cpp).
    // Shortly after, unless a window is shown in the meantime: switching to
    // another Android app brings that one to the front instead.
    ALOGV("configure %s: hidden %d cover %d (was shown %d)", window->alien_package.c_str(),
          hidden, cover, was_shown);
    if (was_shown && (hidden || cover)) {
        display->alien_home_at = monotonic_ns() + ALIEN_HOME_DELAY_NS;
    } else if (!hidden && !cover) {
        display->alien_home_at = 0;
    }

    // Shown by the compositor (app switcher, launcher) while Android draws
    // another task, or none: bring this one to the front. setFocusedTask()
    // would not bring back a task that Android moved behind its home screen.
    uint32_t taskID;
    if (!hidden && !cover && window->alien_backgrounded && window->display->task_1_1
        && window_task_id(window, &taskID))
        window->display->task_1_1->moveTaskToFront(taskID); // oneway

    if (!display->width || !display->height) {
        // Calibration (the first window): the compositor's size for it is
        // the display's size
        handle_window_size(window, static_cast<int32_t>(width), static_cast<int32_t>(height));
    } else if (width > 1 && height > 1) {
        // An alien window is one app's: its size is the app's task's, never
        // Android's display's. Lipstick also repeats the window's current
        // buffer size with every change of visibility (app switcher, home),
        // which must not shrink the display.
        window->alien_width = static_cast<int32_t>(width);
        window->alien_height = static_cast<int32_t>(height);
        alien_shell_resize_task(window);
    }

    alien_surface_ack_configure(surface, serial);
    window->configured = true;
}

static void
alien_surface_handle_close(void *data, struct alien_surface *)
{
    handle_window_close(static_cast<struct window *>(data));
}

static const struct alien_surface_listener alien_surface_listener = {
    alien_surface_handle_configure,
    alien_surface_handle_close,
};

void
alien_shell_bind(struct display *display, struct wl_registry *registry,
                 uint32_t id, uint32_t version)
{
    if (!property_get_bool("persist.waydroid.alien_windows", true)) {
        ALOGI("alien_manager offered, but persist.waydroid.alien_windows is false");
        return;
    }
    display->alien_manager = static_cast<struct alien_manager *>(
            wl_registry_bind(registry, id, &alien_manager_interface, std::min(version, 2U)));
    alien_manager_add_listener(display->alien_manager, &alien_manager_listener, display);
    ALOGI("Using the compositor's alien_manager for app windows");
}

// Asks the compositor to show the window (it is hidden or a cover); lipstick
// raises it if the serial is that of its last configure.
static void
alien_shell_raise(struct window *window)
{
    struct wl_array states;
    wl_array_init(&states);
    alien_surface_request_state(window->alien_surface, &states, window->alien_serial);
    wl_array_release(&states);
    wl_display_flush(window->display->display);
}

// Also checks about once a second for windows of ended tasks.
//
// waydroid.active_apps is set to an app's package whenever Android is asked
// to show it ("waydroid app launch" and "app intent": the launchers,
// notification actions); a set changes the property's serial even with the
// same value. The compositor raises a window itself when it knows it is the
// app's (lipstick matches X-apkd-packageName launchers), but the request
// also comes from elsewhere, so the app's window asks to be raised. The
// window of a task that Android draws comes first; a hidden task's window
// brings its task to the front once shown (configure).
// The windows of tasks that Android does not draw stay (multi-window.cpp);
// those whose task has ended go. Not with windowsMutex held across the
// task HAL calls, which end in the window manager.
static void
alien_close_ended_tasks(struct display *display)
{
    if (!display->task_1_1)
        return;

    std::vector<std::pair<std::string, uint32_t>> backgrounded;
    {
        std::scoped_lock lock(display->windowsMutex);
        for (auto &it : display->windows) {
            uint32_t taskID;
            if (it.second->alien_surface && it.second->alien_backgrounded
                && window_task_id(it.second.get(), &taskID))
                backgrounded.emplace_back(it.first, taskID);
        }
    }

    std::vector<std::string> ended;
    for (const auto &[key, taskID] : backgrounded) {
        auto ret = display->task_1_1->taskExists(taskID);
        if (ret.isOk() && !static_cast<bool>(ret))
            ended.push_back(key);
    }
    if (ended.empty())
        return;

    std::scoped_lock lock(display->windowsMutex);
    for (const auto &key : ended) {
        auto it = display->windows.find(key);
        // Still not drawn: not brought back in the meantime
        if (it != display->windows.end() && it->second->alien_backgrounded)
            display->windows.erase(key);
    }
}

// Shows Android's home once due, if no window is shown by then
static void
alien_show_home_when_due(struct display *display)
{
    int64_t at = display->alien_home_at;
    if (!at || monotonic_ns() < at || !display->task_1_1)
        return;
    display->alien_home_at = 0;
    // The compositor hides the app's window also when the host's display
    // goes off (SailfishKeyboard's HostDisplay sets this, and Android goes
    // to sleep): the app stays on top, as on a phone, and is resumed as it
    // was when the display comes on again
    if (!property_get_bool("waydroid.host_display_on", true)) {
        ALOGI("The display went off: the app on screen stays on top");
        return;
    }
    {
        std::scoped_lock lock(display->windowsMutex);
        for (auto &it : display->windows) {
            struct window *window = it.second.get();
            if (window->alien_surface && !window->alien_hidden && !window->alien_cover)
                return;
        }
    }
    ALOGI("The app on screen was minimized: showing Android's home");
    display->task_1_1->showHome(); // oneway
}

static void *
alien_raise_thread(void *data)
{
    auto display = static_cast<struct display *>(data);
    const prop_info *pi = nullptr;
    uint32_t serial = 0;
    const struct timespec timeout = {1, 0};
    // Short enough for the pending home (alien_home_at)
    const struct timespec tick = {0, 100 * 1000 * 1000};
    int64_t ended_check_at = 0;

    while (display->alien_raise_running) {
        alien_show_home_when_due(display);
        if (monotonic_ns() >= ended_check_at) {
            alien_close_ended_tasks(display); // about once a second
            ended_check_at = monotonic_ns() + 1000 * 1000 * 1000;
        }
        if (!pi) {
            pi = __system_property_find("waydroid.active_apps");
            if (!pi) {
                nanosleep(&timeout, nullptr);
                continue;
            }
            // Waiting for serial 0 returns the current one: the baseline
            if (!__system_property_wait(pi, 0, &serial, &timeout))
                pi = nullptr;
            continue;
        }
        uint32_t new_serial;
        if (!__system_property_wait(pi, serial, &new_serial, &tick))
            continue;
        serial = new_serial;

        char package[PROP_VALUE_MAX];
        property_get("waydroid.active_apps", package, "none");
        if (!strcmp(package, "none") || !strcmp(package, "Waydroid"))
            continue;

        std::scoped_lock lock(display->windowsMutex);
        struct window *target = nullptr;
        for (auto &it : display->windows) {
            struct window *window = it.second.get();
            if (!window->alien_surface || window->alien_package != package)
                continue;
            if (!target || (target->alien_backgrounded && !window->alien_backgrounded))
                target = window;
        }
        if (target && (target->alien_hidden || target->alien_cover))
            alien_shell_raise(target);
    }
    return nullptr;
}

void
alien_shell_start(struct display *display)
{
    if (!display->alien_manager)
        return;
    display->alien_home_at = 0;
    display->alien_raise_running = true;
    if (pthread_create(&display->alien_raise_thread, nullptr, alien_raise_thread, display) != 0) {
        ALOGE("Cannot start the alien window raise thread");
        display->alien_raise_running = false;
    }
}

void
alien_shell_unbind(struct display *display)
{
    if (display->alien_raise_running) {
        display->alien_raise_running = false;
        pthread_join(display->alien_raise_thread, nullptr);
    }

    // Clients go with their last window (alien_shell_destroy_surface)
    if (display->alien_manager) {
        alien_manager_destroy(display->alien_manager);
        display->alien_manager = nullptr;
    }
}

bool
alien_shell_enabled(const struct display *display)
{
    return display->alien_manager != nullptr;
}

bool
alien_shell_create_surface(struct window *window, const std::string &package)
{
    struct display *display = window->display;

    // std::map keeps the element's address, which the client's listener uses
    auto &ref = display->alien_clients[package];
    if (!ref.client) {
        ref.client = alien_manager_create_alien_client(display->alien_manager, package.c_str());
        if (!ref.client) {
            display->alien_clients.erase(package);
            return false;
        }
        alien_client_add_listener(ref.client, &alien_client_listener, &ref);
    }

    window->alien_surface = alien_client_get_alien_surface(ref.client, window->surface);
    if (!window->alien_surface) {
        if (ref.windows == 0) {
            alien_client_destroy(ref.client);
            display->alien_clients.erase(package);
        }
        return false;
    }
    ref.windows++;
    window->alien_package = package;
    alien_surface_add_listener(window->alien_surface, &alien_surface_listener, window);
    return true;
}

void
alien_shell_destroy_surface(struct window *window)
{
    if (!window->alien_surface)
        return;

    alien_surface_destroy(window->alien_surface);
    window->alien_surface = nullptr;

    struct display *display = window->display;
    auto it = display->alien_clients.find(window->alien_package);
    if (it != display->alien_clients.end() && --it->second.windows == 0) {
        alien_client_destroy(it->second.client);
        display->alien_clients.erase(it);
    }
}

void
alien_shell_resize_task(struct window *window)
{
    struct display *display = window->display;
    if (!display->task_1_1 || !display->width || !display->height)
        return;

    // Calibrated by this window's own configure: the display's size
    int32_t width = window->alien_width ? window->alien_width : display->width;
    int32_t height = window->alien_height ? window->alien_height : display->height;

    uint32_t taskID;
    if (!window_task_id(window, &taskID))
        return;

    int32_t w = static_cast<int32_t>(std::floor(width * display->scale));
    int32_t h = static_cast<int32_t>(std::floor(height * display->scale));
    if (w == window->alien_task_width && h == window->alien_task_height)
        return;
    window->alien_task_width = w;
    window->alien_task_height = h;

    // oneway: no call into Android waits here (windowsMutex may be held)
    display->task_1_1->resizeTask(taskID, 0, 0, w, h);
}

void
alien_shell_set_title(struct window *window, const char *title)
{
    alien_surface_set_title(window->alien_surface, title);
}

void
alien_shell_minimize(struct window *window)
{
    alien_surface_set_minimized(window->alien_surface);
    wl_surface_commit(window->surface);
    wl_display_flush(window->display->display);
}

void
alien_shell_show(struct window *window)
{
    if (window->alien_surface && (window->alien_hidden || window->alien_cover))
        alien_shell_raise(window);
}
