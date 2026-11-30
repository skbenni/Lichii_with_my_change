// SPDX-License-Identifier: GPL-3.0-or-later

#include <memory_resource>

#include <catch2/catch_test_macros.hpp>

#include "video_core/renderer_vulkan/vk_pipeline_cache_data.h"

TEST_CASE("Pipeline cache save handles a failed host allocation", "[video_core][vk_cache_data]") {
    std::pmr::vector<char> bytes{std::pmr::null_memory_resource()};
    size_t size = 0;
    unsigned reads = 0;
    const auto read = [&](size_t* read_size, void* data) {
        REQUIRE(data == nullptr);
        ++reads;
        *read_size = 64;
    };

    REQUIRE(Vulkan::TryReadVulkanPipelineCacheData(read, size, bytes) ==
            VK_ERROR_OUT_OF_HOST_MEMORY);
    REQUIRE(bytes.empty());
    REQUIRE(reads == 1);
}

TEST_CASE("Pipeline cache save queries the size then reads the bytes",
          "[video_core][vk_cache_data]") {
    std::vector<char> bytes;
    size_t size = 0;
    unsigned reads = 0;
    const auto read = [&](size_t* read_size, void* data) {
        if (++reads == 1) {
            REQUIRE(data == nullptr);
            *read_size = 64;
        } else {
            REQUIRE(*read_size == 64);
            REQUIRE(data != nullptr);
            static_cast<char*>(data)[0] = 'V';
        }
    };

    REQUIRE(Vulkan::TryReadVulkanPipelineCacheData(read, size, bytes) == VK_SUCCESS);
    REQUIRE(reads == 2);
    REQUIRE(size == 64);
    REQUIRE(bytes.size() == 64);
    REQUIRE(bytes.front() == 'V');
}
