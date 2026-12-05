/**********************************************************************
 * FILE: identify.c
 * PURPOSE: IDE/ATA drive IDENTIFY command helpers
 * PROJECT: DragonWare Base System
 * DATE: 08-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#include "identify.h"

#include <io.h>
#include <kerneltypes.h>
#include <macros.h>
#include <string.h>

#include "idedrv/ctrl.h"
#include "portdef.h"

typedef struct _ATAPortList {
        u16 data;
        u16 error;
        u16 seccount;
        u16 lba0;
        u16 lba1;
        u16 lba2;
        u16 hddevsel;
        u16 status;
        u16 command;
        u16 alt_status;
} ATAPortList;

static void ATASelectDevicePorts(int bus, ATAPortList *list) {
        if (bus == 0) {
                list->data     = ATA_DATA_PRIMARY;
                list->seccount = ATA_SECCOUNT_PRIMARY;
                list->lba0     = ATA_LBA0_PRIMARY;
                list->lba1     = ATA_LBA1_PRIMARY;
                list->lba2     = ATA_LBA2_PRIMARY;
                list->hddevsel = ATA_HDDEVSEL_PRIMARY;
                list->status   = ATA_STATUS_PRIMARY;
                list->command  = ATA_COMMAND_PRIMARY;
        } else {
                list->data     = ATA_DATA_SECONDARY;
                list->seccount = ATA_SECCOUNT_SECONDARY;
                list->lba0     = ATA_LBA0_SECONDARY;
                list->lba1     = ATA_LBA1_SECONDARY;
                list->lba2     = ATA_LBA2_SECONDARY;
                list->hddevsel = ATA_HDDEVSEL_SECONDARY;
                list->status   = ATA_STATUS_SECONDARY;
                list->command  = ATA_COMMAND_SECONDARY;
        }
}

static void ATASwapStringBytes(char *s, int len) {
        for (int i = 0; i < len; i += 2) {
                char t   = s[i];
                s[i]     = s[i + 1];
                s[i + 1] = t;
        }
}

Status IdentifyDrive(int primary, int master, IdentifyData *out) {
        ATAPortList list;
        ATASelectDevicePorts(primary, &list);

        Byte hddev = master ? 0xB0 : 0xA0;

        /* Check if the bus is floating. Now I'm typing this off of memory so my explanation may be
         * wrong, but basically, if nothing is connected in that port, all the lines are pulled high
         * upon the read and nothing pulls them back down, so all bits are set to 1, resulting in
         * 0xFF returned when reading from that port (because all bits are set). */
        Byte floating = inb(list.status);
        if (floating == 0xFF) return STATUS_NOT_FOUND;

        while (inb(list.status) & ATA_STATUS_BSY);

        /* There's a bug (due to how IDE and the microkernel works): If interrupts are enabled, an
         * interrupt will arrive at IRQ14, except we didn't create a listener port at this point, so
         * there's nothing to catch it and pull the INTRQ line down again (or whatever needs to
         * happen, sorry, not an electrical engineer). And no more interrupts will arrive.
         */
        DisableINTRQ(primary);
        outb(list.hddevsel, hddev);
        Wait400ns(primary);

        /* Zero registers as required by spec */
        outb(list.seccount, 0);
        outb(list.lba0, 0);
        outb(list.lba1, 0);
        outb(list.lba2, 0);

        outb(list.command, ATA_CMD_IDENTIFY);
        Wait400ns(primary);

        Byte status = inb(list.status);
        Wait400ns(primary);
        if (!status) return STATUS_NOT_FOUND;

        /* Wait for BSY clear */
        while (status & ATA_STATUS_BSY) status = inb(list.status);

        /* Check if not ATA (probably ATAPI) */
        Byte lba1 = inb(list.lba1);
        Byte lba2 = inb(list.lba2);
        if (lba1 == 0x14 && lba2 == 0xEB) {
                /* ATAPI drive, unsupported */
                return STATUS_UNSUPPORTED;
        }

        status = inb(list.status);
        while (!(status & ATA_STATUS_DRQ) && !(status & ATA_STATUS_ERROR))
                status = inb(list.status);
        if (status & ATA_STATUS_ERROR) return STATUS_BAD;

        /* XXX maybe have this as a struct instead of raw bytes? */
        u16 identify_data[256];
        for (Size i = 0; i < 256; i++)
                identify_data[i] = inw(list.data);

        const Size strsize = sizeof(out->name) - 1;
        memcpy(out->name, identify_data + 27, strsize);
        ATASwapStringBytes(out->name, strsize);
        out->name[strsize] = '\0';

        /*
         * basically, we are guaranteed LBA28 mode in all compatible drives,
         * and therefore we first query the length in LBA28.
         * then, if LBA48 is supported, we compare it with
         * the LBA48 reported length, and pick the biggest of the two.
         *
         * words 60 and 61 are the low and high bits of the 32 (28?) bit integer
         * telling us the amount of sectors in the drive in LBA28 mode.
         * bit 10 of word 83 tells us if lba48 is supported in the first place.
         * if so, words 100 to 103 contain the least to most significant bits respectively
         * of the amount of addressable sectors in the drive in LBA48 mode.
         */
        bool supports_lba48 = (identify_data[83] & 0x400) != 0;
        u32  lba28_len      = ((u32)identify_data[61] << 16) | identify_data[60];
        u64  lba48_len      = 0;
        if (supports_lba48) {
                lba48_len = ((u64)identify_data[103] << 48) | ((u64)identify_data[102] << 32) |
                            ((u64)identify_data[101] << 16) | identify_data[100];
        }

        out->nsectors = max(lba28_len, lba48_len);
        return STATUS_OK;
}
