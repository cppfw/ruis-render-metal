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

#pragma once

#include <Metal/Metal.h>

// Metal headers pull in <assert.h>; the utki headers below need the
// assert macro undefined so utki::assert() resolves to the function, not the macro.
#undef assert

#include <ruis/render/context.hpp>
#include <ruis/render/texture_2d.hpp>
#include <rasterimage/dimensioned.hpp>
#include <rasterimage/image_variant.hpp>

#include <utki/debug.hpp>
#include <utki/span.hpp>

#include <vector>

namespace ruis::render::metal {

// All 8-bit images are normalized to RGBA8 before upload, so this is always
// RGBA8Unorm.
inline MTLPixelFormat to_pixel_format(rasterimage::format /*format*/)
{
	return MTLPixelFormatRGBA8Unorm;
}

// Converts any 8-bit raster image format to RGBA8 data.
inline std::vector<uint8_t> to_rgba8(
	rasterimage::format type, //
	utki::span<const uint8_t> data, //
	rasterimage::dimensioned::dimensions_type dims
)
{
	constexpr uint8_t opaque_alpha = 255;
	const auto w = dims.x();
	const auto h = dims.y();
	const auto pixel_count = size_t(w) * size_t(h);
	std::vector<uint8_t> rgba;
	rgba.reserve(pixel_count * 4);
	switch (type) {
	case rasterimage::format::rgba:
		rgba.assign(data.begin(), data.end());
		break;
	case rasterimage::format::rgb:
		for (size_t i = 0; i < pixel_count; ++i) {
			rgba.push_back(data[i * 3 + 0]);
			rgba.push_back(data[i * 3 + 1]);
			rgba.push_back(data[i * 3 + 2]);
			rgba.push_back(opaque_alpha);
		}
		break;
	case rasterimage::format::greya:
		for (size_t i = 0; i < pixel_count; ++i) {
			auto v = data[i * 2 + 0];
			auto a = data[i * 2 + 1];
			rgba.push_back(v);
			rgba.push_back(v);
			rgba.push_back(v);
			rgba.push_back(a);
		}
		break;
	case rasterimage::format::grey:
		for (size_t i = 0; i < pixel_count; ++i) {
			auto v = data[i];
			rgba.push_back(v);
			rgba.push_back(v);
			rgba.push_back(v);
			rgba.push_back(opaque_alpha);
		}
		break;
	default:
		throw std::logic_error("to_rgba8: unsupported image format");
	}
	return rgba;
}

inline MTLSamplerMinMagFilter to_sampler_filter(texture_2d::filter filter)
{
	switch (filter) {
	case texture_2d::filter::nearest:
		return MTLSamplerMinMagFilterNearest;
	case texture_2d::filter::linear:
		return MTLSamplerMinMagFilterLinear;
	default:
		throw std::logic_error("to_sampler_filter: unsupported sampler filter");
	}
}

inline MTLBlendFactor to_blend_factor(ruis::render::context::blend_factor factor)
{
	switch (factor) {
	case ruis::render::context::blend_factor::zero:
		return MTLBlendFactorZero;
	case ruis::render::context::blend_factor::one:
		return MTLBlendFactorOne;
	case ruis::render::context::blend_factor::src_color:
		return MTLBlendFactorSourceColor;
	case ruis::render::context::blend_factor::one_minus_src_color:
		return MTLBlendFactorOneMinusSourceColor;
	case ruis::render::context::blend_factor::dst_color:
		return MTLBlendFactorDestinationColor;
	case ruis::render::context::blend_factor::one_minus_dst_color:
		return MTLBlendFactorOneMinusDestinationColor;
	case ruis::render::context::blend_factor::src_alpha:
		return MTLBlendFactorSourceAlpha;
	case ruis::render::context::blend_factor::one_minus_src_alpha:
		return MTLBlendFactorOneMinusSourceAlpha;
	case ruis::render::context::blend_factor::dst_alpha:
		return MTLBlendFactorDestinationAlpha;
	case ruis::render::context::blend_factor::one_minus_dst_alpha:
		return MTLBlendFactorOneMinusDestinationAlpha;
	case ruis::render::context::blend_factor::constant_color:
	case ruis::render::context::blend_factor::one_minus_constant_color:
	case ruis::render::context::blend_factor::constant_alpha:
	case ruis::render::context::blend_factor::one_minus_constant_alpha:
		// Metal has no equivalent of constant color/alpha for this renderer
		// (the ruis widget system never uses these factors).
		throw std::logic_error("to_blend_factor: unsupported constant blend factor");
	case ruis::render::context::blend_factor::src_alpha_saturate:
		return MTLBlendFactorSourceAlphaSaturated;
	default:
		throw std::logic_error("to_blend_factor: unsupported blend factor");
	}
}

inline MTLPrimitiveType to_primitive_type(ruis::render::vertex_array::mode mode)
{
	switch (mode) {
	case ruis::render::vertex_array::mode::triangles:
		return MTLPrimitiveTypeTriangle;
	case ruis::render::vertex_array::mode::triangle_strip:
		return MTLPrimitiveTypeTriangleStrip;
	case ruis::render::vertex_array::mode::line_loop:
		throw std::logic_error("to_primitive_type: line_loop is not supported by Metal");
	case ruis::render::vertex_array::mode::triangle_fan:
		// Metal has no triangle fan primitive; fans are only used for the
		// cube map in this renderer, which is rendered as triangles.
		throw std::logic_error("to_primitive_type: triangle_fan is not supported by Metal");
	default:
		throw std::logic_error("to_primitive_type: unsupported render mode");
	}
}

} // namespace ruis::render::metal
