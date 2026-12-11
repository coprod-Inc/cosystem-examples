# Read an IMU with conduit

A small program that uses the installed `libconduit-dev` package to read a
coprod IMU over EtherCAT. It prints the orientation, acceleration and angular
rate ten times a second for two seconds, then the IMU's status bits and die
temperature.

This directory is self-contained: copy it anywhere and build it.

## Requirements

- `libconduit-dev`, from coprod's apt repository; [`../README.md`](../README.md)
  says how to add it.
- CMake 3.16 or newer and a C++20 compiler: GCC 11 or newer, or Clang 14 or
  newer.

```bash
sudo apt install libconduit-dev cmake g++
```

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

`find_package(conduit CONFIG)` finds the package under `/usr`. Linking
`conduit::cosystem` gives the include paths, C++20, and the libraries,
including SOEM, the EtherCAT master conduit drives the NIC with.

## Run

Connect the IMU to an Ethernet port that has no IP traffic of its own, bring
that interface up, and pass its name and the IMU's position on the segment.
The first slave after the master is position 0.

```bash
sudo ip link set eth0 up
sudo ./build/imu_example eth0 0
```

Opening a NIC for EtherCAT needs root, or `CAP_NET_RAW` and `CAP_NET_ADMIN` on
the binary. Without `CAP_SYS_NICE` conduit runs its cycle at normal priority
and prints a warning saying so.

```bash
sudo setcap cap_net_raw,cap_net_admin,cap_sys_nice+ep build/imu_example
./build/imu_example eth0 0
```

Output, for an IMU lying flat:

```text
IMU RuntimeOp
    roll    pitch      yaw        acceleration (m/s²)       angular rate (rad/s)
    0.3°    -0.8°    112.4°      0.05   -0.14    9.81     0.001  -0.002   0.000
    ...
Status: sample_valid accelerometer_fused magnetometer_valid at_rest heading_trusted temperature_valid
Die temperature 41.6 °C
```

A failure prints what went wrong and exits with status 1, for example for a
misspelt interface name:

```text
imu_example: eht0: no such NIC
```

## What the program does

1. `System::instance().add_interface(1000, "eth0")` records the NIC with a
   1 ms cycle. Nothing is opened yet.
2. `add_device<Imu>({.position = 0})` opens the bus and binds the slave at
   position 0 as an IMU.
3. `System::start()` brings the bus to operational. Every cycle refreshes the
   readings from then on.
4. `orientation_euler()`, `acceleration_m_s2()` and `angular_rate_rad_s()`
   return the latest values. Each call returns a `Result`; `COSYSTEM_TRY`
   returns its error from the enclosing function, and `describe()` turns an
   error into text.
5. `System::stop()` brings the bus back down.

To find the IMU without knowing its position, scan the segment with
`Interface::scan_devices()`: every coprod product is listed with its position
and its assigned name.

## Licences

The program links SOEM, which is GPLv2 with a linking exception: the program
does not become GPL, but SOEM's source must come with a binary you
distribute. `libconduit-dev` installs it in `/usr/share/doc/conduit/soem/source`.
Using SOEM as an EtherCAT master also needs an EtherCAT Master License from
Beckhoff Automation GmbH; see `/usr/share/doc/conduit/soem/LICENSE`.
