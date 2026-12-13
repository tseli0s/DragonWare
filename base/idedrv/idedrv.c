/**********************************************************************
 * FILE: idedrv.c
 * PURPOSE: IDE/ATA userspace disk driver entry point
 * PROJECT: DragonWare Base System
 * DATE: 08-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#include <ipc86.h>
#include <kernelapi.h>
#include <kerneltypes.h>
#include <macros.h>
#include <message.h>
#include <object.h>
#include <object/port_object.h>
#include <object/section_object.h>
#include <object/thread_object.h>
#include <stdckdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "idedrv/ctrl.h"
#include "idedrv/protocol.h"
#include "idedrv/rw.h"
#include "identify.h"
#include "portdef.h"

/* I should really implement malloc guys */
static struct __data {
        int whoami;
} thread_data[2];

typedef struct _ATADevice {
        IdentifyData id;
} ATADevice;
static ATADevice devs[4];

/* typedef feels confusing here also yes i gotta implement malloc immediately */
static struct VolumeListenerData {
        LBA    base, len;
        Handle volmgr;
        Handle atabus;
        int    master;
        int    dev;
} volume_listener_data[64];
static Size vld_index = 0;

static inline void die(const char *msg) {
        printf("idedrv: fatal error: %s\n", msg);
        exit(EXIT_FAILURE);
}

static void VolumeListener(void *data) {
        struct VolumeListenerData this = *(struct VolumeListenerData *)data;
        Handle recv                    = CreatePort(nullptr);
        if (recv < 0) {
                Message error             = {0};
                error.header.protocol     = BLOCKDRV_PROTOCOL_V0;
                error.header.reply_handle = -1;
                SendMessage(this.volmgr, &error, SIZE_OF_MESSAGE(error));
                return;
        }
        Message response             = {0};
        response.header.protocol     = BLOCKDRV_PROTOCOL_V0;
        response.header.reply_handle = recv;

        LBA  lastlba;
        bool fail = ckd_add(&lastlba, this.base, this.len);
        if (fail) {
                /* XXX what do we do here? do we try to find the upmost non overflowing bound or
                 * just keep this behaviour forever? */
                puts("idedrv: internal driver bug: upmost LBA calculation overflowed");
                response.header.reply_handle = -1;
        }
        SendMessage(this.volmgr, &response, SIZE_OF_MESSAGE(response));
        if (fail) return;

        Message m;
        while (true) {
                if (ReceiveMessage(recv, &m) != STATUS_OK) continue;
                if (m.header.protocol != BLOCKDRV_PROTOCOL_V0) continue;

                switch (m.header.type) {
                        case BLOCKDRV_READ_SECTOR: {
                                BlockDriverRequest   req;
                                BlockDriverReplyData reply_data = {
                                        BLOCKDRV_SUCCESS,
                                };
                                Handle shmem = -1;
                                memcpy(&req, m.payload.raw, sizeof(BlockDriverRequest));
                                if (_DWTranslateHandle(m.header.sender, req.shared_section,
                                                       &shmem) != STATUS_OK) {
                                        reply_data.reply = BLOCKDRV_INVALID_HANDLE;
                                        goto sendmsg;
                                }

                                void *base = nullptr;
                                if (MapMemorySection(shmem, &base) != STATUS_OK) {
                                        reply_data.reply = BLOCKDRV_OUT_OF_MEMORY;
                                        goto sendmsg;
                                }

                                u32 targetlba = 0;
                                if (ckd_add(&targetlba, req.lba, this.base)) {
                                        reply_data.reply = BLOCKDRV_BAD_PARAMETER;
                                        goto sendmsg;
                                }
                                int dev = (this.dev == 0) ? 0 : 2;
                                if (targetlba >= devs[dev].id.nsectors ||
                                    targetlba >= this.base + this.len) {
                                        reply_data.reply = BLOCKDRV_BAD_PARAMETER;
                                        goto sendmsg;
                                }

                                reply_data.reply = ReadFromDisk(this.atabus, this.dev, this.master,
                                                                targetlba, base);
                        sendmsg:
                                DeleteObject(shmem);
                                memcpy(m.payload.raw, &reply_data, sizeof(BlockDriverReplyData));
                                m.header.payload_length = sizeof(BlockDriverReplyData);

                                if (SendMessage(
                                            m.header.reply_handle, &m,
                                            sizeof(MessageHeader) + sizeof(BlockDriverReplyData)) !=
                                    STATUS_OK) {
                                        puts("idedrv: unable to send message reply");
                                        continue;
                                }
                                break;
                        }
                        case BLOCKDRV_WRITE_SECTOR: {
                                BlockDriverRequest   req;
                                BlockDriverReplyData reply_data = {
                                        BLOCKDRV_SUCCESS,
                                };
                                Handle shmem = -1;
                                memcpy(&req, m.payload.raw, sizeof(BlockDriverRequest));
                                if (_DWTranslateHandle(m.header.sender, req.shared_section,
                                                       &shmem) != STATUS_OK) {
                                        reply_data.reply = BLOCKDRV_INVALID_HANDLE;
                                        goto sendmsg2;
                                }

                                void *base = nullptr;
                                if (MapMemorySection(shmem, &base) != STATUS_OK) {
                                        reply_data.reply = BLOCKDRV_OUT_OF_MEMORY;
                                        goto sendmsg2;
                                }

                                u32 targetlba = 0;
                                if (ckd_add(&targetlba, req.lba, this.base)) {
                                        reply_data.reply = BLOCKDRV_BAD_PARAMETER;
                                        goto sendmsg2;
                                }
                                int dev = (this.dev == 0) ? 0 : 2;
                                if (targetlba >= devs[dev].id.nsectors ||
                                    targetlba >= this.base + this.len) {
                                        reply_data.reply = BLOCKDRV_BAD_PARAMETER;
                                        goto sendmsg2;
                                }

                                reply_data.reply = WriteToDisk(this.atabus, this.dev, this.master,
                                                               targetlba, ((void *)base));
                        sendmsg2:
                                DeleteObject(shmem);
                                memcpy(m.payload.raw, &reply_data, sizeof(BlockDriverReplyData));
                                m.header.payload_length = sizeof(BlockDriverReplyData);

                                if (SendMessage(
                                            m.header.reply_handle, &m,
                                            sizeof(MessageHeader) + sizeof(BlockDriverReplyData)) !=
                                    STATUS_OK) {
                                        puts("idedrv: unable to send message reply");
                                        continue;
                                }
                                break;
                        }
                        default:
                                break;
                }
                _DWYield();
        }
}

static void listener(void *data) {
        struct __data listener_data;
        memcpy(&listener_data, data, sizeof(struct __data));
        int         whoami    = listener_data.whoami;
        const char *busstr    = (whoami == 0) ? "primary" : "secondary";
        char        fmtbuf[6] = {0};
        snprintf(fmtbuf, sizeof(fmtbuf), "HD%d", whoami);

        Handle h    = CreatePort(fmtbuf);
        Handle irq  = CreatePort(nullptr);
        u32    irqn = (whoami == 0) ? 14 : 15;

        if (h < 0) {
                printf("warning: Cannot create listener port for %s bus, disabling access", busstr);
                return;
        }

        if (irq < 0) {
                /* TODO: Have a pure polling fallback here maybe */
                printf("warning: cannot create IRQ dispatch port for %s bus, "
                       "disabling access to bus",
                       busstr);
                goto fail;
        }

        if (BindIRQ(irq, irqn) != STATUS_OK) {
                printf("error: Cannot bind to IRQ %d", irqn);
                goto fail;
        }
        EnableINTRQ(whoami);

        Message m;
        while (true) {
                if (ReceiveMessage(h, &m) != STATUS_OK) continue;
                if (m.header.protocol != BLOCKDRV_PROTOCOL_V0) continue;

                /* ignoring request as we have no way to report back status */
                if (m.header.reply_handle < 0) continue;

                switch (m.header.type) {
                        case BLOCKDRV_READ_SECTOR: {
                                BlockDriverRequest   req;
                                BlockDriverReplyData reply_data = {
                                        BLOCKDRV_SUCCESS,
                                };
                                Handle shmem = -1;
                                memcpy(&req, m.payload.raw, sizeof(BlockDriverRequest));
                                if (_DWTranslateHandle(m.header.sender, req.shared_section,
                                                       &shmem) != STATUS_OK) {
                                        reply_data.reply = BLOCKDRV_INVALID_HANDLE;
                                        goto sendmsg;
                                }

                                void *base;
                                if (MapMemorySection(shmem, &base) != STATUS_OK) {
                                        DeleteObject(shmem);
                                        reply_data.reply = BLOCKDRV_OUT_OF_MEMORY;
                                        goto sendmsg;
                                }

                                reply_data.reply =
                                        ReadFromDisk(irq, whoami, req.master, (u32)req.lba, base);

                                DeleteObject(shmem);
                        sendmsg:
                                memcpy(m.payload.raw, &reply_data, sizeof(BlockDriverReplyData));
                                m.header.payload_length = sizeof(BlockDriverReplyData);

                                if (SendMessage(
                                            m.header.reply_handle, &m,
                                            sizeof(MessageHeader) + sizeof(BlockDriverReplyData)) !=
                                    STATUS_OK) {
                                        puts("idedrv: unable to send message reply");
                                        continue;
                                }
                                break;
                        }
                        case BLOCKDRV_WRITE_SECTOR: {
                                BlockDriverRequest   req;
                                BlockDriverReplyData reply_data = {
                                        BLOCKDRV_SUCCESS,
                                };
                                Handle shmem = -1;
                                memcpy(&req, m.payload.raw, sizeof(BlockDriverRequest));
                                if (_DWTranslateHandle(m.header.sender, req.shared_section,
                                                       &shmem) != STATUS_OK) {
                                        reply_data.reply = BLOCKDRV_INVALID_HANDLE;
                                        goto sendmsg2;
                                }

                                void *base = nullptr;
                                if (MapMemorySection(shmem, &base) != STATUS_OK) {
                                        reply_data.reply = BLOCKDRV_OUT_OF_MEMORY;
                                        goto sendmsg2;
                                }

                                reply_data.reply = WriteToDisk(irq, whoami, req.master,
                                                               (u32)req.lba, ((void *)base));

                                DeleteObject(shmem);
                        sendmsg2:
                                memcpy(m.payload.raw, &reply_data, sizeof(BlockDriverReplyData));
                                m.header.payload_length = sizeof(BlockDriverReplyData);

                                if (SendMessage(
                                            m.header.reply_handle, &m,
                                            sizeof(MessageHeader) + sizeof(BlockDriverReplyData)) !=
                                    STATUS_OK) {
                                        puts("idedrv: unable to send message reply");
                                        continue;
                                }
                                break;
                        }
                        case BLOCKDRV_REQUEST_VOLUME: {
                                Handle send = m.header.reply_handle;

                                if (vld_index < arraysize(volume_listener_data)) {
                                        BlockDriverVolumeRequest req;
                                        memcpy(&req, m.payload.raw,
                                               sizeof(BlockDriverVolumeRequest));

                                        /* LBA 0 is strictly reserved even if you're the fucking
                                         * president of the United States you cannot touch that */
                                        if (req.base < 1) {
                                                m.header.reply_handle = -1;
                                                goto reply;
                                        }

                                        /* once again, FIXME, support slave drives too */
                                        int dev = (whoami == 0) ? 0 : 2;
                                        LBA rangeend;
                                        if (ckd_add(&rangeend, req.base, req.len)) {
                                                m.header.reply_handle = -1;
                                                goto reply;
                                        }

                                        if (rangeend > devs[dev].id.nsectors) {
                                                m.header.reply_handle = -1;
                                                goto reply;
                                        }

                                        volume_listener_data[vld_index] =
                                                (struct VolumeListenerData){
                                                        .base   = req.base,
                                                        .len    = req.len,
                                                        .atabus = irq,
                                                        .master = 0,
                                                        .volmgr = send,
                                                        .dev    = whoami,
                                        };
                                        Handle thread;
                                        if (SpawnThread(VolumeListener,
                                                        &volume_listener_data[vld_index], &thread) ==
                                            STATUS_OK)
                                                vld_index++;
                                        else {
                                                m.header.reply_handle = -1;
                                                goto reply;
                                        }
                                        break;
                                } else
                                        m.header.reply_handle = -1;
                        reply:
                                SendMessage(send, &m, SIZE_OF_MESSAGE(m));
                                break;
                        }
                        default:
                                break;
                }
                _DWYield();
        }
fail:
        if (h >= 0) DeleteObject(h);
        if (irq >= 0) DeleteObject(irq);

        return;
}

int main(void) {
        const u16 ata_ports[] = {
                ATA_CTRL_PRIMARY,       ATA_CTRL_SECONDARY,     ATA_PRIMARY_BASE,
                ATA_SECONDARY_BASE,     ATA_PRIMARY_BASE + 1,   ATA_PRIMARY_BASE + 2,
                ATA_PRIMARY_BASE + 3,   ATA_PRIMARY_BASE + 4,   ATA_PRIMARY_BASE + 5,
                ATA_PRIMARY_BASE + 6,   ATA_PRIMARY_BASE + 7,   ATA_SECONDARY_BASE + 1,
                ATA_SECONDARY_BASE + 2, ATA_SECONDARY_BASE + 3, ATA_SECONDARY_BASE + 4,
                ATA_SECONDARY_BASE + 5, ATA_SECONDARY_BASE + 6, ATA_SECONDARY_BASE + 7,
        };
        if (_DWRequestPorts(ata_ports, sizeof(ata_ports) / sizeof(ata_ports[0])) != STATUS_OK)
                die("Cannot access ATA/IDE I/O ports, permission denied from the kernel.");

        int n = 0;
        for (int bus = 0; bus <= 1; bus++) {
                for (int master = 0; master <= 1; master++) {
                        int index = 2 * bus + master;
                        if (IdentifyDrive(bus, master, &devs[index].id) != STATUS_OK)
                                continue;
                        else {
                                printf("idedrv: Detected connected ATA/IDE compatible medium on "
                                       "bus %d drive %d, model %s, %u sectors\n",
                                       bus, master, devs[index].id.name, devs[index].id.nsectors);
                                n++;
                        }
                }
        }
        if (!n) die("No connected ATA/IDE drives, unloading idedrv driver");

        /* yes. i REALLY need to implement malloc here. */
        for (int i = 0; i <= 1; i++) {
                thread_data[i] = (struct __data){.whoami = i};
                Handle thread;
                Status s       = SpawnThread(listener, &thread_data[i], &thread);
                if (s != STATUS_OK) {
                        printf("idedrv: Failed to spawn listener thread for bus %d: Error reported "
                               "from SpawnThread() is \"%s\"\n",
                               i, StringifyStatus(s));
                }
        }

        /* The other listener threads do the rest of the job, technically we should block entirely
         * here, but I don't have a function for this yet. */
        while (true) {
                _DWYield();
        }
        return 0;
}
