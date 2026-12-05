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
#include <ruis/render/factory.hpp>
#include <ruis/render/texture_2d.hpp>

#include <rasterimage/image_variant.hpp>
#include <utki/span.hpp>

namespace ruis::render::metal {

class factory;

class texture_2d : public ruis::render::texture_2d
{
public:
	NS::SharedPtr<MTL::Texture> texture;
	NS::SharedPtr<MTL::SamplerState> sampler;
	MTL::PixelFormat pixel_format = MTL::PixelFormatRGBA8Unorm;

	texture_2d(
		utki::shared_ref<const ruis::render::factory> factory, //
		rasterimage::format type,
		rasterimage::dimensioned::dimensions_type dims,
		utki::span<const uint8_t> data,
		ruis::render::factory::texture_2d_parameters params
	);

	texture_2d(const texture_2d&) = delete;
	texture_2d& operator=(const texture_2d&) = delete;

	texture_2d(texture_2d&&) = delete;
	texture_2d& operator=(texture_2d&&) = delete;

	~texture_2d() override = default;

	void bind(MTL::RenderCommandEncoder* encoder) const;

	MTL::Texture* raw_texture() const noexcept { return this->texture.get(); }
	MTL::SamplerState* raw_sampler() const noexcept { return this->sampler.get(); }
};

} // namespace ruis::render::metal
