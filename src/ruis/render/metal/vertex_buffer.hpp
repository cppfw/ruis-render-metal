/*
ruis-render-metal - Metal renderer for the ruis GUI library

Copyright (C) 2026-2026  Ivan Gagis <igagis@gmail.com>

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

#pragma once

#include <Metal/Metal.hpp>

// Metal headers pull in <assert.h>; the utki headers below need the
// assert macro undefined so utki::assert() resolves to the function, not the macro.
#undef assert
#include <ruis/render/vertex_buffer.hpp>

#include <r4/vector.hpp>
#include <utki/span.hpp>

namespace ruis::render::metal {

class vertex_buffer : public ruis::render::vertex_buffer
{
public:
	NS::SharedPtr<MTL::Buffer> buffer;

	MTL::Buffer* get_buffer() const noexcept { return this->buffer.get(); }

	vertex_buffer(
		const utki::shared_ref<const ruis::render::factory>& factory, //
		const r4::vector4<float>* data, //
		size_t size
	);

	vertex_buffer(
		const utki::shared_ref<const ruis::render::factory>& factory, //
		const r4::vector3<float>* data, //
		size_t size
	);

	vertex_buffer(
		const utki::shared_ref<const ruis::render::factory>& factory, //
		const r4::vector2<float>* data, //
		size_t size
	);

	vertex_buffer(
		const utki::shared_ref<const ruis::render::factory>& factory, //
		const float* data, //
		size_t size
	);

	vertex_buffer(const vertex_buffer&) = delete;
	vertex_buffer& operator=(const vertex_buffer&) = delete;

	vertex_buffer(vertex_buffer&&) = delete;
	vertex_buffer& operator=(vertex_buffer&&) = delete;

	~vertex_buffer() override = default;

	size_t byte_size() const noexcept { return byte_size_; }
private:
	size_t byte_size_ = 0;
friend class vertex_array;
};

} // namespace ruis::render::metal
