#include <SDL3/SDL.h>
#include <stdio.h>

int main(void)
{
    int count = 0;
    SDL_JoystickID *ids;

    printf("SDL compiled version: %d.%d.%d\n",
           SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION);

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

    printf("SDL_GetJoysticks count: %d\n", count);
    for (int i = 0; i < count; ++i) {
        const SDL_JoystickID id = ids[i];
        const char *name = SDL_GetJoystickNameForID(id);

        printf("\nJoystick %d\n", i);
        printf("  name: %s\n", name ? name : "(unknown)");
        printf("  VID: 0x%04x\n", SDL_GetJoystickVendorForID(id));
        printf("  PID: 0x%04x\n", SDL_GetJoystickProductForID(id));
        printf("  SDL_IsGamepad: %s\n", SDL_IsGamepad(id) ? "YES" : "NO");
    }

    SDL_free(ids);
    SDL_Quit();
    return 0;
}
