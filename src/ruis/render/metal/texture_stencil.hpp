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

#include <ruis/render/texture_stencil.hpp>

namespace ruis::render::metal {

// The Metal renderer does not support stencil attachments yet; this is a
// placeholder subclass kept for source compatibility.
class texture_stencil : public ruis::render::texture_stencil
{
public:
	texture_stencil(
		const utki::shared_ref<const ruis::render::factory>& factory, //
		r4::vector2<uint32_t> dims
	) :
		ruis::render::texture_stencil(factory, dims)
	{}

	texture_stencil(const texture_stencil&) = delete;
	texture_stencil& operator=(const texture_stencil&) = delete;

	texture_stencil(texture_stencil&&) = delete;
	texture_stencil& operator=(texture_stencil&&) = delete;

	~texture_stencil() override = default;
};

} // namespace ruis::render::metal
