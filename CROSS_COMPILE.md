# Cross Compilation for Raspberry Pi (aarch64)

## Overview

Cross compile C++ programs on x86_64 host for Raspberry Pi (aarch64 / Debian trixie).

## Environment

| Item       | Detail                                         |
| ---------- | ---------------------------------------------- |
| Host       | x86_64 Ubuntu, `aarch64-linux-gnu-g++` 13.3.0  |
| Target     | Raspberry Pi aarch64, Debian 13 (trixie)       |
| SSH alias  | `pz3`                                          |
| Sysroot    | `~/sysroot/aarch64-pi/`                        |
| Toolchain  | `~/sysroot/aarch64-pi/toolchain-aarch64.cmake` |

## Sysroot Structure

```
~/sysroot/aarch64-pi/
├── toolchain-aarch64.cmake
├── usr/
│   ├── include/          # headers from Pi
│   └── lib/
│       └── aarch64-linux-gnu/
│           ├── pkgconfig/
│           ├── libgpiod.so / libgpiod.a
│           ├── libgpiodcxx.so / libgpiodcxx.a
│           └── ...
└── lib/
    └── aarch64-linux-gnu/
        ├── ld-linux-aarch64.so.1
        ├── libc.so.6
        └── ...
```

## Usage

### Build with CMake

```bash
cmake -S . -B build \
  -DCMAKE_TOOLCHAIN_FILE=$HOME/sysroot/aarch64-pi/toolchain-aarch64.cmake
cmake --build build
```

### Build directly with g++

```bash
aarch64-linux-gnu-g++ --sysroot=$HOME/sysroot/aarch64-pi \
  -o myapp main.cpp
```

### Deploy to Pi

```bash
scp build/myapp pz3:~/
ssh pz3 '~/myapp'
```

## Update Sysroot

When libraries are updated on the Pi, re-run the sync commands:

```bash
SYSROOT=~/sysroot/aarch64-pi

# Sync headers
rsync -avz --delete \
  --exclude='X11/' --exclude='python3.*/' --exclude='cairo/' \
  --exclude='pixman-1/' --exclude='freetype2/' --exclude='harfbuzz/' \
  --exclude='glib*' --exclude='gio/' --exclude='pango*' \
  --exclude='gtk*' --exclude='gdk*' --exclude='atk/' \
  --exclude='dbus-1*/' --exclude='avahi*/' --exclude='alsa/' \
  --exclude='drm/' --exclude='gbm/' --exclude='wayland*/' \
  pz3:/usr/include/ $SYSROOT/usr/include/

# Sync shared/static libs
rsync -avz -L \
  --include='*.so*' --include='*.a' --include='*.cmake' \
  --include='*.pc' --include='*/' --exclude='*' \
  pz3:/usr/lib/aarch64-linux-gnu/ $SYSROOT/usr/lib/aarch64-linux-gnu/

# Sync runtime libs
rsync -avz -L \
  --include='*.so*' --include='*.a' --include='*/' --exclude='*' \
  pz3:/lib/aarch64-linux-gnu/ $SYSROOT/lib/aarch64-linux-gnu/
```

## Available Pi Libraries

| Library    | Headers               | Link flag          |
| ---------- | --------------------- | ------------------ |
| libgpiod   | `<gpiod.h>`           | `-lgpiod`          |
| libgpiodcxx| `<gpiod.hpp>`         | `-lgpiodcxx`       |
| SPI        | `<linux/spi/spidev.h>`| kernel headers     |
| pthread    | `<pthread.h>`         | `-lpthread`        |
| libm       | `<math.h>`            | `-lm`              |
| zlib       | `<zlib.h>`            | `-lz`              |

## Troubleshooting

### Cannot find library

Make sure the library is installed on the Pi (`ssh pz3 'apt list --installed <pkg>'`),
then re-run the sysroot sync commands.

### Symbolic link issues

The rsync commands use `-L` to follow symlinks, so all `.so` links resolve to real files.

### Verify binary architecture

```bash
readelf -h build/myapp | grep Machine
# Expected: Machine: AArch64
```
