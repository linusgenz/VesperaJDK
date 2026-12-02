# VesperaJDK (OpenJDK 8 Zero for VesperaOS)

Cross-compilation wrapper for **OpenJDK 8 (`jdk8u`)** targeting **VesperaOS (`x86_64-vespera-elf`)** using:
- **Zero VM** (`libffi`-based C++ bytecode interpreter)
- **Static JNI libraries (JEP 178, `-DSTATIC_BUILD`)** linked directly into the `java` binary (`libjvm`, `libjava`, `libzip`, `libverify`, `libfdlibm`, `libnet`, `libnio`)
- **Host-built JRE class libraries** (`rt.jar`, `jce.jar`, `charsets.jar`, `resources.jar`) + generated JNI/HotSpot headers

## 1. Initialize Submodule & Apply VesperaOS Patches

```bash
git submodule update --init
./scripts/apply_patches.sh
```

Whenever you modify files inside `jdk8u/`, refresh `patches/jdk8u-vespera.patch` before committing:
```bash
./scripts/apply_patches.sh --export
```

## 2. Build Host JRE & Generated Headers (once)

Install a JDK 8 boot-JDK and OpenJDK build dependencies on the host:
```bash
sudo apt install openjdk-8-jdk libffi-dev zip unzip autoconf build-essential \
  libfreetype6-dev libcups2-dev libx11-dev libxext-dev libxrender-dev libxtst-dev libxt-dev libasound2-dev
```

Then run:
```bash
./scripts/build_host_jre.sh
```

This populates `host-image/` with:
- `host-image/jre/lib/` (`rt.jar`, etc.)
- `host-image/jdk/gensrc_headers/`
- `host-image/hotspot/generated/`

## 3. Cross-Build & Install into VesperaSysroot

Configure (once):
```bash
cmake -S . -B build-vespera -G Ninja
```

Build `java`:
```bash
ninja -C build-vespera java
```

Install stripped `/bin/java` and JRE class libraries into `VesperaSysroot`:
```bash
cmake --install build-vespera --component jdk_runtime --strip
cmake --install build-vespera --component jdk_jre_libs
```
