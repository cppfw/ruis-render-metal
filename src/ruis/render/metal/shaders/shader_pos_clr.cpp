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

#include "shader_pos_clr.hpp"

namespace ruis::render::metal {

shader_pos_clr::shader_pos_clr(const utki::shared_ref<const ruis::render::factory>& rendering_context) :
	ruis::render::shader(rendering_context),
	shader_base(rendering_context)
{}

void shader_pos_clr::render(
	const r4::matrix4<float>& m, //
	const ruis::render::vertex_array& va
) const
{
	this->draw(m, va, nullptr, r4::vector4<float>{1.0f, 1.0f, 1.0f, 1.0f}, shader_kind::pos_clr);
}

} // namespace ruis::render::metal
