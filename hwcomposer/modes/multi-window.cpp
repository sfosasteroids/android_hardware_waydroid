/*
* Copyright © 2025 Waydroid Project.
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

#include "multi-window.h"

#include <log/log.h>
#include <cutils/properties.h>

constexpr hwc_color_t color_transparent = {0, 0, 0, 0};

window *multi_window_mode::get_window(waydroid_hwc_composer_device_1 *pdev, layer_info &layer_info) {
    auto &windows = pdev->display->windows;
    if (layer_info.type == LayerSplitType::TID) {
        // Create windows based on Task ID in layer name
        if (is_blacklisted(pdev, layer_info.aid, layer_info.component))
            return nullptr;

        auto overlay = overlay_tasks.find(layer_info.tid);
        if (overlay != overlay_tasks.end()) {
            auto base = windows.find(overlay->second);
            return base != windows.end() ? base->second.get() : nullptr;
        }

        auto it = windows.find(layer_info.tid);
        if (it != windows.end()) {
            return it->second.get();
        } else {
            return windows.add(pdev, layer_info.tid, layer_info.aid, layer_info.tid, color_transparent);
        }
    } else if (layer_info.type == LayerSplitType::RawName) {
        if (alien_shell_enabled(pdev->display)) {
            // Alien windows: an app's own layers outside its task's layer
            // tree, named "package/activity(BLAST)" (video, SurfaceView) go
            // into the app's window, the one on screen first
            const auto slash = layer_info.aid.find('/');
            if (slash != std::string::npos && slash > 0) {
                const std::string package = layer_info.aid.substr(0, slash);
                auto top = windows.find(top_app_key);
                if (top != windows.end() && top->second->alien_package == package)
                    return top->second.get();
                for (auto &it : windows) {
                    if (it.second->alien_surface && it.second->alien_package == package)
                        return it.second.get();
                }
                return nullptr;
            }
            // Android's keyboard and navigation bar (Back only, phone mode)
            // are part of the app on screen, as in Android
            if (layer_info.aid != "InputMethod" && layer_info.aid.rfind("NavigationBar", 0) != 0)
                return nullptr;
            auto it = windows.find(top_app_key);
            return it != windows.end() ? it->second.get() : nullptr;
        }
        if (layer_info.aid == "InputMethod") {
            auto it = windows.find("InputMethod");
            if (it != windows.end()) {
                return it->second.get();
            } else {
                return windows.add(pdev, "InputMethod", "InputMethod", "none", color_transparent);
            }
        }
    }
    return nullptr;
}

bool multi_window_mode::can_handle_layer(const hwc_layer_1& layer) {
    return layer.compositionType == HWC_OVERLAY && !(layer.flags & HWC_SKIP_LAYER);
}

// Whether the compositor can show a buffer of this format itself. Sailfish
// OS's QtWayland binds every EGL client buffer as GL_TEXTURE_2D and samples
// it with sampler2D, also the ones libhybris reports as
// EGL_TEXTURE_EXTERNAL_WL: a YUV buffer (video, camera) then shows its raw
// Y, Cb and Cr as red, green and blue (a pink and teal picture). Lipstick's
// covers also draw only a window's own surface, not its subsurfaces.
static bool shown_by_compositor(uint32_t format) {
    switch (format) {
    case HAL_PIXEL_FORMAT_RGBA_8888:
    case HAL_PIXEL_FORMAT_RGBX_8888:
    case HAL_PIXEL_FORMAT_RGB_888:
    case HAL_PIXEL_FORMAT_RGB_565:
    case HAL_PIXEL_FORMAT_BGRA_8888:
    case HAL_PIXEL_FORMAT_RGBA_FP16:
    case HAL_PIXEL_FORMAT_RGBA_1010102:
        return true;
    default:
        return false;
    }
}

// Alien windows: the app on top is one compositor window, and the layers
// that go into it are its task's layers plus, outside the task's layer
// tree, its own (video and other SurfaceViews, "package/...") and
// Android's keyboard and navigation bar (get_window). When one of them is
// a buffer the compositor cannot show, SurfaceFlinger composes all of them
// into its client target (RGBA, in the layer's colour space), which then
// is the window's surface: the right colours, video below the app's
// window as Android stacks it, and the video in the app's cover. Only
// while such a layer is on screen; otherwise each layer is passed on as is.
void multi_window_mode::choose_composed_layers(waydroid_hwc_composer_device_1 *pdev, hwc_display_contents_1_t *contents) {
    composed.assign(contents->numHwLayers, false);
    composed_key.clear();
    if (!alien_shell_enabled(pdev->display))
        return;

    split_layer_names_helper infos;
    infos.setup(pdev, contents->hwLayers, contents->numHwLayers);
    auto candidate = [&](size_t i) {
        const auto &layer = contents->hwLayers[i];
        return layer.compositionType == HWC_FRAMEBUFFER && !(layer.flags & HWC_SKIP_LAYER)
            && !(layer.flags & HWC_IS_CURSOR_LAYER) && layer.handle;
    };

    std::string top_tid, top_package;
    for (size_t i = 0; i < contents->numHwLayers; ++i) {
        const auto &info = infos[i];
        if (candidate(i) && info.type == LayerSplitType::TID
            && !is_blacklisted(pdev, info.aid, info.component) && !overlay_tasks.count(info.tid)) {
            top_tid = info.tid;
            top_package = info.aid;
        }
    }
    if (top_tid.empty())
        return;

    bool needed = false;
    std::vector<bool> in_top(contents->numHwLayers, false);
    for (size_t i = 0; i < contents->numHwLayers; ++i) {
        if (!candidate(i))
            continue;
        const auto &info = infos[i];
        bool top = false;
        if (info.type == LayerSplitType::TID) {
            auto overlay = overlay_tasks.find(info.tid);
            top = info.tid == top_tid || (overlay != overlay_tasks.end() && overlay->second == top_tid);
        } else if (info.type == LayerSplitType::RawName) {
            const auto slash = info.aid.find('/');
            if (slash != std::string::npos && slash > 0)
                top = info.aid.compare(0, slash, top_package) == 0;
            else
                top = info.aid == "InputMethod" || info.aid.rfind("NavigationBar", 0) == 0;
        }
        if (!top)
            continue;
        in_top[i] = true;
        const auto metadata = pdev->gralloc_handler.get_buffer_metadata(
            pdev->display, &contents->hwLayers[i], i);
        if (!shown_by_compositor(metadata.format))
            needed = true;
    }
    if (!needed)
        return;

    composed = std::move(in_top);
    composed_key = top_tid;
    composed_package = top_package;
}

// Android draws only the top task in its phone mode, and the task below it
// too when the top one is translucent. Android's own dialogs (package
// "android": the share sheet, "open with") run in a task of their own over
// the app that opened them; in the compositor they are part of that app's
// window, over its content, as in App Support, not a window of their own
// with nothing behind it.
void multi_window_mode::find_overlay_tasks(waydroid_hwc_composer_device_1 *pdev, const hwc_layer_1 *layers,
                                           split_layer_names_helper &infos, size_t count, bool prepared) {
    overlay_tasks.clear();
    if (!alien_shell_enabled(pdev->display))
        return;
    std::string base;
    for (size_t i = 0; i < count; ++i) {
        const auto &layer = layers[i];
        const bool drawn = prepared
            ? layer.compositionType == HWC_FRAMEBUFFER && !(layer.flags & HWC_SKIP_LAYER)
              && !(layer.flags & HWC_IS_CURSOR_LAYER) && layer.handle
            : is_drawn(layers, i);
        const auto &info = infos[i];
        if (!drawn || info.type != LayerSplitType::TID || is_blacklisted(pdev, info.aid, info.component))
            continue;
        if (info.aid != "android") {
            if (base.empty())
                base = info.tid;
        } else if (!base.empty() && info.tid != base) {
            overlay_tasks[info.tid] = base;
        }
    }
}

int multi_window_mode::setup_prepare(waydroid_hwc_composer_device_1 *pdev, hwc_display_contents_1_t *contents) {
    split_layer_names_helper infos;
    infos.setup(pdev, contents->hwLayers, contents->numHwLayers);
    find_overlay_tasks(pdev, contents->hwLayers, infos, contents->numHwLayers, true);
    choose_composed_layers(pdev, contents);
    return 0;
}

int multi_window_mode::prepare(hwc_layer_1* hwc_layer, size_t i) {
    if (i < composed.size() && composed[i]) {
        hwc_layer->compositionType = HWC_FRAMEBUFFER;
        return 0;
    }
    if (hwc_layer->compositionType == HWC_FRAMEBUFFER) {
        hwc_layer->compositionType = HWC_OVERLAY;
    }
    // TODO: Handle HWC_SIDEBAND
    return 0;
}

// A layer that is shown: passed on, or composed by SurfaceFlinger into the
// client target of its window
bool multi_window_mode::is_drawn(const hwc_layer_1 *layers, size_t i) const {
    return can_handle_layer(layers[i])
        || (i < composed.size() && composed[i] && layers[i].compositionType == HWC_FRAMEBUFFER);
}

int multi_window_mode::setup_set(waydroid_hwc_composer_device_1* pdev, hwc_display_contents_1_t* contents) {
    layer_infos.setup(pdev, contents->hwLayers, contents->numHwLayers);
    return 0;
}

int multi_window_mode::cleanup_stale_windows(waydroid_hwc_composer_device_1* pdev,
                                             hwc_display_contents_1_t* contents) {
    // Alien windows (alien-shell.h) keep Android in its phone mode, where
    // only the top task is drawn. A task without layers is still an app in
    // the compositor (and its app switcher), with its last frame: covered
    // by another app's task. Keyboard focus brings it to the front again;
    // closing it in the compositor removes the task (handle_window_close).
    // When Android's home screen comes up with no app on it while the app
    // on top is on the compositor's screen, it was left with Back at its
    // root (apps are launched on top of Android's home, WayDroidService):
    // its window closes, as a Sailfish app's does when it quits, and the
    // user is back on the compositor's home screen. Android keeps the task,
    // so launching the app again resumes it. A window the compositor hides
    // or shows as a cover stays: Android's home came because the app was
    // minimized (alien-shell.cpp).
    top_app_key.clear();
    bool home_shown = false;
    for (size_t i = 0; i < contents->numHwLayers; ++i) {
        const auto &layer_info = layer_infos[i];
        if (!is_drawn(contents->hwLayers, i) || layer_info.type != LayerSplitType::TID)
            continue;
        if (is_blacklisted(pdev, layer_info.aid, layer_info.component))
            home_shown = true;
        else if (!overlay_tasks.count(layer_info.tid))
            top_app_key = layer_info.key(); // the layers are bottom to top
    }

    // Android brought another app to the front by itself (a link or a
    // share opened in it, Back returning to the app that opened it): its
    // window, hidden or a cover, comes on screen as well. A window the user
    // left (minimized) stays: its app remains on top until Android's home
    // is shown for it (alien-shell.cpp).
    if (alien_shell_enabled(pdev->display)) {
        auto &last_top = pdev->display->alien_last_top;
        if (!top_app_key.empty() && top_app_key != last_top) {
            auto it = pdev->display->windows.find(top_app_key);
            if (it != pdev->display->windows.end())
                alien_shell_show(it->second.get());
        }
        last_top = top_app_key;
    }

    std::vector<struct window *> snapshots;
    pdev->display->windows.erase_if([&](const auto& it){
        const auto& key = it.first;
        struct window *window = it.second.get();
        for (size_t i = 0; i < contents->numHwLayers; ++i) {
            const auto &layer_info = layer_infos[i];
            if (is_drawn(contents->hwLayers, i)
                && layer_info.type != LayerSplitType::Empty && layer_info.key() == key) {
                window->alien_backgrounded = false;
                return false;
            }
        }
        if (window->alien_surface) {
            if (!window->alien_backgrounded && !window->alien_hidden && !window->alien_cover
                && top_app_key.empty() && home_shown)
                return true;
            // Its cover keeps its last frame: a copy of its own, when that
            // is a client target SurfaceFlinger will draw other apps into
            if (!window->alien_backgrounded && window->alien_composed)
                snapshots.push_back(window);
            window->alien_backgrounded = true;
            return false;
        }
        return true;
    });

    for (auto *window : snapshots) {
        window->alien_composed = false;
        pdev->display->egl_work_queue.push_back(std::bind(snapshot_inactive_app_window, pdev->display, window));
    }
    if (!pdev->display->egl_work_queue.empty()) {
        sem_post(&pdev->display->egl_go);
        sem_wait(&pdev->display->egl_done);
    }

    pdev->display->ignored_apps.clear();

    return 0;
}

int multi_window_mode::handle_layer(waydroid_hwc_composer_device_1* pdev, hwc_layer_1* hwc_layer, size_t i) {
    if (hwc_layer->compositionType == HWC_FRAMEBUFFER_TARGET && !composed_key.empty()) {
        // The app's window composed by SurfaceFlinger (choose_composed_layers)
        auto &windows = pdev->display->windows;
        auto it = windows.find(composed_key);
        window *window = it != windows.end() ? it->second.get()
            : windows.add(pdev, composed_key, composed_package, composed_key, color_transparent);
        if (window && hwc_layer->handle) {
            int res = apply_hwc_layer_to_window(pdev, hwc_layer, i, window);
            window->alien_composed = true;
            return res;
        }
    }
    if (!can_handle_layer(*hwc_layer)) {
        if (!(hwc_layer->flags & HWC_SKIP_LAYER) && hwc_layer->compositionType != HWC_FRAMEBUFFER_TARGET
            && !(i < composed.size() && composed[i])) {
            // TODO: Support HWC_BACKGROUND
            ALOGW("Encountered unsupported compositionType: %" PRId32, hwc_layer->compositionType);
        }
        if (hwc_layer->acquireFenceFd != -1) {
            close(hwc_layer->acquireFenceFd);
        }
        return 0;
    }

    assert(hwc_layer->handle);
    window *window = get_window(pdev, layer_infos[i]);

    if (window) {
        window->alien_composed = false;
        return apply_hwc_layer_to_window(pdev, hwc_layer, i, window);
    } else {
        if (hwc_layer->acquireFenceFd != -1) {
            close(hwc_layer->acquireFenceFd);
        }
        return 0;
    }
}

int multi_window_mode::post_processing(waydroid_hwc_composer_device_1 *pdev, hwc_display_contents_1_t *contents) {
    if (contents->flags & HWC_GEOMETRY_CHANGED) {
        neutralize_remaining_subsurfaces(pdev);
    }
    // A window that now has fewer layers than in its last frame, also
    // without a geometry change: when SurfaceFlinger starts composing it
    // (choose_composed_layers), its other layers' subsurfaces are emptied
    for (const auto& [key, window] : pdev->display->windows) {
        if (window->lastLayer == 0)
            continue;
        for (int l = window->lastLayer; l < window->attached_layers && l < (int)window->layers.size(); ++l) {
            wl_surface_attach(window->layers[l].surface, nullptr, 0, 0);
            wl_surface_commit(window->layers[l].surface);
        }
        window->attached_layers = window->lastLayer;
    }
    return 0;
}