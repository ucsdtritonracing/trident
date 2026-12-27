#include "platform/can/can_host.h"

#include "platform/can/can.h"

#include <cstdio>
#include <zmq.hpp>

namespace Platform::Can {

bool HostPeripheral::Start(zmq::context_t& zmq_ctx,
                           const std::string& pub_endpoint,
                           const std::string& sub_endpoint) {
    sub_socket = zmq::socket_t{zmq_ctx, zmq::socket_type::sub};
    pub_socket = zmq::socket_t{zmq_ctx, zmq::socket_type::pub};

    if (pub_endpoint.empty() || sub_endpoint.empty()) {
        return false;
    }

    try {
        sub_socket.set(zmq::sockopt::subscribe, "");
        pub_socket.bind(pub_endpoint);
        sub_socket.connect(sub_endpoint);
    } catch (const zmq::error_t& e) {
        fprintf(stderr, "Failed to start CAN (send %s, receive %s): %s\n",
                pub_endpoint.c_str(), sub_endpoint.c_str(), e.what());
        return false;
    }

    return true;
}

SendStatus HostPeripheral::Send(const Message& message) {
    if (message.length > MAX_CAN_DATA_LENGTH) {
        return SendStatus::ERROR;
    }
    zmq::send_result_t result;
    try {
        result =
            pub_socket.send(zmq::buffer(message.data, message.length), zmq::send_flags::dontwait);
    } catch (const zmq::error_t&) {
        return SendStatus::ERROR;
    }

    if (result) {
        return SendStatus::QUEUED;
    }
    return SendStatus::QUEUE_FULL;
}

PollStatus HostPeripheral::Poll(Message& out) {
    zmq::message_t received;
    zmq::recv_result_t result;

    try {
        result = sub_socket.recv(received, zmq::recv_flags::dontwait);
    } catch (const zmq::error_t&) {
        return PollStatus::ERROR;
    }

    if (!result) {
        return PollStatus::EMPTY;
    }

    if (received.size() > MAX_CAN_DATA_LENGTH) {
        return PollStatus::ERROR;
    }

    out.id = 0;
    out.extended = false;
    out.length = static_cast<uint8_t>(received.size());
    for (size_t i = 0; i < received.size(); i++) {
        out.data[i] = static_cast<const uint8_t*>(received.data())[i];
    }
    return PollStatus::NEW_MESSAGE;
}

PeripheralStatus HostPeripheral::GetStatus() const { return {.bus_state = BusState::BUS_OFF}; }

} // namespace Platform::Can
