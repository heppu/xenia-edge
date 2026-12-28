/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2020 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 */

#ifndef XENIA_BASE_SYSTEM_H_
#define XENIA_BASE_SYSTEM_H_

#include <filesystem>
#include <functional>
#include <string_view>

#include "xenia/base/platform.h"
#include "xenia/base/string.h"

namespace xe {

#if XE_PLATFORM_ANDROID
bool InitializeAndroidSystemForApplicationContext();
void ShutdownAndroidSystem();
#endif

#if XE_PLATFORM_GNU_LINUX
// SDL3, loaded at runtime as xenia-base doesn't link it. Null if it's missing,
// otherwise release it with dlclose.
void* LoadSDL3Library();
#endif

// The URL must include the protocol.
void LaunchWebBrowser(const std::string_view url);
void LaunchFileExplorer(const std::filesystem::path& path);

bool SetProcessPriorityClass(const uint32_t priority_class);

// An id the operating system keeps for this machine, empty when it has none.
std::string GetMachineId();

enum class SimpleMessageBoxType {
  Help,
  Warning,
  Error,
};

#if XE_PLATFORM_GNU_LINUX
// Set on the main thread while the windowed app can show native dialogs.
using SimpleMessageBoxHandler = void (*)(SimpleMessageBoxType type,
                                         const char* title,
                                         const char* message);
void SetSimpleMessageBoxHandler(SimpleMessageBoxHandler handler);

// Only for threads that can safely wait for the UI. Return false if the
// UI loop has stopped so the caller falls back to stderr and logging.
using ThreadMessageBoxDispatcher =
    std::function<bool(SimpleMessageBoxType, std::string_view)>;
void SetThreadMessageBoxDispatcher(ThreadMessageBoxDispatcher dispatcher);
#endif

// This is expected to block the caller until the message box is closed.
void ShowSimpleMessageBox(SimpleMessageBoxType type, std::string_view message);

#if XE_PLATFORM_MAC
// Whether the running executable carries an x86_64 slice Rosetta can launch.
bool ExecutableHasX86_64Slice();
#endif

}  // namespace xe

#endif  // XENIA_BASE_SYSTEM_H_
