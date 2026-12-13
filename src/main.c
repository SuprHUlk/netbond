#include <stdio.h>
#include <ifaddrs.h>
#include <arpa/inet.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>

#include "common.h"

void discover_ifaces(struct iface ifaces[]) {
    struct ifaddrs *addrs;
    if (getifaddrs(&addrs) == -1) {
        perror("getifaddrs");
        return;
    }

    int cnt = 0;

    for (struct ifaddrs *addr = addrs; addr != NULL; addr = addr->ifa_next) {
        if (addr->ifa_addr && addr->ifa_addr->sa_family == AF_INET) {
            char ip[INET_ADDRSTRLEN];
            const struct sockaddr_in *address =
                (const struct sockaddr_in *)addr->ifa_addr;
            if (inet_ntop(AF_INET, &address->sin_addr, ip, sizeof(ip)) == NULL) {
                perror("inet_ntop");
                freeifaddrs(addrs);
                return;
            }
            
            if(strcmp(addr->ifa_name, "eth0") == 0 || strcmp(addr->ifa_name, "wlan0") == 0) {
                snprintf(ifaces[cnt].name, sizeof(ifaces[cnt].name), "%s", addr->ifa_name);
                memcpy(ifaces[cnt].ip, ip, 16);
                cnt++;
            }
            
            
        }
    }

    freeifaddrs(addrs);
}

int main() {

    struct iface ifaces[2] = {0};
    struct sockfd sockfds[2] = {0};
    
    discover_ifaces(ifaces);

    for(int i=0; i < (int)(sizeof(ifaces)/ sizeof(ifaces[0])); i++) {
        int sockfd = socket(AF_INET, SOCK_STREAM, 0);
        if (sockfd == -1) {
            perror("socket");
        }
        if (setsockopt(sockfd, SOL_SOCKET, SO_BINDTODEVICE, ifaces[i].name, strlen(ifaces[i].name)) == -1) {
            perror("setsockopt");
            printf("%s %s \n", ifaces[i].ip, ifaces[i].name);
            return 0;
        }

        sockfds[i].fd = sockfd;
        sockfds[i].iface = ifaces[i];
    }

    for(int i=0; i<2; i++) {
        printf("%d \n", sockfds[i].fd);
    }

    struct addrinfo hints = {0};
    struct addrinfo *result = NULL;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    getaddrinfo("api.ipify.org", "80", &hints, &result);

    // struct addrinfo *res_ptr = result;

int connected[2] = {0};

for (int i = 0; i < 2; i++) {
    for (struct addrinfo *res = result;
         res != NULL;
         res = res->ai_next) {

        if (connect(sockfds[i].fd,
                    res->ai_addr,
                    res->ai_addrlen) == 0) {

            connected[i] = 1;
            printf("Connected: %s\n", sockfds[i].iface.name);
            break;
        }

        perror("connect");
    }
}

for (int i = 0; i < 2; i++) {
    if (!connected[i])
        continue;

    const char *request =
        "GET / HTTP/1.1\r\n"
        "Host: api.ipify.org\r\n"
        "Connection: close\r\n"
        "\r\n";

    ssize_t sent = send(sockfds[i].fd,
                        request, strlen(request), 0);

    if (sent == -1) {
        perror("send");
        continue;
    }

    char buffer[1024];
    ssize_t received;

    while ((received = recv(sockfds[i].fd,
                            buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[received] = '\0';
        printf("[%s] %s", sockfds[i].iface.name, buffer);
    }

    printf("\n");
}

    return 0;
}







