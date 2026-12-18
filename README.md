# PolarMouseLightning

> This is an independent project. It is not affiliated with or endorsed by the WLED project.

This project provides WLED lighting control for a Polar Mouse Droid. It lets the operator select lighting presets on the droid using the FlySky FS-G7P+ remote control or other transmitter.

An ESP8266 WLED usermod that selects WLED presets 1–5 from a single RC receiver PWM channel. The input is GPIO14 (D5 on common NodeMCU boards). If valid pulses stop for 500 ms, the usermod selects preset 1.

## What you need

- The setup used a **Domraem WLED controller** with an ESP8266 and **2 MB** flash. The build below targets `esp8266_2m`.
- The setup used a **FlySky FS-G7P+** transmitter and a compatible receiver with an individual PWM channel output.
- Git, Node.js with npm, and **PlatformIO Core** (`pio`). WLED source is downloaded in the build steps below.

This repository contains only the usermod. Build it inside the full WLED source tree. The original build used WLED commit `f406c6f42e04c9723c71d139df095655a4b1b07c`.

## Install the build tools

Install Git and Node.js (including npm). Install PlatformIO before building. In VS Code, install the **PlatformIO IDE** extension and open its terminal after setup completes. Alternatively, install PlatformIO Core using Python with `python -m pip install platformio` and make sure `pio` is available in your terminal.

## Build

In PowerShell, from a directory where you want to keep WLED, clone the source and check out the version used for the build.

```powershell
git clone https://github.com/wled/WLED.git
Set-Location WLED
git checkout f406c6f42e04c9723c71d139df095655a4b1b07c
```

Copy the `usermods/rc_pwm` directory from this project into the WLED checkout. Replace the source path below if your checkout is elsewhere.

```powershell
Copy-Item -Recurse -LiteralPath C:\projects\polarmouselightning\usermods\rc_pwm -Destination .\usermods\rc_pwm
```

Create `platformio_override.ini` in the WLED root with the following content. If you already have this file, add the environment to it without removing your existing settings.

```ini
[env:domraem_rc]
extends = env:esp8266_2m
custom_usermods =
    rc_pwm
```

Run the web build before compiling the firmware.

```powershell
npm ci
npm run build
pio run -e domraem_rc
```

If `pio` is not recognized, use the PlatformIO terminal in VS Code or run the installed `pio.exe` by its full path. The first build can take several minutes while PlatformIO downloads dependencies.

A successful 2 MB build creates `build_output/release/WLED_16.1.0-dev_ESP02.bin.gz` for OTA and a corresponding `.bin` file. The version in the filename may change with the WLED checkout. Use the generated `ESP02.bin.gz` for a 2 MB ESP8266 OTA update. Check your device's flash size in WLED Info before choosing a build. For a different board or flash size, select its matching WLED environment and verify the pin assignment.

## Install and connect

1. Save a backup of your WLED configuration and presets. In WLED's firmware update page, upload the generated `.bin.gz` and wait for the device to restart.
2. Connect the selected receiver channel's **signal** to **GPIO14 (D5)** and connect receiver **GND** to ESP **GND**. Ensure the signal is 3.3 V compatible. Power the receiver from a suitable supply and do not connect its supply voltage to the ESP GPIO.
3. Make sure GPIO14 is free in WLED's LED and other pin settings. The usermod reserves it at startup. The pin and thresholds are compiled into `usermods/rc_pwm/rc_pwm.cpp`.

## Configure the transmitter and presets

On a FlySky FS-G7P+, open **Auxiliary Channels → CH3–10** and assign a free channel to the desired control. Connect that channel's individual PWM output to GPIO14. In **Receiver Settings → Binding Settings**, choose an output mode with PWM, such as PWM/iBUS. The receiver must be bound to the transmitter.

Create WLED presets with IDs 1 through 5. The usermod maps pulse widths as follows.

| PWM pulse width | WLED preset |
| --- | --- |
| 900 to below 1200 µs | 1 |
| 1200 to below 1400 µs | 2 |
| 1400 to below 1600 µs | 3 |
| 1600 to below 1800 µs | 4 |
| 1800 to 2100 µs | 5 |

Three successive pulses in the same range are required to change presets. A three-position switch normally reaches only presets 1, 3 and 5 if its outputs are near 1000, 1500 and 2000 µs. For all five ranges, use a control that can reach five distinct values. The VR1 knob is continuous, so mark the desired positions if needed. Turning it can briefly select intermediate presets.

If you've got the same transmitter: See the [FlySky G7P+ manual](https://www.flyskytech.com/u_file/photo/20250703/FS-G7P%2B%20User%20manual%2020250312-CN.pdf), sections 6.12, 6.21 and 6.22, for channel assignment, failsafe and output modes.

## Check operation

With the transmitter and receiver on, move the control through its range and check that the expected WLED presets appear. Then turn off the transmitter and check the receiver's failsafe behavior. The usermod selects preset 1 after 500 ms without a valid pulse. If the receiver continues sending a fixed PWM value on signal loss, the usermod treats it as valid. Configure the receiver for no output on loss where supported, and verify the behavior on your setup.

If nothing changes, check the selected channel, common ground, PWM output mode, GPIO14 availability and the preset IDs. WLED's Usermod Setup page may ask you to save once to initialize its configuration. This usermod has no settings on that page.




## Support this project

If you enjoy this project, you can [buy me a coffee](https://buymeacoffee.com/wildben).

<a href="https://buymeacoffee.com/wildben"><img src="bmc_qr.png" alt="Buy me a coffee QR code" width="150"></a>


