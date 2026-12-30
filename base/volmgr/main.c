/**********************************************************************
 * FILE: main.c
 * PURPOSE: Volume manager for DragonWare userland
 * PROJECT: DragonWare Base System
 * DATE: 09-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#include <kernelapi.h>
#include <kerneltypes.h>
#include <macros.h>
#include <message.h>
#include <object.h>
#include <object/port_object.h>
#include <object/section_object.h>
#include <object/thread_object.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "fat32fs/protocol.h"
#include "idedrv/protocol.h"
#include "mbr.h"
#include "protocol.h"

#define MAX_PROBE_RETRIES (5)

typedef struct _DiskDevice {
        char   id[12];
        Handle port;
} DiskDevice;

typedef struct _ListenerData {
        int    ndisk;
        int    npart;
        bool   active;
        LBA    start, end;
        Byte   type;
        Handle listener_thread;
} ListenerData;

static DiskDevice devs[32] = {0};
static int        ndevs    = 0;

static ListenerData partdata[128];
static int          nparts = 0;

[[noreturn]]
static void ListenToPort(void *port) {
        ListenerData *port_data = port;
        char          portname[32];
        snprintf(portname, sizeof(portname), "VOL:HD%dP%d", port_data->ndisk, port_data->npart);

        Handle recv = CreatePort(portname);
        if (recv < 0) {
                puts("volmgr: can't create global listener endpoint");
                goto die;
        }

        Message m;
        bool    claimed = false;
        Handle  claimer = -1;
        while (true) {
                if (ReceiveMessage(recv, &m) != STATUS_OK) continue;
                if (m.header.reply_handle < 0) continue;
                if (m.header.protocol != VOLMGR_PROTOCOL_V0) continue;
                switch (m.header.type) {
                        case VOLMGR_GET_VOLUME_INFO: {
                                VolumeManagerVolumeInfo info = {
                                        .volume_len     = port_data->end - port_data->start,
                                        .result         = STATUS_OK,
                                        .partition_type = port_data->type};
                                memset(m.payload.raw, 0, DEFAULT_MESSAGE_SIZE);
                                memcpy(m.payload.raw, &info, sizeof(VolumeManagerVolumeInfo));

                                m.header.payload_length = sizeof(VolumeManagerVolumeInfo);
                                SendMessage(m.header.reply_handle, &m);
                                DeleteObject(m.header.reply_handle);
                                break;
                        }
                        case VOLMGR_CLAIM_VOLUME: {
                                Handle reply = -1;
                                if (claimed)
                                        goto too_late;
                                else {
                                        claimed = true;
                                        claimer = m.header.reply_handle;
                                }

                                char fmtbuf[16];
                                snprintf(fmtbuf, sizeof(fmtbuf), "HD%d", port_data->ndisk);
                                Handle p = OpenPort(fmtbuf);
                                if (p < 0) {
                                        /* normally this would need a separate label, but because
                                         * we'd return the same status codes either way, we can just
                                         * jump straight to too_late label for any misfortunes :P
                                         * (yes leaving this comment here otherwise it looks
                                         * confusing)*/
                                        claimed = false;
                                        goto too_late;
                                }
                                Message                  slicemsg = {0};
                                BlockDriverVolumeRequest req      = {
                                        .base = port_data->start,
                                        .len  = port_data->end - port_data->start};

                                slicemsg.header = (MessageHeader){
                                        .payload_length = sizeof(BlockDriverVolumeRequest),
                                        .protocol       = BLOCKDRV_PROTOCOL_V0,
                                        .type           = BLOCKDRV_REQUEST_VOLUME};
                                memcpy(slicemsg.payload.raw, &req,
                                       sizeof(BlockDriverVolumeRequest));
                                Status result = IPCCall(&slicemsg, p, recv);
                                DeleteObject(p);
                                reply = slicemsg.header.reply_handle;
                                if (result != STATUS_OK || reply < 0) {
                                        claimed = false;
                                        goto too_late;
                                }

                                memset(m.payload.raw, 0, DEFAULT_MESSAGE_SIZE);
                                Status ok     = STATUS_OK;
                                Size   oksize = sizeof(ok);

                                m.header.payload_length = oksize;
                                memcpy(m.payload.raw, &ok, oksize);
                                goto send_reply;

                        too_late:
                                Status already_claimed = STATUS_BAD;
                                Size   size            = sizeof(already_claimed);
                                memcpy(m.payload.raw, &already_claimed, size);
                                m.header.payload_length = size;
                        send_reply:
                                Handle send = m.header.reply_handle;
                                if (reply >= 0) m.header.reply_handle = reply;
                                SendMessage(send, &m);

                                /* the volume maanger doesnt need to track the slice at all, its
                                 * just for the driver */
                                if (reply >= 0) DeleteObject(reply);
                                break;
                        }
                        case VOLMGR_OPEN_FILE: {
                                Status resultstatus = STATUS_OK;
                                if (!claimed || claimer < 0) {
                                        resultstatus = STATUS_NO_ENDPOINT;
                                        goto badreq;
                                }

                                VolumeManagerFileReq *filereq = (VolumeManagerFileReq*) m.payload.raw;
                                if (!memchr(filereq->path, '\0', VOLMGR_MAX_PATH)) {
                                        resultstatus = STATUS_BAD_ARGUMENT;
                                        goto badreq;
                                }
                                /* The kernel automatically fills the sender field during
                                 * _DWIPCSend(), so we have to store the client's PID in that
                                 * message payload. */
                                FileRequest req  = {
                                        .owner = m.header.sender,
                                };
                                memcpy(&req.request, m.payload.raw, sizeof(VolumeManagerFileReq));
                                memcpy(m.payload.raw, &req, sizeof(req));
                                m.header.payload_length = sizeof(FileRequest);
                                
                                if (SendMessage(claimer, &m) != STATUS_OK) {
                                        resultstatus = STATUS_NO_ENDPOINT;
                                        goto badreq;
                                }
                                DeleteObject(m.header.reply_handle);
                                break;
                        badreq:
                                Message bad = { 0 };
                                VolumeManagerFileData result = {
                                        .result = resultstatus,
                                        .fileid = 0,
                                };
                                bad.header = (MessageHeader) {
                                        .payload_length = sizeof(result),
                                        .protocol = VOLMGR_PROTOCOL_V0,
                                        .type = VOLMGR_OPEN_FILE,
                                        .reply_handle = -1,
                                };
                                memcpy(bad.payload.raw, &result, sizeof(result));
                                SendMessage(m.header.reply_handle, &bad);
                                DeleteObject(m.header.reply_handle);
                                break;
                        }
                }
                _DWYield();
        }
die:
        DeleteObject(port_data->listener_thread);
        unreachable();
}

int main(void) {
        int per_process_objects = _DWSystemQuery(SQ_N_OBJECTS_PER_PROCESS, nullptr);
        for (int i = 0; i < per_process_objects; i++) {
                char fmtbuf[12];
                snprintf(fmtbuf, sizeof(fmtbuf), "HD%d", i);
                Handle hd = OpenPort(fmtbuf);

        /*
         * FIXME: Here's what happens: There's actually a race condition here. The drivers may need
         * time to initialize the ports, but may be preempted by the kernel in the meantime and the
         * kernel may schedule this process next. But even though the disk drivers are ready to
         * create the ports, this driver can't find them yet, so we loop and hope the disk drivers
         * are rescheduled in the meantime. So it all depends on kernel scheduler behaviour.
         *
         * It's a very shitty workaround, so if you're reading this and you have a better idea, I'd
         * seriously beg you to tell me. You can't imagine how much I hate reading this piece of
         * code.
         */
        tryloop:
                if (hd < 0) {
                        if (i == 0) {
                                for (int retry = 0; retry < MAX_PROBE_RETRIES; retry++) {
                                        hd = OpenPort(fmtbuf);
                                        goto tryloop;
                                }
                        } else
                                continue;
                }

                devs[ndevs] = (DiskDevice){
                        .port = hd,
                };
                strncpy(devs[ndevs].id, fmtbuf, sizeof(fmtbuf));
                ndevs++;
        }
        if (!ndevs) {
                puts("volmgr: error: No devices found");
                return -1;
        }

        for (int i = 0; i < ndevs; i++) {
                DiskDevice current = devs[i];
                Handle     shmem   = RequestMemorySection(
                        1, SECTION_SHAREABLE | SECTION_WRITEABLE | SECTION_CACHEABLE);
                void *base;
                if (shmem < 0) {
                        printf("volmgr: During iteration %d/%d, RequestMemorySection() failed. "
                               "Exiting.",
                               i, ndevs);
                        return -1;
                }

                if (MapMemorySection(shmem, &base) != STATUS_OK) {
                        puts("volmgr: Failed to map memory section");
                        return -1;
                }

                Handle tmprecv = CreatePort(nullptr);
                if (tmprecv < 0) {
                        puts("volmgr: error: can't allocate temporary receive port");
                        continue;
                }

                Message m               = {0};
                m.header.protocol       = BLOCKDRV_PROTOCOL_V0;
                m.header.payload_length = sizeof(BlockDriverRequest);
                m.header.type           = BLOCKDRV_READ_SECTOR;
                BlockDriverRequest req  = {.lba            = 0,
                                           .shared_section = shmem,
                                           /* FIXME: Handle slave devices on a bus in idedrv */
                                           .master         = 0,
                                           .__reserved     = 0};
                memcpy(m.payload.raw, &req, sizeof(BlockDriverRequest));

                if (IPCCall(&m, current.port, tmprecv) != STATUS_OK) continue;

                BlockDriverReplyData replydata;
                memcpy(&replydata, m.payload.raw, sizeof(replydata));
                if (replydata.reply != BLOCKDRV_SUCCESS) continue;

                DeleteObject(tmprecv);

                MBRTable table;
                Status   status = ReadMBRTable(base, table);
                DeleteObject(shmem);

                if (status != STATUS_OK) {
                        /* There's probably no MBR table here, no point in trying the dump below */
                        continue;
                } else {
                        for (int j = 0; j < MAX_MBR_ENTRIES; j++) {
                                MBREntry this  = table[j];
                                uint32_t start = this.lba_first_absolute_sector;
                                uint32_t end;
                                if (ckd_add(&end, this.lba_first_absolute_sector,
                                            this.n_sectors_partition)) {
                                        puts("volmgr: partition parsing error: partition size "
                                             "calculation overflowed, possibly buggy partitioner "
                                             "or drive corruption");
                                        continue;
                                }
                                if (!this.partition_type || !start) continue;

                                printf("volmgr: Device %d:%d: LBAs 0x%x-0x%x, "
                                       "active: %d, type: 0x%x\n",
                                       i, j, start, end, (this.status == 0x80) ? 1 : 0,
                                       this.partition_type);

                                partdata[nparts].ndisk  = i;
                                partdata[nparts].npart  = j;
                                partdata[nparts].active = this.status == 0x80;
                                partdata[nparts].start  = this.lba_first_absolute_sector;
                                partdata[nparts].end    = end;
                                partdata[nparts].type   = this.partition_type;

                                Status spawn = SpawnThread(ListenToPort, &partdata[nparts],
                                                           &partdata[nparts].listener_thread);
                                if (spawn != STATUS_OK) {
                                        printf("volmgr: can't spawn listener thread: %s\n",
                                               StringifyStatus(spawn));
                                        continue;
                                }
                                nparts++;
                        }
                }
        }

        /* i should implement a wait for thread operation or something */
        while (true) {
                _DWYield();
        }
}
