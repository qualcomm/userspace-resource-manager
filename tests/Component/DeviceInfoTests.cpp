// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

#include "ErrCodes.h"
#include "TestUtils.h"
#include "TestBaseline.h"
#include "TargetRegistry.h"
#include "Extensions.h"
#include "Utils.h"
#include "URMTests.h"

#define TEST_CLASS "COMPONENT"
#define TEST_SUBCAT "DEVICE_INFO_FETCH"

static TestBaseline baseline;

static void Init() {
    static int8_t initDone = false;
    if(!initDone) {
        initDone = true;
        TargetRegistry::getInstance()->readTargetInfo();
    }
}

URM_TEST(TestDeviceClusterCount, {
    Init();
    int32_t clusterCount = UrmSettings::targetConfigs.mTotalClusterCount;
    int32_t expectedClusterCount = baseline.getExpectedClusterCount();

    std::cout<<"Determined Cluster Count: "<<clusterCount<<std::endl;
    std::cout<<"Expected Cluster Count: "<<expectedClusterCount<<std::endl;

    if(expectedClusterCount == -1) {
        LOG_SKIP("Baseline Could not be fetched for the Target, skipping");
        SKIP;
    }

    E_ASSERT((clusterCount == expectedClusterCount));
})

URM_TEST(TestDeviceCoreCount, {
    Init();
    int32_t coreCount = UrmSettings::targetConfigs.mTotalCoreCount;
    int32_t expectedCoreCount = baseline.getExpectedCoreCount();

    std::cout<<"Determined Core Count: "<<coreCount<<std::endl;
    std::cout<<"Expected Core Count: "<<expectedCoreCount<<std::endl;

    if(expectedCoreCount == -1) {
        LOG_SKIP("Baseline Could not be fetched for the Target, skipping");
        SKIP;
    }

    E_ASSERT((coreCount == expectedCoreCount));
})

URM_TEST(TestDeviceClusterMappingInfo, {
    Init();
    int32_t phy_for_lgc_0 = baseline.getExpectedPhysicalCluster(0);
    if(phy_for_lgc_0 != -1) {
        // Lgc0 does exist
        int32_t phyID = TargetRegistry::getInstance()->getPhysicalClusterId(0);
        std::cout<<"Lgc 0 maps to physical ID: "<<phyID<<", Expected: ["<<phy_for_lgc_0<<"]"<<std::endl;
        E_ASSERT((phy_for_lgc_0 == phyID));
    }

    int32_t phy_for_lgc_1 = baseline.getExpectedPhysicalCluster(1);
    if(phy_for_lgc_1 != -1) {
        // Lgc1 does exist
        int32_t phyID = TargetRegistry::getInstance()->getPhysicalClusterId(1);
        std::cout<<"Lgc 1 maps to physical ID: "<<phyID<<", Expected: ["<<phy_for_lgc_1<<"]"<<std::endl;
        E_ASSERT((phy_for_lgc_1 == phyID));
    }

    int32_t phy_for_lgc_2 = baseline.getExpectedPhysicalCluster(2);
    if(phy_for_lgc_2 != -1) {
        // Lgc2 does exist
        int32_t phyID = TargetRegistry::getInstance()->getPhysicalClusterId(2);
        std::cout<<"Lgc 2 maps to physical ID: "<<phyID<<", Expected: ["<<phy_for_lgc_2<<"]"<<std::endl;
        E_ASSERT((phy_for_lgc_2 == phyID));
    }

    int32_t phy_for_lgc_3 = baseline.getExpectedPhysicalCluster(3);
    if(phy_for_lgc_3 != -1) {
        // Lgc3 does exist
        int32_t phyID = TargetRegistry::getInstance()->getPhysicalClusterId(3);
        std::cout<<"Lgc 3 maps to physical ID: "<<phyID<<", Expected: ["<<phy_for_lgc_3<<"]"<<std::endl;
        E_ASSERT((phy_for_lgc_3 == phyID));
    }
})

URM_TEST(TestDevicePolicyClusterOrder, {
    Init();
    if(!AuxRoutines::fileExists(std::string(POLICY_DIR_PATH) + "policy0")) {
        LOG_SKIP("No cpufreq policy directories on this Target, skipping");
        SKIP;
    }

    // A physical cluster ID is the number of CPUs in the policies processed before
    // it, so it matches the first CPU of the cluster only if the policy directories
    // were processed in numeric order.
    for(int32_t i = 0; i < UrmSettings::targetConfigs.mTotalClusterCount; i++) {
        int32_t phyID = TargetRegistry::getInstance()->getPhysicalClusterId(i);
        int32_t firstCpu = TargetRegistry::getInstance()->getPhysicalCoreId(i, 1);
        E_ASSERT((phyID != -1));
        E_ASSERT((firstCpu == phyID));
    }
})
