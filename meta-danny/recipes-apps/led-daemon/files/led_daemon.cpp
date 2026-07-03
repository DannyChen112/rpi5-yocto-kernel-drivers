#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "led_ioctl.h"
#include <atomic>
#include <thread>
#include <chrono>
#include <csignal>
#include <cerrno>
#include <cstdlib>
#include <sys/socket.h>
#include <sys/un.h>

using namespace std;

#define SOCKET_PATH "/run/led-daemon.sock"

struct LedState {
    std::atomic<int>  act_ms{1000};
    std::atomic<int>  pwr_ms{2000};
    std::atomic<bool> running{false};
    std::atomic<bool> quit{false};
};

static LedState* g_state = nullptr;
void signal_handler(int) {
    if (g_state) g_state->quit = true;
}

void act_thread_func(int fd, LedState& state) {
    auto next = chrono::steady_clock::now();
    while (!state.quit.load()) {
        if (!state.running.load()) {
            ioctl(fd, LED_ACT_OFF);
            next += chrono::milliseconds(50);
            this_thread::sleep_until(next);
            continue;
        }
        int ms = state.act_ms.load();
        ioctl(fd, LED_ACT_ON);
        next += chrono::milliseconds(ms);
        this_thread::sleep_until(next);

        ioctl(fd, LED_ACT_OFF);
        next += chrono::milliseconds(ms);
        this_thread::sleep_until(next);
    }
}

void pwr_thread_func(int fd, LedState& state) {
    auto next = chrono::steady_clock::now();
    while (!state.quit.load()) {
        if (!state.running.load()) {
            ioctl(fd, LED_PWR_OFF);
            next += chrono::milliseconds(50);
            this_thread::sleep_until(next);
            continue;
        }
        int ms = state.pwr_ms.load();
        ioctl(fd, LED_PWR_ON);
        next += chrono::milliseconds(ms);
        this_thread::sleep_until(next);

        ioctl(fd, LED_PWR_OFF);
        next += chrono::milliseconds(ms);
        this_thread::sleep_until(next);
    }
}

void socket_loop(LedState& state) {
    int srv = socket(AF_UNIX, SOCK_STREAM, 0);
    if (srv < 0) { perror("socket"); return; }

    struct sockaddr_un addr = {};
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    unlink(SOCKET_PATH);
    if (bind(srv, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind"); close(srv); return;
    }
    if (listen(srv, 5) < 0) {
        perror("listen"); close(srv); return;
    }

    while (!state.quit.load()) {
        int client = accept(srv, nullptr, nullptr);
        if (client < 0) {
            if (errno == EINTR) continue;
            break;
        }
        char buf[128] = {};
        read(client, buf, sizeof(buf) - 1);

        if (strcmp(buf, "START\n") == 0) {
            state.running = true;
            write(client, "OK\n", 3);
        } else if (strcmp(buf, "STOP\n") == 0) {
            state.running = false;
            write(client, "OK\n", 3);
        } else if (strncmp(buf, "SET_ACT_MS ", 11) == 0) {
            int ms = atoi(buf + 11);
            if (ms > 0) { state.act_ms = ms; write(client, "OK\n", 3); }
            else         write(client, "ERR\n", 4);
        } else if (strncmp(buf, "SET_PWR_MS ", 11) == 0) {
            int ms = atoi(buf + 11);
            if (ms > 0) { state.pwr_ms = ms; write(client, "OK\n", 3); }
            else         write(client, "ERR\n", 4);
        } else if (strcmp(buf, "STATUS\n") == 0) {
            char resp[64];
            snprintf(resp, sizeof(resp), "act_ms=%d pwr_ms=%d running=%d\n",
                     state.act_ms.load(), state.pwr_ms.load(), (int)state.running.load());
            write(client, resp, strlen(resp));
        } else {
            write(client, "ERR\n", 4);
        }

        close(client);
    }

    close(srv);
    unlink(SOCKET_PATH);
}

int main() {
    int fd = open("/dev/led", O_RDWR);
    if (fd < 0) { perror("open /dev/led"); return 1; }

    LedState state;
    g_state = &state;
    signal(SIGINT,  signal_handler);
    signal(SIGTERM, signal_handler);

    std::thread act_on_thread(act_thread_func, fd, ref(state));
    std::thread pwr_on_thread(pwr_thread_func, fd, ref(state));

    socket_loop(state);
    state.quit = true;
    act_on_thread.join();
    pwr_on_thread.join();

    close(fd);
    return 0;
}
