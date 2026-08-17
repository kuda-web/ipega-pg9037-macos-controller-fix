#include <SDL3/SDL.h>
#include <stdio.h>

#define PG9037_VENDOR 0x1949
#define PG9037_PRODUCT 0x0402

static const char mapping[] =
    "0300aac149190000020400001b010000,PG-9037,"
    "a:b0,b:b1,back:b10,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,dpup:h0.1,"
    "leftshoulder:b6,leftstick:b13,lefttrigger:a5,leftx:a0,lefty:a1,"
    "rightshoulder:b7,rightstick:b14,righttrigger:a4,rightx:a2,righty:a3,"
    "start:b11,x:b3,y:b4,platform:macOS,";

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
    int result;
    char *active;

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

    printf("Device: %s\n", SDL_GetJoystickNameForID(id));
    printf("Before mapping: SDL_IsGamepad = %s\n", SDL_IsGamepad(id) ? "YES" : "NO");

    result = SDL_AddGamepadMapping(mapping);
    if (result < 0) {
        fprintf(stderr, "SDL_AddGamepadMapping failed: %s\n", SDL_GetError());
        SDL_free(ids);
        SDL_Quit();
        return 1;
    }

    printf("After mapping: SDL_IsGamepad = %s\n", SDL_IsGamepad(id) ? "YES" : "NO");
    active = SDL_GetGamepadMappingForID(id);
    printf("Active mapping:\n%s\n", active ? active : "(none)");

    SDL_free(active);
    SDL_free(ids);
    SDL_Quit();
    return 0;
}
