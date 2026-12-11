# Read a coprod Power Manager with conduit

A standalone program that uses the installed `libconduit-dev` package to read a
coprod Power Manager over EtherCAT. It prints the device state, STO state,
active faults, slot inventory, and live DC bus / manager temperature / per-slot
voltage, current, power, and temperature measurements at 10 Hz for two seconds.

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
cmake --build build -j
```

## Run

Bring up the EtherCAT Ethernet interface and pass its name and the Power
Manager's 0-based position on the segment (default: `eth0`, position `0`):

```bash
sudo ip link set eth0 up
sudo ./build/power_manager_example eth0 0
```

To run without `sudo`, grant the EtherCAT capabilities to the built binary:

```bash
sudo setcap cap_net_raw,cap_net_admin,cap_sys_nice+ep build/power_manager_example
./build/power_manager_example eth0 0
```
