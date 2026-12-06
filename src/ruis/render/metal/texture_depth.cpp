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

	auto* device = fac.get_device();

	auto descriptor = NS::RetainPtr(MTL::TextureDescriptor::texture2DDescriptor(MTL::PixelFormatDepth32Float, dims.x(), dims.y(), false));
	descriptor->setUsage(MTL::TextureUsageRenderTarget);
	// The texture's storage mode decides whether its memory is shared between the CPU and the GPU
	// (MTL::StorageModeShared) or private to the GPU (MTL::StorageModePrivate), i.e. completely
	// inaccessible to the CPU. Depth/stencil textures cannot be allocated with the shared mode on
	// all devices (e.g. the iOS simulator), and private storage is all they need anyway, since only
	// the GPU ever writes or reads depth attachments.
	descriptor->setStorageMode(MTL::StorageModePrivate);
	this->texture = NS::TransferPtr(device->newTexture(descriptor.get()));
}

} // namespace ruis::render::metal
