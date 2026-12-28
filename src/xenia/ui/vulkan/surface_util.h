/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2026 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 */

#ifndef XENIA_UI_VULKAN_SURFACE_UTIL_H_
#define XENIA_UI_VULKAN_SURFACE_UTIL_H_

#include <algorithm>
#include <cstdint>

namespace xe::ui::vulkan {

// A Wayland buffer must cover the whole logical panel at one integer
// scale. Reduce both dimensions together when a Vulkan limit is smaller
// than the requested size. Zero means no compatible scale fits.
constexpr uint32_t FitWaylandBufferScale(uint32_t width, uint32_t height,
                                         uint32_t scale, uint32_t max_width,
                                         uint32_t max_height) {
  if (!width || !height || !scale || width % scale || height % scale) {
    return 0;
  }
  return std::min(
      {scale, max_width / (width / scale), max_height / (height / scale)});
}

// Query the loader before GTK commits to a display backend on Linux.
bool VulkanRequiresX11();

}  // namespace xe::ui::vulkan

#endif  // XENIA_UI_VULKAN_SURFACE_UTIL_H_
