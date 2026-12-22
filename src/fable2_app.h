// Fable II - ReXGlue recompiled project.

#pragma once

#include <filesystem>
#include <string>

#include <rex/rex_app.h>

#include "any360/host/settings.h"
#include "any360_graphics.h"

#ifdef _WIN32
#include <windows.h>
#endif

class Fable2App : public rex::ReXApp {
 public:
  using rex::ReXApp::ReXApp;

  static std::unique_ptr<rex::ui::WindowedApp> Create(rex::ui::WindowedAppContext& ctx) {
    return std::unique_ptr<Fable2App>(new Fable2App(ctx, "fable2", PPCImageConfig));
  }

  // The runtime's GPU unless --gpu_plugin names another.
  void OnPreSetup(rex::RuntimeConfig& config) override {
    if (config.gpu_plugin.empty()) config.gpu_plugin = "xenos";
  }

  // Any360's GPU (unless --any360_gpu=false) before the title's first Vd* call; then the system calls on any360::sys,
  // every group unless any360_sys_groups names others or none (before the title's first instruction).
  void OnPostSetup() override {
    fable2::StartAny360GraphicsIfAsked();
    any360::host::rexglue::SetDefaultSystemGroups("all");
    any360::host::rexglue::StartSystemFromSettings(game_data_root(), user_data_root());
  }

  // The system binding's own threads (the audio pump, the XMA decoder) stop before the runtime shuts down.
  void OnShutdown() override {
    any360::host::rexglue::StopSystemFromSettings();
  }

  // The entry executable under the name the game folder holds it by (DEFAULT.XEX on a disc copy).
  void OnLoadXexImage(std::string& xex_image) override {
    any360::host::rexglue::UseEntryXexName(game_data_root(), xex_image);
  }

  // Without --game_data_root: a game folder next to the executable, else the repository's (out/build/fable2.exe).
  void OnConfigurePaths(rex::PathConfig& paths) override {
    if (!paths.game_data_root.empty()) return;
    const std::filesystem::path exe_dir = ExecutableDirectory();
    for (const std::filesystem::path& dir : {exe_dir / "game", exe_dir / ".." / ".." / "game"}) {
      std::error_code error;
      if (any360::host::rexglue::HoldsEntryXex(dir)) {
        paths.game_data_root = std::filesystem::weakly_canonical(dir, error);
        return;
      }
    }
  }

 private:
  static std::filesystem::path ExecutableDirectory() {
#ifdef _WIN32
    wchar_t buffer[32768];
    const unsigned long n = GetModuleFileNameW(nullptr, buffer, 32768);
    return std::filesystem::path(std::wstring(buffer, n)).parent_path();
#else
    std::error_code error;
    return std::filesystem::read_symlink("/proc/self/exe", error).parent_path();
#endif
  }
};
