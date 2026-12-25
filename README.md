# QClock
A small Qt clock application with a countdown timer, made for LXQt/Qt.

### Features:

-   Main window with **Clock**, **Timer**, and **Alarms** tabs
-   **Clock** tab shows the current time and is independent from the timer
-   Optional seconds display for the clock and world clocks (Settings → Preferences... → Show seconds)
-   World clocks: add cities/time zones with a searchable picker and remove them individually; the list is saved between runs
-   Timer with hours/minutes/seconds, Start / Pause / Resume / Reset
-   Alarms: add, edit, enable/disable, and delete alarms with a label, optional days of the week, and optional sound; the list is saved between runs
-   Alarms keep working after the QClock window is closed: a background alarm daemon is started at login (via XDG autostart) and launched on demand by QClock if needed; sound and desktop notifications (`notify-send`) are handled by the daemon
-   Shows remaining time and the time the timer will go off (e.g. `05:00 · Ends at 18:23`) unless paused
-   Optional chime when the timer finishes (checkbox on the Timer tab); plays a bundled WAV through `paplay`, `pw-play`, `aplay`, or `ffplay`, falling back to the system beep
-   Optional system tray icon (off by default; enable in Settings → Preferences... → Show system tray icon), with timer-finished notifications when enabled
-   Timer keeps running when you switch tabs or minimize the window
-   Can change font/ font size / opacity
-   Can switch between 12/24h Time format

### Usage:

-   Open the **Clock** tab to see the current time. Use **Add City...** to add world clocks and **Remove** to delete one.
-   Open the **Timer** tab, set a duration and press **Start**.
-   Open the **Alarms** tab, use **Add Alarm** to create an alarm, and toggle **On** to enable or disable it.
-   Use **Settings → Preferences...** to change the clock font, opacity, time format, show/hide seconds, and enable the system tray icon.

## Compiling
For current LXQt (Qt 6):
```
qmake6 && make
./qclock
```
On systems with Qt 5:
```
qmake && make
./qclock
```

## Installing

Prebuilt packages for version 1.0.0 are available in `dist/`.

### Debian / Ubuntu

```
sudo apt install ./dist/qclock_1.0.0-1_amd64.deb
```

### Fedora

```
sudo dnf install ./dist/qclock-1.0.0-1.fc45.x86_64.rpm
```

### Arch Linux

```
sudo pacman -U ./dist/qclock-1.0.0-1-x86_64.pkg.tar.zst
```

### Distro-neutral tarball

`dist/qclock-1.0.0-linux-x86_64.tar.gz` requires the Qt 6 runtime libraries (Qt 6.8 or newer), glibc 2.34 or newer, and an X11 or Wayland desktop session.

```
tar -xzf dist/qclock-1.0.0-linux-x86_64.tar.gz
cd qclock-1.0.0
./bin/qclock                       # run directly
./install.sh                       # install for the current user in ~/.local
sudo ./install.sh /usr/local       # install system-wide
```

After installing a package, launch **QClock** from the application menu or run `qclock`. The alarm daemon (`qclock --daemon`) is registered for login autostart; QClock will also start it automatically if it is not running yet.
