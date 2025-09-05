#include "Chunk.h"

#include <algorithm>
#include <iostream>
#include <cassert>

namespace Ggm
{
	MemoryChunk::MemoryChunk(VkDevice device, VkPhysicalDevice physical, VulkanFunctions fns, VkDeviceSize size, std::int32_t memory_type_index, bool is_dedicated, std::uint32_t& vram_usage, std::uint32_t& vram_host_visible_usage, bool& alloc_failed)
		: m_fns(fns), m_device(device), m_physical(physical), m_size(size), m_memory_type_index(memory_type_index), m_is_dedicated(is_dedicated)
	{
		assert(device != VK_NULL_HANDLE && "Invalid logical device");

		VkMemoryAllocateInfo alloc_info{};
		alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		alloc_info.allocationSize = size;
		alloc_info.memoryTypeIndex = m_memory_type_index;
		if(m_fns.vkAllocateMemory(m_device, &alloc_info, nullptr, &m_memory) != VK_SUCCESS)
		{
			alloc_failed = true;
			return;
		}

		VkPhysicalDeviceMemoryProperties properties;
		m_fns.vkGetPhysicalDeviceMemoryProperties(m_physical, &properties);
		if(properties.memoryTypes[m_memory_type_index].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
		{
			vram_host_visible_usage += size;
			m_is_host_visible = true;
		}
		else
			vram_usage += size;
	}

	[[nodiscard]] std::optional<Allocation> MemoryChunk::Allocate(VkDeviceSize size, VkDeviceSize alignment)
	{
		std::uint32_t i = 0;
		for(auto& [is_free, block] : m_blocks)
		{
			if(!is_free || block.size < size)
				continue;

			VkDeviceSize alignment_offset = 0;
			if(block.offset % alignment > 0)
				alignment_offset = alignment - block.offset % alignment;

			VkDeviceSize base_block_size = block.size;

			if(alignment_offset + size <= block.size)
			{
				block.offset += alignment_offset;
				block.size = size;
				is_free = false;

				Allocation new_block;
				new_block.memory = m_memory;
				new_block.offset = block.offset + block.size;
				new_block.size = base_block_size - (alignment_offset + block.size);

				 // If new block's size is under de minimal defrag size don't bother doing a vector insertion for a block that will basically never be used
				if(new_block.size >= NEW_DEFRAG_BLOCK_MINIMAL_SIZE)
					m_blocks.emplace(m_blocks.begin() + i + 1, std::make_pair(true, std::move(new_block)));
				return block;
			}
			i++;
		}

		if(m_used_size + alignment + size < m_size)
		{
			Allocation new_block;
			new_block.memory = m_memory;
			new_block.offset = m_used_size + alignment;
			new_block.size = size;
			m_blocks.emplace_back(std::make_pair(false, new_block));

			m_used_size += alignment + size;
			return new_block;
		}

		return std::nullopt;
	}

	void MemoryChunk::Deallocate(const Allocation& allocation)
	{
		auto it = std::find_if(m_blocks.begin(), m_blocks.end(), [&allocation](const std::pair<bool, Allocation>& rhs){ return rhs.second == allocation; });
		if(it == m_blocks.end())
		{
			std::cerr << "Memory Chunk : cannot deallocate an allocation that is owned by another chunk" << std::endl;
			std::abort();
		}
		it->first = true;

		bool end = false;
		while(!end)
		{
			end = true;
			for(auto it = m_blocks.begin(); it != m_blocks.end(); ++it)
			{
				if(it->first && it + 1 != m_blocks.end() && (it + 1)->first)
				{
					it->second.size += (it + 1)->second.size;
					m_blocks.erase(it + 1);
					end = false;
					break;
				}
			}
		}
	}

	MemoryChunk::~MemoryChunk()
	{
		m_fns.vkFreeMemory(m_device, m_memory, nullptr);
	}
}

