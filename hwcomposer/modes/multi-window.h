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

#pragma once

#include "waydroid_mode.h"

class multi_window_mode : public waydroid_mode {
    split_layer_names_helper layer_infos;
    // Alien windows: the window key of the topmost app task in this frame
    // (empty without one); Android's navigation bar and keyboard go into
    // its window
    std::string top_app_key;
    // Alien windows: tasks drawn over another app's task that are part of
    // it (Android's own dialogs: the share sheet, "open with"), by task ID,
    // and the task whose window they go into
    std::map<std::string, std::string> overlay_tasks;
    void find_overlay_tasks(waydroid_hwc_composer_device_1 *pdev, const hwc_layer_1 *layers,
                            split_layer_names_helper &infos, size_t count, bool prepared);
    // Alien windows: the layers SurfaceFlinger composes into its client
    // target for the window of the app on top (composed_key) because the
    // compositor cannot show one of them (needs_composition); that target
    // is then the window's only content
    std::vector<bool> composed;
    std::string composed_key;
    std::string composed_package;

    window *get_window(waydroid_hwc_composer_device_1 *pdev, layer_info &layer_info);
    static bool can_handle_layer(const hwc_layer_1& layer);
    bool is_drawn(const hwc_layer_1 *layers, size_t i) const;
    void choose_composed_layers(waydroid_hwc_composer_device_1 *pdev, hwc_display_contents_1_t *contents);

  public:
    int setup_prepare(waydroid_hwc_composer_device_1 *pdev, hwc_display_contents_1_t *contents) override;
    int prepare(hwc_layer_1 *, size_t) override;

    int setup_set(waydroid_hwc_composer_device_1 *pdev, hwc_display_contents_1_t *contents) final;
    int cleanup_stale_windows(waydroid_hwc_composer_device_1* pdev,
                              hwc_display_contents_1_t* contents) final;
    int handle_layer(waydroid_hwc_composer_device_1 *pdev, hwc_layer_1 *hwc_layer, size_t hwc_layer_index) final;
    int post_processing(waydroid_hwc_composer_device_1 *pdev, hwc_display_contents_1_t *contents) final;
};