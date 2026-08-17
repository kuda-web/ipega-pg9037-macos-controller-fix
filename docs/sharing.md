# Sharing this fix responsibly

Share the repository only where the PG-9037, macOS composite HID handling or
the tested SDL3 and Controlify behavior is directly relevant.

Appropriate places may include:

- a relevant SDL GitHub issue or pull request about macOS composite HID gamepads
- a relevant Controlify GitHub issue or discussion about controller discovery
- controller or macOS gaming communities where somebody reports this symptom
- Minecraft Java, Fabric or Controlify communities discussing macOS gamepads

Before posting, search for an existing discussion and follow each project's
contribution and support rules. Link to the technical details and state the
exact tested versions. Do not post the same message across unrelated issues or
communities.

Suggested human-sounding titles:

- `Fix: iPega PG-9037 Bluetooth controller on macOS with SDL3`
- `PG-9037 connects on macOS but SDL3 reports zero controllers`
- `SDL3 gamepad not detected on macOS: composite HID fix for PG-9037`
- `Controlify PG-9037 support on Apple Silicon macOS`
- `macOS composite HID gamepad fix tested with the iPega PG-9037`

Useful facts to include in a relevant report:

- stock SDL 3.4.12 reports zero joysticks
- the device has Keyboard, Mouse and GamePad Application Collections
- its primary HID usage is Keyboard
- the patch uses controller conformance plus Application Collection filtering
- the patched result is 6 axes, 16 buttons and 1 hat
- the mapping was tested with Controlify and Minecraft Java

Do not attach modified Controlify JARs, SDL binaries, private device logs,
Bluetooth addresses or machine identifiers.
