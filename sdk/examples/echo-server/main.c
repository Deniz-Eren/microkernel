/**
 * @file     main.c
 * @brief    Standalone Ring 3 IPC echo server example for microkernel-dev SDK
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/microkernel.h>

#define EXAMPLE_DEV_PATH "/dev/example_echo"

int main(void) {
    int chanid = (int)CreateChannel();
    if (chanid < 0) {
        printf("example_echo: CreateChannel failed (%d)\n", chanid);
        return 1;
    }

    /* Register with sysproc name service (PID 1, channel 1). */
    int nconn = (int)OpenConnection(1, 1);
    if (nconn < 0) {
        printf("example_echo: OpenConnection failed (%d)\n", nconn);
        (void)DestroyChannel(chanid);
        return 1;
    }

    name_msg_t nm;
    memset(&nm, 0, sizeof(nm));
    nm.type = NAME_MSG_ATTACH;
    nm.chanid = (uint32_t)chanid;
    memcpy(nm.path, EXAMPLE_DEV_PATH, sizeof(EXAMPLE_DEV_PATH));

    name_reply_t nr;
    memset(&nr, 0, sizeof(nr));
    long sr = SendMsg(nconn, &nm, sizeof(nm), &nr, sizeof(nr));
    (void)CloseConnection(nconn);
    if (sr < 0 || nr.err != 0) {
        printf("example_echo: register failed (err=%d)\n", nr.err);
        (void)DestroyChannel(chanid);
        return 1;
    }

    echo_msg_t req;
    char rep[96];
    ipc_recv_info_t info;
    for (;;) {
        memset(&req, 0, sizeof(req));
        memset(&info, 0, sizeof(info));
        long msgid = ReceiveMsg(chanid, &req, sizeof(req), &info);
        if (msgid <= 0) {
            continue;
        }
        req.text[sizeof(req.text) - 1] = '\0';
        int n = snprintf(rep, sizeof(rep), "ECHO:%u:%s", req.seq, req.text);
        if (n < 0) {
            rep[0] = '\0';
            n = 0;
        } else if ((size_t)n >= sizeof(rep)) {
            n = (int)(sizeof(rep) - 1u);
        }
        (void)ReplyMsg((int)msgid, rep, (size_t)n + 1u);
    }
}
