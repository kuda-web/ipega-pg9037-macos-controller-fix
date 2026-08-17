# iPega PG-9037 Bluetooth Controller Fix for macOS and SDL3

The iPega PG-9037 can connect to macOS over Bluetooth while SDL3 still reports
zero joysticks. macOS can expose its HID inputs, and browser gamepad testers may
detect it, but SDL3 applications can still miss the controller. This repository
provides a native SDL3/macOS composite HID fix that preserves analog sticks,
triggers, buttons and D-pad input.

This project began with a simple goal: "I want to play Minecraft with my old
controller." The investigation uncovered a general SDL3/macOS controller
detection problem. Controlify and Minecraft Java are the tested real-world
integration, but the SDL source patch is not limited to Minecraft.

The working input path is:

```text
PG-9037 -> Bluetooth -> macOS IOHID -> patched SDL3 -> SDL joystick/gamepad -> application
```

There is no keyboard, WASD or mouse emulation. The sticks remain analog, the
triggers remain controller axes and the D-pad remains controller input. The SDL
patch can be used by compatible SDL3 applications that need to recognize this
controller on macOS.

## Symptoms this fixes

This project addresses the tested case where:

- the PG-9037 connects to macOS Bluetooth but games cannot see it
- the controller appears in a browser gamepad tester but SDL3 applications do
  not detect it
- `SDL_GetJoysticks()` returns zero controllers with stock SDL 3.4.12
- an SDL3 game or application reports no gamepad on Apple Silicon macOS
- Controlify reports no controllers on macOS
- macOS exposes the controller as a composite HID device with Keyboard, Mouse
  and GamePad Application Collections
- native analog gamepad input is wanted instead of keyboard or mouse emulation

Product listings and searches may spell the model as iPega PG-9037, IPEGA
PG-9037, PG9037 or PG 9037. This repository was directly tested with the device
identified by VID `0x1949` and PID `0x0402`.

## What this fix applies to

The core change patches SDL3's Darwin IOHID joystick backend. It is relevant to
macOS software that uses SDL3 and can load the patched SDL library. The patch
makes the raw PG-9037 visible as an SDL joystick. The included mapping then
allows SDL's standardized Gamepad API to open it with correct analog and button
semantics.

This is not a system-wide macOS driver. An application must use the patched SDL3
library, and applications that bundle their own SDL copy must integrate the
patched library themselves. Software that uses a different controller framework
will not automatically change. Browser detection confirms that macOS receives
input, but it does not prove that an SDL3 application can see the controller.

The HID fallback is generic rather than PG-9037-specific, so a similar macOS
composite HID gamepad may benefit. Other controllers still need their own
testing and may need a different mapping.

## Quick start

The basic SDL3 fix takes two local steps:

1. Build SDL 3.4.12 with the composite HID patch.
2. Make the target SDL3 application load the resulting library and PG-9037
   mapping.

Prerequisites:

- an Apple Silicon Mac
- Xcode Command Line Tools
- CMake
- Git
- Python 3.9 or newer

From the repository folder, build the patched SDL library:

```sh
./scripts/build-patched-sdl.sh
```

The result is written to `output/libSDL3.dylib`. Confirm that the patched SDL
can enumerate the controller by compiling the included diagnostic tool:

```sh
cc tools/sdl-enum.c -o /tmp/sdl-enum \
  -I.work/SDL/include \
  -Loutput -lSDL3 \
  -Wl,-rpath,"$(pwd)/output"
/tmp/sdl-enum
```

The expected result is `SDL_GetJoysticks count: 1`. How the patched SDL library
is supplied to another application depends on that application's packaging and
native-loading behavior. Do not overwrite an application's files without a
backup and a version-specific integration plan.

For the tested Minecraft use case, patch your own compatible Controlify JAR:

```sh
python3 scripts/patch-controlify.py /path/to/controlify.jar
```

The patcher creates a backup and a new `*-pg9037-patched.jar`. See the next
section for the exact tested environment.

## Tested Minecraft Java and Controlify integration

The successful game test used Minecraft Java 26.2, Fabric and Controlify
`3.4.1+mc26.2` universal on Apple Silicon macOS. The PG-9037 connected over
Bluetooth and worked as controller input with real analog sticks and triggers,
standard gamepad buttons and a controller D-pad.

Controlify normally loads its SDL gamepad mapping database before controller
discovery. In the tested build, Controlify used its bundled macOS arm64 SDL3
native. Both changes were therefore needed:

- replace the bundled `darwin-aarch64/libSDL3.dylib` with the patched arm64
  library and update its MD5 file
- add the PG-9037 mapping to
  `assets/controlify/controllers/gamecontrollerdb-sdl3.txt`

The included patcher performs and verifies those changes on a JAR supplied by
the user. This repository does not download or distribute Controlify, SDL
binaries, Fabric or Minecraft files.

## Why SDL3 does not detect the PG-9037 on macOS

The PG-9037 is a macOS composite HID gamepad. It exposes Keyboard, Mouse and
GamePad Application Collections, but its primary HID usage is Generic Desktop /
Keyboard. SDL's Darwin IOHID matching can discover the contained GamePad
Application Collection, then SDL 3.4.12 rejects the device because the primary
usage is not Joystick, GamePad or MultiAxisController. The visible result is an
SDL3 controller not detected on macOS and `SDL_GetJoysticks()` returning zero.

The patch adds a constrained fallback. A device with a non-controller primary
usage is accepted only when `IOHIDDeviceConformsTo()` confirms a controller
Application Collection. For that fallback, SDL accepts input elements only
when an ancestor Application Collection is Joystick, GamePad or
MultiAxisController. This prevents sibling keyboard, mouse and consumer-control
inputs from contaminating the joystick.

Normal controllers with a controller primary usage keep the existing SDL
behavior. The fix uses HID structure rather than the PG-9037 product name, VID
or PID. See [technical details](docs/technical-details.md) for the authoritative
implementation explanation.

## Tested hardware and software

Controller:

- iPega / IPEGA PG-9037
- Bluetooth connection using X + HOME mode
- VID `0x1949`
- PID `0x0402`
- firmware observed `1.1.11`
- SDL GUID `0300aac149190000020400001b010000`

Platform:

- Apple Silicon
- arm64
- macOS 26.6.1

Software:

- SDL 3.4.12
- SDL source commit `f87239e71e42da91ca317a12eefb82cfbf3393eb`
- Controlify `3.4.1+mc26.2` universal
- Minecraft Java 26.2
- Fabric

No Bluetooth address, Mac serial number, hardware UUID, host name or account
identifier is included. See the [tested hardware record](docs/tested-hardware.md).

## Building the patched SDL3 library

`scripts/build-patched-sdl.sh` performs the complete source build:

1. checks macOS, arm64 and required commands
2. clones SDL into the ignored `.work` directory
3. checks out the exact tested commit
4. checks and applies `patches/sdl-3.4.12-composite-hid.patch`
5. configures a Release arm64 shared-library build
6. writes the result to `output/libSDL3.dylib`

Rerunning the script resets only its own `.work/SDL` checkout and rebuilds its
own output. Do not use that generated checkout for unrelated SDL work.

## PG-9037 SDL gamepad mapping

The complete tested mapping is in
[`mappings/pg9037-macos.txt`](mappings/pg9037-macos.txt). Its controls are:

| SDL control | Raw input |
| --- | --- |
| A, B, X, Y | `b0`, `b1`, `b3`, `b4` |
| Back, Start | `b10`, `b11` |
| Left stick click, right stick click | `b13`, `b14` |
| Left shoulder, right shoulder | `b6`, `b7` |
| Left trigger, right trigger | `a5`, `a4` |
| Left X, left Y | `a0`, `a1` |
| Right X, right Y | `a2`, `a3` |
| D-pad up, right, down, left | `h0.1`, `h0.2`, `h0.4`, `h0.8` |

Guide/Home did not produce a usable SDL event and is intentionally unmapped.

## Verification

Stock SDL 3.4.12:

```text
SDL_GetJoysticks count: 0
```

Patched SDL:

```text
SDL_GetJoysticks count: 1
Device: PG-9037
VID: 0x1949
PID: 0x0402
Axes: 6
Buttons: 16
Hats: 1
Balls: 0
```

Mapping result:

```text
Before mapping: SDL_IsGamepad = NO
After mapping: SDL_IsGamepad = YES
```

`SDL_OpenGamepad()` then worked successfully. Both sticks, both triggers, all
four face buttons, both shoulders, both stick clicks, Back, Start and every
D-pad direction were verified live. Raw axes produced continuous values across
approximately `-32768` to `+32767`. Mapped triggers reported `0` released and
`32767` pressed.

## Diagnostic tools

The `tools` directory contains small SDL3 programs for enumeration, raw input,
GUID reporting, mapping checks and standardized gamepad input. Compile one
against the built library like this:

```sh
cc tools/sdl-enum.c -o /tmp/sdl-enum \
  -I.work/SDL/include \
  -Loutput -lSDL3 \
  -Wl,-rpath,"$(pwd)/output"
/tmp/sdl-enum
```

Replace `sdl-enum.c` with another tool filename as needed. The live tools run
for 20 seconds and select the PG-9037 by VID and PID when it is present.

## Troubleshooting

### Controller connects but SDL still sees zero joysticks

Confirm the controller is paired in X + HOME mode. Confirm the application is
loading the patched arm64 SDL rather than a stock system, LWJGL or bundled copy.
The tested failure is `SDL_GetJoysticks count: 0` with stock SDL 3.4.12.

### Controlify still reports no controllers

Close Minecraft and check that only the generated patched Controlify JAR is in
the Fabric mods folder. The tested Controlify build used its bundled native, so
adding only the mapping without replacing that SDL library was not sufficient.

### Controller is detected as a joystick but not a gamepad

Load the exact mapping from `mappings/pg9037-macos.txt` and confirm the reported
SDL GUID matches `0300aac149190000020400001b010000`.

### Buttons work but the mapping is wrong

Confirm the controller is the PG-9037 with the tested VID and PID and is paired
in X + HOME mode. A different mode, firmware or model may expose a different
raw topology and requires its own measured mapping.

### Using an Intel Mac instead of Apple Silicon

Intel macOS was not tested. The build and Controlify patching workflow in this
repository intentionally targets arm64 and should not be presented as an Intel
Mac fix.

### Using a different iPega controller

The generic SDL patch may help another composite HID controller, but the
PG-9037 mapping must not be assumed correct for another model. Inspect that
device's HID collections and measure its raw SDL inputs.

### Using a different SDL or Controlify version

The source patch targets the exact SDL commit listed above. A newer SDL source
tree may require a reviewed port. A newer Controlify JAR may use different
resource paths or native-loading behavior, and the patcher will refuse an
unexpected layout.

## Rollback

Close Minecraft, remove the generated `*-pg9037-patched.jar`, and restore the
original JAR or automatic `.backup.jar` copy. The patcher does not modify the
supplied original. Delete `.work/` and `output/` to remove local SDL build
products.

## Limitations

- This was directly tested on the iPega PG-9037.
- Apple Silicon arm64 was tested. Intel macOS was not tested.
- Similar composite HID controllers may benefit from the generic SDL patch,
  but other controllers are not guaranteed to work.
- Home/Guide did not expose a usable mapped input in testing.
- Future SDL or Controlify versions may differ in source structure, bundled
  native paths or mapping behavior.
- Rebuilding a modified JAR can invalidate upstream signatures if a future JAR
  is cryptographically signed.
- This is a source-level compatibility fix, not an upstream SDL release.

## Security and privacy

The repository contains no Bluetooth address, host name, machine identifier,
account identifier, launcher log or raw system report. Build outputs and JARs
are excluded from Git. Run the included check before publishing changes:

```sh
./scripts/sanitize-check.sh
```

The scripts operate locally and do not upload controller, game or account data.
Review third-party downloads and preserve backups of files used with Minecraft.

## License and third-party software

Original scripts, tools and documentation are under the MIT License. SDL uses
the zlib license. Controlify uses LGPL-3.0 and is an external dependency. This
repository does not include SDL source trees, compiled SDL libraries,
Controlify or Fabric JARs, Minecraft files, or third-party controller databases.
See [third-party notices](THIRD_PARTY_NOTICES.md).

Repository publishing details are in [GitHub metadata](docs/github-metadata.md).
Suggestions for responsibly sharing the fix are in [sharing guidance](docs/sharing.md).
