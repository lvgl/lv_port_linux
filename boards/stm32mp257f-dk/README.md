# LVGL ported to STM32MP257F-DK

**:rocket: This repository is available in the [LVGL Project Creator](https://lvgl.io/tools/project-creator), making it easy to create and customize a new project in just a few clicks.**

## Overview

The STM32MP257F-DK is ST's Discovery kit for the STM32MP25 series: a dual Arm
Cortex-A35 application processor with a Cortex-M33 real-time core, a VeriSilicon
GC8000UL 3D GPU and a 1.35 TOPS NPU. The GPU speaks OpenGL ES 3.2, so this board
runs both LVGL's 2D rendering and its 3D/glTF rendering.

Each configuration is listed in [`manifest.json`](manifest.json), so the LVGL Editor
can create and reconfigure the project from it. It's built from
[`configs/base.defconfig`](../../configs/base.defconfig), this folder's
[`board.defconfig`](board.defconfig) (UI resolution) and fragments from
[`configs/fragments/`](../../configs/fragments):

| Configuration               | Fragments                              | Rendering                                          |
| --------------------------- | -------------------------------------- | -------------------------------------------------- |
| Wayland, software rendering | `wayland_dmabuf`, `sw`, `neon`         | Software, NEON + 2 draw units, Wayland DMABUF      |
| Wayland, GPU rendering      | `wayland_egl`, `nanovg` (+ `3d`)       | NanoVG on OpenGL ES 3.2, Wayland EGL, optional 3D  |
| DRM + EGL, GPU rendering    | `drm_egl`, `nanovg` (+ `3d`)           | NanoVG on OpenGL ES 3.2, directly on DRM/KMS       |

For 3D, `3d` enables glTF only. `3d_demos` enables glTF and also runs the 3D truck demo.

Optional fragments for every configuration: `debug`, `asserts`, `demos`, `benchmark`, `system_libs`.

## Buy

You can purchase a STM32MP257F-DK from https://www.st.com/en/evaluation-tools/stm32mp257f-dk.html

## Benchmark


Wayland DMABUF backend, software rendering, 2 draw units, 32 bit color depth, fullscreen.

| Name                      | Avg. CPU | Avg. FPS | Avg. time | render time | flush time |
| :------------------------ | -------: | -------: | --------: | ----------: | ---------: |
| Empty screen              | 11%      | 26       | 31        | 1           | 30         |
| Moving wallpaper          | 16%      | 30       | 31        | 2           | 29         |
| Single rectangle          | 11%      | 30       | 32        | 0           | 32         |
| Multiple rectangles       | 11%      | 30       | 31        | 1           | 30         |
| Multiple RGB images       | 14%      | 30       | 31        | 1           | 30         |
| Multiple ARGB images      | 16%      | 30       | 31        | 2           | 29         |
| Rotated ARGB images       | 19%      | 30       | 31        | 5           | 26         |
| Multiple labels           | 19%      | 29       | 31        | 4           | 27         |
| Screen sized text         | 30%      | 30       | 32        | 8           | 24         |
| Multiple arcs             | 21%      | 30       | 31        | 4           | 27         |
| Containers                | 13%      | 35       | 27        | 1           | 26         |
| Containers with overlay   | 29%      | 30       | 31        | 9           | 22         |
| Containers with opa       | 15%      | 34       | 28        | 2           | 26         |
| Containers with opa_layer | 18%      | 31       | 30        | 4           | 26         |
| Containers with scrolling | 26%      | 30       | 31        | 7           | 24         |
| Widgets demo              | 35%      | 29       | 31        | 11          | 20         |
| All scenes avg.           | 19%      | 30       | 29        | 3           | 26         |

> [!NOTE]
> Flush time appears high, but this is expected: it reflects the driver waiting for vsync, not rendering overhead.
> Actual render time is only a few ms per frame in most scenes, and CPU usage stays low (11–35%) across the board, confirming LVGL runs comfortably on the STM32MP2.

## Specification

### CPU and Memory
- **MPU:** Dual core Arm Cortex-A35 @ 1.5 GHz
- **MCU:** Arm Cortex-M33 @ 400 MHz (TrustZone, FPU/MPU)
- **RAM:** 4 GB (32-Gbit) LPDDR4
- **Flash:** 8 GB (64-Gbit) eMMC 5.1, microSD card slot
- **GPU:** VeriSilicon (Vivante) GC8000UL @ up to 900 MHz — OpenGL ES 3.2,
  Vulkan 1.2, OpenCL 3.0, OpenVX 1.3; up to 150 Mtriangle/s and 900 Mpixel/s
- **NPU:** 1.35 TOPS
- **Video:** hardware H.264 encode/decode

### Display and Touch
- **Interface:** 4-lane LVDS display connector, HDMI output
- **Color Depth:** 32-bit (`LV_COLOR_DEPTH 32`)
- **Panel:** not included with the kit — attach an LVDS panel or an HDMI monitor
- **Camera:** 2-lane MIPI CSI-2 connector

### Connectivity
- Gigabit Ethernet
- 1x USB Type-C (USB 3.0 + Power Delivery, also the power input)
- 2x USB 2.0 High-Speed Type-A
- Wi-Fi 802.11b/g/n and Bluetooth Low Energy 4.1
- GPIO expansion connectors
- Onboard STLINK-V3EC debugger/programmer with virtual COM port

## Getting started

### Hardware setup

You will need the following:
- Development PC
- USB Type-C power supply with Power Delivery
- USB Type-C cable for the STLINK-V3EC (serial console + debug)
- Ethernet cable (recommended, for `scp` and `ssh`)
- A display: HDMI monitor, or an LVDS panel on the display connector
- microSD card, unless you boot from the onboard eMMC

Connect the display, the serial/debug USB-C cable to your PC and the ethernet
cable, then apply power through the USB-C PD input.

### Software setup

Follow ST's *Starter Package* to flash OpenSTLinux onto the board and boot it:
https://wiki.st.com/stm32mpu/wiki/STM32MP25_Discovery_kits_-_Starter_Package

The image boots into a Weston Wayland compositor, which is what the
configurations in this folder target.

Then install the SDK from the *Developer Package* to cross-compile for the
Cortex-A35:
https://wiki.st.com/stm32mpu/wiki/Getting_started/STM32MP2_boards/STM32MP257x-DK/Develop_on_Arm_Cortex-A35/Install_the_SDK

Activate the SDK environment in every terminal you build from. The path depends
on where you installed it, for example:

```shell
. $HOME/STM32MPU_workspace/STM32MP2-Ecosystem-v6.0.0/Developer-Package/SDK/environment-setup-cortexa35-ostl-linux
```

### Build the project

Clone this repository with its submodules:

```shell
git clone --recurse-submodules https://github.com/lvgl/lv_port_linux.git
cd lv_port_linux
```

Configuration is driven by Kconfig, so the Kconfig tools are needed on the host.
Install them in a virtual environment (see the [main README](../../README.md)):

```shell
python3 -m venv env
source env/bin/activate
pip install kconfiglib pcpp
```

Make sure the SDK environment has been activated as described above, then
configure with the fragments of one configuration (the LVGL Editor does this for
you by writing `project.defconfig`). Software rendering with the demos:

```shell
F=configs/fragments
cmake -B build -GNinja -DDEFCONFIG="configs/base.defconfig;boards/stm32mp257f-dk/board.defconfig;$F/wayland_dmabuf.defconfig;$F/sw.defconfig;$F/neon.defconfig;$F/demos.defconfig"
```

Or GPU rendering with 3D and the glTF truck demo:

```shell
F=configs/fragments
cmake -B build -GNinja -DDEFCONFIG="configs/base.defconfig;boards/stm32mp257f-dk/board.defconfig;$F/wayland_egl.defconfig;$F/nanovg.defconfig;$F/3d_demos.defconfig"
```

Then build:

```shell
cmake --build build
```

`cmake` and `ninja` are included in the SDK, so you don't need to install them
separately.

### Run the project

Find the board's IP address by running `ip a` on the serial console, then copy
the binary over:

```shell
scp build/bin/lvglsim root@<board IP>:/home/root/
```

The 3D build also needs its assets. Copy the `3d` folder next to the binary:

```shell
scp -r 3d root@<board IP>:/home/root/
```

On the board, point the client at Weston's socket and run it fullscreen:

```shell
./lvglsim -f
```

Use `-f` to fill the whole screen and `-m` to maximize the window but keep the
taskbar visible. `-W` and `-H` set the window size, e.g. `./lvglsim -W 800 -H 480`.
Run `./lvglsim -h` for all options.

If the truck demo can't find its assets, set `LV_LINUX_3D_PATH` to the directory
holding them, e.g. `export LV_LINUX_3D_PATH=/home/root/3d`.

#### Driver backends

The **Wayland** driver is the natural fit on OpenSTLinux since Weston is
running by default:

- `wayland_dmabuf` (software rendering): LVGL renders in software and hands
  buffers to the compositor through the dmabuf protocol.
- `wayland_egl` + `nanovg` (GPU rendering): the EGL backend, required for
  hardware-accelerated and 3D/glTF rendering.

**DRM/KMS works fine on this board too** if you'd rather drive the display
directly without a compositor. Stop Weston first
(`systemctl stop weston-graphical-session`), then use the `drm_egl` + `nanovg`
fragments for GPU/3D rendering, or `drm` + `sw` + `neon` for software rendering
into dumb buffers.

### Debugging

`gdbserver` is available in the OpenSTLinux image. Run it on the board and
connect from the development PC with the `gdb` from the SDK:

```shell
# on the board
gdbserver :2345 ./lvglsim -f
# on the PC, with the SDK environment activated
$GDB build/bin/lvglsim -ex "target remote <board IP>:2345"
```

## Notes

Documentation and resources for the board and the SoC:
- Product page: https://www.st.com/en/evaluation-tools/stm32mp257f-dk.html
- Board user manual (UM3385): https://www.st.com/resource/en/user_manual/um3385-discovery-kit-with-stm32mp257f-mpu-stmicroelectronics.pdf
- ST wiki, getting started: https://wiki.st.com/stm32mpu/wiki/Getting_started/STM32MP2_boards/STM32MP257x-DK
- STM32MP2 graphics on the ST wiki: https://wiki.st.com/stm32mpu/wiki/Category:Graphics

## Contribution and Support

If you find any issues with the development board feel free to open an Issue in this repository. For LVGL related issues (features, bugs, etc) please use the main [lvgl repository](https://github.com/lvgl/lvgl).

If you found a bug and found a solution too please send a Pull request. If you are new to Pull requests refer to [Our Guide](https://lvgl.io/docs/open/contributing/pull_requests) to learn the basics.
