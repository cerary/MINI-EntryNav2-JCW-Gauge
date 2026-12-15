#ifndef JCW_BOOST_HPP
#define JCW_BOOST_HPP
#include "app.hpp"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

namespace ga {
namespace boost {
static pthread_t thread;
static bool started, stopping;
static sockaddr_in gateway;

inline bool transfer(int fd, unsigned char* bytes, size_t size, bool writing, unsigned long start) {
    while (size) {
        unsigned long elapsed = (unsigned long)monoMs() - start;
        if (elapsed >= 250) return false;
        pollfd item = {fd, (short)(writing ? POLLOUT : POLLIN), 0};
        if (poll(&item, 1, 250 - elapsed) <= 0) return false;
        int flags = 0;
#ifdef MSG_NOSIGNAL
        flags = MSG_NOSIGNAL;
#endif
        ssize_t count = writing ? send(fd, bytes, size, flags) : recv(fd, bytes, size, 0);
        if (count <= 0) return false;
        bytes += count;
        size -= count;
    }
    return true;
}

enum Result { failed, refused, received };

inline Result readPressure(int fd, unsigned did, double divisor, double& pressure) {
    unsigned char high = did >> 8, low = did & 255;
    unsigned char request[] = {0,0,0,5,0,1,0xf4,0x12,0x22,high,low};
    unsigned long start = monoMs();
    if (!transfer(fd, request, sizeof request, true, start)) return failed;
    for (;;) {
        unsigned char header[6], body[4096];
        if (!transfer(fd, header, sizeof header, false, start)) return failed;
        unsigned length = header[2] * 256 + header[3];
        if (header[0] || header[1] || length > sizeof body) return failed;
        if (!transfer(fd, body, length, false, start)) return failed;
        unsigned type = header[4] * 256 + header[5];
        if (type == 0x12) {
            unsigned char alive[] = {0,0,0,2,0,0x13,0,0xf4};
            if (!transfer(fd, alive, sizeof alive, true, start)) return failed;
        }
        if (type != 1 || length < 5 || body[0] != 0x12 || body[1] != 0xf4) continue;
        if (body[2] == 0x7f && body[3] == 0x22 && body[4] != 0x78) return refused;
        if (body[2] != 0x62 || body[3] != high || body[4] != low) continue;
        if (length != 7) return failed;
        pressure = (body[5] * 256 + body[6]) / divisor;
        return received;
    }
}

inline bool connectGateway(int fd) {
#ifdef SO_NOSIGPIPE
    int enabled = 1;
    setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof enabled);
#endif
    if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0) return false;
    if (connect(fd, (sockaddr*)&gateway, sizeof gateway) == 0) return true;
    if (errno != EINPROGRESS) return false;
    pollfd item = {fd, POLLOUT, 0};
    int error = 0;
    socklen_t size = sizeof error;
    return poll(&item, 1, 250) > 0 && getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &size) == 0 && !error;
}

inline bool active() {
    MutexLock lock(g_dataMutex);
    return !stopping && g_state.visible == 0;
}

inline bool sample(int fd, bool& useTarget) {
    double ambient, absolute, target = 0;
    if (readPressure(fd, 0x4201, 256, ambient) != received || ambient < 50 || ambient > 115) return false;
    if (!active() || readPressure(fd, 0x4205, 128, absolute) != received || absolute < 20 || absolute > 450) return false;
    long stamp = monoMs();
    Result result = refused;
    if (useTarget && active()) {
        result = readPressure(fd, 0x4ab0, 256, target);
        if (result != received) useTarget = false;
    }
    MutexLock lock(g_dataMutex);
    if (stopping || g_state.visible != 0) return false;
    AppState& state = g_state;
    state.boostAt = stamp;
    state.boostBar = (absolute - ambient) / 100;
    state.targetBar = (target - ambient) / 100;
    state.hasTarget = result == received && target >= 20 && target < 255.99;
    if (state.boostBar > state.peakBar) state.peakBar = state.boostBar;
    state.hasBoost = true;
    return result != failed;
}

inline void* run(void*) {
    int fd = -1;
    bool useTarget = true;
    unsigned delay = 0;
    for (;;) {
        {
            MutexLock lock(g_dataMutex);
            if (stopping) break;
        }
        if (!active()) {
            if (fd >= 0) close(fd);
            fd = -1;
            delay = 0;
        } else if (delay) {
            --delay;
        } else if (fd < 0) {
            fd = socket(AF_INET, SOCK_STREAM, 0);
            if (fd < 0 || !connectGateway(fd)) {
                if (fd >= 0) close(fd);
                fd = -1;
                delay = 50;
            }
        } else if (!sample(fd, useTarget)) {
            close(fd);
            fd = -1;
            delay = 50;
        } else {
            delay = 3;
        }
        usleep(50000);
    }
    if (fd >= 0) close(fd);
    return NULL;
}

inline void stop() {
    if (!started) return;
    {
        MutexLock lock(g_dataMutex);
        stopping = true;
    }
    pthread_join(thread, NULL);
    started = false;
}

inline void start() {
    stop();
    FILE* config = fopen(GAUGE_DATA_DIR "/boost-gateway.txt", "r");
    if (!config) return;
    char address[32], extra;
    int fields = fscanf(config, "%31s %c", address, &extra);
    fclose(config);
    gateway.sin_family = AF_INET;
    gateway.sin_port = htons(6801);
    if (fields != 1 || inet_pton(AF_INET, address, &gateway.sin_addr) != 1) return;
    if ((ntohl(gateway.sin_addr.s_addr) >> 16) != 0xa9fe) return;
    stopping = false;
    started = pthread_create(&thread, NULL, run, NULL) == 0;
    MutexLock lock(g_dataMutex);
    g_state.boostEnabled = started;
}
}
}
#endif
