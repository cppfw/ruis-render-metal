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

#include "shader_color_pos_tex_alpha.hpp"

namespace ruis::render::metal {

shader_color_pos_tex_alpha::shader_color_pos_tex_alpha(const utki::shared_ref<const ruis::render::factory>& rendering_context) :
	ruis::render::coloring_texturing_shader(rendering_context),
	shader_base(rendering_context)
{}

void shader_color_pos_tex_alpha::render(
	const r4::matrix4<float>& m, //
	const ruis::render::vertex_array& va,
	const r4::vector4<float>& color,
	const ruis::render::texture_2d& tex
) const
{
	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast, "checked by factory")
	auto& tex_metal = static_cast<const texture_2d&>(tex);
	this->draw(m, va, &tex_metal, color, shader_kind::color_pos_tex_alpha);
}

} // namespace ruis::render::metal
