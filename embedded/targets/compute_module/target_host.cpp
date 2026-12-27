#include <cstdlib>
#include <cstdio>
#include <string>

#include "targets/compute_module/target.h"
#include "platform/can/can_host.h"
#include "platform/i2c/i2c_host.h"
#include "platform/clock/clock_host.h"

#include <zmq.hpp>
#include <CLI/CLI.hpp>

// Store the peripheral instances in a private namespace.
// Limits peripheral access to Target::peripherals below.
namespace {

struct CanPorts {
    int send;
    int receive;
};

constexpr CanPorts CAN1_PORTS{.send = 8053, .receive = 8057};
constexpr CanPorts CAN2_PORTS{.send = 8054, .receive = 8058};

std::string MakeAddress(int port) { return "tcp://localhost:" + std::to_string(port); }

zmq::context_t zmq_ctx{1};

Platform::Can::HostPeripheral host_can1{};
Platform::Can::HostPeripheral host_can2{};
Platform::I2c::HostPeripheral host_i2c{};
Platform::Clock::HostPeripheral host_clock{};

} // namespace

namespace Target {

constinit Peripherals peripherals{
    .can1 = host_can1,
    .can2 = host_can2,
    .i2c = host_i2c,
    .clock = host_clock,
};

void Init(int argc, char* argv[]) {
    CLI::App app;

    int port_offset{};
    app.add_option("--port-offset", port_offset, "Offset for ZMQ ports")
        ->check(CLI::Range(0, 1000));

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& e) {
        int parser_exit_code = app.exit(e);
        std::exit(parser_exit_code);
    }

    if (!host_can1.Start(zmq_ctx,
                    MakeAddress(CAN1_PORTS.send + port_offset),
                    MakeAddress(CAN1_PORTS.receive + port_offset))) {
        fprintf(stderr, "Failed to start CAN1. Check for port conflicts.\n");
        std::exit(EXIT_FAILURE);
    }
    if (!host_can2.Start(zmq_ctx,
                    MakeAddress(CAN2_PORTS.send + port_offset),
                    MakeAddress(CAN2_PORTS.receive + port_offset))) {
        fprintf(stderr, "Failed to start CAN2. Check for port conflicts.\n");
        std::exit(EXIT_FAILURE);
    }

    printf("Host port offset: %d\n", port_offset);
    printf("Running on host!\n");
}

} // namespace Target
