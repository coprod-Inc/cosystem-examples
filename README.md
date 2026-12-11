# Cosystem Examples & Getting Started

This repository explains how to install, update, and run **conduit** (`libconduit-dev`) and the **Cosystem GUI** (`cosystem-gui`), and provides standalone C++ examples for coprod hardware.

coprod publishes two packages in its private apt repository on Cloudsmith:

| Package | What it is | Ubuntu releases |
|---|---|---|
| `libconduit-dev` | conduit: headers, static libraries, and CMake files to build your own programs | 22.04, 24.04, 26.04 |
| `cosystem-gui` | the Cosystem GUI: a web interface to scan, configure, and plot devices | 24.04, 26.04 |

Packages are independent — install either or both.

## Examples in this repository

- [`imu/`](imu/): read a coprod IMU and print its orientation, acceleration, angular rate, status bits, and die temperature.
- [`myactuator/`](myactuator/): drive a MyActuator RMD-X2-P28-7 in a sinusoidal position trajectory.
- [`power_manager/`](power_manager/): read a coprod Power Manager and print its STO state, faults, slot inventory, and live DC bus / slot measurements.

---

## 1. Add the Cloudsmith apt repository

You need an entitlement token from coprod. Replace `TOKEN` below with your token. The token is saved in `/etc/apt/sources.list.d/coprod-cosystem.list`; do not commit it to git or share it.

```bash
sudo rm -f /etc/apt/sources.list.d/coprod-cosystem.list
curl -1sLf \
  'https://dl.cloudsmith.io/TOKEN/coprod/cosystem/cfg/setup/bash.deb.sh' \
  | sudo -E bash \
&& curl -1sLf \
  'https://dl.cloudsmith.io/TOKEN/coprod/cosystem/cfg/setup/config.deb.txt?distro=ubuntu&codename=any-version' \
  | sudo tee -a /etc/apt/sources.list.d/coprod-cosystem.list
sudo apt update
```

- The first line installs the repository's signing key and configures the suite for your Ubuntu release (`noble` on 24.04, `resolute` on 26.04), which provides `cosystem-gui`.
- The second line appends the `any-version` suite, which provides `libconduit-dev` (one package for Ubuntu 22.04, 24.04, and 26.04).
- Removing the file first prevents duplicate entries if you re-run the setup.

Verify that apt sees both packages:

```bash
apt policy cosystem-gui libconduit-dev
```

---

## 2. Install

```bash
sudo apt install cosystem-gui libconduit-dev
```

`cosystem-gui` bundles everything it needs to drive EtherCAT and does not require `libconduit-dev`.

To build the C++ examples (or your own programs), also install CMake and a C++20 compiler:

```bash
sudo apt install cmake g++
```

---

## 3. Update

When coprod publishes new packages:

```bash
sudo apt update
sudo apt install --only-upgrade cosystem-gui libconduit-dev
```

If a pre-release `cosystem-gui` package was republished under the same version string (for example `0.0.0~ubuntu24.04`), force apt to fetch the updated build with `--reinstall`:

```bash
sudo apt install --reinstall cosystem-gui
```

Check the installed versions (and which `libconduit-dev` version `cosystem-gui` was linked against):

```bash
dpkg-query -W -f='${Package} ${Version} (${Built-Using})\n' libconduit-dev cosystem-gui
```

- Because `libconduit-dev` provides static libraries, **rebuild your C++ programs** after upgrading `libconduit-dev` so they pick up the new version.
- After an Ubuntu release upgrade (for example 24.04 → 26.04), re-run **Step 1** because the GUI apt line names the Ubuntu codename and release upgrades disable third-party sources.

---

## 4. Run the Cosystem GUI

```bash
cosystem-gui
```

It prompts for your `sudo` password because EtherCAT requires raw network access (`CAP_NET_RAW`, `CAP_NET_ADMIN`) and real-time scheduling (`CAP_SYS_NICE`). The launcher immediately drops root privileges and runs `cosystem-gui-backend` as your user with only those capabilities. Press `Ctrl+C` to stop it.

Open <http://localhost:8080> in your browser (or `http://<robot-ip>:8080` from another machine). One browser tab can be connected at a time.

Common options:

```bash
cosystem-gui --port 8081   # listen on a different port
cosystem-gui --help        # list all backend options
```

> **Note:** The GUI and a C++ program cannot drive the same EtherCAT network interface at the same time. Stop the GUI before running an example, and vice versa.

---

## 5. Build and run the examples

Each subdirectory (`imu/`, `myactuator/`, `power_manager/`) is a standalone CMake project.

### Build

```bash
# IMU
cmake -S imu -B imu/build -DCMAKE_BUILD_TYPE=Release
cmake --build imu/build -j

# MyActuator
cmake -S myactuator -B myactuator/build -DCMAKE_BUILD_TYPE=Release
cmake --build myactuator/build -j

# Power Manager
cmake -S power_manager -B power_manager/build -DCMAKE_BUILD_TYPE=Release
cmake --build power_manager/build -j
```

### Run

Bring up the dedicated EtherCAT Ethernet interface (replace `eth0` with your NIC name, and `0` with the slave's 0-based position on the bus):

```bash
sudo ip link set eth0 up

sudo ./imu/build/imu_example eth0 0
sudo ./myactuator/build/myactuator_sine eth0 0
sudo ./power_manager/build/power_manager_example eth0 0
```

To run an example binary without `sudo`, grant the required Linux capabilities once:

```bash
sudo setcap cap_net_raw,cap_net_admin,cap_sys_nice+ep imu/build/imu_example
./imu/build/imu_example eth0 0
```

See each example's `README.md` for details on its output and arguments.

---

## 6. Link your own program against conduit

`libconduit-dev` installs a standard CMake config package:

```cmake
cmake_minimum_required(VERSION 3.16)
project(my_robot LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(conduit 0.1 CONFIG REQUIRED)

add_executable(my_robot main.cpp)
target_link_libraries(my_robot PRIVATE conduit::cosystem)
```

- Include `<cosystem/cosystem.hpp>` and start from `cosystem::System::instance()`.
- Header comments under `/usr/include/cosystem/` serve as the API reference.
- `conduit::cosystem` links statically (including SOEM, which is GPLv2 with a linking exception; see `/usr/share/doc/conduit/soem/LICENSE` when distributing binaries).

---

## 7. Remove

```bash
sudo apt remove cosystem-gui libconduit-dev
sudo rm -f /etc/apt/sources.list.d/coprod-cosystem.list
sudo apt update
```
