# Recommended GitHub metadata

Use these values when creating the public repository.

## Repository name

```text
ipega-pg9037-macos-controller-fix
```

## Repository description

```text
Native iPega PG-9037 Bluetooth gamepad support for Apple Silicon macOS and SDL3, with tested Controlify and Minecraft Java integration.
```

## Recommended topics

GitHub currently permits up to 20 repository topics. This focused set covers
the tested controller, platform, input stack and Minecraft integration:

```text
ipega
pg9037
ipega-pg9037
macos
apple-silicon
arm64
sdl
sdl3
gamepad
bluetooth-controller
hid
composite-hid
iohid
minecraft
minecraft-java
controlify
fabric
game-controller
macos-gaming
controller-support
```

## First release

Release name:

```text
v1.0.0 - Initial PG-9037 macOS SDL3 support
```

Release description:

```text
Initial tested release providing native iPega PG-9037 Bluetooth gamepad support on Apple Silicon macOS through the patched SDL3 Darwin IOHID path. The core patch exposes the controller to compatible SDL3 applications and is not limited to Minecraft.

Tested with SDL 3.4.12, Controlify 3.4.1+mc26.2, Fabric and Minecraft Java 26.2. The fix preserves analog sticks, analog triggers, gamepad buttons and D-pad input.

This release contains source patches, a controller mapping, diagnostic source tools and local build and patching scripts. It does not distribute SDL binaries, Controlify JARs, Fabric files or Minecraft files.
```

## Where to enter this information on GitHub

### When creating the GitHub repository

Enter these values in GitHub's new repository form:

- **Repository name:** paste the value from `Repository name` above.
- **Description:** paste the value from `Repository description` above.
- **Visibility:** choose Public when ready to publish.
- **Initialize this repository:** do not add another README, `.gitignore` or
  license because this local project already contains them.

After creating the empty GitHub repository, use the push commands GitHub shows
for an existing local repository.

### After the files are visible on GitHub

On the repository's main page, find the **About** panel on the right and click
its gear icon:

1. Paste the repository description into **Description**.
2. Leave **Website** empty unless the project later has a real project site.
3. Add each value from `Recommended topics` to **Topics**.
4. Save the changes.

Topics are entered one at a time without commas. All 20 recommended topics are
lowercase and within GitHub's topic limit.

### Creating the first release

Create the release only after the first commit has been pushed:

1. Open the repository on GitHub.
2. Click **Releases**.
3. Click **Create a new release** or **Draft a new release**.
4. In **Choose a tag**, enter `v1.0.0` and create it from the `main` branch.
5. Paste the value from `First release` into **Release title**.
6. Paste the release description into **Describe this release**.
7. Do not attach a Controlify JAR or compiled SDL library.
8. Click **Publish release**.

GitHub automatically provides source archives for the tagged repository. No
release binary needs to be uploaded for this project.
