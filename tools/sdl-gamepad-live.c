#include <SDL3/SDL.h>
#include <stdio.h>

#define PG9037_VENDOR 0x1949
#define PG9037_PRODUCT 0x0402

typedef struct {
    SDL_GamepadAxis value;
    const char *name;
} AxisInfo;

typedef struct {
    SDL_GamepadButton value;
    const char *name;
} ButtonInfo;

static const char mapping[] =
    "0300aac149190000020400001b010000,PG-9037,"
    "a:b0,b:b1,back:b10,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,dpup:h0.1,"
    "leftshoulder:b6,leftstick:b13,lefttrigger:a5,leftx:a0,lefty:a1,"
    "rightshoulder:b7,rightstick:b14,righttrigger:a4,rightx:a2,righty:a3,"
    "start:b11,x:b3,y:b4,platform:macOS,";

static const AxisInfo axes[] = {
    { SDL_GAMEPAD_AXIS_LEFTX, "LEFTX" },
    { SDL_GAMEPAD_AXIS_LEFTY, "LEFTY" },
    { SDL_GAMEPAD_AXIS_RIGHTX, "RIGHTX" },
    { SDL_GAMEPAD_AXIS_RIGHTY, "RIGHTY" },
    { SDL_GAMEPAD_AXIS_LEFT_TRIGGER, "LEFT_TRIGGER" },
    { SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, "RIGHT_TRIGGER" }
};

static const ButtonInfo buttons[] = {
    { SDL_GAMEPAD_BUTTON_SOUTH, "SOUTH" },
    { SDL_GAMEPAD_BUTTON_EAST, "EAST" },
    { SDL_GAMEPAD_BUTTON_WEST, "WEST" },
    { SDL_GAMEPAD_BUTTON_NORTH, "NORTH" },
    { SDL_GAMEPAD_BUTTON_BACK, "BACK" },
    { SDL_GAMEPAD_BUTTON_START, "START" },
    { SDL_GAMEPAD_BUTTON_LEFT_STICK, "LEFT_STICK" },
    { SDL_GAMEPAD_BUTTON_RIGHT_STICK, "RIGHT_STICK" },
    { SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, "LEFT_SHOULDER" },
    { SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, "RIGHT_SHOULDER" },
    { SDL_GAMEPAD_BUTTON_DPAD_UP, "DPAD_UP" },
    { SDL_GAMEPAD_BUTTON_DPAD_DOWN, "DPAD_DOWN" },
    { SDL_GAMEPAD_BUTTON_DPAD_LEFT, "DPAD_LEFT" },
    { SDL_GAMEPAD_BUTTON_DPAD_RIGHT, "DPAD_RIGHT" }
};

static SDL_JoystickID find_pg9037(SDL_JoystickID *ids, int count)
{
    for (int i = 0; i < count; ++i) {
        if (SDL_GetJoystickVendorForID(ids[i]) == PG9037_VENDOR &&
            SDL_GetJoystickProductForID(ids[i]) == PG9037_PRODUCT) {
            return ids[i];
        }
    }
    return 0;
}

int main(void)
{
    int count = 0;
    SDL_JoystickID *ids;
    SDL_JoystickID id;
    SDL_Gamepad *gamepad;
    Sint16 last_axes[SDL_arraysize(axes)];
    bool last_buttons[SDL_arraysize(buttons)];
    Uint64 start;

    if (!SDL_Init(SDL_INIT_GAMEPAD)) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    ids = SDL_GetJoysticks(&count);
    if (!ids) {
        fprintf(stderr, "SDL_GetJoysticks failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    id = find_pg9037(ids, count);
    if (!id) {
        fprintf(stderr, "PG-9037 (VID 0x1949, PID 0x0402) not found.\n");
        SDL_free(ids);
        SDL_Quit();
        return 1;
    }

    printf("Before mapping: SDL_IsGamepad = %s\n", SDL_IsGamepad(id) ? "YES" : "NO");
    if (SDL_AddGamepadMapping(mapping) < 0) {
        fprintf(stderr, "SDL_AddGamepadMapping failed: %s\n", SDL_GetError());
        SDL_free(ids);
        SDL_Quit();
        return 1;
    }
    printf("After mapping: SDL_IsGamepad = %s\n", SDL_IsGamepad(id) ? "YES" : "NO");

    gamepad = SDL_OpenGamepad(id);
    SDL_free(ids);
    if (!gamepad) {
        fprintf(stderr, "SDL_OpenGamepad failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    printf("Opened standardized gamepad: %s\n", SDL_GetGamepadName(gamepad));
    printf("Exercise all mapped controls. The test runs for 20 seconds.\n\n");

    for (int i = 0; i < (int)SDL_arraysize(axes); ++i) {
        last_axes[i] = SDL_GetGamepadAxis(gamepad, axes[i].value);
        printf("AXIS   %-14s = %6d\n", axes[i].name, last_axes[i]);
    }
    for (int i = 0; i < (int)SDL_arraysize(buttons); ++i) {
        last_buttons[i] = SDL_GetGamepadButton(gamepad, buttons[i].value);
    }

    start = SDL_GetTicks();
    while (SDL_GetTicks() - start < 20000) {
        SDL_UpdateGamepads();
        for (int i = 0; i < (int)SDL_arraysize(axes); ++i) {
            const Sint16 value = SDL_GetGamepadAxis(gamepad, axes[i].value);
            if (SDL_abs((int)value - (int)last_axes[i]) > 1000) {
                printf("AXIS   %-14s = %6d\n", axes[i].name, value);
                last_axes[i] = value;
            }
        }
        for (int i = 0; i < (int)SDL_arraysize(buttons); ++i) {
            const bool value = SDL_GetGamepadButton(gamepad, buttons[i].value);
            if (value != last_buttons[i]) {
                printf("BUTTON %-14s = %s\n", buttons[i].name, value ? "DOWN" : "UP");
                last_buttons[i] = value;
            }
        }
        fflush(stdout);
        SDL_Delay(10);
    }

    SDL_CloseGamepad(gamepad);
    SDL_Quit();
    return 0;
}
