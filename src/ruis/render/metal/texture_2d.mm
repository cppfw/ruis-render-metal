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

	id<MTLDevice> device = fac.get_device();

	// the descriptor
	MTLTextureDescriptor* descriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:pixel_format
		width:(NSUInteger)width
		height:(NSUInteger)height
		mipmapped:NO];
	descriptor.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget;

	this->texture = [device newTextureWithDescriptor:descriptor];

	if (data.size() > 0) {
		auto rgba = to_rgba8(type, data, dims);

		// upload the pixels through a temporary CPU-mapped buffer
		constexpr auto bytes_per_row = 4;
		auto row_pitch = width * bytes_per_row;
		auto total_bytes = row_pitch * height;
		auto buffer = [device newBufferWithLength:total_bytes
		options:MTLResourceStorageModeShared];
		std::memcpy(buffer.contents, rgba.data(), total_bytes);

		id<MTLCommandQueue> queue = fac.get_queue();
		id<MTLCommandBuffer> command_buffer = [queue commandBuffer];
		id<MTLBlitCommandEncoder> blit_encoder = [command_buffer blitCommandEncoder];
		[blit_encoder copyFromBuffer:buffer
			sourceOffset:0
			sourceBytesPerRow:row_pitch
			sourceBytesPerImage:row_pitch * height
			sourceSize:MTLSizeMake(width, height, 1)
			toTexture:this->texture
			destinationSlice:0
			destinationLevel:0
			destinationOrigin:MTLOriginMake(0, 0, 0)];
		[blit_encoder endEncoding];
		[command_buffer commit];
		[command_buffer waitUntilCompleted];
	}

	// the sampler
	MTLSamplerDescriptor* sampler_descriptor = [MTLSamplerDescriptor new];
	sampler_descriptor.minFilter = MTLSamplerMinMagFilterLinear;
	sampler_descriptor.magFilter = to_sampler_filter(params.mag_filter);
	sampler_descriptor.mipFilter = MTLSamplerMipFilterNotMipmapped;
	sampler_descriptor.sAddressMode = MTLSamplerAddressModeClampToEdge;
	sampler_descriptor.tAddressMode = MTLSamplerAddressModeClampToEdge;

	this->sampler = [device newSamplerStateWithDescriptor:sampler_descriptor];
}

void texture_2d::bind(id<MTLRenderCommandEncoder> encoder) const
{
	[encoder setFragmentTexture:this->texture atIndex:0];
	[encoder setFragmentSamplerState:this->sampler atIndex:0];
}

} // namespace ruis::render::metal
