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

#include "texture_2d.hpp"

#include "factory.hpp"
#include "metal.hpp"

#include <rasterimage/dimensioned.hpp>
#include <rasterimage/image_variant.hpp>


namespace ruis::render::metal {

texture_2d::texture_2d(
	utki::shared_ref<const ruis::render::factory> factory, //
	rasterimage::format type,
	rasterimage::dimensioned::dimensions_type dims,
	utki::span<const uint8_t> data,
	ruis::render::factory::texture_2d_parameters params
) :
	ruis::render::texture_2d(factory, dims)
{
	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast)
	auto& fac = static_cast<const ruis::render::metal::factory&>(factory.get());

	const auto width = dims.x();
	const auto height = dims.y();
	const auto pixel_format = to_pixel_format(type);
	this->pixel_format = pixel_format;

	auto* device = fac.get_device();

	// the descriptor
	auto descriptor = NS::RetainPtr(MTL::TextureDescriptor::texture2DDescriptor(pixel_format, width, height, false));
	descriptor->setUsage(MTL::TextureUsageShaderRead | MTL::TextureUsageRenderTarget);

	this->texture = NS::TransferPtr(device->newTexture(descriptor.get()));

	if (data.size() > 0) {
		auto rgba = to_rgba8(type, data, dims);

		// upload the pixels through a temporary CPU-mapped buffer
		constexpr auto bytes_per_row = 4;
		auto row_pitch = width * bytes_per_row;
		auto total_bytes = row_pitch * height;
		auto buffer = NS::TransferPtr(device->newBuffer(total_bytes, MTL::ResourceStorageModeShared));
		std::memcpy(buffer.get()->contents(), rgba.data(), total_bytes);

		auto queue = fac.get_queue();
		auto command_buffer = queue->commandBuffer();
		auto blit_encoder = command_buffer->blitCommandEncoder();
		blit_encoder->copyFromBuffer(
			buffer.get(), //
			0, // byte offset
			row_pitch, // bytes per row
			row_pitch * height, // bytes per image
			MTL::Size::Make(width, height, 1), // source size
			this->texture.get(), // destination texture
			0, // slice
			0, // level
			MTL::Origin::Make(0, 0, 0) // destination origin
		);
		blit_encoder->endEncoding();
		command_buffer->commit();
		command_buffer->waitUntilCompleted();
	}

	// the sampler
	auto sampler_descriptor = NS::TransferPtr(MTL::SamplerDescriptor::alloc()->init());
	sampler_descriptor->setMinFilter(MTL::SamplerMinMagFilterLinear);
	sampler_descriptor->setMagFilter(to_sampler_filter(params.mag_filter));
	sampler_descriptor->setMipFilter(MTL::SamplerMipFilterNotMipmapped);
	sampler_descriptor->setSAddressMode(MTL::SamplerAddressModeClampToEdge);
	sampler_descriptor->setTAddressMode(MTL::SamplerAddressModeClampToEdge);

	this->sampler = NS::TransferPtr(device->newSamplerState(sampler_descriptor.get()));
}

void texture_2d::bind(MTL::RenderCommandEncoder* encoder) const
{
	encoder->setFragmentTexture(this->texture.get(), 0);
	encoder->setFragmentSamplerState(this->sampler.get(), 0);
}

} // namespace ruis::render::metal
