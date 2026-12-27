/* SPDX-License-Identifier: LGPL-2.1+ */

#include <pthread.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

#include "sd-bus.h"

#include "bus-internal.h"
#include "fd-util.h"
#include "string-util.h"

static const char payload[] = "passed through the bus";

static void check_peer_pid(sd_bus *bus) {
        _cleanup_(sd_bus_creds_unrefp) sd_bus_creds *creds = NULL;
        pid_t pid = 0;

        assert_se(sd_bus_get_owner_creds(bus, SD_BUS_CREDS_PID, &creds) >= 0);
        assert_se(sd_bus_creds_get_pid(creds, &pid) >= 0);
        assert_se(pid == getpid());
}

static void *server(void *p) {
        int *socket_fd = p;
        _cleanup_(sd_bus_unrefp) sd_bus *bus = NULL;
        sd_id128_t id;
        bool quit = false;

        assert_se(sd_id128_randomize(&id) >= 0);
        assert_se(sd_bus_new(&bus) >= 0);
        assert_se(sd_bus_set_fd(bus, *socket_fd, *socket_fd) >= 0);
        assert_se(sd_bus_set_server(bus, 1, id) >= 0);
        assert_se(sd_bus_negotiate_fds(bus, true) >= 0);
        assert_se(sd_bus_start(bus) >= 0);

        while (!quit) {
                _cleanup_(sd_bus_message_unrefp) sd_bus_message *m = NULL, *reply = NULL;
                int r = sd_bus_process(bus, &m);

                assert_se(r >= 0);
                if (r == 0) {
                        assert_se(sd_bus_wait(bus, (uint64_t) -1) >= 0);
                        continue;
                }
                if (!m || !sd_bus_message_is_method_call(m, "org.freedesktop.systemd.test", "ReadFd"))
                        continue;

                check_peer_pid(bus);

                int fd = -1;
                char buf[sizeof(payload)] = {};
                assert_se(sd_bus_message_read_basic(m, 'h', &fd) >= 0);
                assert_se(read(fd, buf, sizeof(buf) - 1) == (ssize_t) sizeof(buf) - 1);

                assert_se(sd_bus_message_new_method_return(m, &reply) >= 0);
                assert_se(sd_bus_message_append(reply, "s", buf) >= 0);
                assert_se(sd_bus_send(bus, reply, NULL) >= 0);
                quit = true;
        }

        sd_bus_flush(bus);
        return NULL;
}

int main(void) {
        _cleanup_(sd_bus_message_unrefp) sd_bus_message *m = NULL, *reply = NULL;
        _cleanup_(sd_bus_unrefp) sd_bus *bus = NULL;
        int sockets[2];
        _cleanup_close_pair_ int pipefd[2] = { -1, -1 };
        const char *text = NULL;
        pthread_t thread;

        assert_se(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) >= 0);
        assert_se(pipe(pipefd) >= 0);
        assert_se(write(pipefd[1], payload, sizeof(payload) - 1) == (ssize_t) sizeof(payload) - 1);

        assert_se(pthread_create(&thread, NULL, server, &sockets[0]) == 0);

        assert_se(sd_bus_new(&bus) >= 0);
        assert_se(sd_bus_set_fd(bus, sockets[1], sockets[1]) >= 0);
        assert_se(sd_bus_negotiate_fds(bus, true) >= 0);
        assert_se(sd_bus_start(bus) >= 0);
        check_peer_pid(bus);

        assert_se(sd_bus_message_new_method_call(bus, &m, "org.freedesktop.systemd.test", "/",
                                                 "org.freedesktop.systemd.test", "ReadFd") >= 0);
        assert_se(sd_bus_message_append(m, "h", pipefd[0]) >= 0);
        assert_se(sd_bus_call(bus, m, 0, NULL, &reply) >= 0);
        assert_se(sd_bus_message_read(reply, "s", &text) >= 0);
        assert_se(strcmp(text, payload) == 0);

        assert_se(pthread_join(thread, NULL) == 0);
        return EXIT_SUCCESS;
}
