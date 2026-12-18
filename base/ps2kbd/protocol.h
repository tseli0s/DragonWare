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
 * @brief A list of modifier keys codes sent on a @ref KBD_MODIFIER_DISPATCH message.
 * @details Messages of type @ref KBD_MODIFIER_DISPATCH also dispatch, in the first four bytes of
 * the payload, a member of this enum corresponding to the modifier key pressed. The highest bit
 * indicates that the modifier was on the right side of the keyboard, where applicable.
 * @since v0.0.2
 */
typedef enum _ModifierKey : u32 {
        MODKEY_INVALID = 0, /** << Invalid modifier key, ignore it. */
        MODKEY_CAPSLOCK,    /** << Caps Lock key pressed */
        MODKEY_CTRL,        /** << Ctrl key pressed */
        MODKEY_ALT,         /** << Alt key pressed */
        MODKEY_SHIFT,       /** << Shift key pressed */
        MODKEY_FN,          /** << Fn key pressed */
        MODKEY_SUPER,       /** << Super key pressed */
        MODKEY_F1,          /** << F1 key pressed */
        MODKEY_F2,          /** << F2 key pressed. */
        MODKEY_F3,          /** << F3 key pressed. */
        MODKEY_F4,          /** << F4 key pressed. */
        MODKEY_F5,          /** << F5 key pressed. */
        MODKEY_FN_LOCK,     /** << Fn Lock toggle key pressed. */
        MODKEY_NUMLOCK,     /** << Num Lock key pressed. */
        MODKEY_SCROLLLOCK,  /** << Scroll Lock key pressed. */
        MODKEY_HYPER,       /** << Hyper key pressed. */
        MODKEY_META,        /** << Meta key pressed. */
        MODKEY_MENU,        /** << Application / Context Menu key pressed. */
} ModifierKey;

/**
 * @brief Helper to determine if a modifier key is on the right side of the keyboard or not.
 * @details This simply tests if @p _key has the highest bit set or not.
 * @sa ModifierKey
 * @since v0.0.2
 */
#define IS_RIGHT_KEY(_key)       ((((ModifierKey)_key) & (1U << 31)) != 0U)

/**
 * @brief Strip off the bit that indicates the side on the physical keyboard of the modifier key and
 * return it as a regular member of @ref ModifierKey.
 * @sa ModifierKey
 * @since v0.0.2
 */
#define NORMALIZE_MODIFIER(_mod) (((u32)_mod) & ~(1U << 31))

/**
 * @brief Keyboard server protocol version 1
 * @details As part of the v0.0.2 release, the keyboard protocol was upgraded to have a cleaner ABI
 * and interface. It is only partially compatible with the previous protocol version 0.
 * @since v0.0.2
 * @note The older protocol (version 0) was removed as part of the v0.0.2 release.
 */
#define KBD_PROTOCOL_V1          ((u16)(0xCEB0))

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
 * @brief Payload contents of a @ref KBD_MODIFIER_DISPATCH message coming from the keyboard server.
 * @since v0.0.2
 */
typedef struct _KbdModifierDispatchEvent {
        ModifierKey key;
        bool release;
} KbdModifierDispatchEvent;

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
