# Native tests

The test programs use the protocol and application source code.
A board is not necessary.
The [test records](../../../../docs/build-validation.md) give the results for each version.

## Test procedure

1. Open a terminal in the Paper Catch repository directory.
2. Start the test program.

   ```sh
   python tools/test_native.py
   ```

The [test program](../../../../tools/test_native.py) compiles 21 native test suites.
The 15 protocol suites use the PGPemu test data.
The six application suites examine refresh timing, Xtensa crash data, credential selection, diagnostic storage, LED feedback, and audio cues.

The compiler is Clang or GCC.
The C programs use GNU C17.
The C++ programs use C++17.
Windows also uses Visual Studio C++ Build Tools for the native linker.

The program puts executables and the public credential header in `.cache/native-tests/`.
A private credential export is not necessary.
The credential test uses the loader and storage code with an in-memory NVS.

## Test data

A test includes the firmware `.c` file.
The `stubs/` directory contains ESP-IDF test headers.
The file `stubs/nvs_mem.h` contains the in-memory NVS functions.
Each test supplies functions for external operations, such as timers and GATT transmissions.

`test_pgp_control_protocol.c` uses the [Control Service vectors](../../../../protocol/control_vectors.txt).
`test_autobutton.c` uses the packet parser and button scheduler together.
Its cases include cooldown intervals, queued presses, enabled spins, and phone isolation.
The cases also examine diagnostic reasons for skipped, queued, canceled, and sent responses.

The packets in `fixtures/led_patterns.h` are example data.
The packets are not records of device traffic.
These results apply to the example packets.
A device test with the game stays necessary.

The [README](../../../../README.md#development-and-validation) gives the Python and renderer test procedures.
