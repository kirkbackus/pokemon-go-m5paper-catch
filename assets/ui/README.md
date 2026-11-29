# Screen assets

`main/ui_assets.h` contains the font and icon data.
The data uses one bit for each pixel.
The firmware does not use a filesystem or a runtime font parser for these assets.

## Make example images

1. Open a terminal in the repository directory.
2. Install the optional Python packages.

   ```sh
   python -m pip install -r tools/requirements-ui.txt
   ```

3. Start the renderer tests.

   ```sh
   python tools/preview_ui.py
   ```

The program compiles the C++ renderer.
The program makes 400×600 PNG files in `.cache/firmware-ui/`.
A C++17 compiler is necessary.
Windows uses Visual Studio C++ Build Tools.

The test cases include usual states, errors, `WAIT`, setup, and large or empty counts.
The count and battery data are examples.
The default 0.8.2 firmware starts Bluetooth advertising with the shared credential set.
The setup state stays available for renderer tests.

### Replace the README figure

After a screen change, do this procedure:

1. Make new example images with the procedure above.
2. Copy the connected-state image.

   ```sh
   python -c "from shutil import copyfile; copyfile('.cache/firmware-ui/connected.png', 'docs/images/trainer-card.png')"
   ```

3. Keep the example-data caption below the figure.

## Generate the compiled assets

This procedure is necessary only after a change to a font or an icon source.

1. Install `tools/requirements-ui.txt` with the command above.
2. Start the asset generator.

   ```sh
   python tools/generate_ui_assets.py
   ```

The generator uses Pillow and CairoSVG.
SVG conversion also uses a Cairo runtime.
A renderer test with the existing header uses Pillow and the C++ compiler.
A usual firmware compilation uses the header in the source files.

The generator keeps white game-icon pixels and removes shadow pixels.
The generator makes one-bit data without dithering.
The firmware applies six colors.
The renderer positions text with glyph pixel limits.
Large count values use smaller characters.

## Button color marks

The 0.8.2 interface uses these color marks to identify the physical buttons.
The table gives dimensions and positions in pixels on the 400×600 screen.
The left and top positions start at the top left screen corner.

| Color | Button | Left | Top | Width | Height |
| --- | --- | --- | --- | --- | --- |
| Green | A | 0 | 35 | 12 | 60 |
| Blue | B | 0 | 116 | 12 | 60 |
| Yellow | C | 144 | 0 | 112 | 12 |

The yellow mark is at the top center.
The side marks identify A and B on the left edge.
The [button instructions](../../README.md#buttons) give their functions.

The catch-rate ring has a thickness of six pixels.

## Source files and licenses

### Font

[LiberationSans-Regular.ttf](LiberationSans-Regular.ttf) is from Liberation Fonts 2.1.5.
The license is [SIL OFL 1.1](liberation-LICENSE).
The [release page](https://github.com/liberationfonts/liberation-fonts/releases/tag/2.1.5) gives the source archive.

Archive: `liberation-fonts-ttf-2.1.5.tar.gz`.
SHA-256:

```text
7191c669bf38899f73a2094ed00f7b800553364f90e2637010a69c0e268f25d0
```

The source font file has no changes.
The firmware contains a bitmap subset of this font.

### Footprint icon

[footprints.svg](footprints.svg) is from [Lucide 0.468.0](https://github.com/lucide-icons/lucide/blob/0.468.0/icons/footprints.svg).
The license is in [lucide-LICENSE](lucide-LICENSE).

### Game icons

The game icons are [btn_pokeball_white_shadow.png](btn_pokeball_white_shadow.png) and [btn_pokestop_white.png](btn_pokestop_white.png).
The source is [PokeMiners](https://github.com/PokeMiners/pogo_assets/tree/db10df75d6f6f92018d9786af0aecc238fecc4ef/Images/Menu%20Icons).
The source revision is `db10df75d6f6f92018d9786af0aecc238fecc4ef`.
Pokémon / Niantic keep ownership of the game artwork.
The software license does not give rights to this artwork.

The [project source records](../../THIRD_PARTY.md) give the component revisions and license conditions.
The [test records](../../docs/build-validation.md) give the test results.
