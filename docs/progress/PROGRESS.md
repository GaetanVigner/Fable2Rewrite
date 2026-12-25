# Fable II: rewrite progress

Generated on 2026-12-25 by [Any360](https://github.com/GaetanVigner/Any360)'s `tools/title_progress.py`. Built and tested with Any360 0.1.1440 (42db4235). What is still missing, step by step: [ROADMAP.md](ROADMAP.md). Every function: [functions.csv](functions.csv). Counts: [progress.json](progress.json).

![Progress](progress.svg)

## Where it stands

| Axis | Done | Of | Share | Notes |
|---|---|---|---|---|
| System calls on `any360::sys` | 240 | 254 | 94% | all eight groups, by default (`--any360_sys_groups=none` for ReXGlue's kernel) |
| Graphics on `any360::gfx` (GPU features Any360 handles) | 285 | 286 | 100% | by default (`--any360_gpu=false` for ReXGlue's GPU) |
| Host (XEX loader, address space, threads, window, input, audio output) | 0 | 2 | 0% | ReXGlue's host runs the title; Any360 steps 13 and 14 |
| Game functions rewritten in C++ | 2 | 45,907 | <0.01% | 0 more verified against the original in the sandbox |
| Functions of the studio's engine, shared by its titles, rewritten in Any360 | 5 | 5 | 100% | of those recognised so far, not of the whole engine |
| Library functions (SDK, middleware) replaced | 46 | 6,808 | 0.7% | replaced as units, not decompiled |
| Middleware functions (third-party physics, AI, scripting, video) | - | 7,635 | - | kept recompiled or relinked from the vendor's library, not rewritten |
| Instructions of rewritten functions | 4,887 | 4,500,085 | 0.1% | PowerPC instructions of the original |

## System calls

The 254 kernel and XAM functions the title imports, by the group a title switches to `any360::sys` at once. **any360**: on any360::sys in this title. **opt-in**: bound to any360::sys behind a flag that is off by default: ReXGlue's runtime answers it. **ready**: native in Any360, its binding not in this title yet. **unbound**: native in Any360, bound by nothing yet: ReXGlue's runtime answers it. **runtime**: ReXGlue's runtime, not in Any360. **stub**: a stub in every runtime. **missing**: provided by nothing.

| Group | any360 | opt-in | ready | unbound | runtime | stub | missing | Total |
|---|---|---|---|---|---|---|---|---|
| stateless | 39 | 0 | 0 | 0 | 0 | 0 | 0 | 39 |
| files | 22 | 0 | 0 | 0 | 0 | 0 | 0 | 22 |
| objects | 24 | 0 | 0 | 0 | 0 | 0 | 0 | 24 |
| threads | 33 | 0 | 0 | 0 | 0 | 0 | 0 | 33 |
| memory | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 19 |
| xam | 83 | 0 | 0 | 0 | 0 | 3 | 0 | 86 |
| input | 3 | 0 | 0 | 0 | 0 | 0 | 0 | 3 |
| audio | 7 | 0 | 0 | 0 | 0 | 0 | 0 | 7 |
| video | 10 | 0 | 0 | 11 | 0 | 0 | 0 | 21 |

<details><summary>Every call</summary>

| Group | Library | Function | State |
|---|---|---|---|
| stateless | xboxkrnl | `DbgBreakPoint` | any360 |
| stateless | xboxkrnl | `DbgPrint` | any360 |
| stateless | xboxkrnl | `ExGetXConfigSetting` | any360 |
| stateless | xboxkrnl | `KeBugCheck` | any360 |
| stateless | xboxkrnl | `KeBugCheckEx` | any360 |
| stateless | xboxkrnl | `KeEnableFpuExceptions` | any360 |
| stateless | xboxkrnl | `RtlCaptureContext` | any360 |
| stateless | xboxkrnl | `RtlCompareMemoryUlong` | any360 |
| stateless | xboxkrnl | `RtlCompareStringN` | any360 |
| stateless | xboxkrnl | `RtlFillMemoryUlong` | any360 |
| stateless | xboxkrnl | `RtlImageXexHeaderField` | any360 |
| stateless | xboxkrnl | `RtlInitAnsiString` | any360 |
| stateless | xboxkrnl | `RtlInitUnicodeString` | any360 |
| stateless | xboxkrnl | `RtlMultiByteToUnicodeN` | any360 |
| stateless | xboxkrnl | `RtlNtStatusToDosError` | any360 |
| stateless | xboxkrnl | `RtlRaiseException` | any360 |
| stateless | xboxkrnl | `RtlTimeFieldsToTime` | any360 |
| stateless | xboxkrnl | `RtlTimeToTimeFields` | any360 |
| stateless | xboxkrnl | `RtlUnicodeToMultiByteN` | any360 |
| stateless | xboxkrnl | `RtlUnwind` | any360 |
| stateless | xboxkrnl | `RtlUpcaseUnicodeChar` | any360 |
| stateless | xam | `XGetAVPack` | any360 |
| stateless | xam | `XGetGameRegion` | any360 |
| stateless | xam | `XGetLanguage` | any360 |
| stateless | xam | `XamGetExecutionId` | any360 |
| stateless | xam | `XamGetSystemVersion` | any360 |
| stateless | xam | `XamVoiceClose` | any360 |
| stateless | xam | `XamVoiceCreate` | any360 |
| stateless | xam | `XamVoiceHeadsetPresent` | any360 |
| stateless | xam | `XamVoiceSubmitPacket` | any360 |
| stateless | xboxkrnl | `XeCryptSha` | any360 |
| stateless | xboxkrnl | `XeCryptShaFinal` | any360 |
| stateless | xboxkrnl | `XeCryptShaInit` | any360 |
| stateless | xboxkrnl | `XeCryptShaUpdate` | any360 |
| stateless | xboxkrnl | `__C_specific_handler` | any360 |
| stateless | xboxkrnl | `_snprintf` | any360 |
| stateless | xboxkrnl | `_vsnprintf` | any360 |
| stateless | xboxkrnl | `sprintf` | any360 |
| stateless | xboxkrnl | `vswprintf` | any360 |
| files | xboxkrnl | `IoCheckShareAccess` | any360 |
| files | xboxkrnl | `IoCompleteRequest` | any360 |
| files | xboxkrnl | `IoCreateDevice` | any360 |
| files | xboxkrnl | `IoDeleteDevice` | any360 |
| files | xboxkrnl | `IoInvalidDeviceRequest` | any360 |
| files | xboxkrnl | `IoRemoveShareAccess` | any360 |
| files | xboxkrnl | `IoSetShareAccess` | any360 |
| files | xboxkrnl | `NtCreateFile` | any360 |
| files | xboxkrnl | `NtFlushBuffersFile` | any360 |
| files | xboxkrnl | `NtOpenFile` | any360 |
| files | xboxkrnl | `NtQueryDirectoryFile` | any360 |
| files | xboxkrnl | `NtQueryFullAttributesFile` | any360 |
| files | xboxkrnl | `NtQueryInformationFile` | any360 |
| files | xboxkrnl | `NtQueryVolumeInformationFile` | any360 |
| files | xboxkrnl | `NtReadFile` | any360 |
| files | xboxkrnl | `NtReadFileScatter` | any360 |
| files | xboxkrnl | `NtSetInformationFile` | any360 |
| files | xboxkrnl | `NtWriteFile` | any360 |
| files | xboxkrnl | `ObCreateSymbolicLink` | any360 |
| files | xboxkrnl | `ObDeleteSymbolicLink` | any360 |
| files | xboxkrnl | `StfsControlDevice` | any360 |
| files | xboxkrnl | `StfsCreateDevice` | any360 |
| objects | xboxkrnl | `KeInitializeSemaphore` | any360 |
| objects | xboxkrnl | `KeReleaseSemaphore` | any360 |
| objects | xboxkrnl | `KeResetEvent` | any360 |
| objects | xboxkrnl | `KeSetEvent` | any360 |
| objects | xboxkrnl | `KeWaitForMultipleObjects` | any360 |
| objects | xboxkrnl | `KeWaitForSingleObject` | any360 |
| objects | xboxkrnl | `NtCancelTimer` | any360 |
| objects | xboxkrnl | `NtClearEvent` | any360 |
| objects | xboxkrnl | `NtClose` | any360 |
| objects | xboxkrnl | `NtCreateEvent` | any360 |
| objects | xboxkrnl | `NtCreateMutant` | any360 |
| objects | xboxkrnl | `NtCreateSemaphore` | any360 |
| objects | xboxkrnl | `NtCreateTimer` | any360 |
| objects | xboxkrnl | `NtDuplicateObject` | any360 |
| objects | xboxkrnl | `NtReleaseMutant` | any360 |
| objects | xboxkrnl | `NtReleaseSemaphore` | any360 |
| objects | xboxkrnl | `NtSetEvent` | any360 |
| objects | xboxkrnl | `NtSetTimerEx` | any360 |
| objects | xboxkrnl | `NtWaitForMultipleObjectsEx` | any360 |
| objects | xboxkrnl | `NtWaitForSingleObjectEx` | any360 |
| objects | xboxkrnl | `ObDereferenceObject` | any360 |
| objects | xboxkrnl | `ObIsTitleObject` | any360 |
| objects | xboxkrnl | `ObReferenceObject` | any360 |
| objects | xboxkrnl | `ObReferenceObjectByHandle` | any360 |
| threads | xboxkrnl | `ExCreateThread` | any360 |
| threads | xboxkrnl | `ExTerminateThread` | any360 |
| threads | xboxkrnl | `HalReturnToFirmware` | any360 |
| threads | xboxkrnl | `KeAcquireSpinLockAtRaisedIrql` | any360 |
| threads | xboxkrnl | `KeDelayExecutionThread` | any360 |
| threads | xboxkrnl | `KeEnterCriticalRegion` | any360 |
| threads | xboxkrnl | `KeGetCurrentProcessType` | any360 |
| threads | xboxkrnl | `KeLeaveCriticalRegion` | any360 |
| threads | xboxkrnl | `KeQueryPerformanceFrequency` | any360 |
| threads | xboxkrnl | `KeQuerySystemTime` | any360 |
| threads | xboxkrnl | `KeRaiseIrqlToDpcLevel` | any360 |
| threads | xboxkrnl | `KeReleaseSpinLockFromRaisedIrql` | any360 |
| threads | xboxkrnl | `KeResumeThread` | any360 |
| threads | xboxkrnl | `KeSetAffinityThread` | any360 |
| threads | xboxkrnl | `KeSetBasePriorityThread` | any360 |
| threads | xboxkrnl | `KeTlsAlloc` | any360 |
| threads | xboxkrnl | `KeTlsFree` | any360 |
| threads | xboxkrnl | `KeTlsGetValue` | any360 |
| threads | xboxkrnl | `KeTlsSetValue` | any360 |
| threads | xboxkrnl | `KeTryToAcquireSpinLockAtRaisedIrql` | any360 |
| threads | xboxkrnl | `KfAcquireSpinLock` | any360 |
| threads | xboxkrnl | `KfLowerIrql` | any360 |
| threads | xboxkrnl | `KfReleaseSpinLock` | any360 |
| threads | xboxkrnl | `KiApcNormalRoutineNop` | any360 |
| threads | xboxkrnl | `NtQueueApcThread` | any360 |
| threads | xboxkrnl | `NtResumeThread` | any360 |
| threads | xboxkrnl | `NtSuspendThread` | any360 |
| threads | xboxkrnl | `NtYieldExecution` | any360 |
| threads | xboxkrnl | `RtlEnterCriticalSection` | any360 |
| threads | xboxkrnl | `RtlInitializeCriticalSection` | any360 |
| threads | xboxkrnl | `RtlInitializeCriticalSectionAndSpinCount` | any360 |
| threads | xboxkrnl | `RtlLeaveCriticalSection` | any360 |
| threads | xboxkrnl | `RtlTryEnterCriticalSection` | any360 |
| memory | xboxkrnl | `ExAllocatePoolTypeWithTag` | any360 |
| memory | xboxkrnl | `ExFreePool` | any360 |
| memory | xboxkrnl | `KeLockL2` | any360 |
| memory | xboxkrnl | `KeUnlockL2` | any360 |
| memory | xboxkrnl | `MmAllocatePhysicalMemoryEx` | any360 |
| memory | xboxkrnl | `MmFreePhysicalMemory` | any360 |
| memory | xboxkrnl | `MmGetPhysicalAddress` | any360 |
| memory | xboxkrnl | `MmQueryAddressProtect` | any360 |
| memory | xboxkrnl | `MmQueryAllocationSize` | any360 |
| memory | xboxkrnl | `MmQueryStatistics` | any360 |
| memory | xboxkrnl | `MmSetAddressProtect` | any360 |
| memory | xboxkrnl | `NtAllocateVirtualMemory` | any360 |
| memory | xboxkrnl | `NtFreeVirtualMemory` | any360 |
| memory | xboxkrnl | `NtProtectVirtualMemory` | any360 |
| memory | xboxkrnl | `NtQueryVirtualMemory` | any360 |
| memory | xboxkrnl | `RtlFreeAnsiString` | any360 |
| memory | xboxkrnl | `RtlUnicodeStringToAnsiString` | any360 |
| memory | xam | `XamAlloc` | any360 |
| memory | xam | `XamFree` | any360 |
| xam | xboxkrnl | `ExRegisterTitleTerminateNotification` | any360 |
| xam | xam | `NetDll_WSACleanup` | any360 |
| xam | xam | `NetDll_WSAGetLastError` | any360 |
| xam | xam | `NetDll_WSAGetOverlappedResult` | any360 |
| xam | xam | `NetDll_WSARecvFrom` | any360 |
| xam | xam | `NetDll_WSASendTo` | any360 |
| xam | xam | `NetDll_WSAStartup` | any360 |
| xam | xam | `NetDll_XNetCleanup` | any360 |
| xam | xam | `NetDll_XNetConnect` | any360 |
| xam | xam | `NetDll_XNetGetConnectStatus` | stub |
| xam | xam | `NetDll_XNetGetTitleXnAddr` | any360 |
| xam | xam | `NetDll_XNetInAddrToXnAddr` | any360 |
| xam | xam | `NetDll_XNetQosListen` | any360 |
| xam | xam | `NetDll_XNetQosRelease` | any360 |
| xam | xam | `NetDll_XNetRandom` | any360 |
| xam | xam | `NetDll_XNetRegisterKey` | stub |
| xam | xam | `NetDll_XNetStartup` | any360 |
| xam | xam | `NetDll_XNetUnregisterInAddr` | any360 |
| xam | xam | `NetDll_XNetUnregisterKey` | stub |
| xam | xam | `NetDll_XNetXnAddrToInAddr` | any360 |
| xam | xam | `NetDll_XNetXnAddrToMachineId` | any360 |
| xam | xam | `NetDll___WSAFDIsSet` | any360 |
| xam | xam | `NetDll_accept` | any360 |
| xam | xam | `NetDll_bind` | any360 |
| xam | xam | `NetDll_closesocket` | any360 |
| xam | xam | `NetDll_connect` | any360 |
| xam | xam | `NetDll_inet_addr` | any360 |
| xam | xam | `NetDll_ioctlsocket` | any360 |
| xam | xam | `NetDll_listen` | any360 |
| xam | xam | `NetDll_recv` | any360 |
| xam | xam | `NetDll_recvfrom` | any360 |
| xam | xam | `NetDll_select` | any360 |
| xam | xam | `NetDll_send` | any360 |
| xam | xam | `NetDll_sendto` | any360 |
| xam | xam | `NetDll_setsockopt` | any360 |
| xam | xam | `NetDll_socket` | any360 |
| xam | xam | `XMsgCancelIORequest` | any360 |
| xam | xam | `XMsgCompleteIORequest` | any360 |
| xam | xam | `XMsgInProcessCall` | any360 |
| xam | xam | `XMsgStartIORequest` | any360 |
| xam | xam | `XMsgStartIORequestEx` | any360 |
| xam | xam | `XNetLogonGetTitleID` | any360 |
| xam | xam | `XNotifyGetNext` | any360 |
| xam | xam | `XamContentClose` | any360 |
| xam | xam | `XamContentCreateEnumerator` | any360 |
| xam | xam | `XamContentCreateEx` | any360 |
| xam | xam | `XamContentGetCreator` | any360 |
| xam | xam | `XamContentGetDeviceState` | any360 |
| xam | xam | `XamCreateEnumeratorHandle` | any360 |
| xam | xam | `XamEnumerate` | any360 |
| xam | xam | `XamGetOverlappedResult` | any360 |
| xam | xam | `XamGetPrivateEnumStructureFromHandle` | any360 |
| xam | xam | `XamLoaderLaunchTitle` | any360 |
| xam | xam | `XamLoaderTerminateTitle` | any360 |
| xam | xam | `XamNotifyCreateListener` | any360 |
| xam | xam | `XamParseGamerTileKey` | any360 |
| xam | xam | `XamReadTileToTexture` | any360 |
| xam | xam | `XamSessionCreateHandle` | any360 |
| xam | xam | `XamSessionRefObjByHandle` | any360 |
| xam | xam | `XamShowAchievementsUI` | any360 |
| xam | xam | `XamShowDeviceSelectorUI` | any360 |
| xam | xam | `XamShowDirtyDiscErrorUI` | any360 |
| xam | xam | `XamShowGamerCardUIForXUID` | any360 |
| xam | xam | `XamShowKeyboardUI` | any360 |
| xam | xam | `XamShowMarketplaceUI` | any360 |
| xam | xam | `XamShowMessageBoxUI` | any360 |
| xam | xam | `XamShowMessageBoxUIEx` | any360 |
| xam | xam | `XamShowSigninUI` | any360 |
| xam | xam | `XamTaskSchedule` | any360 |
| xam | xam | `XamUserAreUsersFriends` | any360 |
| xam | xam | `XamUserCheckPrivilege` | any360 |
| xam | xam | `XamUserCreateAchievementEnumerator` | any360 |
| xam | xam | `XamUserGetMembershipTierFromXUID` | any360 |
| xam | xam | `XamUserGetName` | any360 |
| xam | xam | `XamUserGetOnlineCountryFromXUID` | any360 |
| xam | xam | `XamUserGetSigninInfo` | any360 |
| xam | xam | `XamUserGetSigninState` | any360 |
| xam | xam | `XamUserGetXUID` | any360 |
| xam | xam | `XamUserReadProfileSettings` | any360 |
| xam | xam | `XamUserWriteProfileSettings` | any360 |
| xam | xboxkrnl | `XexCheckExecutablePrivilege` | any360 |
| xam | xboxkrnl | `XexGetModuleHandle` | any360 |
| xam | xboxkrnl | `XexGetModuleSection` | any360 |
| xam | xboxkrnl | `XexGetProcedureAddress` | any360 |
| xam | xboxkrnl | `XexLoadImage` | any360 |
| xam | xboxkrnl | `XexUnloadImage` | any360 |
| input | xam | `XamInputGetCapabilities` | any360 |
| input | xam | `XamInputGetState` | any360 |
| input | xam | `XamInputSetState` | any360 |
| audio | xboxkrnl | `XAudioGetVoiceCategoryVolume` | any360 |
| audio | xboxkrnl | `XAudioGetVoiceCategoryVolumeChangeMask` | any360 |
| audio | xboxkrnl | `XAudioRegisterRenderDriverClient` | any360 |
| audio | xboxkrnl | `XAudioSubmitRenderDriverFrame` | any360 |
| audio | xboxkrnl | `XAudioUnregisterRenderDriverClient` | any360 |
| audio | xboxkrnl | `XMACreateContext` | any360 |
| audio | xboxkrnl | `XMAReleaseContext` | any360 |
| video | xboxkrnl | `VdCallGraphicsNotificationRoutines` | any360 |
| video | xboxkrnl | `VdEnableDisableClockGating` | unbound |
| video | xboxkrnl | `VdEnableRingBufferRPtrWriteBack` | any360 |
| video | xboxkrnl | `VdGetCurrentDisplayGamma` | unbound |
| video | xboxkrnl | `VdGetCurrentDisplayInformation` | unbound |
| video | xboxkrnl | `VdGetSystemCommandBuffer` | any360 |
| video | xboxkrnl | `VdInitializeEngines` | any360 |
| video | xboxkrnl | `VdInitializeRingBuffer` | any360 |
| video | xboxkrnl | `VdInitializeScalerCommandBuffer` | any360 |
| video | xboxkrnl | `VdIsHSIOTrainingSucceeded` | unbound |
| video | xboxkrnl | `VdPersistDisplay` | unbound |
| video | xboxkrnl | `VdQueryVideoFlags` | unbound |
| video | xboxkrnl | `VdQueryVideoMode` | unbound |
| video | xboxkrnl | `VdRetrainEDRAM` | unbound |
| video | xboxkrnl | `VdRetrainEDRAMWorker` | unbound |
| video | xboxkrnl | `VdSetDisplayMode` | unbound |
| video | xboxkrnl | `VdSetGraphicsInterruptCallback` | any360 |
| video | xboxkrnl | `VdSetSystemCommandBufferGpuIdentifierAddress` | any360 |
| video | xboxkrnl | `VdShutdownEngines` | any360 |
| video | xboxkrnl | `VdSwap` | any360 |
| video | xam | `XGetVideoMode` | unbound |

</details>

## Graphics

What `any360::gfx` handles of the Xbox 360 GPU (the same for every title; a title uses a part of it). In this title: by default (`--any360_gpu=false` for ReXGlue's GPU).

| Family | Native | Not yet | Total |
|---|---|---|---|
| command processor | 43 | 0 | 43 |
| primitive types | 11 | 0 | 11 |
| render features | 55 | 0 | 55 |
| render target formats | 14 | 0 | 14 |
| shader ALU scalar | 50 | 0 | 50 |
| shader ALU vector | 30 | 0 | 30 |
| shader control flow | 16 | 0 | 16 |
| shader fetch | 9 | 0 | 9 |
| texture formats | 42 | 1 | 43 |
| vertex formats | 15 | 0 | 15 |

## Game code

Every function of the executable by module (named address ranges; the rest by 1 MB area until symbol recovery names them). **native**: rewritten: bound to C++. **verified**: checked against the original in the sandbox. **library**: SDK code, replaced as a unit by Any360. **middleware**: third-party engine code (physics, AI, video ...): kept or relinked, not rewritten. **recompiled**: recompiled PowerPC, still to rewrite.

| Module | Kind | Functions | Instructions | Native | Verified | Still recompiled | Native share |
|---|---|---|---|---|---|---|---|
| default.xex (the game) | game | 45,907 | 3,311,128 | 2 | 0 | 45,905 | <0.01% |
| XDK D3DX and XGraphics (shader compiler) | library | 4,253 | 517,222 | 0 | 0 | 4,253 | 0% |
| Havok Physics 5.1.0 | middleware | 4,885 | 309,946 | 1 | 0 | 4,884 | 0.02% |
| Kynapse (AI) (version not established) | middleware | 1,807 | 117,853 | 0 | 0 | 1,807 | 0% |
| Lua 5.1.2 | middleware | 808 | 54,395 | 0 | 0 | 808 | 0% |
| libpng and zlib | library | 346 | 34,216 | 0 | 0 | 346 | 0% |
| XDK audio (XAudio, XMA) | library | 478 | 33,716 | 5 | 0 | 473 | 1.0% |
| C runtime (CRT) | library | 568 | 31,476 | 9 | 0 | 559 | 1.6% |
| XDK D3D runtime | library | 408 | 24,280 | 9 | 0 | 399 | 2.2% |
| XDK Xbox Live and voice (XOnline, XHV) | library | 387 | 22,831 | 0 | 0 | 387 | 0% |
| Bink video | middleware | 104 | 15,089 | 0 | 0 | 104 | 0% |
| XAPI (Win32 layer over the kernel and XAM) | library | 280 | 14,601 | 2 | 0 | 278 | 0.7% |
| zlib 1.2.3 | library | 37 | 6,788 | 0 | 0 | 37 | 0% |
| library functions among the game code | library | 51 | 2,137 | 21 | 0 | 30 | 41% |
| lionhead engine | engine | 5 | 1,723 | 5 | 0 | 0 | 100% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaV_execute | middleware | 1 | 1,143 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaD_precall | middleware | 1 | 190 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaV_settable | middleware | 1 | 141 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaS_newlstr (patched: MurmurHash2 constant 0x5BD1E995) | middleware | 1 | 97 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaV_gettable | middleware | 1 | 88 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaD_poscall | middleware | 1 | 82 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaH_next | middleware | 1 | 82 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_setmetatable | middleware | 1 | 76 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lapi (luaC_checkGC then a new object; calls Lionhead 821E51D0) | middleware | 1 | 73 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaH_get | middleware | 1 | 60 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaC_step | middleware | 1 | 52 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lapi/lauxlib (userdata check through lua_getmetatable) | middleware | 1 | 47 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaD_call | middleware | 1 | 47 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaH_getnum | middleware | 1 | 45 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaO_rawequalObj | middleware | 1 | 43 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_getmetatable | middleware | 1 | 39 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_getfield | middleware | 1 | 36 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaH_set | middleware | 1 | 36 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaV_tonumber (called by lua_tonumber) | middleware | 1 | 32 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_rawequal | middleware | 1 | 28 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaT_gettmbyobj | middleware | 1 | 26 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_touserdata | middleware | 1 | 25 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaH_getstr | middleware | 1 | 25 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaM_realloc_ | middleware | 1 | 24 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_next | middleware | 1 | 24 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_tonumber | middleware | 1 | 22 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): luaT_gettm | middleware | 1 | 22 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_rawgeti | middleware | 1 | 22 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lapi (index2adr, LUA_TNONE test) | middleware | 1 | 22 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_type | middleware | 1 | 18 | 0 | 0 | 1 | 0% |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_pushvalue | middleware | 1 | 17 | 0 | 0 | 1 | 0% |

<details><summary>The 54 rewritten functions</summary>

| Address | Module | Instructions | Handler | File |
|---|---|---|---|---|
| `8217AB30` | library functions among the game code | 9 | `CrtWcslen` | xdk_natives.cpp |
| `82188388` | library functions among the game code | 9 | `D3dState` | xdk_natives.cpp |
| `821883B0` | library functions among the game code | 9 | `D3dState` | xdk_natives.cpp |
| `821884C0` | library functions among the game code | 7 | `D3dState` | xdk_natives.cpp |
| `821BFFF0` | library functions among the game code | 9 | `D3dState` | xdk_natives.cpp |
| `821DC600` | library functions among the game code | 32 | `D3dState` | xdk_natives.cpp |
| `821FAA08` | library functions among the game code | 38 | `D3dState` | xdk_natives.cpp |
| `821FABA0` | library functions among the game code | 35 | `D3dState` | xdk_natives.cpp |
| `821FAFF8` | library functions among the game code | 38 | `D3dState` | xdk_natives.cpp |
| `821FE2F0` | library functions among the game code | 6 | `CrtGetExp` | xdk_natives.cpp |
| `82200D48` | library functions among the game code | 8 | `CrtFinite` | xdk_natives.cpp |
| `822050E0` | library functions among the game code | 17 | `CrtIsnan` | xdk_natives.cpp |
| `822225C8` | library functions among the game code | 5 | `D3dState` | xdk_natives.cpp |
| `8222C3E8` | library functions among the game code | 15 | `CrtFloorNative` | xdk_natives.cpp |
| `8226B018` | library functions among the game code | 7 | `D3dState` | xdk_natives.cpp |
| `82284448` | default.xex (the game) | 26 | `Fable2IdSearch` | id_search.cpp |
| `822955C0` | library functions among the game code | 15 | `CrtCeilNative` | xdk_natives.cpp |
| `8229A778` | library functions among the game code | 7 | `D3dState` | xdk_natives.cpp |
| `822A5F40` | library functions among the game code | 7 | `D3dState` | xdk_natives.cpp |
| `822AA628` | default.xex (the game) | 433 | `Fable2HdrHistogram` | hdr_histogram.cpp |
| `822C08C0` | library functions among the game code | 8 | `D3dState` | xdk_natives.cpp |
| `822C0948` | library functions among the game code | 5 | `D3dState` | xdk_natives.cpp |
| `822CD828` | library functions among the game code | 23 | `CrtStrncpy` | xdk_natives.cpp |
| `82B8C1C8` | lionhead engine | 461 | `ANY360_ENGINE_BIND_LIONHEAD_HUFFMAN_DXT1` | engine_natives.cpp |
| `82B8D010` | lionhead engine | 976 | `ANY360_ENGINE_BIND_LIONHEAD_HUFFMAN_ALPHA` | engine_natives.cpp |
| `82B908D0` | XDK D3D runtime | 33 | `D3dState` | xdk_natives.cpp |
| `82B90B18` | XDK D3D runtime | 9 | `D3dState` | xdk_natives.cpp |
| `82B90B90` | XDK D3D runtime | 7 | `D3dState` | xdk_natives.cpp |
| `82B90BC0` | XDK D3D runtime | 9 | `D3dState` | xdk_natives.cpp |
| `82B90BF8` | XDK D3D runtime | 9 | `D3dState` | xdk_natives.cpp |
| `82B90C30` | XDK D3D runtime | 7 | `D3dState` | xdk_natives.cpp |
| `82B90FC0` | XDK D3D runtime | 16 | `D3dState` | xdk_natives.cpp |
| `82B91278` | XDK D3D runtime | 7 | `D3dState` | xdk_natives.cpp |
| `82B93150` | XDK D3D runtime | 33 | `D3dBufferAppend` | xdk_natives.cpp |
| `82C5F2D8` | lionhead engine | 22 | `ANY360_ENGINE_BIND_LIONHEAD_CLAMP` | engine_natives.cpp |
| `82C60180` | lionhead engine | 126 | `ANY360_ENGINE_BIND_LIONHEAD_NOISE_SHAPE_BLOCK` | engine_natives.cpp |
| `82C613D0` | lionhead engine | 138 | `ANY360_ENGINE_BIND_LIONHEAD_ENVELOPE` | engine_natives.cpp |
| `82CA3980` | C runtime (CRT) | 15 | `CrtStrchr` | xdk_natives.cpp |
| `82CA3B30` | C runtime (CRT) | 3 | `CrtParseNative` | xdk_natives.cpp |
| `82CA5FF0` | C runtime (CRT) | 188 | `CrtParseNative` | xdk_natives.cpp |
| `82CA62E0` | C runtime (CRT) | 8 | `CrtParseNative` | xdk_natives.cpp |
| `82CA6300` | C runtime (CRT) | 27 | `CrtParseNative` | xdk_natives.cpp |
| `82CA70C0` | C runtime (CRT) | 22 | `CrtStrrchr` | xdk_natives.cpp |
| `82CA99C8` | C runtime (CRT) | 19 | `CrtStrncat` | xdk_natives.cpp |
| `82CA9A18` | C runtime (CRT) | 17 | `CrtWcscmp` | xdk_natives.cpp |
| `82CAAAC8` | C runtime (CRT) | 23 | `CrtWcsncpy` | xdk_natives.cpp |
| `82CC1C20` | XAPI (Win32 layer over the kernel and XAM) | 6 | `XapiSetLastError` | xdk_natives.cpp |
| `82CC1C70` | XAPI (Win32 layer over the kernel and XAM) | 8 | `XapiGetLastError` | xdk_natives.cpp |
| `82CD42B8` | XDK audio (XAudio, XMA) | 69 | `ANY360_XDK_BIND_XAUDIO_XMA_SUBMIT` | xdk_natives.cpp |
| `82CD6010` | XDK audio (XAudio, XMA) | 1497 | `ANY360_XDK_BIND_XAUDIO_I3DL2` | xdk_natives.cpp |
| `82CD7788` | XDK audio (XAudio, XMA) | 79 | `ANY360_XDK_BIND_XAUDIO_I3DL2_PROCESS` | xdk_natives.cpp |
| `82CD8E38` | XDK audio (XAudio, XMA) | 58 | `ANY360_XDK_BIND_XAUDIO_MIX_RAMP` | xdk_natives.cpp |
| `82CD8F58` | XDK audio (XAudio, XMA) | 224 | `ANY360_XDK_BIND_XAUDIO_MIX` | xdk_natives.cpp |
| `82D519A8` | Havok Physics 5.1.0 | 3 | `CrtParseNative` | xdk_natives.cpp |

</details>

## Host

Any360's own steps towards hosting a title without ReXGlue's runtime ([Any360 README](https://github.com/GaetanVigner/Any360#state)).

| Step | What | State |
|---|---|---|
| 9 | no call reaching the runtime: every path, the raw hard drive devices, the profile defaults on `any360::sys` | done (Crackdown; the host stays ReXGlue's until step 13) |
| 10 | a second title (The Simpsons Game) on the full system binding | done (all groups, levels, saves, sound, gamepad) |
| 11 | third and fourth titles (Test Drive Unlimited, Sonic 06) | partial: Test Drive Unlimited boots to its title screen with all eight groups on `any360::sys` and no call reaching the runtime; gameplay, saves and sound not checked yet; Sonic 06 not started |
| 12 | paths no title took yet: `XMA*` decoding, STFS packages, several users, guide UIs, Live offline, xbdm | partial: 850 of 2,914 exports native with scenario tests; the reference stubs sorted ([docs/SYS_STUBS.md](https://github.com/GaetanVigner/Any360/blob/main/docs/SYS_STUBS.md)): none left to implement, all 114 Xenia stubs too answered natively (avatars, media, profile and user, content, information, Kinect, settings and others, guide screens, modules, input, network and notifications, the SMC and the last ones) (2 object and module calls, 10 content, network, callback and thread look-up calls, 9 language, memory, Xapi, IPTV and LZX decompression calls, 24 cryptography and key calls, 14 Win32 forms, 19 XAM information calls, 11 kernel calls, 16 guide and Kinect calls and 17 profile calls done), 255 debug only, 1,799 never seen |
| 13 | Any360's own host: XEX loader, address space, threads, guest dispatch, MMIO, devices | not started |
| 14 | the platform layer: window, input, audio, presenter on Windows and Linux (Steam Deck) | partial: SDL3 audio output only |
| 15 | graphics through `any360::gfx` only, no `rexgpu-xenos` | partial: three titles draw through `any360::gfx`, the GPU session's plan in [docs/GFX.md](https://github.com/GaetanVigner/Any360/blob/main/docs/GFX.md) |
| 16 | porting a new title: a converter served from GitHub (as AnyPS5) and built into the cross-platform launcher, from a XEX to a running build with no title-specific code in Any360 | not started |
