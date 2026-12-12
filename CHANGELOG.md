# Changelog

## 2.22.3

- Check the loaded systemd fan service before reusing a saved profile. After a
  failed reload, retry the reload even if the file on disk already matches.
  If systemd still reports a stale or unexpected unit, leave the running fan
  service and saved percentage untouched.
- Users of optional fan controls should [update the root-owned fan-control
  helper](docs/guide.md#optional-controls-installation-and-removal).

## 2.22.2

- Keep profile switching and rollback independent of the panel's output
  connection. If a rollback is incomplete, Loadlet points to **Profiles →
  Original control**. Rollback only revisits fan channels it attempted to change.
- Restore the CPU profile at boot even when the GPU driver is still loading.
  Saved fan services start independently. Reuse enabled services and avoid
  reloading systemd for each identical fan template.
- Keep CPU, memory and process readings available when GPU telemetry stalls.
  Skip storage entries hidden by overlay mounts.
- Update the optional system helpers to get the profile fixes. See the
  [control setup instructions](docs/guide.md#optional-controls-installation-and-removal).

## 2.22.1

- Fix profile changes that disable CPU boost on drivers with both global and
  per-policy controls. Restore global boost before restoring per-policy settings.
- Check boot-service enablement before changing hardware or stopping automatic
  game profiles. Recover the previous manual and automatic settings if the
  transition fails while stopping automation.
- Update the installed root-owned `power-profile` helper if you use optional
  CPU and fan controls. After an interrupted rollback, use **Original control**
  before reapplying a saved profile.
- Refresh the Marketplace preview and screenshots for processes, cooling,
  memory observation and the profile editor.

## 2.22.0

- Show TCP receive and send rates in the expanded process table. Sort by the
  combined rate and hover over a reading for the observed session volume.
- Add a pinned subtotal under the column headings for CPU, GPU, memory and
  measured network traffic across all search matches. The label and divider use
  the theme accent. Search also matches readable executable names.
- The process column covers sampled TCP over IPv4 and IPv6. The interface-wide
  Network tile also counts UDP, including HTTP/3 (QUIC).

## 2.21.1

- Fix Omarchy 4.6 compatibility in `LoadletLocale.qml` where `I18n.registryFile`
  switched from `FileView.text()` to `WatchedFile.text`, restoring live
  localization, number formatting and panel rendering on both Omarchy 4.5 and 4.6.
- Update the inert UI test harness for Omarchy 4.6 `WatchedFile` and `FileView`
  properties.

## 2.21.0

- Control NVIDIA GPU fans directly through NVML and AMD GPU fans through
  `amdgpu` in Fans and Profiles. Discover motherboard, AIO and laptop fans
  and sensors through Linux hwmon, with output limits from the driver.
- Raise managed fan output at 80 °C and resume the requested output after
  three consecutive readings below 75 °C.
- Expand CPU governor choices and support per-policy boost and ACPI
  `platform_profile`. Restore each handler's saved choice when the original
  aggregate profile was `custom`.
- Fix issues found in the C++ sampler, Python helpers and QML frontend during
  the codebase review. Render plugin text as plain text and neutralize markup
  and directional controls in dynamic control labels, tooltips and notifications.

## 2.20.2

- Run authenticated process actions through an administrator-installed, root-owned
  helper. Polkit receives the fixed helper path and process identity arguments.
  The plugin reports when the helper is missing or its path is unsafe.

## 2.20.1

- Allow explicit termination of another user's process, including root-owned
  virtual machines, through system administrator authentication. Keep the exact
  sampled PID/start time, recheck all ownership IDs after authentication and
  preserve desktop/session protection and separate force confirmation.
- Bound authorization to two minutes and the privileged operation to five seconds.
  Canceling or denying authentication sends no signal; no privileged helper,
  persistent grant, automatic escalation or same-name fallback is introduced.
- Explain authentication and virtual-machine data loss in all four existing
  catalogs. Add helper and native UI regressions; retain ordinary same-user actions.

## 2.20.0

- Add a temporary pin button beside Close on every page. Keep Loadlet open
  while working in other windows or on another monitor; unpin to restore
  outside-click dismissal. Expand and Collapse still control size independently.
- Move the existing content between the normal popup and a card-sized native
  surface. Preserve page, selected process, search, scroll position and profile
  drafts without restarting sampling. Closing clears the temporary pin.
- Add native UI coverage for pin/unpin, every page, explicit close and Escape.
  Include the new surface in source installation. Keep sampler bytes unchanged.
- Bind the existing 2.19.2 walkthrough to its published source commit; it remains
  historical media and does not show the pin control.

## 2.19.2

- Replace unsupported Home/End/PageUp/PageDown attached signal handlers with
  native `Keys.onPressed` key dispatch. The 2.19.1 handlers prevented the entire
  plugin from loading, not just the language picker.
- Restore the existing 2.19.0 installation for immediate cooling-control access.
  Its live IPC reports `ready`; no fan/profile settings or root helpers changed.
  Keep this source correction separate from the running installation during play.
  The subsequent release pass validates offscreen loading, language keyboard
  input, memory/event logic, native framing and packaged installation. Production
  loading and actual notification delivery remain unverified.
- Style horizontal overflow indicators with a thin native accent line. Show the
  saved language at the beginning of the available viewport.
- Give memory charts distinct object names and scope chart regression lookups.
  Add native/JavaScript/QML memory regressions and controller admission coverage.
- Publish a 30-second Full HD fframes walkthrough with native demonstration UI,
  reproducible source and explicit limits. See [release checks](docs/release-2.19.2.md).

## 2.19.1

- Replace the five-row language viewport with a full-height list, readable
  start-aligned names, descriptions, locale codes and explicit fallback labels.
  Reveal the saved selection on opening; keep search/Back pinned and suppress
  panel letter shortcuts while typing. Preserve all registry choices and drafts.
- Add optional native memory-growth notifications during explicit observation,
  deduplicated by process instance and grouped at most once a minute. Clicking
  opens Memory, never starts collection or applies system changes.
- Retain up to 20 growth-event snapshots per session, including after process
  exit, and include them in Copy report. No persistent incident database or
  leak-proof claim; Stop keeps events, new Start/reload clears them.
- No tests, renders, real notification or observation was run in this delivery.
  The native sampler binary is unchanged.

## 2.19.0

- Make Memory an explicit one-hour growth observation, using the existing native
  reader at approximately 30-second intervals, including with the panel closed.
- Separate system/cache/anonymous/shared/slab/swap and memory-stall readings.
  Track PID/start identity, anonymous trends and optional PSS/private-page history.
  Missing samples break comparisons rather than becoming zero.
- Show bounded growth candidates with disclosed thresholds, not leak verdicts.
  Keep Stop and Copy report reachable; retain at most 121 local snapshots, no
  automatic persistence, application termination or provider call.
- Keep authenticated cache cleanup secondary and unavailable during observation.
  Preserve existing saved capture settings, process actions and hardware controls.
- Rebuild the sampler. Tests, renders, live observation and independent review
  were not run for this delivery.

## 2.18.12

- Keep a stable native process-list model instead of replacing the JavaScript
  array on every CPU/GPU update. Update sorted row data in place, preserving the
  scroll rank and PID/start-time selection. Only explicit sort/search resets the
  viewport; keyboard movement reveals its selected row.
- Add Processes by memory to the Memory page, reusing the existing sorted table
  and guarded termination flow. Explain why zombies and application heaps cannot
  be reclaimed with cache cleanup. No automatic kill or extra reclaim operation.
- No tests, renders or live scrolling acceptance were run for this delivery.

## 2.18.11

- Add a Memory tab and a RAM-tile shortcut for explicit cache cleanup. Keep the
  operation alive across page changes and preserve the existing panel dimensions.
- Confirm and authenticate each request through Polkit, then sync and drop clean
  caches. Add no automatic cleanup, persistent grant or application termination.
- Show actual before/after cache and available-memory snapshots, denial, failure
  and unknown outcomes. Cache size is not guaranteed reclaimable memory.
- Preserve the sampler binary and saved profiles/settings. Cleanup, tests and
  visual acceptance were not executed during implementation.

## 2.18.10

- Move the four existing catalogs into plugin-owned JSON, using native
  Commons.Translations with one shared adapter for saved language overrides.
- Add a bounded searchable picker for the host registry. Preserve legacy zh as
  zh-CN; untranslated choices use English, not another language.
- Localize displayed metric numbers, dates and abbreviated durations; inherit
  RTL reading layout while preserving chart and physical diagram coordinates.
- Accept all 50 registry codes for an explicitly requested inline agent answer.
  The other 46 UI catalogs, fluent review, plural conversion and complete RTL
  acceptance remain unfinished. Tests and visual checks were not run for this batch.

## 2.18.9

- Stop repeated NVIDIA library unload/reload from accumulating eventfds in the
  reader. Retain the mapping, not the NVML session; each sample still shuts down
  NVML and inactive/unknown GPUs remain excluded.
- Remove the unimported legacy Messages catalog and nine obsolete power-model
  functions. Active translations, telemetry and control behavior are unchanged.
- Add a failing-baseline/passing-candidate lifecycle regression. Document the
  separate shared-shell memory spike, dependency review and evidence limits in
  [the resource and simplification report](docs/resource-simplification-20261030.md).

## 2.18.8

- Align compact and expanded cards with the memory strip and pinned actions.
  Share card/header heights and top-align values despite different detail lines.
- Put scroll thumbs in the existing outside padding rather than reserving a
  right-only content gutter, including the profile editor.
- Migrate UI checks to single-row tabs and the dedicated Profiles editor. Cover
  inert Save, explicit Apply, icon persistence, draft routes and narrow layouts.
- Record the requested module audit, evidence and remaining gaps in
  [the UI audit](docs/ui-audit-20261030.md).

## 2.18.7

- Keep the four navigation tabs in one row. Use label-sized widths with shared
  spare space rather than sizing every tab for the longest label.
- Scroll horizontally on constrained widths and reveal focused/selected tabs.
  Preserve profile icons, editing and explicit Apply behavior.

## 2.18.6

- Add the missing top-level Profiles tab for selection, creation, editing, Apply,
  automatic switching and Original control. Keep individual fan controls on Fans.
- Add a labeled six-icon picker to the profile editor using existing glyphs and
  the existing saved icon field. Overview shortcuts use the selected icon.
- Keep tabs visible during editing and wrap them when labels do not fit one row.
  Preserve active attribution for name/icon-only edits; Save never applies hardware.

## 2.18.5

- Move profile creation and editing to a dedicated page with CPU and cooling
  sections, a scrolling form, a Back route and pinned Save/Cancel actions.
- Expose New profile directly on Fans. Saving selects the saved preset but never
  applies it; Apply and Original control stay outside the editor.
- Preserve the single profile/status owner, existing settings and hardware-control
  recovery. Cancel/Back/close discard drafts; expansion preserves them.

## 2.18.4

- Consolidate desktop diagnostics and laptop corrections on main. Preserve native
  high-resolution capture, existing settings, histories and saved profiles.
- Prevent agent metadata discovery from writing bytecode into the watched plugin
  tree. Discover installed agents without running them; keep Pi inline analysis
  and explicit terminal handoff for other agents.
- Share saved-profile shortcuts with the existing apply owner. Invalidate failed
  status, clear obsolete fan drafts and preserve compact process-row space.
- Merge bounded sensor-history retention, GPU identity-map processing, monotonic
  journal admission and pressure flushing, policy-context budgeting and thermal
  discovery admission. Rebuild the packaged sampler from the combined source.
- Restore independent resources after control failures and retain unresolved
  recovery identities. Optional root-owned helpers require a separate update.
- Follow the live shell language by default while preserving saved overrides.
  The 50-locale migration and performance/soak campaign remain incomplete.

## 2.18.3 (checkpoint)

- Remove the unsupported tabChangesFocus assignment from the Qt Quick question
  editor. It prevented the entire 2.18.2 plugin from loading, including recording.
- Keep the named-model picker, multiline question and existing saved settings.

## 2.18.2 (checkpoint)

- Replace the primary provider/model text field with named choices from local Pi
  configuration, a Pi-default option and a secondary manual-model fallback.
  Remember explicit model selection for Loadlet without changing Pi defaults.
- Add a multiline optional question, Ctrl+Enter, adjacent Analyze/Cancel actions
  and a visible provider-usage notice. Separate local charts from the agent form.
- Collapse recording options, exports, long explanations and legacy diagnostics
  instead of stacking them all into the primary interaction.

## 2.18.1 (checkpoint)

- Save diagnostic recording preference and CPU interval; resume in a new session
  after shared-shell reload. New installations remain opt-in/off by default.
- Add explicit Pi analysis inside Settings → History, with model/question fields,
  a selectable answer, Copy and Cancel. No terminal or automatic inference needed.
- Bound the supplied summary, output and job lifetime; stop the owned runner on
  cancellation or panel teardown. Pi credentials/provider settings stay external.
- Preserve the native sampler, legacy histories, saved profiles and system controls.

## 2.18.0 (checkpoint)

- Add explicit native 250/500/1000 ms diagnostic sessions, incident markers and
  monotonic skip-ahead scheduling in the existing reader. Additional recording is opt-in.
- Correlate temperatures, CPU/process candidates, GPU batches and pressure in
  bounded schema-2 raw/aggregate storage; preserve legacy history and settings.
- Add bounded local window reports, extrema-preserving charts, 60-second drilldown,
  private exports and explicit Omarchy/Pi terminal handoff. No models during capture.
- Reduce measured collection overhead, but do not claim the proposed 1% CPU target.
  See docs/fast-diagnostics.md for implemented scope and unverified behavior.

## 2.17.2

- Separate underlined page navigation from the lighter Cooling toolbar. Keep
  Diagram at the left and recording state at the right.
- Put Category beside the selected sensor; hide it with the chart when the map
  is open and disable it without a selected sensor.
- Give diagram, recording, category, edit, save, delete and history distinct
  outline icons. Keep labels, native controls, settings and hardware behavior.
- Publish the accepted 2.17.x interface to main, with a new 24-second native-QML
  walkthrough, current README/Marketplace preview and a Twitter/X draft.

## 2.17.1 (checkpoint)

- Correct the cramped compact computer map: short localized names, multiline
  measurements and more drawing space. Avoid overlapping CPU/fan hit targets.
- Stack the full-width diagram above its labels on narrower or large-font panels.
  Keep expanded layout, telemetry, assignments and physical controls unchanged.

## 2.17.0 (checkpoint)

- Separate profile selection from Apply and Edit; show the selected configuration
  and active preset separately. Add Save and apply, Cancel/Escape and deletion
  confirmation. Editing hides unrelated channel controls.
- Expose the automatic non-game return preset explicitly; retain saved profiles
  and all privileged helper behavior.
- Show fresh temperature, RPM and GPU-percent callouts on the computer map, with
  per-sensor hover details and min–max ranges. No new sampler or physical mapping.

- Integrate nyaadesu's PR1: skip unreadable hwmon sensors instead of treating a
  read error as frame overflow. Overlong lines still fail the capacity guard.
  The maintainer rebuilt the packaged sampler and refreshed its provenance.

## 2.16.0

Consolidated release of sensor categories, process GPU telemetry, persistent fan
outputs and named CPU/cooling profiles, with automatic Steam/Proton switching.

- Fix profile payload encoding across Qt6.8 and Qt6.12. A local-only green UI run
  previously hid the older-Qt failure seen in CI.
- Exclude Proton/Wine infrastructure processes before installation-path game
  detection; keep Steam metadata required and GPU load irrelevant.
- Expire stale automatic status, report unknown game state on errors, remove
  runtime status with the owned service, and roll back failed activation.
- Manual fan actions leave automatic mode before applying their explicit request.
- Preserve timeout failure against late process completion and forward request
  cancellation to the owned authentication/application child.
- Validate saved profile structure; retain profiles used by active automation.
- Refresh package provenance, reproducible-build evidence, documentation and
  actual-consumer screenshots. Optional root-owned controls have explicit setup,
  update, service lifetime and removal instructions.

Physical reboot, acoustic/energy improvement, every game launcher, and universal
hardware support are not established by the automated checks. See the release
report for exact acceptance and unresolved coverage.

## 2.15.1

Added optional automatic profile switching for Steam/Proton games. This checkpoint
was installed before a dedicated test pass; the2.16.0 audit found package and
cross-Qt regression failures. It was not a clean release baseline.

## 2.15.0

Corrected clicked-row dropdown selection and category filtering. Added named
profiles combining CPU policy, motherboard percentages and optional NVIDIA fans.

## 2.14.4–2.14.7

Persistent exact motherboard fan outputs, per-process GPU telemetry, separate
per-adapter expanded columns and shorter GPU headings.
