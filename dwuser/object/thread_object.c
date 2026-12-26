/**********************************************************************
 * FILE: thread_object.c
 * PURPOSE: Section object wrappers
 * PROJECT: DragonWare User Library
 * DATE: 09-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#include <kernelapi.h>
#include <kerneltypes.h>
#include <object.h>
#include <object/section_object.h>
#include <stdint.h>

#define STACK_PAGES_NEEDED (4)

Status SpawnThread(void (*__fn)(void *), void *data, Handle *thread) {
        *thread            = -1;
        const int pagesize = _DWSystemQuery(SQ_PAGE_SIZE, nullptr);
        void     *stack;
        Handle    stackobj =
                RequestMemorySection(STACK_PAGES_NEEDED, SECTION_CACHEABLE | SECTION_WRITEABLE);
        Handle this_thread = -1;
        if (stackobj < 0) return STATUS_OUT_OF_MEMORY;

        if (MapMemorySection(stackobj, &stack) != STATUS_OK) goto bad_oom;

        UserThreadData thread_data = {
                .entry      = __fn,
                .stack      = (void *)(((uintptr_t)stack) + (pagesize * STACK_PAGES_NEEDED)),
                .extra_data = data};

        this_thread = CreateObject(nullptr, OBJ_THREAD, 0);
        if (this_thread < 0) goto bad_oom;

        if (InvokeObject(this_thread, THREAD_CREATE, &thread_data) != STATUS_OK) goto bad_oom;
        if (InvokeObject(this_thread, THREAD_RUN, nullptr) != STATUS_OK) goto bad_sched;

        *thread = this_thread;
        return STATUS_OK;

bad_oom:
        if (this_thread >= 0) DeleteObject(this_thread);
        if (stackobj >= 0) DeleteObject(stackobj);
        return STATUS_OUT_OF_MEMORY;
bad_sched:
        if (this_thread >= 0) DeleteObject(this_thread);
        if (stackobj >= 0) DeleteObject(stackobj);
        return STATUS_RETRY;
}
