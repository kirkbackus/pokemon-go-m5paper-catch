# Game audio assets

The firmware contains seven Pokémon GO sound effects.
The [audio guide](../../docs/audio-cues.md) gives the event meanings and sound controls.
The [manifest](manifest.json) gives source links, source filenames, SHA-256 hashes, and output measurements.

## Sources

The selection uses titles from the [Pokémon GO soundboard](https://www.101soundboards.com/boards/1063453-pokemon-go-sfx).
Three clips are copies of user downloads.
Four clips are from [PokeMiners](https://github.com/PokeMiners/pogo_assets) revision `db10df75d6f6f92018d9786af0aecc238fecc4ef`.
The source files stay in [source/](source/).

| Firmware file | Sound title | Source |
| --- | --- | --- |
| [pokemon.wav](pokemon.wav) | `Pokemon appear` | PokeMiners, `se_go_pokemon_appear.wav` |
| [stop.wav](stop.wav) | `Pokestop open` | User download, `se-go-pokestop-open` |
| [sent.wav](sent.wav) | `Click ok` | PokeMiners, `click_ok.wav` |
| [caught.wav](caught.wav) | `Ball gotcha` | PokeMiners, `se_go_ball_gotcha.wav` |
| [items.wav](items.wav) | `Pokestop item` | User download, `pokestop-item.mp3` |
| [fled.wav](fled.wav) | `Pokemon run` | User download, `pokemon-run.mp3` |
| [warning.wav](warning.wav) | `SEQ SE DECIDE4 error` | PokeMiners, `SEQ_SE_DECIDE4_error.wav` |

The Pokémon Company and Niantic keep ownership of the game sounds.
The software license does not give rights to these sound assets.

## Audio format

The firmware files use mono PCM WAV with a sample rate of 22,050 Hz and signed 16-bit samples.
The preparation program removes edge silence and sets the maximum peak level to 70 percent.
It adds a short fade and five milliseconds of silence at each end.
This process reduces clicks at playback boundaries.
The maximum permitted effect duration is 1.5 seconds before the added silence.

The files contain a 44-byte WAV header followed by PCM samples.
ESP-IDF embeds these files in flash memory.
A usual compilation does not need FFmpeg, network access for audio, or files from Downloads.

## Conversion procedure

This procedure is necessary only after a source-audio change.

1. Install FFmpeg and make the `ffmpeg` command available.
2. Put the source audio in `assets/audio/source/`.
3. Set the source filenames, source links, and source hashes in the manifest.
4. Start the preparation program.

   ```sh
   python tools/prepare_audio.py
   ```

5. Do the Python tests.

   ```sh
   python -m unittest discover -s tests -v
   ```

6. Compile the firmware with the [build and installation procedure](../../README.md#build-and-install).

The program uses the source files in this repository.
It does not download or change files in Downloads.
The output files and manifest stay in `assets/audio/`.
Different FFmpeg versions can give different output hashes.
