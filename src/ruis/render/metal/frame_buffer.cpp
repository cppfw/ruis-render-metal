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

#include "frame_buffer.hpp"

#include "factory.hpp"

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

	auto buffer = NS::TransferPtr(fac.get_device()->newBuffer(total_bytes, MTL::ResourceStorageModeShared));

	auto queue = fac.get_queue();
	auto command_buffer = queue->commandBuffer();
	auto blit_encoder = command_buffer->blitCommandEncoder();
	blit_encoder->copyFromTexture(
		fb_color.texture.get(), // source texture
		0, // slice
		0, // level
		MTL::Origin::Make(0, 0, 0), // source origin
		MTL::Size::Make(width, height, 1), // source size
		buffer.get(), // destination buffer
		0, // destination offset
		row_pitch, // destination bytes per row
		row_pitch * height // destination bytes per image
	);
	blit_encoder->endEncoding();
	command_buffer->commit();
	command_buffer->waitUntilCompleted();

	auto* data = static_cast<uint8_t*>(buffer.get()->contents());
	auto im = rasterimage::image<uint8_t, 4>::make(this->dims(), data);
	// NOTE: do NOT flip_vertical() here. Unlike OpenGL (readback origin at bottom),
	// Metal blit returns rows top-down, which is the image convention.
	return {std::move(im)};
}
