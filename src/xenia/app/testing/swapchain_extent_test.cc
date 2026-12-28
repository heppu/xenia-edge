/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2026 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 */

#include "xenia/ui/vulkan/surface_util.h"

#include "third_party/catch/include/catch.hpp"

namespace xe::ui::vulkan {

TEST_CASE("Wayland keeps the full panel inside Vulkan framebuffer limits") {
  REQUIRE(FitWaylandBufferScale(9000, 4500, 3, 8192, 8192) == 2);
  REQUIRE(FitWaylandBufferScale(4500, 9000, 3, 8192, 8192) == 2);
  REQUIRE(FitWaylandBufferScale(9000, 4500, 3, 2999, 8192) == 0);
  REQUIRE(FitWaylandBufferScale(1920, 1080, 2, 8192, 8192) == 2);
  REQUIRE(FitWaylandBufferScale(1920, 1081, 2, 8192, 8192) == 0);
  REQUIRE(FitWaylandBufferScale(1920, 1080, 1, 8192, 8192) == 1);
  REQUIRE(FitWaylandBufferScale(0, 1080, 1, 8192, 8192) == 0);
}

}  // namespace xe::ui::vulkan
