# Loadlet

A native Omarchy system monitor with a CPU/RAM character, per-GPU process usage,
sensor history, and optional automatic CPU and cooling profiles for Steam games.

[Releases](https://github.com/PavelLizunov/omarchy-loadlet/releases) ·
[Guide](docs/guide.md) · [Changelog](CHANGELOG.md)

[![Loadlet 2.22.1 with process search, per-GPU usage and TCP rates, demonstration data](preview.png)](docs/images/2.22.1/README.md)

[More screenshots](docs/images/2.22.1/README.md) · [Watch the 2.19.2 walkthrough](docs/video/2.19.2/loadlet-2.19.2.mp4)

## Install

Requires Omarchy Quattro, Linux x86_64, Git and Python 3. The sampler is included;
no compiler, make or first-run download is required.

```sh
omarchy plugin add https://github.com/PavelLizunov/omarchy-loadlet.git --enable
```

The plugin runs unsandboxed with your user permissions inside the existing shared
shell. Ordinary monitoring needs no root access and makes no runtime network
requests. Installation does not replace an existing plugin with the same ID.
[Binary source and reproducibility](docs/binary-provenance.md).

## Use

Click the bar character to open Loadlet. CPU fills its left eye, RAM the right.
Expand for per-GPU processes, [TCP traffic and search subtotals](docs/guide.md#filter-subtotals-and-process-network-traffic). Pin the panel to keep it open while working on another screen.
Unpin restores outside-click dismissal; closing clears the pin. Cooling groups sensors and offers bounded, opt-in history.
Unknown readings stay unavailable; manual sensor locations do not claim physical connector identity.

Profiles combines fan output with CPU boost, governor, energy preference and a
frequency cap. Select a preset, then Apply or Edit. Save only stores a preset;
Apply activates it. Overview has shortcuts; Fans holds individual controls.
Optional automatic switching selects Games for Steam/Proton processes and returns
to your non-game preset after exit, including with the panel closed. Non-Steam
games without Steam metadata are not detected. Manual control cancels automation.
The map shows fresh temperatures and RPM; no noise, temperature or performance benefit is guaranteed.

Settings → History offers opt-in 250/500/1000 ms CPU diagnostics, incident markers,
correlated local charts and an on-demand Pi answer inside the panel. Start/Stop and
the interval are saved; recording resumes in a new session after shell reload.
Recording runs in the existing reader, with bounded storage and no automatic AI
calls. Ask an agent discovers installed runners. Pi offers inline analysis with
named model choices; other agents receive an explicit terminal handoff. Manual
inline analysis sends a small summary to your configured Pi provider.
[Usage and limits](docs/fast-diagnostics.md).

![CPU and cooling profile editor, demonstration data](docs/images/2.22.1/profiles.png)

The Memory tab offers an explicit one-hour observation of system memory and
process growth. Compare cache with anonymous pages, available memory, swap and
memory stalls. Select a process for anonymous, proportional-share and private-page
history; growth warnings are investigation candidates, not proven leaks. Stop
keeps the local session until reload; copy its report before starting again.
Growth candidates also become session events, with optional native desktop
notifications. One event per process instance, up to 20 per session; clicking a
notification opens Memory. This is not a persistent incident database.
Processes by memory opens the existing table, without automatic termination.
Manual authenticated cache cleanup remains a secondary diagnostic tool, not a
leak fix. [Observation and limits](docs/guide.md#memory-growth-observation).

## Optional system controls

Ending another owner's process requires Polkit and the optional [root-owned process helper](docs/guide.md#authenticate-process-actions).
Optional CPU/fan control needs authenticated root-owned Python helpers, systemd and
Polkit/sudo. Fans controls writable hwmon PWM on motherboards, AIOs and laptops,
including DRFXI/IT8613, plus NVIDIA (NVML) and discrete AMD (`amdgpu` hwmon) GPU fans.

The control adapter maintains system services and a 24-hour, fixed-helper sudoers
grant. Saved output can persist after logout or plugin removal. Read the
[setup, limits and complete removal procedure](docs/guide.md#optional-controls-installation-and-removal)
before enabling it. Ordinary plugin updates do not replace root-owned helpers.

## Update and remove

```sh
omarchy plugin update slovn.activity-lite
omarchy plugin remove slovn.activity-lite
```

Before removing an installation with optional controls, disable automatic mode
and restore original control as described in the guide. Plugin removal alone does
not uninstall system helpers/services or delete your local history.

## Development and support

[Build and checks](docs/guide.md#build-and-install) · [2.20.1 scope](docs/release-2.20.1.md) ·
[2.16.0 audit evidence and limits](docs/release-2.16.0.md) ·
[Issues](https://github.com/PavelLizunov/omarchy-loadlet/issues)

Russian, English, German and Simplified Chinese have native JSON catalogs; the
other 46 registry languages use English fallback. [Localization](docs/localization.md).
Report plugin/Omarchy versions and reproducible steps; review exports before sharing.
Marketplace review is commit-specific, not certification of current upstream code.

MIT licensed. Derived from Kristoffer Haugland's Activity Monitor;
[attributions](ATTRIBUTIONS.md) retain upstream and adapted-control provenance.
