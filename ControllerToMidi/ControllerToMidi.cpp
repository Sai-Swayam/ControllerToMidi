#include <vector>
#include <windows.h>
#include <Xinput.h>
#include <RtMidi.h>
#include <iostream>
#include <conio.h>
#include <map>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>

#pragma comment(lib, "Xinput.lib")
#pragma comment(lib, "winmm.lib")

static const unsigned int BUTTON_CODE_LT = 0x10000u;
static const unsigned int BUTTON_CODE_RT = 0x20000u;

static std::string buttonNameFromCode(unsigned int code) {
    if (code == XINPUT_GAMEPAD_A) return "A";
    if (code == XINPUT_GAMEPAD_B) return "B";
    if (code == XINPUT_GAMEPAD_X) return "X";
    if (code == XINPUT_GAMEPAD_Y) return "Y";
    if (code == XINPUT_GAMEPAD_DPAD_UP) return "DPAD_UP";
    if (code == XINPUT_GAMEPAD_DPAD_DOWN) return "DPAD_DOWN";
    if (code == XINPUT_GAMEPAD_DPAD_LEFT) return "DPAD_LEFT";
    if (code == XINPUT_GAMEPAD_DPAD_RIGHT) return "DPAD_RIGHT";
    if (code == XINPUT_GAMEPAD_START) return "START";
    if (code == XINPUT_GAMEPAD_BACK) return "BACK";
    if (code == XINPUT_GAMEPAD_LEFT_SHOULDER) return "LB";
    if (code == XINPUT_GAMEPAD_RIGHT_SHOULDER) return "RB";
    if (code == BUTTON_CODE_LT) return "LT";
    if (code == BUTTON_CODE_RT) return "RT";
    // fallback: return numeric string
    return std::to_string((unsigned int)code);
}

static unsigned int buttonCodeFromName(const std::string &nameIn) {
    std::string name = nameIn;
    // trim
    while (!name.empty() && isspace((unsigned char)name.front())) name.erase(name.begin());
    while (!name.empty() && isspace((unsigned char)name.back())) name.pop_back();
    // uppercase
    std::transform(name.begin(), name.end(), name.begin(), ::toupper);
    if (name == "A") return XINPUT_GAMEPAD_A;
    if (name == "B") return XINPUT_GAMEPAD_B;
    if (name == "X") return XINPUT_GAMEPAD_X;
    if (name == "Y") return XINPUT_GAMEPAD_Y;
    if (name == "DPAD_UP") return XINPUT_GAMEPAD_DPAD_UP;
    if (name == "DPAD_DOWN") return XINPUT_GAMEPAD_DPAD_DOWN;
    if (name == "DPAD_LEFT") return XINPUT_GAMEPAD_DPAD_LEFT;
    if (name == "DPAD_RIGHT") return XINPUT_GAMEPAD_DPAD_RIGHT;
    if (name == "START") return XINPUT_GAMEPAD_START;
    if (name == "BACK") return XINPUT_GAMEPAD_BACK;
    if (name == "LB") return XINPUT_GAMEPAD_LEFT_SHOULDER;
    if (name == "RB") return XINPUT_GAMEPAD_RIGHT_SHOULDER;
    if (name == "LT") return BUTTON_CODE_LT;
    if (name == "RT") return BUTTON_CODE_RT;
    // If numeric string, allow numeric codes
    try {
        unsigned long v = std::stoul(name);
        return (WORD)v;
    } catch (...) {
    }
    return 0;
}

static bool saveProfile(const std::map<unsigned int, std::pair<unsigned char, std::string>> &buttonMap, const std::string &filename, int triggerOn, int triggerOff) {
    // ensure profiles directory
    CreateDirectoryA("profiles", NULL);
    std::string fname = filename;
    if (fname.size() < 5 || fname.substr(fname.size()-5) != ".json") fname += ".json";
    std::string path = std::string("profiles\\") + fname;
    std::ofstream ofs(path);
    if (!ofs) return false;
    ofs << "{\n  \"mappings\": [\n";
    bool first = true;
    for (auto &p : buttonMap) {
        if (!first) ofs << ",\n";
        first = false;
        std::string bname = buttonNameFromCode(p.first);
        int note = (int)p.second.first;
        std::string label = p.second.second;
        // simple JSON escaping for label
        for (auto &ch : label) if (ch == '"') ch = '\'';
        ofs << "    { \"button\": \"" << bname << "\", \"note\": " << note << ", \"label\": \"" << label << "\" }";
    }
    ofs << "\n  ],\n  \"triggerOn\": " << triggerOn << ",\n  \"triggerOff\": " << triggerOff << "\n}\n";
    ofs.close();
    return true;
}

static bool loadProfile(std::map<unsigned int, std::pair<unsigned char, std::string>> &buttonMap, const std::string &filename, int &outTriggerOn, int &outTriggerOff) {
    std::string fname = filename;
    if (fname.size() < 5 || fname.substr(fname.size()-5) != ".json") fname += ".json";
    std::string path = std::string("profiles\\") + fname;
    std::ifstream ifs(path);
    if (!ifs) return false;
    std::stringstream ss;
    ss << ifs.rdbuf();
    std::string content = ss.str();
    size_t pos = 0;
    std::map<unsigned int, std::pair<unsigned char, std::string>> newMap;
    while (true) {
        size_t bpos = content.find("\"button\"", pos);
        if (bpos == std::string::npos) break;
        size_t colon = content.find(':', bpos);
        if (colon == std::string::npos) break;
        size_t q1 = content.find('"', colon);
        if (q1 == std::string::npos) break;
        size_t q2 = content.find('"', q1+1);
        if (q2 == std::string::npos) break;
        std::string bname = content.substr(q1+1, q2-q1-1);

        // find note
        size_t npos = content.find("\"note\"", q2);
        if (npos == std::string::npos) break;
        size_t ncolon = content.find(':', npos);
        if (ncolon == std::string::npos) break;
        size_t nstart = content.find_first_not_of(" \t\n", ncolon+1);
        if (nstart == std::string::npos) break;
        size_t nend = nstart;
        while (nend < content.size() && (isdigit((unsigned char)content[nend]) )) nend++;
        std::string notestr = content.substr(nstart, nend-nstart);
        int note = 0;
        try { note = std::stoi(notestr); } catch(...) { note = 0; }

        // find label
        size_t lpos = content.find("\"label\"", nend);
        std::string label = "";
        if (lpos != std::string::npos) {
            size_t lcolon = content.find(':', lpos);
            if (lcolon != std::string::npos) {
                size_t lq1 = content.find('"', lcolon);
                if (lq1 != std::string::npos) {
                    size_t lq2 = content.find('"', lq1+1);
                    if (lq2 != std::string::npos) label = content.substr(lq1+1, lq2-lq1-1);
                }
            }
        }

        unsigned int bcode = buttonCodeFromName(bname);
        if (bcode == 0) {
            // try numeric
            try { bcode = (unsigned int)std::stoul(bname); } catch(...) { bcode = 0; }
        }
        if (bcode != 0) {
            newMap[bcode] = { (unsigned char)note, label.empty() ? std::to_string(note) : label };
        }
        pos = nend;
    }
    // try to find triggerOn/Off
    size_t ton = content.find("\"triggerOn\"");
    if (ton != std::string::npos) {
        size_t colon = content.find(':', ton);
        if (colon != std::string::npos) {
            size_t s = content.find_first_not_of(" \t\n", colon+1);
            size_t e = s;
            while (e < content.size() && (isdigit((unsigned char)content[e]) || content[e]=='-')) e++;
            try { outTriggerOn = std::stoi(content.substr(s, e-s)); } catch(...) {}
        }
    }
    size_t toff = content.find("\"triggerOff\"");
    if (toff != std::string::npos) {
        size_t colon = content.find(':', toff);
        if (colon != std::string::npos) {
            size_t s = content.find_first_not_of(" \t\n", colon+1);
            size_t e = s;
            while (e < content.size() && (isdigit((unsigned char)content[e]) || content[e]=='-')) e++;
            try { outTriggerOff = std::stoi(content.substr(s, e-s)); } catch(...) {}
        }
    }
    if (newMap.empty()) return false;
    buttonMap = std::move(newMap);
    return true;
}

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

        int portIndex;
        std::cout << "Select port number: ";
        std::cin >> portIndex;

        if (portIndex < 0 || portIndex >= (int)nPorts) {
            std::cout << "Invalid port index.\n";
            return 1;
        }

        midi.openPort(portIndex);
        std::cout << "Connected to MIDI port.\n";

        XINPUT_STATE state{};
        XINPUT_STATE prevState{};

        bool ltPrev = false;
        bool rtPrev = false;
        int triggerOnThreshold = 215;
        int triggerOffThreshold = 215;

        int mode = 0; // 0=drum, 1=pitch, 2=mod
        const char* modeNames[] = { "Drum", "Pitch", "Modulation" };

        std::cout << "Listening for controller input...\n";
        std::cout << "Current mode: " << modeNames[mode] << std::endl;

        bool startPrev = false;

        // Dynamic button -> (note, name) mapping so user can remap at runtime
        std::map<unsigned int, std::pair<unsigned char, std::string>> buttonMap;
        // Initialize with defaults similar to previous hard-coded mapping
        buttonMap[XINPUT_GAMEPAD_A] = { 36, "Kick" };
        buttonMap[XINPUT_GAMEPAD_DPAD_LEFT] = { 36, "Kick" };
        buttonMap[XINPUT_GAMEPAD_DPAD_RIGHT] = { 38, "Snare" };
        buttonMap[XINPUT_GAMEPAD_DPAD_UP] = { 36, "Kick" };
        buttonMap[XINPUT_GAMEPAD_DPAD_DOWN] = { 43, "Floor Tom" };
        buttonMap[XINPUT_GAMEPAD_B] = { 38, "Snare" };
        buttonMap[XINPUT_GAMEPAD_X] = { 42, "Hi-hat" };
        buttonMap[XINPUT_GAMEPAD_Y] = { 46, "Open hat" };

        auto openInteractiveMenu = [&](void) {
            // Clear any pending console input
            while (_kbhit()) _getch();
            std::string cmd;
            while (true) {
                std::cout << "\n--- Interactive Mapping Menu ---\n";
                std::cout << "L - List mappings\n";
                std::cout << "M - Map button to MIDI note\n";
                std::cout << "R - Remove mapping\n";
                std::cout << "S - Save profile\n";
                std::cout << "O - Load profile\n";
                std::cout << "T - Set trigger thresholds\n";
                std::cout << ": (colon) or E - Exit menu\n";
                std::cout << "Enter choice: ";
                std::getline(std::cin, cmd);
                if (cmd.empty()) continue;
                char c = toupper(cmd[0]);
                if (c == 'L') {
                    std::cout << "Current mappings:\n";
                    for (auto &p : buttonMap) {
                        std::string bname = buttonNameFromCode(p.first);
                        std::cout << bname << " -> " << (int)p.second.first << " (" << p.second.second << ")\n";
                    }
                }
                else if (c == 'M') {
                    std::cout << "Available button names: A B X Y DPAD_UP DPAD_DOWN DPAD_LEFT DPAD_RIGHT START BACK LB RB\n";
                    std::cout << "Enter button name: ";
                    std::string bname;
                    std::getline(std::cin, bname);
                    if (bname.empty()) continue;
                    unsigned int bcode = buttonCodeFromName(bname);
                    if (bcode == 0) {
                        std::cout << "Unknown button name.\n";
                        continue;
                    }
                    std::cout << "Enter MIDI note number (0-127): ";
                    std::string noteStr;
                    std::getline(std::cin, noteStr);
                    int note = atoi(noteStr.c_str());
                    if (note < 0 || note > 127) {
                        std::cout << "Invalid note.\n";
                        continue;
                    }
                    std::cout << "Enter label (single word): ";
                    std::string label;
                    std::getline(std::cin, label);
                    if (label.empty()) label = "Mapped";
                    buttonMap[bcode] = { (unsigned char)note, label };
                    std::cout << "Mapped " << bname << " -> " << note << " (" << label << ")\n";
                }
                else if (c == 'R') {
                    std::cout << "Enter button name to remove mapping: ";
                    std::string bname;
                    std::getline(std::cin, bname);
                    if (bname.empty()) continue;
                    WORD bcode = buttonCodeFromName(bname);
                    if (bcode == 0) {
                        std::cout << "Unknown button name.\n";
                        continue;
                    }
                    auto it = buttonMap.find(bcode);
                    if (it != buttonMap.end()) {
                        buttonMap.erase(it);
                        std::string bdisp = buttonNameFromCode(bcode);
                        std::cout << "Mapping removed for " << bdisp << ".\n";
                    } else {
                        std::cout << "No mapping for that button.\n";
                    }
                }
                else if (c == 'S') {
                    std::cout << "Enter profile name to save (no path): ";
                    std::string pname;
                    std::getline(std::cin, pname);
                    if (pname.empty()) continue;
                    bool ok = saveProfile(buttonMap, pname, triggerOnThreshold, triggerOffThreshold);
                    if (ok) std::cout << "Profile saved to profiles\\" << (pname.size() >= 5 && pname.substr(pname.size()-5) == ".json" ? pname : pname + ".json") << "\n";
                    else std::cout << "Failed to save profile.\n";
                }
                else if (c == 'O') {
                    std::cout << "Enter profile name to load (no path): ";
                    std::string pname;
                    std::getline(std::cin, pname);
                    if (pname.empty()) continue;
                    int newOn = triggerOnThreshold;
                    int newOff = triggerOffThreshold;
                    bool ok = loadProfile(buttonMap, pname, newOn, newOff);
                    if (ok) {
                        triggerOnThreshold = newOn;
                        triggerOffThreshold = newOff;
                        std::cout << "Profile loaded. Current mappings:\n";
                        for (auto &p : buttonMap) {
                            std::string bname = buttonNameFromCode(p.first);
                            std::cout << bname << " -> " << (int)p.second.first << " (" << p.second.second << ")\n";
                        }
                        std::cout << "Trigger thresholds: on=" << triggerOnThreshold << " off=" << triggerOffThreshold << "\n";
                    } else {
                        std::cout << "Failed to load profile. Make sure profiles\\<name>.json exists and is valid.\n";
                    }
                }
                else if (c == 'T') {
                    std::cout << "Current trigger thresholds: on=" << triggerOnThreshold << " off=" << triggerOffThreshold << "\n";
                    std::cout << "Enter new ON threshold (0-255): ";
                    std::string onStr;
                    std::getline(std::cin, onStr);
                    int onVal = atoi(onStr.c_str());
                    if (onVal >= 0 && onVal <= 255) triggerOnThreshold = onVal;
                    std::cout << "Enter new OFF threshold (0-255): ";
                    std::string offStr;
                    std::getline(std::cin, offStr);
                    int offVal = atoi(offStr.c_str());
                    if (offVal >= 0 && offVal <= 255) triggerOffThreshold = offVal;
                    std::cout << "Updated thresholds: on=" << triggerOnThreshold << " off=" << triggerOffThreshold << "\n";
                }
                else if (c == ':' || c == 'E') {
                    std::cout << "Exiting interactive menu.\n";
                    break;
                }
            }
            // ensure we don't leave leftover input
            while (_kbhit()) _getch();
        };

        while (true) {
            if (XInputGetState(0, &state) == ERROR_SUCCESS) {
                // Mode switching
                bool startNow = state.Gamepad.wButtons & XINPUT_GAMEPAD_START;
                if (startNow && !startPrev) {
                    mode = (mode + 1) % 3;
                    std::cout << "Mode changed to: " << modeNames[mode] << std::endl;
                }
                startPrev = startNow;

                // Only send drum notes in drum mode using dynamic mapping
                if (mode == 0) {
                    for (auto &p : buttonMap) {
                        unsigned int bcode = p.first;
                        unsigned char note = p.second.first;
                        const std::string &name = p.second.second;
                        if (bcode == BUTTON_CODE_LT) {
                            // treat LT as trigger button using thresholds
                            bool now = state.Gamepad.bLeftTrigger >= triggerOnThreshold ? true : false;
                            bool before = ltPrev;
                            if (now && !before) {
                                sendNote(midi, 0x90, note, 100);
                                std::cout << name << " ON\n";
                            }
                            if (!now && before) {
                                sendNote(midi, 0x80, note, 0);
                                std::cout << name << " OFF\n";
                            }
                            ltPrev = now;
                        } else if (bcode == BUTTON_CODE_RT) {
                            bool now = state.Gamepad.bRightTrigger >= triggerOnThreshold ? true : false;
                            bool before = rtPrev;
                            if (now && !before) {
                                sendNote(midi, 0x90, note, 100);
                                std::cout << name << " ON\n";
                            }
                            if (!now && before) {
                                sendNote(midi, 0x80, note, 0);
                                std::cout << name << " OFF\n";
                            }
                            rtPrev = now;
                        } else {
                            // regular digital button
                            bool pressedNow = (state.Gamepad.wButtons & (WORD)bcode) != 0;
                            bool pressedBefore = (prevState.Gamepad.wButtons & (WORD)bcode) != 0;
                            if (pressedNow && !pressedBefore) {
                                sendNote(midi, 0x90, note, 100);
                                std::cout << name << " ON\n";
                            }
                            if (!pressedNow && pressedBefore) {
                                sendNote(midi, 0x80, note, 0);
                                std::cout << name << " OFF\n";
                            }
                        }
                    }
                }

                // Left/Right triggers: only use pitch/mod behavior when not in drum mode
                if (mode != 0) {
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
                }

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
                // Check for ':' key to open interactive menu (non-blocking)
                if (_kbhit()) {
                    int ch = _getch();
                    if (ch == ':') {
                        openInteractiveMenu();
                        std::cout << "Resuming controller input...\n";
                        std::cout << "Current mode: " << modeNames[mode] << std::endl;
                    }
                }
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