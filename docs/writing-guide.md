# Documentation rules

The language rules are from [ASD-STE100 Issue 9](https://asd-ste100.org/assets/files/ASD-STE100_ISSUE9.pdf), dated January 15, 2025.
The [ASD website](https://asd-ste100.org/STE_faq.html) identifies the applicable issue.
This file gives project terminology and inspection procedures.

## Inspection procedure

1. Use the standard dictionary to select general words.
2. Use each word with its specified part of speech and meaning.
3. For procedures, use a maximum of 20 words in each sentence.
4. For descriptions, use a maximum of 25 words in each sentence.
5. Give each step one instruction.
6. Put necessary conditions before the instruction.
7. Use commands for instructions.
8. Use the active voice when the agent is known.
9. Give each paragraph one subject.
10. Use a maximum of six sentences in each paragraph.
11. Do not use contractions.
12. Do not use semicolons in prose.
13. Keep noun groups to a maximum of three words, unless an identified technical term makes more words necessary.
14. Use the same term for the same item.
15. Use American English spelling.
16. Make sure that the language changes keep the technical facts correct.
17. Examine local links, heading links, and examples.
18. Compare the screenshot and color mark table with `main/paper_ui.cpp` after a screen change.
19. Identify the firmware version for each test result.

The standard dictionary gives the approved word forms and meanings.
Sentence length is one part of the language inspection.
A vocabulary inspection also examines grammar and the context of each word.

## Text with unchanged source characters

These items keep their source characters:

- Program commands and code.
- Filenames, paths, identifiers, hashes, and version numbers.
- Hardware names and software labels.
- Diagnostic messages from the source program.
- License texts and copyright notices.

These items are source text or technical data.
The project keeps the license files unchanged.
New descriptive prose uses the documentation rules.

## Technical nouns

These terms apply to this project.
Software terms use the computer-terminology category in rule 1.5.
Names, measurements, and legal terms use their applicable technical-noun categories.
Plural forms keep the same meaning.

| Preferred term | Meaning in this project |
| --- | --- |
| authentication | Protocol operation necessary for an accepted GO Plus connection |
| authentication blob | The 256-byte value in a credential set |
| battery runtime | Operation time on battery power |
| BLE | Bluetooth Low Energy |
| Bluetooth advertising | Radio announcements for device discovery |
| bond | Saved Bluetooth security data for a phone |
| bootloader | Program that starts an application image |
| callback | Function that the system calls for an event |
| catch attempt | A game request to catch a Pokémon |
| catch count | Number of caught Pokémon |
| catch cooldown | Interval during which the firmware prevents automatic catch attempts |
| catch rate | Catch count divided by the sum of catches and flees |
| companion application | The PGPemu application for phone settings and updates |
| compiled firmware | Application image from the compiler and linker |
| compilation | The process that makes executable firmware from source code |
| compiler | Program that makes executable code from source code |
| color mark | Screen area that identifies a physical button by color |
| configuration | Values that select program operation |
| core | Processor execution unit |
| credential import | Installation of a custom credential set in device NVS |
| credential loader | Program that selects the shared or saved credential set |
| credential set | Bluetooth address, device key, authentication blob, and display name |
| custom credential set | User-selected credential set in device NVS |
| default firmware | Firmware that uses the repository settings without custom changes |
| default setting | The value that applies without a user change |
| dependency | Software component necessary for a different component |
| device key | The 16-byte key in a credential set |
| diagnostic message | Program text that gives state or error data |
| diagnostic journal | Bounded sequence of numeric event records in flash memory |
| response timeout | Diagnostic interval without a game outcome after a sent button notification |
| status LED | LED that shows connection state, target messages, and physical button inputs |
| activity LED | LED that shows automatic button sends and game outcomes |
| CRC | Cyclic redundancy check for a stored block |
| JSONL | File format with one JSON object on each line |
| ring | Storage that replaces its oldest block when full |
| schema | Versioned rules for data fields |
| dithering | Pixel method that gives colors between the available colors |
| ELF file | File that contains executable code and program metadata |
| event | Signal that identifies a game or system operation |
| field | Named value in a data structure |
| firmware | Program code for the PaperColor device |
| firmware image | Binary file for device installation |
| flash memory | Nonvolatile memory that contains firmware and records |
| framebuffer | Memory that contains the screen image |
| GATT | Generic Attribute Profile, the Bluetooth data interface |
| game connection | Authenticated connection between Pokémon GO and the device |
| glyph | Pixel shape of a text character |
| hash | Calculated value to compare data |
| header file | C or C++ source declarations that a different source file includes |
| hook | Application function that a protocol event calls |
| host computer | Computer that compiles firmware or operates test programs |
| identifier | Program name or value that identifies an item |
| image codec | Software that changes image formats |
| IMU | Inertial measurement unit |
| input combination | A set of input values for a test |
| JSON | JavaScript Object Notation, the credential configuration format |
| lifetime count | Saved count for remembered phones |
| linker | Program that makes an executable image from compiled code |
| MAC | Bluetooth device address |
| metadata | Data about a program, file, or image |
| mutex | Program object that controls access to shared data |
| namespace | Named group of NVS keys |
| native test | Test program for the host computer |
| NVS | Nonvolatile storage for settings and credentials |
| OS | Operating system |
| OTA | Firmware installation through Bluetooth without a USB cable |
| packet | Group of bytes in a protocol message |
| parser | Program that reads structured data |
| partition | Address range for firmware or records in flash memory |
| pending count | Count that RAM contains before an NVS write |
| pixel | One element of a screen image |
| PMIC | Power management integrated circuit |
| private credential data | Custom credential data from the user |
| protocol | Message rules for a connection |
| provisioning mode | Companion state that accepts credentials when no set is active |
| PSRAM | Pseudo-static random-access memory for the framebuffer |
| RAM | Random-access memory |
| renderer | Program that makes the pixel image |
| repository | Project source files with version control |
| RTC | Real-time clock |
| runtime | Period during which the firmware operates |
| scheduler | Program that controls the time of button notifications |
| SDK | Software development kit |
| session count | Count since the last device restart |
| session key | Temporary key for a phone connection |
| shared credential set | The specified public credential set in `config/shared-go-plus.json` |
| snapshot | Protocol values at one point in time |
| source code | Program text before compilation |
| source revision | Identifier for one version of source code |
| SPI | Serial Peripheral Interface |
| spin count | Number of game item-received events |
| stub | Test code that replaces an external function or header |
| task | FreeRTOS unit of program execution |
| test case | Input and expected result for a test |
| test suite | Group of related test cases |
| timer | Program object that starts an operation after an interval |
| toolchain | Compiler, linker, and related programs |
| USB | Universal Serial Bus |
| watchdog | System that finds a program timing error |

Hardware names, software names, document titles, and literal labels keep the same spelling.
Examples include Paper Catch, PaperColor, Pokémon GO, PGPemu, PlatformIO, ESP-IDF, and `WAIT`.
Units, processor names, program identifiers, and license names are also technical nouns.


These nouns also have applicable technical meanings.

| Category | Terms |
| --- | --- |
| Hardware | board, button, cable, connector, screen, panel, ring, card, battery, processor, circuit, bus, driver |
| Software | program, software, directory, version, state, status, update, format, storage, service, port, command, interface |
| Program data | field, address, context, notification, packet, snapshot, icon, font, character, glyph, table, vector |
| Test records | log, backup, checksum, image, executable, byte sequence, test case, test suite |
| Measurements | bit, byte, second, minute, hour, KB, MB, MHz, percent, zero, one, three, four, six, eight |
| Legal records | license, copyright, ownership, notice, distribution, publication |
| Language records | word, sentence, paragraph, grammar, vocabulary, part of speech, word form, verb tense, participle, gerund |

| Preferred term | Meaning in this project |
| --- | --- |
| credential store | NVS records that contain a credential set |
| cooldown level | Counter that selects the next catch cooldown interval |
| phone isolation | A cooldown on one phone does not cause a cooldown on other phones |
| task priority | Scheduler value that controls task selection |
| audio cue | Short sound that identifies an event or sound command |
| confirmation cue | Sound after a sound command |
| audio queue | Pending audio cues for the speaker task |
| master volume | Speaker level that applies to all audio channels |
| playback | Speaker-driver operation that produces tone samples |
| chirp | One short tone for a game target |
| speaker | Internal PaperColor audio output component |
| tone | Audio signal with a specified frequency and duration |
| rising tones | Tone sequence with an increase in frequency |
| falling tones | Tone sequence with a decrease in frequency |
| stereo | Audio format with two output channels |
| mono | Audio format with one channel |
| PCM | Pulse-code modulation audio format |
| WAV | Audio file container for PCM samples |
| sample rate | Number of audio samples each second |
| peak level | Largest absolute audio sample value |
| decoder | Program that makes audio samples from compressed audio |
| sound effect | Recorded game sound for one action or event |
| silence | Audio interval with zero or near-zero sample values |
| fade | Gradual change in audio amplitude at a clip boundary |
| critical section | Code region with protected access to data |
| static RAM | RAM that program declarations reserve |
| pixel limits | Smallest rectangle that contains the pixels of a glyph |
| pixel comparison | Program operation that finds differences between two screen images |
| frame | One set of display pixels |
| public source file | The specified credential file for distribution in this repository |
| compilation directory | Directory that contains generated files and executable output |
| runtime field | Program data value in RAM during operation |
| generic event | Game signal without a Pokémon species identifier |
| metadata field | Named value with data about a file or image |

## Technical verbs

These verbs identify computer processes in rule 1.12.
Use an approved verb when that verb gives the same accurate instruction.
Use each technical verb only for its specified technical operation.

| Verb | Meaning in this project |
| --- | --- |
| advertise | Send Bluetooth discovery announcements |
| call | Start a software function from a different function |
| cache | Keep data for subsequent program access |
| clear | Remove program data or set its state to an initial value |
| catch | Start the Pokémon GO catch operation |
| compile | Make program code from source code |
| confirm | Accept an OTA image as the active image after the start interval |
| copy | Write the same data to a different location |
| disable | Set a software function to a state that is not active |
| download | Get data from a network source |
| enable | Set a software function to its active state |
| embed | Put fixed data in a compiled firmware image |
| enter | Put commands or data into a computer interface |
| erase | Remove flash-memory contents or NVS records |
| export | Make a file from program data |
| generate | Make data or a file from specified inputs |
| import | Read a credential file for a device write |
| initialize | Set the initial program or memory state |
| install | Write firmware or credential data to its specified location |
| load | Copy data into active program memory |
| pair | Make a Bluetooth bond with a phone |
| parse | Read a structured file or packet to identify its fields |
| pause | Stop Bluetooth advertising temporarily |
| queue | Put a notification, cue, or command in a software queue |
| refresh | Send a new image to the e-paper panel |
| reject | Do not accept incorrect data or an incorrect image |
| render | Make pixels from display data |
| flush | Write pending journal records to flash memory |
| reset | Set a count or state to its specified initial value |
| restart | Stop and start the application |
| save | Write data for subsequent operation |
| set | Give a value to a software field |
| share | Make data available to a different person or system |
| spin | Start the game operation that gets items from a PokéStop |
| upload | Send a firmware image to the device |
| validate | Examine the format of a file or packet |

These verbs use simple tenses and the applicable participles.
Gerunds apply only as identified technical nouns or as modifiers in technical nouns.
The prose term is `catch cooldown`.
The related code identifier is `backoff`.
