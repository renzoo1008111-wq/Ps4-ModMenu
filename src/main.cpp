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
    EXPORT const char *g_pluginName = "MyModMenu";
    EXPORT const char *g_pluginDesc = "Starter PS4 PRX Mod Menu";
    EXPORT const char *g_pluginAuth = "Developer";
    EXPORT uint32_t g_pluginVersion = 0x00000100;
}

bool g_running = true;
bool g_menuOpen = false;
int g_selectedOption = 0;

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

void* MenuThread(void* arg) {
    scePadInit();
    int32_t userId = 0;
    sceUserServiceGetInitialUser(&userId);
    int32_t padHandle = scePadOpen(userId, 0, 0, nullptr);

    OrbisPadData padData;
    uint32_t prevButtons = 0;

    Notify("MyModMenu Loaded! Press L1 + D-Pad Right to open.");

    while (g_running) {
        if (scePadReadState(padHandle, &padData) == 0 && padData.connected) {
            uint32_t pressed = padData.buttons & ~prevButtons;
            prevButtons = padData.buttons;

            if ((padData.buttons & ORBIS_PAD_BUTTON_L1) && (pressed & ORBIS_PAD_BUTTON_RIGHT)) {
                g_menuOpen = !g_menuOpen;
                Notify(g_menuOpen ? "Menu: OPENED" : "Menu: CLOSED");
            }

            if (g_menuOpen) {
                if (pressed & ORBIS_PAD_BUTTON_DOWN) {
                    g_selectedOption = (g_selectedOption + 1) % 2;
                    Notify(g_selectedOption == 0 ? "> Option 1: Infinite Health" : "> Option 2: Max Ammo");
                }
                if (pressed & ORBIS_PAD_BUTTON_CROSS) {
                    if (g_selectedOption == 0) {
                        Notify("Toggled: Infinite Health");
                    } else if (g_selectedOption == 1) {
                        Notify("Toggled: Max Ammo");
                    }
                }
            }
        }
        sceKernelUsleep(16000);
    }
    return nullptr;
}

extern "C" {
    int module_start(size_t argc, const void* args) {
        OrbisPthread thread;
        scePthreadCreate(&thread, nullptr, MenuThread, nullptr, "ModMenuThread");
        return 0;
    }

    int module_stop(size_t argc, const void* args) {
        g_running = false;
        return 0;
    }
}
