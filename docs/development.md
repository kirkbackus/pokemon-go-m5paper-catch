# Development and validation

The [quick start](../README.md#build-and-install) gives source, dependency, compilation, and USB installation commands.
Enter the commands below in the repository directory.

## Compilation

The PaperColor C151 has 16 MB flash memory and 8 MB PSRAM.
The first compilation downloads the specified M5Stack libraries and the ESP-IDF 5.4.0 toolchain.
The firmware image is `.pio/build/papercolor/firmware.bin`.
The [architecture guide](architecture.md#compilation-and-tests) gives toolchain details and the procedure for compilation without PlatformIO.

### SDK configuration changes

ESP-IDF keeps existing values in the generated `sdkconfig.papercolor` file.
Changes to `sdkconfig.defaults` do not replace those values.
Before compiling updated power settings in an existing checkout, move `sdkconfig.papercolor` outside the project directory.
Keep that file if it contains custom configuration.
The next compilation generates a new configuration from `sdkconfig.defaults`.
For a compilation without PlatformIO, the generated file is `sdkconfig`.

The power settings enable Bluetooth modem sleep and CPU frequency scaling.
The CPU maximum is 160 MHz, and the application sets an 80 MHz minimum.
Automatic Light-sleep stays disabled to preserve peripheral operation.

## Automated tests

Install the Python packages from `tools/requirements.txt` before these tests.

1. Do the Python tests.

   ```sh
   python -m unittest discover -s tests -v
   ```

2. Do the native tests.

   ```sh
   python tools/test_native.py
   ```

Native tests use Clang or GCC with a native linker.
Windows also uses Visual Studio C++ Build Tools.
Tests cover protocol code, storage, connections, button timing, catch cooldowns, credential selection, and screen intervals.
The [native test guide](../components/pgpemu/src/pc/README.md) describes suites and test data.

## Screen tests

1. Install the optional Python packages.

   ```sh
   python -m pip install -r tools/requirements-ui.txt
   ```

2. Do the renderer tests.

   ```sh
   python tools/preview_ui.py
   ```

The images are in `.cache/firmware-ui/`.
The [screen asset instructions](../assets/ui/README.md) identify sources and describe asset generation and README image updates.
The [audio asset instructions](../assets/audio/README.md) describe sound preparation.

Automated tests do not replace tests during game operation.
The [test records](build-validation.md) give results for each version.
The [hardware checklist](hardware-validation.md) gives remaining device tests.

## USB logs and problem reports

Connect the device with a USB data cable.
Replace `COM7` with its USB port.

```sh
python -m platformio device monitor --port COM7 --baud 115200
```

For problem reports, give the board model, firmware version, phone OS, and steps to reproduce the problem.
Remove custom credentials from logs before you share them.
The [diagnostic guide](diagnostics.md) describes journal export and event inspection.

## Contributions

In a pull request, describe the change and related test results.
For a screen change, include new example images.
Use the [documentation rules](writing-guide.md) for descriptive prose.
