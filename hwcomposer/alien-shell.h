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

/*
 * Windows through lipstick's alien_manager protocol (Sailfish OS).
 *
 * Sailfish OS's compositor ties a window to an app by the window's process.
 * All of Waydroid's windows come from this one process, so with xdg-shell
 * the home screen cannot tell the Android apps apart. For Android apps
 * lipstick has alien_manager instead: a window made through an alien_client
 * created with a package name gets that package as its class name, and the
 * home screen matches it with the launcher whose desktop file has
 * X-apkd-packageName=<package>. Every Android app then is its own app in
 * the app switcher, with its own cover.
 *
 * One alien_client per Android package, shared by the package's windows
 * (tasks). Used instead of xdg_wm_base when the compositor offers
 * alien_manager; set persist.waydroid.alien_windows=false to keep xdg-shell.
 */

#pragma once

#include <cstdint>
#include <string>

struct display;
struct window;
struct wl_registry;
struct alien_client;

// An alien_client and the number of windows that use it.
struct alien_client_ref {
    struct alien_client *client = nullptr;
    unsigned int windows = 0;
    // Last oom_score from the compositor (its background-killing priority
    // for the app); not passed on to Android yet.
    int32_t oom_score = 0;
};

// Binds alien_manager from the registry, unless disabled by the property.
void alien_shell_bind(struct display *display, struct wl_registry *registry,
                      uint32_t id, uint32_t version);

// Starts raising app windows on requests to show an app (after the
// display's Wayland thread runs).
void alien_shell_start(struct display *display);

// Releases alien_manager on display teardown. Clients stay until their
// last window is destroyed.
void alien_shell_unbind(struct display *display);

// Whether new windows are made as alien surfaces.
bool alien_shell_enabled(const struct display *display);

// Makes window->surface the alien surface of the Android package.
// Call with display->windowsMutex held.
bool alien_shell_create_surface(struct window *window, const std::string &package);

// Destroys the window's alien surface, and the package's alien_client with
// its last window. Call with display->windowsMutex held.
void alien_shell_destroy_surface(struct window *window);

// Sizes the window's Android task to the window's size from the compositor
// (freeform tasks, multi-window mode). Not before the display is calibrated.
void alien_shell_resize_task(struct window *window);

void alien_shell_set_title(struct window *window, const char *title);
void alien_shell_minimize(struct window *window);
// Asks the compositor to show the window, when it is hidden or a cover
void alien_shell_show(struct window *window);
