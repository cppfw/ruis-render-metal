/*
ruis-render-metal - Metal renderer

Copyright (C) 2012-2026  Ivan Gagis <igagis@gmail.com>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

/* ================ LICENSE END ================ */

#include "index_buffer.hpp"

#include <vector>

#include "factory.hpp"

using namespace ruis::render::metal;

index_buffer::index_buffer(
	const utki::shared_ref<const ruis::render::factory>& factory, //
	utki::span<const uint32_t> data
) :
	ruis::render::index_buffer(factory),
	count(data.size()),
	index_type(MTLIndexTypeUInt32)
{
	auto& fac = static_cast<const ruis::render::metal::factory&>(factory.get());
	auto byte_size = data.size() * sizeof(uint32_t);
	auto buf = [fac.get_device() newBufferWithLength:byte_size
		options:MTLResourceStorageModeShared];
	std::memcpy(buf.contents, data.data(), byte_size);
	this->buffer = buf;
}

index_buffer::index_buffer(
	const utki::shared_ref<const ruis::render::factory>& factory, //
	utki::span<const uint16_t> data
) :
	ruis::render::index_buffer(factory),
	count(data.size()),
	index_type(MTLIndexTypeUInt32)
{
	std::vector<uint32_t> indices;
	indices.reserve(data.size());
	for (auto i : data) {
		indices.push_back(static_cast<uint32_t>(i));
	}

	auto& fac = static_cast<const ruis::render::metal::factory&>(factory.get());
	auto byte_size = indices.size() * sizeof(uint32_t);
	auto buf = [fac.get_device() newBufferWithLength:byte_size
		options:MTLResourceStorageModeShared];
	std::memcpy(buf.contents, indices.data(), byte_size);
	this->buffer = buf;
}
