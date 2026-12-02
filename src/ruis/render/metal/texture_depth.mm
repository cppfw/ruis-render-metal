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

#include "texture_depth.hpp"

#include "factory.hpp"

namespace ruis::render::metal {

texture_depth::texture_depth(
	const utki::shared_ref<const ruis::render::factory>& factory, //
	rasterimage::dimensioned::dimensions_type dims
) :
	ruis::render::texture_depth(factory, dims)
{
	auto& fac = static_cast<const ruis::render::metal::factory&>(factory.get());

	id<MTLDevice> device = fac.get_device();

	MTLTextureDescriptor* descriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float
		width:(NSUInteger)dims.x()
		height:(NSUInteger)dims.y()
		mipmapped:NO];
	descriptor.usage = MTLTextureUsageRenderTarget;
	this->texture = [device newTextureWithDescriptor:descriptor];
}

} // namespace ruis::render::metal
