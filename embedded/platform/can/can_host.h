#pragma once

#include "platform/can/can.h"

#include <zmq.hpp>
#include <string>

namespace Platform::Can {

class HostPeripheral : public Peripheral {
public:
    /**
     * @brief Start the host peripheral.
     *
     * @returns false if ZMQ context is invalid, or sockets fail to bind. Otherwise true.
     */
    bool Start(zmq::context_t& zmq_ctx,
               const std::string& pub_endpoint,
               const std::string& sub_endpoint);

    SendStatus Send(const Message& message) override;
    PollStatus Poll(Message& out) override;
    PeripheralStatus GetStatus() const override;

private:
    zmq::socket_t pub_socket;
    zmq::socket_t sub_socket;
};

} // namespace Platform::Can
