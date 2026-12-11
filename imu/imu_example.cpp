// Read a coprod IMU over EtherCAT and print its orientation, acceleration and
// angular rate ten times a second for two seconds.
//
// Usage: imu_example [NIC] [POSITION]
//
//   NIC       the Ethernet interface the EtherCAT segment is on (default eth0)
//   POSITION  the IMU's place on that segment, counted from the master,
//             first slave 0 (default 0)
//
// Opening a NIC for EtherCAT needs root, or CAP_NET_RAW and CAP_NET_ADMIN.

#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <numbers>
#include <string_view>
#include <thread>

#include <cosystem/cosystem.hpp>

namespace {

constexpr int kSamples = 20;
constexpr auto kSamplePeriod = std::chrono::milliseconds(100);

double degrees(double radians) {
    return radians * 180.0 / std::numbers::pi;
}

cosystem::VoidResult print_samples(const cosystem::Imu& imu) {
    std::cout << "IMU " << imu.state() << '\n';
    std::printf("%8s %8s %8s   %24s   %24s\n", "roll", "pitch", "yaw", "acceleration (m/s²)",
                "angular rate (rad/s)");
    for (int sample = 0; sample < kSamples; ++sample) {
        const cosystem::EulerAngles angles = COSYSTEM_TRY(imu.orientation_euler());
        const cosystem::Vector3 acceleration = COSYSTEM_TRY(imu.acceleration_m_s2());
        const cosystem::Vector3 rate = COSYSTEM_TRY(imu.angular_rate_rad_s());
        std::printf("%7.1f° %7.1f° %7.1f°   %7.2f %7.2f %7.2f   %7.3f %7.3f %7.3f\n",
                    degrees(angles.roll), degrees(angles.pitch), degrees(angles.yaw),
                    acceleration.x, acceleration.y, acceleration.z, rate.x, rate.y, rate.z);
        std::this_thread::sleep_for(kSamplePeriod);
    }

    const cosystem::ImuStatus status = COSYSTEM_TRY(imu.status());
    std::cout << "Status: " << status << '\n';
    if (const auto die_C = COSYSTEM_TRY(imu.temperature_C())) {
        std::printf("Die temperature %.1f °C\n", *die_C);
    }
    return {};
}

cosystem::VoidResult run(std::string_view nic, std::uint16_t position) {
    auto& system = cosystem::System::instance();

    // Record the NIC with a 1 ms cycle, then bind the slave at that position as
    // an IMU. Binding fails when that slave is not an IMU.
    cosystem::Interface* interface = COSYSTEM_TRY(system.add_interface(1000, nic));
    cosystem::Imu* imu = COSYSTEM_TRY(interface->add_device<cosystem::Imu>({.position = position}));

    // Bring the bus to operational and start the cyclic exchange. From here on
    // the IMU's readings are refreshed every cycle.
    COSYSTEM_TRY(system.start());

    const cosystem::VoidResult printed = print_samples(*imu);
    const cosystem::VoidResult stopped = system.stop();
    return printed ? stopped : printed;
}

}  // namespace

int main(int argc, char** argv) {
    const std::string_view nic = argc > 1 ? argv[1] : "eth0";
    std::uint16_t position = 0;
    if (argc > 2) {
        const std::string_view text = argv[2];
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), position);
        if (error != std::errc{} || end != text.data() + text.size()) {
            std::cerr << "imu_example: POSITION must be a number, not '" << text << "'\n";
            return 2;
        }
    }

    if (const cosystem::VoidResult result = run(nic, position); !result) {
        std::cerr << "imu_example: " << cosystem::describe(result.error()) << '\n';
        return 1;
    }
    return 0;
}
