# ControllerToMidi Project

## Project Description

**ControllerToMidi** is a Windows-based application that converts Xbox 360 game controller (XInput) input into MIDI (Musical Instrument Digital Interface) messages. This allows users to use a standard game controller as a drum pad or musical input device by mapping controller buttons and triggers to MIDI notes.

### Key Features

- **XInput Support**: Reads input from Xbox 360 controllers connected to Windows
- **MIDI Output**: Sends MIDI note-on and note-off messages to configurable MIDI output ports
- **Hysteresis-Based Trigger Handling**: Uses adjustable thresholds for analog trigger activation and deactivation
- **Button Mapping**: Maps controller buttons and triggers to customizable MIDI drum kit sounds
- **Real-time Processing**: Continuously polls controller input and sends MIDI messages with ~5ms polling interval

### Technical Stack

- **Language**: C++17
- **Libraries**: 
  - XInput (Windows input handling)
  - RtMidi (MIDI output)
  - Windows API
- **Platform**: Windows

---

## MIDI Note Options

MIDI notes are represented by numeric values (0-127). Below is a comprehensive list of commonly used drum kit and percussion sounds that can be passed as the note parameter in the functions.

### GM (General MIDI) Drum Kit Notes

#### Kick Drums
| MIDI Note | Name | Description |
|-----------|------|-------------|
| 35 | Acoustic Bass Drum | Acoustic kick drum sound |
| 36 | Bass Drum 1 | Electronic/synthetic kick drum |
| 37 | Side Stick | Stick click sound |

#### Snare & Rim Sounds
| MIDI Note | Name | Description |
|-----------|------|-------------|
| 38 | Acoustic Snare | Traditional snare drum |
| 40 | Electric Snare | Electronic snare sound |
| 37 | Side Stick | Sharp click/stick sound |
| 39 | Hand Clap | Clap sound |

#### Hi-Hat & Closed Cymbals
| MIDI Note | Name | Description |
|-----------|------|-------------|
| 42 | Closed Hi-Hat | Tight, closed cymbal sound |
| 44 | Pedal Hi-Hat | Hi-hat with foot pedal control |

#### Open Cymbals
| MIDI Note | Name | Description |
|-----------|------|-------------|
| 46 | Open Hi-Hat | Open, sustaining cymbal sound |
| 49 | Crash Cymbal 1 | Heavy crash sound |
| 57 | Crash Cymbal 2 | Alternate crash sound |

#### Toms
| MIDI Note | Name | Description |
|-----------|------|-------------|
| 47 | High Tom (hi tom) | High pitched tom |
| 45 | Low Tom | Low pitched tom |
| 43 | High Floor Tom | High floor tom sound |
| 41 | Low Floor Tom | Low floor tom sound |
| 48 | High Mid Tom | High mid-range tom |
| 50 | High Tom (alternative) | Alternate high tom |

#### Percussion & Effects
| MIDI Note | Name | Description |
|-----------|------|-------------|
| 51 | Ride Cymbal | Bright cymbal sound |
| 52 | Chinese Cymbal | Distinctive Chinese cymbal |
| 53 | Ride Bell | Bell sound on ride cymbal |
| 55 | Splash Cymbal | Short splash cymbal |
| 59 | Ride Cymbal 2 | Alternate ride cymbal |
| 60 | Chinese Cymbal (alt) | Alternate Chinese cymbal |
| 61 | Pad 1 | Ambient pad sound |
| 63 | High Bongo | High bongo drum |
| 64 | Low Bongo | Low bongo drum |
| 65 | Mute High Conga | Muted high conga |
| 66 | Open High Conga | Open high conga |
| 67 | Low Conga | Low conga drum |

#### Current Project Mappings

The project currently uses the following controller-to-MIDI mappings:

| Controller Input | MIDI Note | Sound Name | Current Use |
|------------------|-----------|-----------|------------|
| A Button | 36 | Bass Drum 1 | Kick drum |
| D-Pad Left | 36 | Bass Drum 1 | Kick drum |
| D-Pad Right | 38 | Acoustic Snare | Snare |
| B Button | 38 | Acoustic Snare | Snare |
| X Button | 42 | Closed Hi-Hat | Hi-hat |
| Y Button | 46 | Open Hi-Hat | Open hat |
| LT (Left Trigger) | 46 | Open Hi-Hat | Open hat |
| RT (Right Trigger) | 42 | Closed Hi-Hat | Hi-hat |

---

## Function Signatures

### `sendNote()`

Sends a MIDI message to output a note.

```cpp
void sendNote(RtMidiOut& midi, unsigned char status, unsigned char note, unsigned char velocity)
```

**Parameters:**
- `midi`: Reference to the MIDI output object
- `status`: MIDI status byte (0x90 = note-on, 0x80 = note-off)
- `note`: MIDI note number (0-127)
- `velocity`: Note velocity/volume (0-127, where 127 is maximum)

### `processTrigger()`

Processes analog trigger input with hysteresis thresholds and sends appropriate MIDI messages.

```cpp
void processTrigger(RtMidiOut& midi,
                    unsigned char currVal,
                    bool& prevState,
                    unsigned char note,
                    const char* label,
                    int onThreshold,
                    int offThreshold)
```

**Parameters:**
- `midi`: Reference to the MIDI output object
- `currVal`: Current trigger analog value (0-255)
- `prevState`: Reference to boolean storing previous trigger state (ON/OFF)
- `note`: MIDI note to send when trigger activates
- `label`: Display label for console output
- `onThreshold`: Trigger value at or above which the trigger becomes ON
- `offThreshold`: Trigger value at or below which the trigger becomes OFF (while ON)

**Hysteresis Behavior:**
- **When OFF**: Trigger becomes ON only when `currVal >= onThreshold`
- **When ON**: Trigger remains ON as long as `currVal > offThreshold`

---

## Configuration

### Trigger Hysteresis Thresholds

Current settings (in main loop):
```cpp
const int triggerOnThreshold = 255;   // Full press needed to activate
const int triggerOffThreshold = 230;  // Release to ~90% to deactivate
```

These values can be adjusted to change trigger sensitivity.

---

## Future Enhancements

This section will be updated as the project evolves. Potential enhancements may include:
- Configuration file for dynamic button/trigger mapping
- Additional analog stick support
- Velocity sensitivity based on trigger pressure
- Custom MIDI channel selection
- Support for multiple controllers
