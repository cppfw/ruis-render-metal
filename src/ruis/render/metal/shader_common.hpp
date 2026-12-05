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

namespace ruis::render::metal {

// All renderers share one Metal shader library: a single vertex function
// (with a [[buffer]] slot per vertex buffer) and a matching fragment function
// per shader kind. The uniforms block is passed as a constant buffer slot 0.

inline constexpr const char* shader_library_source()
{
	return R"msl(
#include <metal_stdlib>
using namespace metal;

struct Uniforms {
	float matrix[16]; // row-major 4x4
	float color[4];
};

// compute pos' = M * pos with a row-major matrix M:
// pos' = (m[0]*pos.x + m[1]*pos.y + m[2]*pos.z + m[3]*pos.w, ...)
float4 transform_position(const constant Uniforms& u, float4 pos)
{
	float4 result;
	result.x = u.matrix[0]*pos.x + u.matrix[1]*pos.y + u.matrix[2]*pos.z + u.matrix[3]*pos.w;
	result.y = u.matrix[4]*pos.x + u.matrix[5]*pos.y + u.matrix[6]*pos.z + u.matrix[7]*pos.w;
	result.z = u.matrix[8]*pos.x + u.matrix[9]*pos.y + u.matrix[10]*pos.z + u.matrix[11]*pos.w;
	result.w = u.matrix[12]*pos.x + u.matrix[13]*pos.y + u.matrix[14]*pos.z + u.matrix[15]*pos.w;
	return result;
}

// ---- color ----
struct ColorVertexOut {
	float4 position [[position]];
};

vertex ColorVertexOut color_vertex(
	const device float4* in [[buffer(1)]],
	const device uint* indices [[buffer(3)]],
	const constant Uniforms& uni [[buffer(0)]],
	uint vid [[vertex_id]])
{
	ColorVertexOut out;
	out.position = transform_position(uni, in[indices[vid]]);
	return out;
}

fragment float4 color_fragment(
	ColorVertexOut in [[stage_in]],
	const constant Uniforms& uni [[buffer(0)]])
{
	return float4(uni.color[0], uni.color[1], uni.color[2], uni.color[3]);
}

// ---- pos_clr ----
struct PosClrVertexOut {
	float4 position [[position]];
	float4 color [[user(locn0)]];
};

vertex PosClrVertexOut pos_clr_vertex(
	const device float4* in [[buffer(1)]],
	const device float4* a1 [[buffer(2)]],
	const device uint* indices [[buffer(3)]],
	const constant Uniforms& uni [[buffer(0)]],
	uint vid [[vertex_id]])
{
	uint index = indices[vid];
	PosClrVertexOut out;
	out.position = transform_position(uni, in[index]);
	out.color = a1[index];
	return out;
}

fragment float4 pos_clr_fragment(
	PosClrVertexOut in [[stage_in]],
	const constant Uniforms& uni [[buffer(0)]])
{
	return in.color;
}

// ---- color_pos_lum ----
struct ColorLumVertexOut {
	float4 position [[position]];
	float lum [[user(locn0)]];
};

vertex ColorLumVertexOut color_pos_lum_vertex(
	const device float4* in [[buffer(1)]],
	const device float4* a1 [[buffer(2)]],
	const device uint* indices [[buffer(3)]],
	const constant Uniforms& uni [[buffer(0)]],
	uint vid [[vertex_id]])
{
	uint index = indices[vid];
	ColorLumVertexOut out;
	out.position = transform_position(uni, in[index]);
	// the a1 attribute is stored padded to 16-byte float4 strides:
	// the luminance is in the .x component
	out.lum = a1[index].x;
	return out;
}

fragment float4 color_pos_lum_fragment(
	ColorLumVertexOut in [[stage_in]],
	const constant Uniforms& uni [[buffer(0)]])
{
	return float4(uni.color[0], uni.color[1], uni.color[2], uni.color[3] * in.lum);
}

// ---- pos_tex ----
struct PosTexVertexOut {
	float4 position [[position]];
	float2 texcoord [[user(locn0)]];
};

vertex PosTexVertexOut pos_tex_vertex(
	const device float4* in [[buffer(1)]],
	const device float4* a1 [[buffer(2)]],
	const device uint* indices [[buffer(3)]],
	const constant Uniforms& uni [[buffer(0)]],
	uint vid [[vertex_id]])
{
	uint index = indices[vid];
	PosTexVertexOut out;
	out.position = transform_position(uni, in[index]);
	out.texcoord = a1[index].xy;
	return out;
}

fragment float4 pos_tex_fragment(
	PosTexVertexOut in [[stage_in]],
	const constant Uniforms& uni [[buffer(0)]],
	texture2d<float> tex [[texture(0)]],
	sampler smp [[sampler(0)]])
{
	return tex.sample(smp, in.texcoord);
}

// ---- color_pos_tex ----
struct ColorTexVertexOut {
	float4 position [[position]];
	float2 texcoord [[user(locn0)]];
};

vertex ColorTexVertexOut color_pos_tex_vertex(
	const device float4* in [[buffer(1)]],
	const device float4* a1 [[buffer(2)]],
	const device uint* indices [[buffer(3)]],
	const constant Uniforms& uni [[buffer(0)]],
	uint vid [[vertex_id]])
{
	uint index = indices[vid];
	ColorTexVertexOut out;
	out.position = transform_position(uni, in[index]);
	out.texcoord = a1[index].xy;
	return out;
}

fragment float4 color_pos_tex_fragment(
	ColorTexVertexOut in [[stage_in]],
	const constant Uniforms& uni [[buffer(0)]],
	texture2d<float> tex [[texture(0)]],
	sampler smp [[sampler(0)]])
{
	float4 sampled = tex.sample(smp, in.texcoord);
	return sampled * float4(uni.color[0], uni.color[1], uni.color[2], uni.color[3]);
}

// ---- color_pos_tex_alpha ----
struct ColorTexAlphaVertexOut {
	float4 position [[position]];
	float2 texcoord [[user(locn0)]];
};

vertex ColorTexAlphaVertexOut color_pos_tex_alpha_vertex(
	const device float4* in [[buffer(1)]],
	const device float4* a1 [[buffer(2)]],
	const device uint* indices [[buffer(3)]],
	const constant Uniforms& uni [[buffer(0)]],
	uint vid [[vertex_id]])
{
	uint index = indices[vid];
	ColorTexAlphaVertexOut out;
	out.position = transform_position(uni, in[index]);
	out.texcoord = a1[index].xy;
	return out;
}

fragment float4 color_pos_tex_alpha_fragment(
	ColorTexAlphaVertexOut in [[stage_in]],
	const constant Uniforms& uni [[buffer(0)]],
	texture2d<float> tex [[texture(0)]],
	sampler smp [[sampler(0)]])
{
	float4 sampled = tex.sample(smp, in.texcoord);
	return float4(uni.color[0], uni.color[1], uni.color[2], uni.color[3] * sampled.x);
}
)msl";
}

} // namespace ruis::render::metal
