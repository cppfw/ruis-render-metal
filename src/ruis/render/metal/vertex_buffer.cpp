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

#include "vertex_buffer.hpp"

#include "factory.hpp"

using namespace ruis::render::metal;

// the layout mirrors the directx renderer: every vertex buffer is a flat
// array of 16-byte float4s (position in buffer 0, a1 attribute in buffer 1,
// both padded to 16 bytes)

vertex_buffer::vertex_buffer(const utki::shared_ref<const ruis::render::factory>& factory, const r4::vector4<float>* data, size_t size) :
	ruis::render::vertex_buffer(factory, size)
{
	auto& fac = static_cast<const ruis::render::metal::factory&>(factory.get());

	std::vector<float> flat(size * 4);
	for (size_t i = 0; i != size; ++i) {
		flat[i * 4 + 0] = data[i].x();
		flat[i * 4 + 1] = data[i].y();
		flat[i * 4 + 2] = data[i].z();
		flat[i * 4 + 3] = data[i].w();
	}

	auto byte_size = flat.size() * sizeof(float);
	this->buffer = NS::TransferPtr(fac.get_device()->newBuffer(byte_size, MTL::ResourceStorageModeShared));
	std::memcpy(this->buffer.get()->contents(), flat.data(), byte_size);
	this->byte_size_ = byte_size;
}

vertex_buffer::vertex_buffer(const utki::shared_ref<const ruis::render::factory>& factory, const r4::vector3<float>* data, size_t size) :
	ruis::render::vertex_buffer(factory, size)
{
	auto& fac = static_cast<const ruis::render::metal::factory&>(factory.get());

	std::vector<float> flat(size * 4);
	for (size_t i = 0; i != size; ++i) {
		flat[i * 4 + 0] = data[i].x();
		flat[i * 4 + 1] = data[i].y();
		flat[i * 4 + 2] = data[i].z();
		flat[i * 4 + 3] = 1.0f;
	}

	auto byte_size = flat.size() * sizeof(float);
	this->buffer = NS::TransferPtr(fac.get_device()->newBuffer(byte_size, MTL::ResourceStorageModeShared));
	std::memcpy(this->buffer.get()->contents(), flat.data(), byte_size);
	this->byte_size_ = byte_size;
}

vertex_buffer::vertex_buffer(const utki::shared_ref<const ruis::render::factory>& factory, const r4::vector2<float>* data, size_t size) :
	ruis::render::vertex_buffer(factory, size)
{
	auto& fac = static_cast<const ruis::render::metal::factory&>(factory.get());

	std::vector<float> flat(size * 4);
	for (size_t i = 0; i != size; ++i) {
		flat[i * 4 + 0] = data[i].x();
		flat[i * 4 + 1] = data[i].y();
		flat[i * 4 + 2] = 0.0f;
		flat[i * 4 + 3] = 1.0f;
	}

	auto byte_size = flat.size() * sizeof(float);
	this->buffer = NS::TransferPtr(fac.get_device()->newBuffer(byte_size, MTL::ResourceStorageModeShared));
	std::memcpy(this->buffer.get()->contents(), flat.data(), byte_size);
	this->byte_size_ = byte_size;
}

vertex_buffer::vertex_buffer(const utki::shared_ref<const ruis::render::factory>& factory, const float* data, size_t size) :
	ruis::render::vertex_buffer(factory, size)
{
	auto& fac = static_cast<const ruis::render::metal::factory&>(factory.get());

	// store the luminance in .x, padded to the 16-byte float4 stride
	std::vector<float> flat(size * 4, 0.0f);
	for (size_t i = 0; i != size; ++i) {
		flat[i * 4 + 0] = data[i];
	}

	auto byte_size = flat.size() * sizeof(float);
	this->buffer = NS::TransferPtr(fac.get_device()->newBuffer(byte_size, MTL::ResourceStorageModeShared));
	std::memcpy(this->buffer.get()->contents(), flat.data(), byte_size);
	this->byte_size_ = byte_size;
}
