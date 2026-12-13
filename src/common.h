struct iface {
    char name[32];
    char ip[INET_ADDRSTRLEN];
};

struct sockfd {
    int fd;
    struct iface iface;
};