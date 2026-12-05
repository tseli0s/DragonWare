/**********************************************************************
 * FILE: identify.h
 * PURPOSE: IDE/ATA drive IDENTIFY command helpers
 * PROJECT: DragonWare Base System
 * DATE: 08-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#pragma once

#include <kerneltypes.h>

/**
 * @brief Data returned by @ref IdentifyDrive
 * @since v0.0.2
 */
typedef struct _IdentifyData {
        u64  nsectors;
        char name[41]; /* 40 characters + null terminator */
} IdentifyData;

/**
 * @brief Probes for a connected ATA/IDE compatible storage medium on the given (bus, slot)
 * configuration. Returns a status code depending on the result.
 * @param primary 0 for the primary bus, 1 for the secondary bus.
 * @param master 0 for the master drive, 1 for the slave drive.
 * @param[out] out A nonnull pointer to a @ref IdentifyData struct to store the drive's name and
 * amount of sectors.
 * @warning This function disables INTRQ for the given bus @p primary (See @ref EnableINTRQ to
 * reenable them, which is important to do once there's a listener for IRQ 14)
 * @returns STATUS_OK if there's a drive connected in that (master, bus) configuration. STATUS_BAD
 * if a hardware error occured, STATUS_NOT_FOUND if a drive is not detected in that slot.
 * @since v0.0.2
 */
[[gnu::nonnull]]
Status IdentifyDrive(int primary, int master, IdentifyData *out);
