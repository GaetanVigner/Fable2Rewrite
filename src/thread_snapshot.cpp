// The scheduling state of the threads at one moment (NtQuerySystemInformation, SystemProcessInformation): this
// process's threads running, ready or waiting, with the ready ones' priorities, and the machine's threads running and
// ready (the idle process left out); the process's page faults and the free memory. Read when a tick's sleep came back
// late.
#include <windows.h>
#include <psapi.h>

#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

namespace fable2 {

namespace {

struct ThreadInfo {
  LARGE_INTEGER kernel_time, user_time, create_time;
  ULONG wait_time;
  PVOID start_address;
  HANDLE process_id, thread_id;
  LONG priority, base_priority;
  ULONG context_switches, state, wait_reason;
};

constexpr ULONG kProcessInformation = 5;
constexpr size_t kThreadsOffset = 0x100, kProcessIdOffset = 0x50;
enum : ULONG { kReady = 1, kRunning = 2, kStandby = 3, kDeferredReady = 7 };

using QueryFn = LONG(NTAPI*)(ULONG, PVOID, ULONG, PULONG);

}  // namespace

std::string ThreadSnapshot() {
  static const auto query =
      reinterpret_cast<QueryFn>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation"));
  static std::mutex mutex;
  std::lock_guard<std::mutex> lock(mutex);
  static std::vector<uint8_t> buffer(4 << 20);
  if (!query) return "no snapshot";
  ULONG size = 0;
  while (query(kProcessInformation, buffer.data(), ULONG(buffer.size()), &size) == LONG(0xC0000004))
    buffer.resize(size_t(size) * 2);
  const auto self = uintptr_t(GetCurrentProcessId());
  int own_running = 0, own_ready = 0, own_waiting = 0, all_running = 0, all_ready = 0;
  std::string ready_priorities;
  for (size_t at = 0;;) {
    const uint8_t* process = buffer.data() + at;
    const ULONG next = *reinterpret_cast<const ULONG*>(process);
    const ULONG count = *reinterpret_cast<const ULONG*>(process + 4);
    const auto id = *reinterpret_cast<const uintptr_t*>(process + kProcessIdOffset);
    const auto* threads = reinterpret_cast<const ThreadInfo*>(process + kThreadsOffset);
    for (ULONG i = 0; i < count; ++i) {
      const ULONG state = threads[i].state;
      const bool running = state == kRunning;
      const bool ready = state == kReady || state == kDeferredReady || state == kStandby;
      if (id != 0) {
        all_running += running;
        all_ready += ready;
      }
      if (id != self) continue;
      own_running += running;
      own_waiting += !running && !ready;
      if (ready) {
        ++own_ready;
        ready_priorities += ' ' + std::to_string(threads[i].priority);
      }
    }
    if (!next) break;
    at += next;
  }
  char text[256];
  std::snprintf(text, sizeof(text), "this process %d running, %d ready (priorities:%s), %d waiting; machine (idle threads left out) %d running, %d ready",
                own_running, own_ready, ready_priorities.empty() ? " none" : ready_priorities.c_str(), own_waiting,
                all_running, all_ready);
  return text;
}

uint64_t ProcessPageFaults() {
  PROCESS_MEMORY_COUNTERS counters{};
  counters.cb = sizeof(counters);
  return K32GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)) ? counters.PageFaultCount : 0;
}

double FreeMemoryGB() {
  MEMORYSTATUSEX status{};
  status.dwLength = sizeof(status);
  return GlobalMemoryStatusEx(&status) ? double(status.ullAvailPhys) / double(1ull << 30) : 0.0;
}

}  // namespace fable2
