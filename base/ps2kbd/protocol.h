/**********************************************************************
 * FILE: protocol.h
 * PURPOSE: DragonWare Keyboard Server protocol exports
 * PROJECT: DragonWare Base System
 * DATE: 04-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#pragma once

#if (DRAGONWARE_VERSION_MAJOR == 0) && (DRAGONWARE_VERSION_MINOR == 0) && \
        (DRAGONWARE_VERSION_PATCH < 2)
/* Protocol version 0 (Deprecated) */
#define KBD_PROTOCOL_V0 ((u16)(0x5E74))
#endif

/**
 * @brief Keyboard server protocol version 1
 * @details As part of the v0.0.2 release, the keyboard protocol was upgraded to have a cleaner ABI
 * and interface. It is only partially compatible with the previous protocol version 0.
 * @since v0.0.2
 * @note The older protocol (version 0) was removed as part of the v0.0.2 release.
 */
#define KBD_PROTOCOL_V1 ((u16)(0xCEB0))

/**
 * @brief Payload contents of a @ref KBD_KEY_DISPATCH message coming from the keyboard server.
 * @since v0.0.2
 */
typedef struct [[gnu::packed]] _KbdKeyDispatchEvent {
        char ascii_key;   /** << Key pressed, as an ASCII character. */
        bool released;    /** << If true, this was a key release, otherwise it was a key press. */
        Byte reserved[2]; /** << Unused, only present for alignment. */
} KbdKeyDispatchEvent;

/**
 * @brief Payload contents of a reply to a @ref KBD_LISTENER_REQUEST operation.
 * @since v0.0.2
 */
typedef struct [[gnu::packed]] _KbdRequestListener {
        Status result;      /** << Result of the claim request (See description of @ref
                               KBD_LISTENER_REQUEST) */
        Byte   reserved[4]; /** << Unused, may be used in a future version without breaking ABI. */
} KbdRequestListener;

/**
 * @brief Key dispatch event sent to the client application.
 * @details Whenever a client is connected to a driver and the driver receives a keyboard event, a
 * message of this type will be dispatched to the client application registered as the listener.
 * More details about it are specified in the returned payload of @ref KbdKeyDispatchEvent.
 * @since v0.0.1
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
