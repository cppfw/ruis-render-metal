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

#include <ruis/render/vertex_array.hpp>

namespace ruis::render::metal {

class vertex_array : public ruis::render::vertex_array
{
public:
	vertex_array(
		const utki::shared_ref<const ruis::render::factory>& factory, //
		const buffers_type& buffers,
		const utki::shared_ref<const ruis::render::index_buffer>& indices,
		const mode rendering_mode
	);

	vertex_array(const vertex_array&) = delete;
	vertex_array& operator=(const vertex_array&) = delete;

	vertex_array(vertex_array&&) = delete;
	vertex_array& operator=(vertex_array&&) = delete;

	~vertex_array() override = default;
};

} // namespace ruis::render::metal
