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
    SDL_GUID guid;
    char guid_string[33];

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

    guid = SDL_GetJoystickGUIDForID(id);
    SDL_GUIDToString(guid, guid_string, sizeof(guid_string));

    printf("Name: %s\n", SDL_GetJoystickNameForID(id));
    printf("VID:  0x%04x\n", SDL_GetJoystickVendorForID(id));
    printf("PID:  0x%04x\n", SDL_GetJoystickProductForID(id));
    printf("GUID: %s\n", guid_string);
    printf("SDL_IsGamepad: %s\n", SDL_IsGamepad(id) ? "YES" : "NO");

    SDL_free(ids);
    SDL_Quit();
    return 0;
}
