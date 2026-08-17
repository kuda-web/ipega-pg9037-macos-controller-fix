# SDL3 macOS composite HID gamepad technical details

This document explains why SDL3 did not detect an iPega PG-9037 Bluetooth
controller on macOS and how the Darwin IOHID patch handles the device without
including inputs from its sibling keyboard and mouse collections.

## Composite HID layout

The PG-9037 presents more than one HID Application Collection on macOS. The
observed device contains Keyboard, Mouse and GamePad collections. Its primary
usage is Generic Desktop / Keyboard even though it also conforms to Generic
Desktop / GamePad.

The useful controller data is inside the GamePad Application Collection:

- Generic Desktop X, Y, Z, Rz and HatSwitch
- two Simulation page axes used by the triggers
- 16 Button page inputs

This is a composite HID description problem, not a request to translate the
device into keyboard or mouse events.

## Discovery followed by rejection

SDL's Darwin IOHID matching can discover this device because its descriptor
contains a GamePad Application Collection. During device setup, SDL 3.4.12
`GetDeviceInfo()` separately reads `kIOHIDPrimaryUsagePageKey` and
`kIOHIDPrimaryUsageKey`.

The stock code accepts only a primary usage of Generic Desktop / Joystick,
GamePad or MultiAxisController. Since this controller reports Keyboard as its
primary usage, it is rejected after matching. The result is
`SDL_GetJoysticks count: 0`.

## Fallback behavior

The patch keeps the existing path for devices whose primary usage is already
Joystick, GamePad or MultiAxisController. If the primary usage is something
else, it asks `IOHIDDeviceConformsTo()` whether the device contains any of
those controller Application Collections. A device without such a collection
is still rejected.

Simply removing the primary usage check would be unsafe. SDL could treat
keyboard, mouse or consumer-control inputs in the same composite device as
joystick controls. That can inflate control counts, create false button events
and expose unrelated inputs to games.

For the fallback path, each candidate input element must have an ancestor
Application Collection with one of these usages:

- Generic Desktop / Joystick
- Generic Desktop / GamePad
- Generic Desktop / MultiAxisController

Walking the element's parent chain isolates the real controller collection and
excludes sibling Keyboard, Mouse and Consumer Control collections. Normal
controllers retain the established element processing path, so their behavior
does not change.

## Why the fix is generic

The patch does not inspect the product name, VID, PID or SDL GUID. It handles a
class of composite HID devices whose primary usage is not controller-like but
which contain a valid controller Application Collection. The PG-9037 is the
tested case. Similar devices may benefit, but each still needs testing and may
need its own SDL mapping.

## Observed result

With the patch, SDL exposes one raw joystick with 6 axes, 16 buttons and 1 hat.
The separate mapping promotes that raw joystick to SDL's standardized Gamepad
API. The patch and mapping solve different layers of the problem and both are
needed for this tested setup.
