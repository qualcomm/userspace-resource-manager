// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

#include <thread>
#include <string>
#include <mutex>
#include <memory>
#include <fstream>
#include <sstream>
#include <dirent.h>
#include <algorithm>

#include "Helpers.h"
#include "PredefCallbacks.h"

static int32_t cpuId = 6;

static void workloadPostprocessCallback(void* context) {
    if(context == nullptr) {
        return;
    }

    PostProcessCBData* cbData = static_cast<PostProcessCBData*>(context);
    if(cbData == nullptr) {
        return;
    }

    pid_t pid = cbData->mPid;

    cpu_set_t mask;
    CPU_ZERO(&mask);
    CPU_SET(cpuId, &mask);

    LOGE("TYPE_DEBUG_LOG", "workload Called, pid = " + std::to_string(pid));
    if(pid > 0) {
        TYPELOGV(NOTIFY_NODE_WRITE, "sched_setaffinity()", pid);
        if(sched_setaffinity(pid, sizeof(mask), &mask) == -1) {
            TYPELOGV(ERRNO_LOG, "sched_setaffinity", strerror(errno));
        }
    }

    if(++cpuId == 12) {
        cpuId = 6;
    }
}

__attribute__((constructor))
static void registerWithUrm() {
    URM_REGISTER_POST_PROCESS_CB("qnn-net-run", workloadPostprocessCallback);
}
