#include <SDL3/SDL.h>
#include <stdio.h>

#define PG9037_VENDOR 0x1949
#define PG9037_PRODUCT 0x0402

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
    SDL_Joystick *joystick;
    int axes;
    int buttons;
    int hats;
    Sint16 *last_axes;
    bool *last_buttons;
    Uint8 *last_hats;
    Uint64 start;

    if (!SDL_Init(SDL_INIT_JOYSTICK)) {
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

    joystick = SDL_OpenJoystick(id);
    SDL_free(ids);
    if (!joystick) {
        fprintf(stderr, "SDL_OpenJoystick failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    axes = SDL_GetNumJoystickAxes(joystick);
    buttons = SDL_GetNumJoystickButtons(joystick);
    hats = SDL_GetNumJoystickHats(joystick);
    last_axes = SDL_calloc((size_t)axes, sizeof(*last_axes));
    last_buttons = SDL_calloc((size_t)buttons, sizeof(*last_buttons));
    last_hats = SDL_calloc((size_t)hats, sizeof(*last_hats));
    if ((axes && !last_axes) || (buttons && !last_buttons) || (hats && !last_hats)) {
        fprintf(stderr, "Out of memory.\n");
        SDL_free(last_axes);
        SDL_free(last_buttons);
        SDL_free(last_hats);
        SDL_CloseJoystick(joystick);
        SDL_Quit();
        return 1;
    }

    printf("Opened: %s\n", SDL_GetJoystickName(joystick));
    printf("Axes: %d\n", axes);
    printf("Buttons: %d\n", buttons);
    printf("Hats: %d\n", hats);
    printf("Balls: %d\n", SDL_GetNumJoystickBalls(joystick));
    printf("\nExercise all controls. The test runs for 20 seconds.\n\n");

    for (int i = 0; i < axes; ++i) {
        last_axes[i] = SDL_GetJoystickAxis(joystick, i);
        printf("AXIS   %2d = %6d\n", i, last_axes[i]);
    }
    for (int i = 0; i < buttons; ++i) {
        last_buttons[i] = SDL_GetJoystickButton(joystick, i);
    }
    for (int i = 0; i < hats; ++i) {
        last_hats[i] = SDL_GetJoystickHat(joystick, i);
    }

    start = SDL_GetTicks();
    while (SDL_GetTicks() - start < 20000) {
        SDL_UpdateJoysticks();
        for (int i = 0; i < axes; ++i) {
            const Sint16 value = SDL_GetJoystickAxis(joystick, i);
            if (SDL_abs((int)value - (int)last_axes[i]) > 1000) {
                printf("AXIS   %2d = %6d\n", i, value);
                last_axes[i] = value;
            }
        }
        for (int i = 0; i < buttons; ++i) {
            const bool value = SDL_GetJoystickButton(joystick, i);
            if (value != last_buttons[i]) {
                printf("BUTTON %2d = %s\n", i, value ? "DOWN" : "UP");
                last_buttons[i] = value;
            }
        }
        for (int i = 0; i < hats; ++i) {
            const Uint8 value = SDL_GetJoystickHat(joystick, i);
            if (value != last_hats[i]) {
                printf("HAT    %2d = 0x%02x\n", i, value);
                last_hats[i] = value;
            }
        }
        fflush(stdout);
        SDL_Delay(10);
    }

    SDL_free(last_axes);
    SDL_free(last_buttons);
    SDL_free(last_hats);
    SDL_CloseJoystick(joystick);
    SDL_Quit();
    return 0;
}
