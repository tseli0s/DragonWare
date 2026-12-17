/**********************************************************************
 * FILE: ipc.h
 * PURPOSE: Synchronous Inter Process Communication primitives
 * PROJECT: DragonWare Kernel
 * DATE: 03-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#pragma once

#include <ktypes.h>

#include "task/message.h"

/**
 * @brief Send the message @p m to the @ref Port object pointed to by @p handle.
 * @param handle A @b local handle to the port to send the @ref Message to. Must be a valid handle.
 * @param[in] m The message to copy.
 * @warning @p m is a @b user pointer.
 * @note Sending a message is @b asynchronous, ie. It is sent without expecting a reply immediately.
 * @returns @ref STATUS_OK if the message was delivered. @ref STATUS_OUT_OF_BOUNDS if @p handle
 * doesn't point to a valid object. @ref STATUS_BAD_ARGUMENT if the message is invalid (Too large
 * payload size or bad pointer). @ref STATUS_NO_ENDPOINT if the receiver is unavailable. @ref
 * STATUS_MSGQUEUE_FULL if the port's internal queue cannot fit any more messages.
 * @since v0.0.1
 */
Status _DWIPCSend(int handle, Message *m);

/**
 * @brief Dequeue a message from the @ref Port object pointer to by @p handle and store it in @p
 * msave. Block if there are no available messages until a message arrives in @p handle.
 * @param handle Handle to the port object to receive a message from. Must be a valid handle.
 * @param[in] msave Pointer to copy the message to. Must be a valid pointer.
 * @warning This function will @b block execution if no messages remain in the @ref Port pointed to
 * by @p handle, until a message arrives.
 * @returns @ref STATUS_OK if the message was copied succesfully. @ref STATUS_OUT_OF_BOUNDS if the
 * handle is out of range of possible handles. @ref STATUS_NO_ENDPOINT if the port pointed to by @p
 * handle couldn't be located. @ref STATUS_BAD_ARGUMENT if the caller is not the owner of the port.
 * @ref STATUS_BAD if copying the message to @p msave failed.
 * @since v0.0.1
 */
Status _DWIPCReceive(int handle, Message *msave);
