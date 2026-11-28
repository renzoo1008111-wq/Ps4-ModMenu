#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <orbis/libkernel.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <Common.h>
#include <GoldHEN.h>

#define EXPORT __attribute__((visibility("default")))

extern "C" {
    EXPORT const char *g_pluginName = "FC27AllOfflineMenu";
    EXPORT const char *g_pluginDesc = "FC 27 All Offline Modes Menu (CUSA57220 v01.11)";
    EXPORT const char *g_pluginAuth = "Developer";
    EXPORT uint32_t g_pluginVersion = 0x00000300;
}

bool g_running = true;
bool g_menuOpen = false;
int g_category = 0; // 0=Manager Career, 1=Player Career, 2=Kick-Off/Tournaments, 3=Skill Games
int g_selectedOption = 0;

// Toggle states
bool g_infTransferBudget = false;
bool g_infWageBudget     = false;
bool g_maxSkillPoints    = false;
bool g_maxPlayerXP       = false;
bool g_maxStamina        = false;
bool g_freezeMatchClock  = false;
bool g_freezeDrillTimer  = false;

// =========================================================================
// MEMORY OFFSETS FOR CUSA57220 v01.11
// Replace 0x00000000 with your scanned hex addresses from GoldHEN/PS4Cheater
// =========================================================================
uint64_t ADDR_TRANSFER_BUDGET = 0x00000000; // int32
uint64_t ADDR_WAGE_BUDGET     = 0x00000000; // int32
uint64_t ADDR_SKILL_POINTS    = 0x00000000; // int32
uint64_t ADDR_PLAYER_XP       = 0x00000000; // int32
uint64_t ADDR_HOME_SCORE      = 0x00000000; // int32
uint64_t ADDR_AWAY_SCORE      = 0x00000000; // int32
uint64_t ADDR_PLAYER_STAMINA  = 0x00000000; // float (100.0f)
uint64_t ADDR_MATCH_TIMER     = 0x00000000; // float
uint64_t ADDR_DRILL_SCORE     = 0x00000000; // int32
uint64_t ADDR_DRILL_TIMER     = 0x00000000; // float

void Notify(const char* fmt, ...) {
    OrbisNotificationRequest Buffer;
    memset(&Buffer, 0, sizeof(Buffer));

    va_list args;
    va_start(args, fmt);
    vsnprintf(Buffer.message, sizeof(Buffer.message), fmt, args);
    va_end(args);

    Buffer.type = NotificationRequest;
    Buffer.unk3 = 0;
    Buffer.useIconImageUri = 0;
    Buffer.targetId = -1;
    sceKernelSendNotificationRequest(0, &Buffer, sizeof(Buffer), 0);
}

template <typename T>
T ReadMemory(uint64_t address) {
    if (address == 0) return T{};
    return *reinterpret_cast<volatile T*>(address);
}

template <typename T>
void WriteMemory(uint64_t address, T value) {
    if (address == 0) return;
    *reinterpret_cast<volatile T*>(address) = value;
}

int GetOptionCount(int category) {
    switch (category) {
        case 0: return 2;
        case 1: return 2;
        case 2: return 4;
        case 3: return 2;
        default: return 2;
    }
}

void ShowCurrentOption() {
    if (g_category == 0) {
        switch (g_selectedOption) {
            case 0: Notify("[Manager 1/2] Inf Transfer Budget: %s", g_infTransferBudget ? "ON" : "OFF"); break;
            case 1: Notify("[Manager 2/2] Inf Wage Budget: %s", g_infWageBudget ? "ON" : "OFF"); break;
        }
    } else if (g_category == 1) {
        switch (g_selectedOption) {
            case 0: Notify("[Player Career 1/2] Max Skill Points: %s", g_maxSkillPoints ? "ON" : "OFF"); break;
            case 1: Notify("[Player Career 2/2] Max Player XP: %s", g_maxPlayerXP ? "ON" : "OFF"); break;
        }
    } else if (g_category == 2) {
        switch (g_selectedOption) {
            case 0: Notify("[Match/Tourney 1/4] +1 Home Goal (Press X)"); break;
            case 1: Notify("[Match/Tourney 2/4] +1 Away Goal (Press X)"); break;
            case 2: Notify("[Match/Tourney 3/4] Infinite Stamina: %s", g_maxStamina ? "ON" : "OFF"); break;
            case 3: Notify("[Match/Tourney 4/4] Freeze Match Clock: %s", g_freezeMatchClock ? "ON" : "OFF"); break;
        }
    } else if (g_category == 3) {
        switch (g_selectedOption) {
            case 0: Notify("[Skill Games 1/2] Set Max Drill Score (Press X)"); break;
            case 1: Notify("[Skill Games 2/2] Freeze Drill Timer: %s", g_freezeDrillTimer ? "ON" : "OFF"); break;
        }
    }
}

void* MenuThread(void* arg) {
    // Wait 8 seconds so FC 27 initializes UserService & Controller Handles first
    sceKernelSleep(8);

    int32_t userId = 0;
    sceUserServiceGetInitialUser(&userId);

    // Grab the game's existing controller handle (do NOT call scePadOpen)
    int32_t padHandle = scePadGetHandle(userId, 0, 0);
    if (padHandle < 0) {
        scePadInit();
        padHandle = scePadOpen(userId, 0, 0, nullptr);
    }

    OrbisPadData padData;
    uint32_t prevButtons = 0;

    Notify("FC 27 All-Modes Menu Loaded! Press L1 + Right.");

    while (g_running) {
        // Re-fetch handle if the game hadn't opened it yet at 8s
        if (padHandle < 0) {
            sceUserServiceGetInitialUser(&userId);
            padHandle = scePadGetHandle(userId, 0, 0);
            sceKernelSleep(1);
            continue;
        }

        if (scePadReadState(padHandle, &padData) == 0 && padData.connected) {
            uint32_t pressed = padData.buttons & ~prevButtons;
            prevButtons = padData.buttons;

            // Open / Close Menu: Hold L1 + Press D-Pad Right
            if ((padData.buttons & ORBIS_PAD_BUTTON_L1) && (pressed & ORBIS_PAD_BUTTON_RIGHT)) {
                g_menuOpen = !g_menuOpen;
                if (g_menuOpen) {
                    ShowCurrentOption();
                } else {
                    Notify("FC 27 Menu: CLOSED");
                }
            }

            if (g_menuOpen && !(padData.buttons & ORBIS_PAD_BUTTON_L1)) {
                int maxOptions = GetOptionCount(g_category);

                // Switch Mode Tab (Right = Next Tab, Left = Previous Tab)
                if (pressed & ORBIS_PAD_BUTTON_RIGHT) {
                    g_category = (g_category + 1) % 4;
                    g_selectedOption = 0;
                    ShowCurrentOption();
                }
                if (pressed & ORBIS_PAD_BUTTON_LEFT) {
                    g_category = (g_category + 3) % 4;
                    g_selectedOption = 0;
                    ShowCurrentOption();
                }

                // Navigate Options Up / Down
                if (pressed & ORBIS_PAD_BUTTON_DOWN) {
                    g_selectedOption = (g_selectedOption + 1) % maxOptions;
                    ShowCurrentOption();
                }
                if (pressed & ORBIS_PAD_BUTTON_UP) {
                    g_selectedOption = (g_selectedOption - 1 + maxOptions) % maxOptions;
                    ShowCurrentOption();
                }

                // Activate / Toggle Option with Cross (X)
                if (pressed & ORBIS_PAD_BUTTON_CROSS) {
                    if (g_category == 0) {
                        if (g_selectedOption == 0) {
                            g_infTransferBudget = !g_infTransferBudget;
                            if (g_infTransferBudget) WriteMemory<int32_t>(ADDR_TRANSFER_BUDGET, 999999999);
                        } else if (g_selectedOption == 1) {
                            g_infWageBudget = !g_infWageBudget;
                            if (g_infWageBudget) WriteMemory<int32_t>(ADDR_WAGE_BUDGET, 50000000);
                        }
                    } else if (g_category == 1) {
                        if (g_selectedOption == 0) {
                            g_maxSkillPoints = !g_maxSkillPoints;
                            if (g_maxSkillPoints) WriteMemory<int32_t>(ADDR_SKILL_POINTS, 999);
                        } else if (g_selectedOption == 1) {
                            g_maxPlayerXP = !g_maxPlayerXP;
                            if (g_maxPlayerXP) WriteMemory<int32_t>(ADDR_PLAYER_XP, 9999999);
                        }
                    } else if (g_category == 2) {
                        if (g_selectedOption == 0) {
                            int32_t score = ReadMemory<int32_t>(ADDR_HOME_SCORE);
                            WriteMemory<int32_t>(ADDR_HOME_SCORE, score + 1);
                            Notify("Home Score: %d", score + 1);
                        } else if (g_selectedOption == 1) {
                            int32_t score = ReadMemory<int32_t>(ADDR_AWAY_SCORE);
                            WriteMemory<int32_t>(ADDR_AWAY_SCORE, score + 1);
                            Notify("Away Score: %d", score + 1);
                        } else if (g_selectedOption == 2) {
                            g_maxStamina = !g_maxStamina;
                        } else if (g_selectedOption == 3) {
                            g_freezeMatchClock = !g_freezeMatchClock;
                        }
                    } else if (g_category == 3) {
                        if (g_selectedOption == 0) {
                            WriteMemory<int32_t>(ADDR_DRILL_SCORE, 999999);
                            Notify("Max Drill Score Applied!");
                        } else if (g_selectedOption == 1) {
                            g_freezeDrillTimer = !g_freezeDrillTimer;
                        }
                    }
                    ShowCurrentOption();
                }
            }

            // Continuous freeze loops (only runs if address != 0)
            if (g_maxStamina && ADDR_PLAYER_STAMINA != 0) WriteMemory<float>(ADDR_PLAYER_STAMINA, 100.0f);
            if (g_freezeMatchClock && ADDR_MATCH_TIMER != 0) WriteMemory<float>(ADDR_MATCH_TIMER, 0.0f);
            if (g_freezeDrillTimer && ADDR_DRILL_TIMER != 0) WriteMemory<float>(ADDR_DRILL_TIMER, 60.0f);
        }

        sceKernelUsleep(16000); // ~60Hz poll
    }

    return nullptr;
}

extern "C" {
    EXPORT int module_start(size_t argc, const void *args) {
        OrbisPthread thread;
        scePthreadCreate(&thread, nullptr, MenuThread, nullptr, "FC27_ModMenuThread");
        return 0;
    }

    EXPORT int module_stop(size_t argc, const void *args) {
        g_running = false;
        return 0;
    }
}
