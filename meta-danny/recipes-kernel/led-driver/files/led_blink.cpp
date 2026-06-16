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
using namespace std;

std::atomic<bool> stop_flag(false);

void stop_program(int sig) {
    stop_flag = true;
}

void act_thread_func(int fd) {
    auto next = chrono::steady_clock::now();
    while (!stop_flag) {
        ioctl(fd, LED_ACT_ON);
        next += chrono::milliseconds(1000);
        this_thread::sleep_until(next);

        ioctl(fd, LED_ACT_OFF);
        next += chrono::milliseconds(1000);
        this_thread::sleep_until(next);
    }
}

void pwr_thread_func(int fd) {
    auto next = chrono::steady_clock::now();
    while (!stop_flag) {
        ioctl(fd, LED_PWR_ON);
        next += chrono::milliseconds(2000);
        this_thread::sleep_until(next);

        ioctl(fd, LED_PWR_OFF);
        next += chrono::milliseconds(2000);
        this_thread::sleep_until(next);
    }
}

int main(){
    int fd = open("/dev/led", O_RDWR);
    if (fd < 0) {
        perror("open /dev/led");
        return 1;
    }   
    signal(SIGINT,  stop_program);
    std::thread act_on_thread(act_thread_func, fd);
    std::thread pwr_on_thread(pwr_thread_func, fd);


    act_on_thread.join();
    pwr_on_thread.join();

    close(fd);
    return 0;
}