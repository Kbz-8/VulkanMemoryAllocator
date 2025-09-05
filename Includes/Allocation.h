#ifndef GGM_BLOCK_H
#define GGM_BLOCK_H

#define VK_NO_PROTOTYPES
#include <vulkan/vulkan_core.h>
#include <algorithm>

namespace Ggm
{
	struct Allocation
	{
		VkDeviceMemory memory = VK_NULL_HANDLE;
		VkDeviceSize offset = 0;
		VkDeviceSize size = 0;

		[[nodiscard]] inline bool operator==(const Allocation& rhs) const noexcept { return memory == rhs.memory && offset == rhs.offset && size == rhs.size; }
	};
}

#endif
