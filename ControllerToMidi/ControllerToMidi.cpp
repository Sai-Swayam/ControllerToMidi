#include <vector>
#include <windows.h>
#include <Xinput.h>
#include <RtMidi.h>
#include <iostream>

#pragma comment(lib, "Xinput.lib")
#pragma comment(lib, "winmm.lib")

void sendNote(RtMidiOut& midi, unsigned char status, unsigned char note, unsigned char velocity) {
    std::vector<unsigned char> message = { status, note, velocity };
    midi.sendMessage(&message);
}

// Send pitch bend (14-bit value: 0-16383, center=8192)
void sendPitchBend(RtMidiOut& midi, int value) {
    // Clamp value
    if (value < 0) value = 0;
    if (value > 16383) value = 16383;
    unsigned char lsb = value & 0x7F;
    unsigned char msb = (value >> 7) & 0x7F;
    std::vector<unsigned char> msg = { 0xE0, lsb, msb };
    midi.sendMessage(&msg);
}

// Send modulation wheel (CC 1, value 0-127)
void sendModWheel(RtMidiOut& midi, int value) {
    if (value < 0) value = 0;
    if (value > 127) value = 127;
    std::vector<unsigned char> msg = { 0xB0, 0x01, (unsigned char)value };
    midi.sendMessage(&msg);
}

// Process a trigger (LT/RT) using hysteresis thresholds and mode
void processTrigger(RtMidiOut& midi,
                    unsigned char currVal,
                    bool& prevState,
                    unsigned char note,
                    const char* label,
                    int onThreshold,
                    int offThreshold,
                    int mode, // 0=drum, 1=pitch, 2=mod
                    bool isLeft // true=LT, false=RT
                    ) {
    bool now;
    if (!prevState) {
        now = currVal >= onThreshold;
    } else {
        now = currVal > offThreshold;
    }

    // Drum mode: send notes
    if (mode == 0) {
        if (now && !prevState) {
            sendNote(midi, 0x90, note, 100);
            std::cout << label << " ON\n";
        }
        if (!now && prevState) {
            sendNote(midi, 0x80, note, 0);
            std::cout << label << " OFF\n";
        }
    }
    // Pitch mode: LT=up, RT=down
    else if (mode == 1) {
        if (now && !prevState) {
            int bend = isLeft ? 16383 : 0; // LT=max up, RT=max down
            sendPitchBend(midi, bend);
            std::cout << (isLeft ? "Pitch Up" : "Pitch Down") << "\n";
        }
        if (!now && prevState) {
            sendPitchBend(midi, 8192); // Return to center
            std::cout << "Pitch Center\n";
        }
    }
    // Modulation mode: LT/RT send mod wheel
    else if (mode == 2) {
        if (now && !prevState) {
            int mod = isLeft ? 127 : 0; // LT=max, RT=min
            sendModWheel(midi, mod);
            std::cout << (isLeft ? "Mod Wheel Max" : "Mod Wheel Min") << "\n";
        }
        if (!now && prevState) {
            sendModWheel(midi, 64); // Return to center
            std::cout << "Mod Wheel Center\n";
        }
    }
    prevState = now;
}

int main() {
    try {
        RtMidiOut midi;

        unsigned int nPorts = midi.getPortCount();
        std::cout << "Ports found: " << nPorts << std::endl;
        if (nPorts == 0) {
            std::cout << "No MIDI output ports available.\n";
            return 1;
        }

        std::cout << "Available MIDI ports:\n";
        for (unsigned int i = 0; i < nPorts; i++) {
            std::cout << i << ": " << midi.getPortName(i) << std::endl;
        }

        /*
        int portIndex;
        std::cout << "Select port number: ";
        std::cin >> portIndex;

        if (portIndex < 0 || portIndex >= (int)nPorts) {
            std::cout << "Invalid port index.\n";
            return 1;
        }

        midi.openPort(portIndex);
        */

        midi.openPort(9);
        std::cout << "Connected to MIDI port.\n";

        XINPUT_STATE state{};
        XINPUT_STATE prevState{};

        bool ltPrev = false;
        bool rtPrev = false;
        const int triggerOnThreshold = 215;
        const int triggerOffThreshold = 215;

        int mode = 0; // 0=drum, 1=pitch, 2=mod
        const char* modeNames[] = { "Drum", "Pitch", "Modulation" };

        std::cout << "Listening for controller input...\n";
        std::cout << "Current mode: " << modeNames[mode] << std::endl;

        bool startPrev = false;

        while (true) {
            if (XInputGetState(0, &state) == ERROR_SUCCESS) {
                // Mode switching
                bool startNow = state.Gamepad.wButtons & XINPUT_GAMEPAD_START;
                if (startNow && !startPrev) {
                    mode = (mode + 1) % 3;
                    std::cout << "Mode changed to: " << modeNames[mode] << std::endl;
                }
                startPrev = startNow;

                struct ButtonMap {
                    WORD button;
                    unsigned char note;
                    const char* name;
                };

                ButtonMap buttons[] = {
                    { XINPUT_GAMEPAD_A, 36, "Kick" },
                    { XINPUT_GAMEPAD_DPAD_LEFT, 36, "Kick" },
                    { XINPUT_GAMEPAD_DPAD_RIGHT, 38, "Snare" },
                    { XINPUT_GAMEPAD_DPAD_UP, 36, "Kick" },
                    { XINPUT_GAMEPAD_DPAD_DOWN, 43, "Floor Tom" },
                    { XINPUT_GAMEPAD_B, 38, "Snare" },
                    { XINPUT_GAMEPAD_X, 42, "Hi-hat" },
                    { XINPUT_GAMEPAD_Y, 46, "Open hat" }
                };

                // Only send drum notes in drum mode
                if (mode == 0) {
                    for (auto& b : buttons) {
                        bool pressedNow = state.Gamepad.wButtons & b.button;
                        bool pressedBefore = prevState.Gamepad.wButtons & b.button;
                        if (pressedNow && !pressedBefore) {
                            sendNote(midi, 0x90, b.note, 100);
                            std::cout << b.name << " ON\n";
                        }
                        if (!pressedNow && pressedBefore) {
                            sendNote(midi, 0x80, b.note, 0);
                            std::cout << b.name << " OFF\n";
                        }
                    }
                }

                // Left Trigger
                processTrigger(midi,
                               state.Gamepad.bLeftTrigger,
                               ltPrev,
                               36,
                               "LT Kick",
                               triggerOnThreshold,
                               triggerOffThreshold,
                               mode,
                               true);

                // Right Trigger
                processTrigger(midi,
                               state.Gamepad.bRightTrigger,
                               rtPrev,
                               42,
                               "RT Hi-hat",
                               triggerOnThreshold,
                               triggerOffThreshold,
                               mode,
                               false);

                // Left analog stick X: pitch bend (always)
                int ly = state.Gamepad.sThumbLY;
                // full 14-bit mapping (0–16383), invert so up = pitch up
                int pitch = ((ly + 32768) * 16383) / 65535;
                sendPitchBend(midi, pitch);
                
                // Right analog stick Y: modulation wheel (always)
                int ry = state.Gamepad.sThumbRY;
                // -32768 to 32767 -> 0 to 127
                int mod = ((ry + 32768) * 127) / 65535;
                sendModWheel(midi, mod);

                prevState = state;
            }
            Sleep(5);
        }
    }
    catch (RtMidiError& error) {
        std::cout << "RtMidi Error: " << error.getMessage() << std::endl;
        std::cin.get();
        return 1;
    }
    return 0;
}