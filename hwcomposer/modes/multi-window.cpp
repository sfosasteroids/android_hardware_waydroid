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

int multi_window_mode::prepare(hwc_layer_1* hwc_layer, size_t) {
    if (hwc_layer->compositionType == HWC_FRAMEBUFFER) {
        hwc_layer->compositionType = HWC_OVERLAY;
    }
    // TODO: Handle HWC_SIDEBAND
    return 0;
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
        if (!can_handle_layer(contents->hwLayers[i]) || layer_info.type != LayerSplitType::TID)
            continue;
        if (is_blacklisted(pdev, layer_info.aid, layer_info.component))
            home_shown = true;
        else
            top_app_key = layer_info.key(); // the layers are bottom to top
    }

    pdev->display->windows.erase_if([&](const auto& it){
        const auto& key = it.first;
        struct window *window = it.second.get();
        for (size_t i = 0; i < contents->numHwLayers; ++i) {
            const auto &layer_info = layer_infos[i];
            const auto &layer = contents->hwLayers[i];
            if (can_handle_layer(layer)
                && layer_info.type != LayerSplitType::Empty && layer_info.key() == key) {
                window->alien_backgrounded = false;
                return false;
            }
        }
        if (window->alien_surface) {
            if (!window->alien_backgrounded && !window->alien_hidden && !window->alien_cover
                && top_app_key.empty() && home_shown)
                return true;
            window->alien_backgrounded = true;
            return false;
        }
        return true;
    });

    pdev->display->ignored_apps.clear();

    return 0;
}

int multi_window_mode::handle_layer(waydroid_hwc_composer_device_1* pdev, hwc_layer_1* hwc_layer, size_t i) {
    if (!can_handle_layer(*hwc_layer)) {
        if (!(hwc_layer->flags & HWC_SKIP_LAYER) && hwc_layer->compositionType != HWC_FRAMEBUFFER_TARGET) {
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
    return 0;
}