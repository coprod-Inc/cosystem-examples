# Move a MyActuator RMD-X2-P28-7 in a sine wave

A standalone program that uses the installed `libconduit-dev` package and the
`cosystem::MyActuator` facade (`cosystem::myactuator::kX2_P28_7`) to move a
MyActuator X2-7 drive in a smooth sinusoidal position trajectory around its
starting angle.

This directory is self-contained: copy it anywhere and build it against the
apt-installed `libconduit-dev`.

## Requirements

- `libconduit-dev`, from coprod's apt repository (see [`../README.md`](../README.md)).
- CMake 3.16 or newer and a C++20 compiler (`g++` 11+ or `clang++` 14+).

```bash
sudo apt install libconduit-dev cmake g++
```

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Run

Pass the Ethernet interface name and the drive's 0-based position on the
EtherCAT chain (default: `eth0`, position `0`):

```bash
sudo ip link set eth0 up
sudo ./build/myactuator_sine eth0 0
```

Press `Ctrl+C` at any time to stop cleanly (the drive is disabled and the bus
is stopped before exit).
