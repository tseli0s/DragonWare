/**********************************************************************
 * FILE: ps2kbd.c
 * PURPOSE: PS/2 Keyboard Userspace Driver for the DragonWare kernel
 * PROJECT: DragonWare Base System
 * DATE: 04-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#define PS2_ENABLE_SCANNING   (0xF4)
#define PS2_DISABLE_PORT1     (0xAD)
#define PS2_DISABLE_PORT2     (0xA7)
#define PS2_ENABLE_PORT1      (0xAE)
#define PS2_ENABLE_PORT2      (0xA8)
#define PS2_READ_CONFIG_BYTE  (0x20)
#define PS2_WRITE_CONFIG_BYTE (0x60)
#define PS2_SELF_TEST         (0xAA)
#define PS2_RESET_EVERYTHING  (0xFF)

/*
 * Major TODOs and features for this keyboard server:
 - Implement modifier support
 - Handle non US keyboard layouts
 - (Maybe) support wide characters (in a newer protocol revision) for other scripts
*/

#include <kernelapi.h>
#include <kerneltypes.h>
#include <macros.h>
#include <message.h>
#include <object.h>
#include <object/port_object.h>
#include <string.h>

#include "io.h"
#include "port.h"
#include "protocol.h"
#include "scantochar.h"

#define SCANCODE_CTRL       ((Byte)0x1D) /* Left Ctrl */
#define SCANCODE_SHIFT_L    ((Byte)0x2A) /* Left Shift */
#define SCANCODE_SHIFT_R    ((Byte)0x36) /* Right Shift */
#define SCANCODE_ALT        ((Byte)0x38) /* Left Alt */
#define SCANCODE_CAPSLOCK   ((Byte)0x3A)
#define SCANCODE_F1         ((Byte)0x3B)
#define SCANCODE_F2         ((Byte)0x3C)
#define SCANCODE_F3         ((Byte)0x3D)
#define SCANCODE_F4         ((Byte)0x3E)
#define SCANCODE_F5         ((Byte)0x3F)
#define SCANCODE_NUMLOCK    ((Byte)0x45)
#define SCANCODE_SCROLLLOCK ((Byte)0x46)

static const char ascii_table[128] = {
        [0x00] = 0,    [0x01] = 27,   [0x02] = '1',  [0x03] = '2',  [0x04] = '3',  [0x05] = '4',
        [0x06] = '5',  [0x07] = '6',  [0x08] = '7',  [0x09] = '8',  [0x0A] = '9',  [0x0B] = '0',
        [0x0C] = '-',  [0x0D] = '=',  [0x0E] = '\b', [0x0F] = '\t',

        [0x10] = 'q',  [0x11] = 'w',  [0x12] = 'e',  [0x13] = 'r',  [0x14] = 't',  [0x15] = 'y',
        [0x16] = 'u',  [0x17] = 'i',  [0x18] = 'o',  [0x19] = 'p',  [0x1A] = '[',  [0x1B] = ']',
        [0x1C] = '\n', [0x1D] = 0,

        [0x1E] = 'a',  [0x1F] = 's',  [0x20] = 'd',  [0x21] = 'f',  [0x22] = 'g',  [0x23] = 'h',
        [0x24] = 'j',  [0x25] = 'k',  [0x26] = 'l',  [0x27] = ';',  [0x28] = '\'', [0x29] = '`',

        [0x2A] = 0,    [0x2B] = '\\',

        [0x2C] = 'z',  [0x2D] = 'x',  [0x2E] = 'c',  [0x2F] = 'v',  [0x30] = 'b',  [0x31] = 'n',
        [0x32] = 'm',  [0x33] = ',',  [0x34] = '.',  [0x35] = '/',

        [0x36] = 0,    [0x37] = '*',  [0x38] = 0,    [0x39] = ' ',

        [0x47] = '7',  [0x48] = '8',  [0x49] = '9',  [0x4A] = '-',  [0x4B] = '4',  [0x4C] = '5',
        [0x4D] = '6',  [0x4E] = '+',  [0x4F] = '1',  [0x50] = '2',  [0x51] = '3',  [0x52] = '0',
        [0x53] = '.',
};

/* If zero, there's no listener. Kernel processes start from PID 1. */
static Handle listener_handle = -1;

/** @brief Disables the 8042 controller from sending any events while any
 * critical operations are taking place.
 */
static inline void DisableDevicePorts(void) {
        i8042Write(PS2_DISABLE_PORT1);
        i8042Write(PS2_DISABLE_PORT2); /* If the controller is single-channel, this'll be ignored */
}

/** @brief Enables the 8042 controller connected devices, and allows them to dispatch interrupts and
 * receive user input.
 */
static inline void EnableDevicePorts(void) {
        i8042Write(PS2_ENABLE_PORT1);
        i8042Write(PS2_ENABLE_PORT2); /* If the controller is single-channel, this'll be ignored */
}

/**
 * @brief Requests a self test from the 8042 controller and returns whether the self-test
 * passed or not.
 */
static Status Perform8042SelfTest(void) {
        i8042Write(PS2_SELF_TEST);
        Byte result = i8042Read();

        /* Only 0x55 is considered a pass value, any other value is an error */
        if (result != 0x55) return STATUS_BAD;
        return STATUS_OK;
}

/**
 * @brief Attempts to detect the presence of an i8042 controller in the system.
 * @returns STATUS_OK if the controller is present, STATUS_BAD if it could not be detected or/and is
 * faulty.
 */
static Status Probe8042Controller(void) {
        /* DragonWare doesn't support ACPI, so we'll have to test the old fashioned way. */
        DisableDevicePorts();
        FlushControllerData();

        /* controller configuration byte, before we modified it */
        i8042Write(PS2_READ_CONFIG_BYTE);
        Byte old_ccb = i8042Read();
        Byte new_ccb = old_ccb;

        /*
         * Disable IRQ and translation, also make sure clock signal is enabled.
         * See https://wiki.osdev.org/I8042_PS/2_Controller#Initialising_the_PS/2_Controller to
         * understand the bit values here.
         */
        new_ccb &= (Byte)(~((1U << 0) | (1U << 4) | (1U << 6)));
        i8042Write(PS2_WRITE_CONFIG_BYTE);
        i8042WriteData(new_ccb);

        if (Perform8042SelfTest() != STATUS_OK) {
                i8042Write(PS2_WRITE_CONFIG_BYTE);
                i8042WriteData(old_ccb); /* Try to restore the original state we started with,
                                          * in case of faulty hardware.*/
                return STATUS_BAD;
        }

        /* Now reenable IRQs and translation */
        new_ccb |= ((1 << 0) | (1 << 6));
        i8042Write(PS2_WRITE_CONFIG_BYTE);
        i8042WriteData(new_ccb);

        /*
         * Devices must be reenabled for the code below
         * https://wiki.osdev.org/I8042_PS/2_Controller#Initialising_the_PS/2_Controller
         * (Step 9)
         */
        EnableDevicePorts();

        /* Now reset devices, and check if there's any device out there responding to all the
         * configuration we just did */
        i8042WriteData(PS2_RESET_EVERYTHING);
        Byte response = i8042Read();
        if (response != 0xFA) return STATUS_BAD;

        Byte pass = i8042Read();
        if (pass != 0xAA) return STATUS_BAD;

        return STATUS_OK;
}

static inline bool IsModifier(Byte scancode) {
        switch (scancode) {
                case SCANCODE_CTRL:
                case SCANCODE_SHIFT_L:
                case SCANCODE_SHIFT_R:
                case SCANCODE_ALT:
                case SCANCODE_CAPSLOCK:
                case SCANCODE_F1:
                case SCANCODE_F2:
                case SCANCODE_F3:
                case SCANCODE_F4:
                case SCANCODE_F5:
                case SCANCODE_NUMLOCK:
                case SCANCODE_SCROLLLOCK:
                        return true;
                default:
                        return false;
        }
}

static inline ModifierKey ScancodeToModifierKey(Byte scancode) {
        switch (scancode) {
                case SCANCODE_CAPSLOCK:
                        return MODKEY_CAPSLOCK;
                case SCANCODE_CTRL:
                        return MODKEY_CTRL;
                case SCANCODE_ALT:
                        return MODKEY_ALT;
                case SCANCODE_SHIFT_L:
                        return MODKEY_SHIFT;
                case SCANCODE_SHIFT_R:
                        return (ModifierKey)((uint32_t)MODKEY_SHIFT | (1U << 31));
                case SCANCODE_F1:
                        return MODKEY_F1;
                case SCANCODE_F2:
                        return MODKEY_F2;
                case SCANCODE_F3:
                        return MODKEY_F3;
                case SCANCODE_F4:
                        return MODKEY_F4;
                case SCANCODE_F5:
                        return MODKEY_F5;
                case SCANCODE_NUMLOCK:
                        return MODKEY_NUMLOCK;
                case SCANCODE_SCROLLLOCK:
                        return MODKEY_SCROLLLOCK;
                default:
                        return MODKEY_INVALID;
        }
}

int main(void) {
        /* We need IO port access from the kernel to read the bytes from the controller. Note that
         * PS2_PORT_COMMAND is the same as PS2_PORT_STATUS in this case so no reason to also specify
         * it */
        u16 ports_needed[] = {PS2_PORT_STATUS, PS2_PORT_DATA};
        if (_DWRequestPorts(ports_needed, arraysize(ports_needed)) != STATUS_OK) return -1;
        if (Probe8042Controller() != STATUS_OK) return -0xDD;

        i8042WriteData(PS2_ENABLE_SCANNING);

        /* Drain any previously collected events to avoid deadlocks in the PIC */
        FlushControllerData();

        /* Only one keyboard is supported per session for now */
        Handle irqline = CreatePort("KEYBOARD");
        BindIRQ(irqline, 1);

        while (true) {
                Message m;
                ReceiveMessage(irqline, &m);
                /* IRQ fired, we need to handle it. */
                if (m.header.sender == KERNEL_SENDER) {
                        u8   scancode = 0;
                        char c        = 0;

                        /* Drain ALL scancodes from the port before acknowledging the IRQ. The PS/2
                         * controller is weird, it won't send more interrupts if the port is not
                         * drained for some reason. Or so does a bug I spent hours fixing says. */
                        while (inb(PS2_PORT_STATUS) & 0x01) {
                                bool release = false;
                                scancode     = inb(PS2_PORT_DATA);
                                if (scancode & 0x80) {
                                        /* this was a key release, and ScancodeToCharacter() will
                                         * fail. We need to clear bit 7 first before calling
                                         * ScancodeToCharacter() */
                                        release = true;
                                        scancode ^= 0x80;
                                }
                                c = ScancodeToCharacter(ascii_table, scancode);
                                if (listener_handle < 0) continue;
                                if (!c) {
                                        if (IsModifier(scancode)) {
                                                Message     modmsg = {0};
                                                KbdModifierDispatchEvent mod = {
                                                        .key = ScancodeToModifierKey(scancode),
                                                        .release = release
                                                };
                                                modmsg.header   = (MessageHeader){
                                                        .payload_length = sizeof(mod),
                                                        .protocol       = KBD_PROTOCOL_V1,
                                                        .type           = KBD_MODIFIER_DISPATCH,
                                                        .reply_handle   = -1,
                                                };
                                                memcpy(modmsg.payload.raw, &mod,
                                                       modmsg.header.payload_length);
                                                SendMessage(listener_handle, &modmsg);
                                        }
                                        continue;
                                }

                                Message             keymsg;
                                KbdKeyDispatchEvent ev = {
                                        .ascii_key = c,
                                        .released  = release,
                                };

                                keymsg.header.protocol       = KBD_PROTOCOL_V1;
                                keymsg.header.reply_handle   = -1;
                                keymsg.header.type           = KBD_KEY_DISPATCH;
                                keymsg.header.payload_length = sizeof(ev);
                                memset(keymsg.payload.raw, 0, sizeof(keymsg.payload.raw));
                                memcpy(keymsg.payload.raw, &ev, sizeof(ev));

                                SendMessage(listener_handle, &keymsg);
                        }
                        AcknowledgeIRQ(irqline, 1);
                } else {
                        /* future me, should i also support the older version here? (28/11/2026) */
                        if (m.header.protocol != KBD_PROTOCOL_V1) continue;
                        switch (m.header.type) {
                                case KBD_LISTENER_REQUEST: {
                                        /* Processes must specify a reply handle to receive
                                         * the status from the server about the request and
                                         * future events. */
                                        if (m.header.reply_handle < 0) break;

                                        Message reply               = {0};
                                        reply.header.protocol       = KBD_PROTOCOL_V1;
                                        KbdRequestListener req      = {0};
                                        reply.header.payload_length = sizeof(req);

                                        if (listener_handle < 0) {
                                                req.result      = STATUS_OK;
                                                listener_handle = m.header.reply_handle;
                                        } else
                                                req.result = STATUS_BAD;

                                        memcpy(reply.payload.raw, &req, sizeof(req));
                                        SendMessage(m.header.reply_handle, &reply);
                                        break;
                                }
                                default:
                                        break;
                        }
                }
        }

        return 0;
}
