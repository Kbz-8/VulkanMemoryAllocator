#ifndef GGM_CHUNK_H
#define GGM_CHUNK_H

#include <vector>
#include <cstdint>
#include <optional>

#include "Allocation.h"
#include "VulkanFunctions.h"

namespace Ggm
{
	constexpr std::uint32_t NEW_DEFRAG_BLOCK_MINIMAL_SIZE = 64; // 64B

	class MemoryChunk
	{
		public:
			MemoryChunk(VkDevice device, VkPhysicalDevice physical, VulkanFunctions fns, VkDeviceSize size, std::int32_t memory_type_index, bool is_dedicated, std::uint32_t& vram_usage, std::uint32_t& vram_host_visible_usage, bool& alloc_failed);

			[[nodiscard]] inline std::optional<Allocation> Allocate(VkDeviceSize size, VkDeviceSize alignment);
			inline void Deallocate(const Allocation& allocation);
			[[nodiscard]] inline bool Has(const Allocation& allocation) const noexcept { return allocation.memory == m_memory; }
			[[nodiscard]] inline std::int32_t GetMemoryTypeIndex() const noexcept { return m_memory_type_index; }
			[[nodiscard]] inline bool IsDedicated() const noexcept { return m_is_dedicated; }
			[[nodiscard]] inline bool IsHostVisible() const noexcept { return m_is_host_visible; }
			[[nodiscard]] inline VkDeviceSize GetSize() const noexcept { return m_size; }

			~MemoryChunk();

		protected:
			VulkanFunctions m_fns;
			std::vector<std::pair<bool, Allocation>> m_blocks;
			VkDevice m_device = VK_NULL_HANDLE;
			VkPhysicalDevice m_physical = VK_NULL_HANDLE;
			VkDeviceMemory m_memory = VK_NULL_HANDLE;
			VkDeviceSize m_size;
			VkDeviceSize m_used_size = 0;
			std::int32_t m_memory_type_index;
			bool m_is_dedicated;
			bool m_is_host_visible = false;
	};
}

#include "Chunk.inl"

#endif
