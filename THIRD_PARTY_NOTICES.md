# Third-party notices

This repository contains original documentation, helper tools and scripts under
the MIT License. It does not distribute SDL, Controlify, Minecraft, Fabric or
any compiled third-party binary.

## SDL

The file `patches/sdl-3.4.12-composite-hid.patch` is a source patch for SDL
3.4.12. SDL is Copyright (C) 1997-2026 Sam Lantinga and is distributed under
the zlib license. See the upstream SDL repository for its license and source:

https://github.com/libsdl-org/SDL

The build script fetches SDL from its upstream repository at commit
`f87239e71e42da91ca317a12eefb82cfbf3393eb`. SDL is not vendored here.

## Controlify

Controlify is an external Minecraft mod distributed under LGPL-3.0. It is not
included in this repository. The local patching tool operates only on a JAR
supplied by the user.

https://github.com/isXander/Controlify

## Minecraft and Fabric

Minecraft is a product of Mojang Studios. Fabric is a third-party modding
toolchain. Neither project, its binaries nor account data are included here.
