#include "NetworkBase.h"

bool NetworkBase::send_packet(int sock, const std::vector<char>& payload) {
    int total_sent = 0;
    uint32_t length = payload.size();
    uint32_t net_length = htonl(payload.size());
    int total_size = 4 + length;

    std::vector<char> packet;
    packet.reserve(4 + length);

    // Add prefix
    packet.insert(packet.end(), (char*)&net_length, (char*)&net_length + 4);

    // Add payload
    packet.insert(packet.end(), payload.begin(), payload.end());

    while (total_sent < total_size) {
        int n = send(sock, packet.data() + total_sent, total_size - total_sent, 0);

        if (n > 0) {
            total_sent += n;
        } else if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // Socket not ready for writing, will resume next time
                break;
            } else {
                return false;
            }
        }
    }

    return true;
}

bool NetworkBase::receive_packet(int sock, PacketState& st, int connection_id) {

    // get size of data being received from socket
    if (st.reading_length) {
        int n = recv(sock, st.length_buffer + st.received_so_far, 4 - st.received_so_far, 0);

        if (n > 0) {
            st.received_so_far += n;

            if (st.received_so_far == 4) {
                st.reading_length = false;
                st.received_so_far = 0;

                uint32_t net_len;
                memcpy(&net_len, st.length_buffer, 4);
                uint32_t host_len = ntohl(net_len);

                st.expected_size = host_len;
                st.payload.resize(host_len);
            }

            return true;
        } 
        
        if (n == 0) {
            // disconnect
            return false;
        } 
        
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            return true;
        } 
        
        return false;
    } 

    if (!st.reading_length){ // this seems unnecessary, remove this if statement?
        // handle receiving payload
        int n = recv(sock, st.payload.data() + st.received_so_far, st.expected_size - st.received_so_far, 0);

        if (n > 0) {
            st.received_so_far += n;

            if (st.received_so_far == st.expected_size) {
                // all data received
                // implement process data function
                // temporary test here:
                // for (char c : temp.payload) {
                //     std::cout << c;
                // }

                // std::cout << "\nReceived from client: "
                //  << std::string(temp.payload.begin(),
                //     temp.payload.end()) << "\n";

                queue_packet(st.payload, connection_id);

                // reset packet state
                st.reading_length = true;
                st.expected_size = 0;
                st.received_so_far = 0;
                st.payload.clear();
            }

            return true;
        } 
        
        if (n == 0) {
            // disconnect
            return false;
        } 
        
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            return true;
        } 

        return false;

    }

    return true;
}

// default param -1 for client
void NetworkBase::queue_packet(const std::vector<char>& payload, int connection_id) {
    Message pkt;
    pkt.cmd = (NetCommand)payload[0];
    pkt.body.assign(payload.begin() + 1, payload.end());
    pkt.connection_id = connection_id;

    packet_queue.push_back(std::move(pkt));
}

bool NetworkBase::get_next_packet(Message& out) {
    if (packet_queue.empty()) {
        return false;
    }

    out = std::move(packet_queue.front());
    packet_queue.pop_front();

    return true;
}