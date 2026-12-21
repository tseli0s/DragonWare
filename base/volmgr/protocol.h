/**********************************************************************
 * FILE: protocol.h
 * PURPOSE: Volume manager communication protocol
 * PROJECT: DragonWare Base System
 * DATE: 11-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#pragma once

#include <kerneltypes.h>
#include <object.h>

/** @brief Volume manager protocol version 0 magic number constant */
#define VOLMGR_PROTOCOL_V0 ((u16)0xD4DA)

/**
 * @brief Maximum length of a single path in a filesystem supported by the volume manager.
 * @note This limit is hardcoded due to the limitations of a single @ref Message 's payload size. It
 * will be lifted later.
 * @since v0.0.2
 */
#define VOLMGR_MAX_PATH    ((Size)226)

/**
 * @brief Data returned by the @ref VOLMGR_GET_VOLUME_INFO call.
 * @since v0.0.2
 */
typedef struct [[gnu::packed]] _VolumeManagerVolumeInfo {
        u64    volume_len;     /** << Length of the volume in sectors */
        u32    partition_type; /** << MBR partition type */
        Status result;      /** << Must be @ref STATUS_OK for the rest of the data to be valid. */
} VolumeManagerVolumeInfo;

/**
 * @brief Different kinds of requests that the volume manager in DragonWare understands.
 * @since v0.0.2
 */
typedef enum _VolumeManagerRequest : unsigned long {
        VOLMGR_GET_VOLUME_INFO = 1, /** << Get information about a single volume */
        VOLMGR_CLAIM_VOLUME = 2, /** << Claim this volume and accept future requests for it (Returns
                 a Status code in the message payload) */
} VolumeManagerRequest;
