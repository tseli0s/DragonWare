/**********************************************************************
 * FILE: protocol.h
 * PURPOSE: Filesystem communication protocol
 * PROJECT: DragonWare Base System
 * DATE: 12-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#pragma once

#include "volmgr/protocol.h"

/**
 * @brief Filesystem driver protocol version 0
 */
#define FSDRV_PROTOCOL_V0 ((u16)(0xF5D1))

/**
 * @brief A request for an operation to a file for a specific process.
 * @warning This is not meant to be used by clients. @b Only the volume manager should construct
 * this. For more information, see the protocol documentation of @ref VOLMGR_PROTOCOL_V0 under @b
 * base/volmgr/protocol.h
 * @since v0.0.2
 */
typedef struct [[gnu::packed]] _FileRequest {
        ProcessID            owner;
        VolumeManagerFileReq request;
} FileRequest;
