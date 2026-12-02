/**********************************************************************
 * FILE: node.c
 * PURPOSE: Device Manager node implementations and interfaces
 * PROJECT: DragonWare Kernel
 * DATE: 02-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#include "node.h"

#include <kmalloc.h>
#include <kstring.h>

#include "class.h"
#include "devmgr.h"
#include "ktypes.h"
#include "log.h"

DeviceManagerNode *MakeDeviceNode(const char *name, DeviceClass class) {
        if (!name || name[0] == '\0') return nullptr;
        if (strlen(name) > MAX_DEVICE_NODE_NAME) return nullptr;
        DeviceManagerNode *node = kzalloc(sizeof(DeviceManagerNode));
        if (!node) return nullptr;

        strncpy(node->attr.name, name, MAX_DEVICE_NODE_NAME);
        node->attr.name[MAX_DEVICE_NODE_NAME - 1] = '\0'; /* Just to be sure */

        node->attr.claimed = false;
        node->next         = nullptr;
        node->child        = nullptr;

        /* devtable->ddo will be set by the driver manually */
        node->devtable = (DeviceInterfaceTable){
                .class = class,
                .ddo   = nullptr,
        };
        node->private_state = nullptr;

        return node;
}

void RenameDeviceNode(DeviceManagerNode *node, const char *new_name) {
        if (node == GetRootDeviceManagerNode())
                LogMessage(LOG_WARNING,
                           "Renaming root device tree node! This should be done carefully.");
        strncpy(node->attr.name, new_name, MAX_DEVICE_NODE_NAME);
        node->attr.name[MAX_DEVICE_NODE_NAME - 1] = '\0';
}
