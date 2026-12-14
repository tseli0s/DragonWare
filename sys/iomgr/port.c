/**********************************************************************
 * FILE: port.c
 * PURPOSE: IPC port interface implementation
 * PROJECT: DragonWare Kernel
 * DATE: 04-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#include "port.h"

#include <kmalloc.h>
#include <kstring.h>
#include <ktypes.h>
#include <log.h>
#include <macros.h>
#include <mmutils.h>

#include "task/process.h"

typedef struct _PortNode {
        Port             *port;
        struct _PortNode *next;
} PortNode;

static PortNode *port_list_head = nullptr;

Status InitializePortTree(void) {
        port_list_head = nullptr;
        return STATUS_OK;
}

Status CreatePort(const char *name, Thread *owner, Port **portsave) {
        bool is_global_port = true;
        if (!name) is_global_port = false;

        if (is_global_port && !(owner->owner->flags & PROC_C_SERVER)) return STATUS_BAD;

        /* Quick and dirty way to avoid duplicates, but because a linked list traversal takes time,
         * this has the disadvantage of slowing down the system a little bit more every time a new
         * global port is added. */
        if (is_global_port && FindPortByName(name) != nullptr) return STATUS_UNSUPPORTED;

        Port *port = kmalloc(sizeof(Port));
        if (!port) return STATUS_OUT_OF_MEMORY;

        if (name) {
                if (strlen(name) >= MAX_PORT_NAME) return STATUS_BAD_ARGUMENT;
                strncpy(port->name, name, MAX_PORT_NAME);
                port->name[MAX_PORT_NAME - 1] = '\0';
        }

        ZeroMemory(port->msgbuf);
        port->head = port->tail = port->count = 0;
        port->owner                           = owner;

        if (is_global_port) {
                PortNode *node = kmalloc(sizeof(PortNode));
                if (!node) {
                        kfree(port);
                        return STATUS_OUT_OF_MEMORY;
                }

                node->port     = port;
                node->next     = port_list_head;
                port_list_head = node;
                LogMessage(LOG_INFO, "New global endpoint port: %s owned by %p", name, owner);
        }

        *portsave = port;
        return STATUS_OK;
}

[[gnu::pure]]
Port *FindPortByName(const char *name) {
        PortNode *current = port_list_head;
        while (current) {
                if (strncmp(current->port->name, name, MAX_PORT_NAME) == 0) return current->port;
                current = current->next;
        }
        return nullptr;
}

void DeletePort(Port *p) {
        PortNode *iter = port_list_head;
        PortNode *prev = nullptr;

        while (iter) {
                if (iter->port == p) {
                        if (prev)
                                prev->next = iter->next;
                        else
                                port_list_head = iter->next;

                        kfree(iter);
                        kfree(p);
                        return;
                }
                prev = iter;
                iter = iter->next;
        }
}
