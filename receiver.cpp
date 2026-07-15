#include <iostream>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

using namespace std;

const int MAXN = 100005;
bool vis[MAXN]; // Tracking duplicates like a standard graph traversal

int main() {
    memset(vis, false, sizeof(vis));

    int sock_in = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr_in;
    memset(&addr_in, 0, sizeof(addr_in));
    addr_in.sin_family = AF_INET;
    addr_in.sin_port = htons(47002);
    addr_in.sin_addr.s_addr = inet_addr("127.0.0.1");
    bind(sock_in, (struct sockaddr *)&addr_in, sizeof(addr_in));

    int sock_out = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in player_addr;
    memset(&player_addr, 0, sizeof(player_addr));
    player_addr.sin_family = AF_INET;
    player_addr.sin_port = htons(47020);
    player_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    unsigned char rx_buf[512];
    unsigned char recovery_buf[164];

    while (true) {
        ssize_t bytes_read = recvfrom(sock_in, rx_buf, sizeof(rx_buf), 0, NULL, NULL);
        if (bytes_read < 164) continue;

        uint32_t curr_seq_net;
        memcpy(&curr_seq_net, rx_buf, 4);
        uint32_t curr_seq = ntohl(curr_seq_net);

        // 1. Process primary frame directly
        if (curr_seq < MAXN && !vis[curr_seq]) {
            vis[curr_seq] = true;
            sendto(sock_out, rx_buf, 164, 0, (struct sockaddr *)&player_addr, sizeof(player_addr));
        }

        // 2. Extract and process piggybacked frame (FEC)
        if (bytes_read >= 324 && curr_seq > 0) {
            uint32_t prev_seq = curr_seq - 1;
            
            if (prev_seq < MAXN && !vis[prev_seq]) {
                vis[prev_seq] = true;
                
                uint32_t prev_seq_net = htonl(prev_seq);
                memcpy(recovery_buf, &prev_seq_net, 4);
                memcpy(recovery_buf + 4, rx_buf + 164, 160);
                
                sendto(sock_out, recovery_buf, 164, 0, (struct sockaddr *)&player_addr, sizeof(player_addr));
            }
        }
    }
    return 0;
}