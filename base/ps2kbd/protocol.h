/**********************************************************************
 * FILE: protocol.h
 * PURPOSE: DragonWare Keyboard Server protocol exports
 * PROJECT: DragonWare Base System
 * DATE: 04-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#pragma once

/* Protocol version 0 (Other protocols may be invented in the future) */
#define KBD_PROTOCOL_V0       ((u16)(0x5E74))

/*
 * Message type: Key dispatch (The server received a keyboard event and dispatches it to the active
 * listener).
 *
 * Payload contents:
 * - Byte 0 = Key pressed (As ASCII character)
 * - Byte 1 = 1 if key release, 0 otherwise.
 * - Bytes 2-3 = Set to 0 automatically.
 */
#define KBD_KEY_DISPATCH      (0x01)

/**
 * @brief @b Special key dispatch event sent to the client application.
 * @details Whenever a client is connected to a driver and the driver receives a keyboard event of
 * which the character is nonprintable or a control character, a message of this type will be
 * dispatched to the client application registered as the listener.
 * @warning This interface is not fully stabilized and may change in the future.
 * @todo Unimplemented in the @b ps2kbd driver as of now. Implement it (easy beginner task).
 * @since v0.0.1
 */
#define KBD_MODIFIER_DISPATCH (0x02)

/**
 * @brief Requests from a driver to listen to all future keyboard events and dispatch them to the
 * caller. Returns the resulting status code in a @ref KbdRequestListener payload as a reply to this
 * message.
 * @since v0.0.1
 */
#define KBD_LISTENER_REQUEST  (0x03)
