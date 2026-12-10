# Loadlet 2.22.1 screenshots

The screenshots show the native Loadlet panel with demonstration readings.

## Processes

![Expanded process search with two GPU columns, TCP rates and a pinned subtotal](../../../preview.png)

## Compact overview

![Compact overview with CPU, GPU, memory and active processes](overview.png)

## Cooling

![Cooling diagram with temperature and fan readings assigned to components](cooling.png)

## Memory observation

![Memory growth observation with a retained event and system history](memory.png)

## CPU and cooling profiles

![Games profile editor with CPU Boost, firmware mode and cooling controls](profiles.png)

## Capture details

The Qt 6.12 offscreen fixture uses Omarchy 4.6.0 host widgets and the Tokyo
Night palette. The process reader, file access, IPC and privilege adapters are
inert. [Capture fixture](../../../test/render-marketplace.qml) · [Asset hashes](manifest.json)

```sh
python3 -B test/render-marketplace.py /tmp/loadlet-screenshots
```
