// Read a coprod Power Manager over EtherCAT and print its DC bus, manager
// temperature, STO state, slot inventory, and live slot measurements.
//
// Usage: power_manager_example [NIC] [POSITION]
//
//   NIC       the Ethernet interface the EtherCAT segment is on (default eth0)
//   POSITION  the Power Manager's place on that segment, counted from the
//             master, first slave 0 (default 0)
//
// Opening a NIC for EtherCAT needs root, or CAP_NET_RAW and CAP_NET_ADMIN.

#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <optional>
#include <string_view>
#include <thread>

#include <cosystem/cosystem.hpp>

namespace {

constexpr std::uint32_t kCycleTimeUs = 1000;  // 1 kHz EtherCAT cycle
constexpr int kSamples = 20;
constexpr auto kSamplePeriod = std::chrono::milliseconds(100);

void print_opt(const char* label, const std::optional<double>& value, const char* unit) {
    if (value) {
        std::printf(" %s=%6.2f%s", label, *value, unit);
    } else {
        std::printf(" %s=   ---%s", label, unit);
    }
}

cosystem::VoidResult print_inventory(const cosystem::PowerManager& pm) {
    std::cout << "PowerManager state: " << cosystem::to_string(pm.state()) << '\n';
    std::cout << "STO: " << cosystem::to_string(COSYSTEM_TRY(pm.sto())) << '\n';

    const auto faults = COSYSTEM_TRY(pm.faults());
    if (faults.empty()) {
        std::cout << "Faults: none\n";
    } else {
        std::cout << "Faults (" << faults.size() << "):\n";
        for (const auto& f : faults) {
            std::cout << "  - ";
            if (f.slot) {
                std::cout << "slot " << *f.slot << ": ";
            } else {
                std::cout << "device: ";
            }
            std::cout << cosystem::to_string(f.type<cosystem::PowerFault>()) << " (" << f.description
                      << ")\n";
        }
    }

    std::cout << "Slots:\n";
    for (int n = 1; n <= cosystem::kSlotCount; ++n) {
        const auto slot = pm.slot(n);
        const cosystem::SlotInfo info = COSYSTEM_TRY(slot.info());
        const cosystem::SlotState state = COSYSTEM_TRY(slot.state());
        std::cout << "  slot " << n << ": " << info.name << " (detected=" << cosystem::to_string(info.detected)
                  << ", state=" << cosystem::to_string(state) << ", measures=" << cosystem::to_string(info.measures)
                  << ")\n";
    }
    return {};
}

cosystem::VoidResult print_samples(const cosystem::PowerManager& pm) {
    COSYSTEM_TRY(print_inventory(pm));

    std::cout << "\nLive measurements (" << kSamples << " samples @ 10 Hz):\n";
    for (int sample = 0; sample < kSamples; ++sample) {
        const double bus_v = COSYSTEM_TRY(pm.dc_bus_voltage_V());
        const double mgr_c = COSYSTEM_TRY(pm.manager_temperature_C());
        std::printf("[%2d] bus=%5.2fV  mgr=%5.1fC\n", sample, bus_v, mgr_c);

        for (int n = 1; n <= cosystem::kSlotCount; ++n) {
            const auto slot = pm.slot(n);
            const auto v = COSYSTEM_TRY(slot.voltage_V());
            const auto i = COSYSTEM_TRY(slot.current_A());
            const auto p = COSYSTEM_TRY(slot.power_W());
            const auto t = COSYSTEM_TRY(slot.temperature_C());
            if (!v && !i && !p && !t) {
                continue;
            }
            std::printf("     slot %d (%-16s):", n,
                        std::string(cosystem::to_string(COSYSTEM_TRY(slot.state()))).c_str());
            print_opt("V", v, "V");
            print_opt("I", i, "A");
            print_opt("P", p, "W");
            print_opt("T", t, "C");
            std::printf("\n");
        }
        std::this_thread::sleep_for(kSamplePeriod);
    }
    return {};
}

cosystem::VoidResult run(std::string_view nic, std::uint16_t position) {
    auto& system = cosystem::System::instance();

    cosystem::Interface* interface = COSYSTEM_TRY(system.add_interface(kCycleTimeUs, nic));
    cosystem::PowerManager* pm =
        COSYSTEM_TRY(interface->add_device<cosystem::PowerManager>({.position = position}));

    COSYSTEM_TRY(system.start());

    const cosystem::VoidResult printed = print_samples(*pm);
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
            std::cerr << "power_manager_example: POSITION must be a number, not '" << text << "'\n";
            return 2;
        }
    }

    if (const cosystem::VoidResult result = run(nic, position); !result) {
        std::cerr << "power_manager_example: " << cosystem::describe(result.error()) << '\n';
        return 1;
    }
    return 0;
}
