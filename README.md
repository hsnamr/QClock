# A simple clock widget in Qt
A small clock application with a countdown timer, made for LXQt/Qt.

### Features:

-   Main window with **Clock** and **Timer** tabs
-   **Clock** tab shows the current time and is independent from the timer
-   Optional seconds display for the clock and world clocks (Settings → Preferences... → Show seconds)
-   World clocks: add cities/time zones with a searchable picker and remove them individually; the list is saved between runs
-   Timer with hours/minutes/seconds, Start / Pause / Resume / Reset
-   Shows remaining time and the time the timer will go off (e.g. `05:00 · Ends at 18:23`) unless paused
-   Optional chime when the timer finishes (checkbox on the Timer tab); plays a bundled WAV through `paplay`, `pw-play`, `aplay`, or `ffplay`, falling back to the system beep
-   Tray notification when the timer finishes
-   Timer keeps running when you switch tabs or minimize the window
-   Can change color/ font/ font size / opacity
-   Can switch between 12/24h Time format

### Usage:

-   Open the **Clock** tab to see the current time. Use **Add City...** to add world clocks and **Remove** to delete one.
-   Open the **Timer** tab, set a duration and press **Start**.
-   Use **Settings → Preferences...** to change the clock font, color, opacity, time format, and show/hide seconds.

## Compiling
For current LXQt (Qt 6):
```
qmake6 && make
./clock
```
On systems with Qt 5:
```
qmake && make
./clock
```

## Installing the package
A prebuilt Debian package for amd64 is available in `dist/`:
```
sudo apt install ./dist/qclock_1.0.0-1_amd64.deb
```
Then launch **Clock** from the application menu or run `qclock`.
