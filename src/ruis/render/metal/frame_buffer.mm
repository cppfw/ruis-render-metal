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

#include "frame_buffer.hpp"

#include "context.hpp"
#include "texture_2d.hpp"

#include <utki/span.hpp>

using namespace ruis::render::metal;

frame_buffer::frame_buffer(
	const utki::shared_ref<ruis::render::context>& rendering_context, //
	std::shared_ptr<ruis::render::texture_2d> color,
	std::shared_ptr<ruis::render::texture_depth> depth,
	std::shared_ptr<ruis::render::texture_stencil> stencil
) :
	ruis::render::frame_buffer(
		rendering_context, //
		std::move(color),
		std::move(depth),
		std::move(stencil)
	)
{}

rasterimage::image_variant frame_buffer::get_color_pixels()
{
	if (this->color == nullptr) {
		throw std::logic_error("frame_buffer::get_color_pixels(): no color attachment");
	}

	auto& fb_color = static_cast<texture_2d&>(*this->color);

	auto width = this->dims().x();
	auto height = this->dims().y();
	constexpr auto bytes_per_pixel = 4;
	auto row_pitch = width * bytes_per_pixel;
	auto total_bytes = row_pitch * height;

	auto& fac = static_cast<const ruis::render::metal::factory&>(this->rendering_context.get().fac());

	auto buffer = [fac.get_device() newBufferWithLength:total_bytes
		options:MTLResourceStorageModeShared];

	auto queue = fac.get_queue();
	id<MTLCommandBuffer> command_buffer = [queue commandBuffer];
	id<MTLBlitCommandEncoder> blit_encoder = [command_buffer blitCommandEncoder];
	[blit_encoder copyFromTexture:fb_color.texture
		sourceSlice:0
		sourceLevel:0
		sourceOrigin:MTLOriginMake(0, 0, 0)
		sourceSize:MTLSizeMake(width, height, 1)
		toBuffer:buffer
		destinationOffset:0
		destinationBytesPerRow:row_pitch
		destinationBytesPerImage:row_pitch * height];
	[blit_encoder endEncoding];
	[command_buffer commit];
	[command_buffer waitUntilCompleted];

	auto* data = static_cast<uint8_t*>(buffer.contents);
	auto im = rasterimage::image<uint8_t, 4>::make(this->dims(), data);
	// NOTE: do NOT flip_vertical() here. Unlike OpenGL (readback origin at bottom),
	// Metal blit returns rows top-down, which is the image convention.
	return {std::move(im)};
}
