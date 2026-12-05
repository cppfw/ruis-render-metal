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

#include "shader_base.hpp"

#include "context.hpp"

#include <cstring>

namespace ruis::render::metal {

void shader_base::draw(
	const r4::matrix4<float>& m, //
	const ruis::render::vertex_array& va,
	const texture_2d* tex,
	const r4::vector4<float>& color,
	shader_kind kind
) const
{
	auto& ctx = static_cast<context&>(ruis::render::context::current());

	// the r4 matrix is a contiguous array of 16 floats (4 rows x 4 columns)
	uniforms_struct uniforms{};
	std::memcpy(uniforms.matrix, m.data(), sizeof(uniforms.matrix));
	uniforms.color[0] = color.x();
	uniforms.color[1] = color.y();
	uniforms.color[2] = color.z();
	uniforms.color[3] = color.w();

	ctx.draw(kind, va, tex, &uniforms);
}

} // namespace ruis::render::metal
