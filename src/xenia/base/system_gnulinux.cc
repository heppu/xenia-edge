/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2020 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 */

#include <dlfcn.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <utility>

#include "xenia/base/logging.h"
#include "xenia/base/string.h"
#include "xenia/base/system.h"

// Forward-declared instead of pulling in <SDL3/SDL.h> — xenia-base must not
// drag SDL onto its include path, and only the dlsym() cast needs the type.
struct SDL_Window;
namespace {
using SDL_ShowSimpleMessageBox_fn = bool (*)(uint32_t flags, const char* title,
                                             const char* message,
                                             SDL_Window* window);
using SDL_OpenURL_fn = bool (*)(const char* url);
using SDL_GetError_fn = const char* (*)();
constexpr uint32_t kSDL_MessageBoxError = 0x00000010;
constexpr uint32_t kSDL_MessageBoxWarning = 0x00000020;
constexpr uint32_t kSDL_MessageBoxInformation = 0x00000040;
}  // namespace

namespace xe {

void* LoadSDL3Library() {
  // The versioned soname is what the runtime package installs. The unversioned
  // one only comes with the development package.
  void* libsdl = dlopen("libSDL3.so.0", RTLD_LAZY | RTLD_LOCAL);
  if (!libsdl) {
    libsdl = dlopen("libSDL3.so", RTLD_LAZY | RTLD_LOCAL);
  }
  return libsdl;
}

namespace {
SimpleMessageBoxHandler message_box_handler = nullptr;
thread_local ThreadMessageBoxDispatcher message_box_dispatcher;

// Goes through the desktop portal or xdg-open, never a shell.
void OpenUrl(const std::string& url) {
  void* libsdl = LoadSDL3Library();
  if (!libsdl) {
    XELOGE("Failed to open {}: {}", xe::strip_pii(url), dlerror());
    return;
  }
  auto pSDL_OpenURL =
      reinterpret_cast<SDL_OpenURL_fn>(dlsym(libsdl, "SDL_OpenURL"));
  auto pSDL_GetError =
      reinterpret_cast<SDL_GetError_fn>(dlsym(libsdl, "SDL_GetError"));
  if (!pSDL_OpenURL) {
    XELOGE("Failed to open {}: SDL_OpenURL is unavailable", xe::strip_pii(url));
  } else if (!pSDL_OpenURL(url.c_str())) {
    XELOGE("Failed to open {}: {}", xe::strip_pii(url),
           pSDL_GetError ? pSDL_GetError() : "unknown error");
  }
  dlclose(libsdl);
}
}  // namespace

void LaunchWebBrowser(const std::string_view url) { OpenUrl(std::string(url)); }

void LaunchFileExplorer(const std::filesystem::path& path) {
  std::error_code ec;
  OpenUrl(std::filesystem::absolute(path, ec).string());
}

void SetSimpleMessageBoxHandler(SimpleMessageBoxHandler handler) {
  message_box_handler = handler;
}

void SetThreadMessageBoxDispatcher(ThreadMessageBoxDispatcher dispatcher) {
  message_box_dispatcher = std::move(dispatcher);
}

void ShowSimpleMessageBox(SimpleMessageBoxType type, std::string_view message) {
  if (SkipSimpleMessageBox(type, message)) {
    return;
  }
  uint32_t flags;
  const char* title;
  switch (type) {
    default:
    case SimpleMessageBoxType::Help:
      title = "Xenia Help";
      flags = kSDL_MessageBoxInformation;
      break;
    case SimpleMessageBoxType::Warning:
      title = "Xenia Warning";
      flags = kSDL_MessageBoxWarning;
      break;
    case SimpleMessageBoxType::Error:
      title = "Xenia Error";
      flags = kSDL_MessageBoxError;
      break;
  }

  // Both wx and SDL require the main thread. Only workers that explicitly
  // opt in can wait for it to process a dialog request.
  const std::string text(message);
  if (gettid() == getpid()) {
    // The windowed app can show a dialog even on Wayland without Zenity.
    if (message_box_handler) {
      message_box_handler(type, title, text.c_str());
      return;
    }
    if (void* libsdl = LoadSDL3Library()) {
      auto show = reinterpret_cast<SDL_ShowSimpleMessageBox_fn>(
          dlsym(libsdl, "SDL_ShowSimpleMessageBox"));
      bool shown = show && show(flags, title, text.c_str(), nullptr);
      dlclose(libsdl);
      if (shown) {
        return;
      }
    }
  } else if (message_box_dispatcher && message_box_dispatcher(type, message)) {
    return;
  }

  // Startup errors can precede logging initialization.
  std::fprintf(stderr, "%s: %s\n", title, text.c_str());
  if (!IsLogWriterThread()) {
    XELOGE("{}: {}", title, message);
  }
}

bool SetProcessPriorityClass(const uint32_t priority_class) { return true; }

std::string GetMachineId() {
  // systemd's, else the copy D-Bus kept before systemd.
  for (const char* path : {"/etc/machine-id", "/var/lib/dbus/machine-id"}) {
    std::ifstream file(path);
    std::string id;
    if (file >> id) {
      return id;
    }
  }
  return {};
}
}  // namespace xe
