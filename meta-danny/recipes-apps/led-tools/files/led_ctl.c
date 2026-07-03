#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "/run/led-daemon.sock"

int main(int argc, char *argv[]) {
    if (argc < 2) { fprintf(stderr, "usage: led-ctl <CMD>\n"); return 1; }

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    struct sockaddr_un addr = {};
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("connect"); return 1;
    }

    char buf[256] = {};
    for (int i = 1; i < argc; i++) {
        if (i > 1) strcat(buf, " ");
        strcat(buf, argv[i]);
    }
    strcat(buf, "\n");
    write(fd, buf, strlen(buf));

    char resp[128] = {};
    read(fd, resp, sizeof(resp) - 1);
    printf("%s", resp);

    close(fd);
    return 0;
}
