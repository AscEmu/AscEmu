# AscEmu Launcher

Native AscEmu launcher for the Forever and Midnight clients, written in C++ with a Dear ImGui interface on Direct3D 11. The result is one executable without a runtime to install.

## Installation

`AscEmu Launcher.exe` is intentionally designed to live directly beside the client executable: `Wow.exe` of the Forever client (`_forever_`) or the Midnight client (`_retail_`), or `WowB.exe` of a beta client. The launcher reads the client version and its `.flavor.info` to tell the two apart and shows the matching look.

```text
_forever_/
  Wow.exe
  AscEmu Launcher.exe
  WTF/
    Config.wtf
```

The launcher does not store or search for a World of Warcraft path. It always uses `Wow.exe` (or `WowB.exe`) from its own directory and reports a clear error if the executable is missing.


## Client profiles

The launcher serves two clients and themes itself after the one it finds:

- **Forever** (`wowf`, version 1.60.1): builds **69893-72000**; 71619 is the live client of 2026-12-22.
- **Midnight** (`wow`, version 12.1.7): builds **71401-72000**; 71586 (12.1.7) is the live client of 2026-12-18.

The runtime region-key patch was verified on Forever with the beta builds 69893-70205 and the live clients 70959, 71037 and 71139; a run with 71346, 71542, 71619 and the Midnight client is still open.

For a supported build the launcher:

- writes the configured Battle.net portal to `WTF/Config.wtf`;
- launches WoW with `-config Config.wtf` (the client resolves that name inside `WTF`, matching the known-good launcher behavior);
- uses the known-good `none` launch path: no pre-launch portal/registry/GameCrypto memory patches are applied;
- starts the client suspended, attaches the region-key monitor and resumes it;
- scans the heap of the client for the runtime `RegionGroup 1..n` table (ids 1..n in a row, 0x28 bytes per record, at least 8 records);
- accepts a table only when its records hold Ed25519 public keys (or are empty) and record 8, the one the server signs for, holds a key; anything else with the same shape is model or layout data and stays untouched;
- replaces all 32-byte region public keys of the table when it becomes available;
- keeps monitoring and patches the table the client builds for the next connect;
- writes what it found, skipped and patched to `%LOCALAPPDATA%\AscEmu\Launcher\launcher.log`;
- plays a Windows notification sound after a successful region-key patch.

## Build requirements

- Windows 10/11 x64
- Visual Studio 18 2026 with the C++ desktop workload
- CMake 3.24+

Dear ImGui is part of the repository (`dep/imgui`), nothing has to be downloaded or installed.

## Build with AscEmu

The launcher is one of the AscEmu tools: with **BUILD_TOOLS** enabled in the CMake configuration of AscEmu, Visual Studio
builds the target `ascemu_launcher` together with the other tools and the install step copies `AscEmu Launcher.exe` into
the tools folder.

## Build on its own

From a Visual Studio Developer Command Prompt in this folder:

```bat
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release --target ascemu_launcher
```

Built output:

```text
build\bin\ascemu_launcher\Release\
```

Copy the finished executable into the publish folder:

```bat
cmake --build build --config Release --target ascemu_launcher_publish
```

Published output:

```text
build\publish\ascemu_launcher\
```

## Settings

Settings are read from `launcher.json` next to `AscEmu Launcher.exe` first, then from:

```text
%LOCALAPPDATA%\AscEmu\Launcher\launcher.json
```

Without a file the launcher uses the portal `bnet.ascemu.local:1119`. The service line shows the checked portal and the
reason when it is offline; its tooltip names the settings file in use.

## Server field

The SERVER button in the top bar opens a field for the logon server, an IP or a domain. On save the value is written to
`launcher.json` and kept across restarts. The launcher connects to it, reads the host name from the server certificate,
writes that host as the portal, maps it to the entered address in the hosts file and trusts the certificate. `Server`
can also be set in `launcher.json` directly; left empty the launcher uses `Portal` and `ServerAddress` below.

## Host and certificate setup

When the portal host is a name that does not resolve (e.g. the default `bnet.ascemu.local`), the launcher maps it to
`ServerAddress` (default `127.0.0.1`) in the Windows hosts file on first start, asking once through UAC. Set
`AutoConfigureHosts` to `false` to manage the entry yourself, or point `ServerAddress` at the server when it is not local.
Left empty, `CaCertificatePath` makes the launcher read the root certificate the logonserver presents in its TLS
handshake; set to a CA `.pem` it takes that file. A root that is not trusted yet is added to the machine root store in
the same elevation.

The client only accepts the logonserver when its certificate names the portal host (logon.conf `<TLS HostNames>`,
written into a newly created certificate) and the root of that certificate is trusted in the machine root store.

## account UI / launcher backend

The launcher already has a account UI area and a direct TLS reachability check against the configured Battle.net endpoint. A real account UI should come from an authenticated AscEmu launcher API on `bnetserver`; it is intentionally not read directly from the database or fabricated locally.

## Build note

The launcher links the C++ runtime statically, also when it is built with the server, and uses only
Windows components besides Dear ImGui: Direct3D 11 for the window, SChannel for the TLS check of the Battle.net service
and the certificate store API for the root certificate. The interface fonts are Segoe UI and Bahnschrift of the system.

## Battle.net availability

The launcher checks the configured Battle.net service every 10 seconds. The PLAY button is enabled only when the client executable is present, its build is supported, and Battle.net is reachable. If the service goes offline, PLAY is disabled automatically and becomes available again when the service recovers.
