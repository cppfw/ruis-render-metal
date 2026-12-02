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

#include "texture_cube.hpp"

#include "factory.hpp"
#include "metal.hpp"

namespace ruis::render::metal {

texture_cube::texture_cube(
	const utki::shared_ref<const ruis::render::factory>& factory, //
	const std::array<cube_face_image, num_cube_faces>& faces
) :
	ruis::render::texture_cube(factory)
{
	auto& fac = static_cast<const ruis::render::metal::factory&>(factory.get());

	auto device = fac.get_device();
	auto pixel_format = to_pixel_format(faces.front().type);
	auto size = faces.front().dims.x();
	auto descriptor = [MTLTextureDescriptor textureCubeDescriptorWithPixelFormat:pixel_format
		size:size
		mipmapped:NO];
	descriptor.usage = MTLTextureUsageShaderRead;
	this->texture = [device newTextureWithDescriptor:descriptor];

	auto bytes_per_row = (NSUInteger)size * 4;
	for (size_t face_idx = 0; face_idx < num_cube_faces; ++face_idx) {
		auto& face = faces[face_idx];
		auto rgba = to_rgba8(face.type, face.data, face.dims);
		auto region = MTLRegionMake2D(
			0, 0, //
			(NSUInteger)size,
			(NSUInteger)size
		);
		[this->texture replaceRegion:region
			mipmapLevel:0
			slice:face_idx
			withBytes:rgba.data()
			bytesPerRow:bytes_per_row
			bytesPerImage:(size_t)size * bytes_per_row];
	}
}

} // namespace ruis::render::metal
