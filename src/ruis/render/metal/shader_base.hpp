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

#include <r4/matrix.hpp>
#include <r4/vector.hpp>
#include <ruis/render/factory.hpp>
#include <utki/shared.hpp>

#include "frame_buffer.hpp"
#include "texture_2d.hpp"
#include "vertex_array.hpp"

namespace ruis::render::metal {

// the shader kinds supported by the Metal renderer.
// keep order in sync with the MSL source in shader_common.hpp.
enum class shader_kind : uint8_t {
	color = 0,
	color_pos_lum = 1,
	color_pos_tex = 2,
	color_pos_tex_alpha = 3,
	pos_clr = 4,
	pos_tex = 5
};

// the uniform block layout passed to the vertex shader
struct uniforms_struct {
	float matrix[16]; // row-major 4x4
	float color[4];
};

class shader_base
{
protected:
	const utki::shared_ref<const ruis::render::factory> factory;

	shader_base(const utki::shared_ref<const ruis::render::factory>& factory) :
		factory(factory)
	{}

	shader_base(const shader_base&) = delete;
	shader_base& operator=(const shader_base&) = delete;

	shader_base(shader_base&&) = delete;
	shader_base& operator=(shader_base&&) = delete;

	~shader_base() = default;

	void draw(
		const r4::matrix4<float>& m, //
		const ruis::render::vertex_array& va,
		const texture_2d* texture,
		const r4::vector4<float>& color,
		shader_kind kind
	) const;
};

} // namespace ruis::render::metal
