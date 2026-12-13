/**
 * @file     main.c
 * @brief    Portable Ring 3 block device IPC server (/dev/blk)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "blk_backend.h"
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/blk.h>
#include <sys/ipc.h>

/* need:: COMP_IPC_0015 */

static int register_name(const char *path, int chanid) {
    int conn = (int)OpenConnection(1u, 1u);
    if (conn < 0) {
        return -1;
    }
    name_msg_t msg = {0};
    name_reply_t rep = {0};
    msg.type = NAME_MSG_ATTACH;
    msg.chanid = (uint32_t)chanid;
    strncpy(msg.path, path, NAME_MAX_PATH - 1u);
    long r = SendMsg(conn, &msg, sizeof(msg), &rep, sizeof(rep));
    (void)CloseConnection(conn);
    return (r < 0 || rep.err != 0) ? -1 : 0;
}

int main(void) {
    if (blk_backend_init() != 0) {
        printf("[blkdrv] no block device found (idle)\n");
        return 0;
    }

    int svc_chan = (int)CreateChannel();
    if (svc_chan < 0 || register_name("/dev/blk", svc_chan) != 0) {
        printf("[FAIL] blkdrv failed to register /dev/blk\n");
        return 1;
    }
    printf("[OK] blkdrv registered /dev/blk\n");

    static blk_req_t req;
    static blk_rep_t rep;
    ipc_recv_info_t info = {0};
    for (;;) {
        memset(&req, 0, sizeof(req));
        memset(&rep, 0, sizeof(rep));
        long msgid =
            ReceiveMsg(svc_chan, &req, offsetof(blk_req_t, data), &info);
        if (msgid <= 0) {
            continue;
        }
        rep.sector_size = BLK_SECTOR_SIZE;
        rep.num_sectors = blk_backend_capacity();
        if (req.op == BLK_OP_INFO) {
            rep.err = 0;
            rep.irq_count = blk_backend_irq_count();
            rep.flush_count = blk_backend_flush_count();
            (void)ReplyMsg((int)msgid, &rep, offsetof(blk_rep_t, data));
            continue;
        }
        if (req.op == BLK_OP_FLUSH) {
            int rc = blk_backend_flush();
            rep.err = rc;
            rep.irq_count = blk_backend_irq_count();
            rep.flush_count = blk_backend_flush_count();
            (void)ReplyMsg((int)msgid, &rep, offsetof(blk_rep_t, data));
            continue;
        }
        if (req.op == BLK_OP_READ) {
            int rc = blk_backend_io(0, req.lba, req.count, rep.data);
            rep.err = rc;
            rep.irq_count = blk_backend_irq_count();
            rep.flush_count = blk_backend_flush_count();
            rep.bytes = (rc == 0) ? (req.count * BLK_SECTOR_SIZE) : 0u;
            ipc_iov_t iov = {
                .base = &rep,
                .len = offsetof(blk_rep_t, data) + rep.bytes,
            };
            (void)WriteMsgV((int)msgid, 0u, &iov, 1u);
            (void)ReplyMsg((int)msgid, NULL, 0u);
            continue;
        }
        if (req.op == BLK_OP_WRITE) {
            size_t want = (size_t)req.count * BLK_SECTOR_SIZE;
            int rc = -EINVAL;
            if (req.count > 0u && req.count <= BLK_MAX_SECTORS) {
                ipc_iov_t iov = {.base = req.data, .len = want};
                long got =
                    ReadMsgV((int)msgid, offsetof(blk_req_t, data), &iov, 1u);
                if (got == (long)want) {
                    rc = blk_backend_io(1, req.lba, req.count, req.data);
                } else {
                    rc = -EFAULT;
                }
            }
            rep.err = rc;
            rep.irq_count = blk_backend_irq_count();
            rep.flush_count = blk_backend_flush_count();
            rep.bytes = (rc == 0) ? (uint32_t)want : 0u;
            (void)ReplyMsg((int)msgid, &rep, offsetof(blk_rep_t, data));
            continue;
        }
        rep.err = -EINVAL;
        (void)ReplyMsg((int)msgid, &rep, offsetof(blk_rep_t, data));
    }
}
