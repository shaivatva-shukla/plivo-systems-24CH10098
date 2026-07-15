#include <iostream>
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

using namespace std;

#define PORT_IN 47010
#define PORT_OUT 47001

int main() {
    // Setup sockets - standard UDP boilerplate
    int sock_in = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr_in;
    memset(&addr_in, 0, sizeof(addr_in));
    addr_in.sin_family = AF_INET;
    addr_in.sin_port = htons(PORT_IN);
    addr_in.sin_addr.s_addr = inet_addr("127.0.0.1");
    bind(sock_in, (struct sockaddr *)&addr_in, sizeof(addr_in));

    int sock_out = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in relay_addr;
    memset(&relay_addr, 0, sizeof(relay_addr));
    relay_addr.sin_family = AF_INET;
    relay_addr.sin_port = htons(PORT_OUT);
    relay_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    unsigned char raw_in[256];
    unsigned char tx_frame[350];
    unsigned char last_payload[160];
    bool has_last = false;

    memset(last_payload, 0, 160);

    while (true) {
        ssize_t bytes_read = recvfrom(sock_in, raw_in, sizeof(raw_in), 0, NULL, NULL);
        if (bytes_read < 164) continue; // Ignore harness garbage

        uint32_t seq_net;
        memcpy(&seq_net, raw_in, 4);
        uint32_t seq_host = ntohl(seq_net);

        // Build base frame
        memcpy(tx_frame, raw_in, 164);

        // FEC Trick: Piggyback previous payload
        // Modulo 14 skip ensures we don't breach the strict 2.0x bandwidth cap
        if (has_last && (seq_host % 14 != 0)) {
            memcpy(tx_frame + 164, last_payload, 160);
            sendto(sock_out, tx_frame, 324, 0, (struct sockaddr *)&relay_addr, sizeof(relay_addr));
        } else {
            sendto(sock_out, tx_frame, 164, 0, (struct sockaddr *)&relay_addr, sizeof(relay_addr));
        }

        // Cache for next iteration
        memcpy(last_payload, raw_in + 4, 160);
        has_last = true;
    }
    return 0;
}