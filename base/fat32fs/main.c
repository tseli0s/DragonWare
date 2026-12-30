/**********************************************************************
 * FILE: main.c
 * PURPOSE: FAT32 filesystem driver for DragonWare (entry point)
 * PROJECT: DragonWare Base System
 * DATE: 12-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#include <kernelapi.h>
#include <kerneltypes.h>
#include <macros.h>
#include <message.h>
#include <object/port_object.h>
#include <object/thread_object.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "protocol.h"
#include "volmgr/mbrtypes.h"
#include "volmgr/protocol.h"

/* FIXME implement malloc for gods sake, im not doing another major thing until i have malloc */
static struct __data {
        Handle volmgr_handle;
        Handle listener_handle;
} thread_data[16];
static Size n_thread_data = 0;

static inline bool IsFAT32Volume(Handle vol) {
        Message                 m    = {0};
        VolumeManagerVolumeInfo info = {0};
        Handle                  recv = CreatePort(nullptr);
        m.header.protocol            = VOLMGR_PROTOCOL_V0;
        m.header.type                = VOLMGR_GET_VOLUME_INFO;
        m.header.payload_length      = 0;

        if (IPCCall(&m, vol, recv) != STATUS_OK) goto bad;
        memcpy(&info, m.payload.raw, sizeof(VolumeManagerVolumeInfo));
        if (info.result != STATUS_OK) goto bad;
        switch (info.partition_type) {
                case MBR_PARTITION_FAT32_CHS:
                case MBR_PARTITION_FAT32_LBA:
                        break;
                default:
                        goto bad;
        }

        DeleteObject(recv);
        return true;

bad:
        DeleteObject(recv);
        return false;
}

[[noreturn]]
static void FilesystemListener(void* ptr) {
        ProcessID volmgr;
        struct __data this = *(struct __data*)ptr;
        Message claimmsg   = {0};
        Handle  recv       = CreatePort(nullptr);
        if (recv < 0) goto bad;

        claimmsg.header = (MessageHeader){
                .reply_handle = recv,
                .type         = VOLMGR_CLAIM_VOLUME,
                .protocol     = VOLMGR_PROTOCOL_V0,
        };
        Status call = IPCCall(&claimmsg, this.volmgr_handle, recv);
        if (call != STATUS_OK) {
                printf("fat32fs: can't call into the volume manager: %s\n", StringifyStatus(call));
                goto bad;
        }
        Status claim_status;
        memcpy(&claim_status, claimmsg.payload.raw, sizeof(Status));
        if (unlikely(claim_status != STATUS_OK)) {
                puts("fat32fs: can't claim volume, bailing out");
                goto bad;
        } else
                volmgr = claimmsg.header.sender;

        Message            m        = {0};
        Handle             blockdev = claimmsg.header.reply_handle;
        while (true) {
                if (ReceiveMessage(recv, &m) != STATUS_OK) {
                        puts("fat32fs: can't receive message inside FilesystemListener() loop");
                        continue;
                }
                if (m.header.protocol == VOLMGR_PROTOCOL_V0) {
                        if (m.header.sender != volmgr) continue;
                        switch ((VolumeManagerRequest)m.header.type) {
                                case VOLMGR_OPEN_FILE:
                                        Handle      reply = m.header.reply_handle;
                                        FileRequest req;
                                        memcpy(&req, m.payload.raw, sizeof(FileRequest));

                                        VolumeManagerFileData data = {.fileid = 0,
                                                                      .result = STATUS_UNSUPPORTED};
                                        memcpy(m.payload.raw, &data, sizeof(data));
                                        m.header.reply_handle   = -1;
                                        m.header.payload_length = sizeof(VolumeManagerFileData);

                                        SendMessage(reply, &m);
                                        continue;
                                default:
                                        puts("fat32fs: Volume manager sent unsupported message "
                                             "type, ignoring.");
                                        continue;
                        }
                        _DWYield();
                }
        bad:
                while (this.listener_handle < 0) DeleteObject(recv);
                DeleteObject(this.volmgr_handle);
                DeleteObject(this.listener_handle);
                unreachable();
        }
}

int main(void) {
        /*
         * wait until all the partitions are created
         * again, a very hackish solution, but it works (see idedrv, volmgr, ...)
         * actually ive had an idea, dependency based initialization,
         * just like init systems on most Unixes nowadays. leaving this
         * comment here or ill forget it (TODO).
         */
        for (int i = 0; i < 30; i++) {
                _DWYield();
        }

        for (int i = 0; i < 32; i++) {
                for (int j = 0; j < 4 && n_thread_data < arraysize(thread_data); j++) {
                        char fmt[32] = {0};
                        snprintf(fmt, sizeof(fmt), "VOL:HD%dP%d", i, j);
                        Handle volume = OpenPort(fmt);
                        if (volume < 0) continue;

                        if (IsFAT32Volume(volume)) {
                                thread_data[n_thread_data].volmgr_handle = volume;

                                if (SpawnThread(FilesystemListener, &thread_data[n_thread_data],
                                                &thread_data[n_thread_data].listener_handle) !=
                                    STATUS_OK)
                                        continue;
                                n_thread_data++;
                        }
                }
        }

        /* This variable implicitly also tells us how many partitions have been found by this driver
         * (and possibly, but not necessarily, claimed) */
        if (!n_thread_data) {
                puts("fat32fs: No FAT32 partitions detected. Unloading driver.");
                exit(EXIT_FAILURE);
        }

        while (true) {
                _DWYield();
        }
}
