// Move a MyActuator RMD-X2-P28-7 drive in a sinusoidal position pattern over
// EtherCAT using the MyActuator facade.
//
// Usage: myactuator_sine [NIC] [POSITION]
//
//   NIC       the Ethernet interface the EtherCAT segment is on (default eth0)
//   POSITION  the drive's place on that segment, counted from the master,
//             first slave 0 (default 0)
//
// Opening a NIC for EtherCAT needs root, or CAP_NET_RAW and CAP_NET_ADMIN.

#include <atomic>
#include <charconv>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <numbers>
#include <string_view>
#include <thread>

#include <cosystem/cosystem.hpp>

namespace {

constexpr std::uint32_t kCycleTimeUs = 1000;  // 1 kHz EtherCAT cycle
constexpr double kAmplitudeRad = 0.5;         // ±0.5 rad (~28.6 deg) around start
constexpr double kFrequencyHz = 0.25;         // 4 s per full cycle
constexpr double kDurationS = 10.0;           // total run time
constexpr auto kControlPeriod = std::chrono::milliseconds(10);
constexpr int kPrintEveryTicks = 20;          // print every 200 ms

std::atomic<bool> g_stop_requested{false};

void on_signal(int) {
    g_stop_requested.store(true, std::memory_order_relaxed);
}

cosystem::VoidResult run_sine(cosystem::MyActuator& motor) {
    // Enable does not clear a latched fault; inspect and reset it first.
    if (COSYSTEM_TRY(motor.drive_state()) == cosystem::Cia402State::Fault) {
        if (const auto fault = COSYSTEM_TRY(motor.drive_fault())) {
            std::cout << "Resetting latched fault: " << fault->description << '\n';
        }
        COSYSTEM_TRY(motor.fault_reset());
    }

    // Enter Cyclic Synchronous Position (CSP) mode and hold current position.
    COSYSTEM_TRY(motor.enable_cyclic_position());

    const double start_rad = COSYSTEM_TRY(motor.position_rad());
    std::printf("Starting sine wave around %.3f rad (amp=%.2f rad, freq=%.2f Hz, dur=%.1f s)\n",
                start_rad, kAmplitudeRad, kFrequencyHz, kDurationS);
    std::printf("%6s  %10s  %10s  %10s\n", "t (s)", "target rad", "actual rad", "vel rad/s");

    const auto t0 = std::chrono::steady_clock::now();
    int tick = 0;

    while (!g_stop_requested.load(std::memory_order_relaxed)) {
        const double elapsed_s =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        if (elapsed_s >= kDurationS) {
            break;
        }

        const double target_rad =
            start_rad + kAmplitudeRad * std::sin(2.0 * std::numbers::pi * kFrequencyHz * elapsed_s);
        COSYSTEM_TRY(motor.set_target_position_rad(target_rad));

        if (tick % kPrintEveryTicks == 0) {
            const double actual_rad = COSYSTEM_TRY(motor.position_rad());
            const double vel_rad_s = COSYSTEM_TRY(motor.velocity_rad_s());
            std::printf("%6.2f  %10.3f  %10.3f  %10.3f\n",
                        elapsed_s, target_rad, actual_rad, vel_rad_s);
        }

        ++tick;
        std::this_thread::sleep_for(kControlPeriod);
    }

    // Return smoothly to the starting angle before disabling.
    COSYSTEM_TRY(motor.set_target_position_rad(start_rad));
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    return {};
}

cosystem::VoidResult run(std::string_view nic, std::uint16_t position) {
    auto& system = cosystem::System::instance();

    cosystem::Interface* interface = COSYSTEM_TRY(system.add_interface(kCycleTimeUs, nic));
    cosystem::Cia402Drive* raw =
        COSYSTEM_TRY(interface->add_device<cosystem::Cia402Drive>({.position = position}));
    cosystem::MyActuator motor =
        COSYSTEM_TRY(cosystem::MyActuator::bind(*raw, cosystem::myactuator::kX2_P28_7));

    std::cout << "Bound " << motor.spec() << '\n';
    std::cout << "Scaling:\n" << motor.scaling() << '\n';

    COSYSTEM_TRY(system.start());

    const cosystem::VoidResult moved = run_sine(motor);
    const cosystem::VoidResult disabled = motor.disable();
    const cosystem::VoidResult stopped = system.stop();

    if (!moved) {
        return moved;
    }
    if (!disabled) {
        return disabled;
    }
    return stopped;
}

}  // namespace

int main(int argc, char** argv) {
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    const std::string_view nic = argc > 1 ? argv[1] : "eth0";
    std::uint16_t position = 0;
    if (argc > 2) {
        const std::string_view text = argv[2];
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), position);
        if (error != std::errc{} || end != text.data() + text.size()) {
            std::cerr << "myactuator_sine: POSITION must be a number, not '" << text << "'\n";
            return 2;
        }
    }

    if (const cosystem::VoidResult result = run(nic, position); !result) {
        std::cerr << "myactuator_sine: " << cosystem::describe(result.error()) << '\n';
        return 1;
    }
    return 0;
}
