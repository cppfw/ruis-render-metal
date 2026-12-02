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

#include "context.hpp"

#include <algorithm>
#include <cstring>
#include <limits>
#include <unordered_map>

#include <ruis/render/frame_buffer.hpp>
#include <utki/shared.hpp>

#include "factory.hpp"
#include "frame_buffer.hpp"
#include "index_buffer.hpp"
#include "vertex_buffer.hpp"
#include "texture_2d.hpp"
#include "texture_depth.hpp"
#include "vertex_array.hpp"

namespace ruis::render::metal {

context::context(
	utki::shared_ref<ruis::render::native_window> native_window, //
	utki::shared_ref<const ruis::render::factory> factory
) :
	ruis::render::context(
		native_window, //
		factory, //
		// Metal has NDC with +Y up and the frame buffer origin at the top-left;
		// the framework is y-down, so flip the Y axis.
		{
			.initial_matrix = ruis::mat4()
				.set_identity().scale(2, -2, 1).translate(-0.5, -0.5, 0)
		} // clang-format on
	)
{}

context::~context()
{
	// finish any pending frames without presenting
	while (!this->m_frame_stack.empty()) {
		this->teardown_frame();
	}
}

// =============================================================================
// helpers
// =============================================================================

CAMetalLayer* context::get_metal_layer() const noexcept
{
	if (const auto metal_layer = this->native_window.get().get_native_metal_layer()) {
		auto* layer = (__bridge CAMetalLayer*)metal_layer;
		if (layer.device == nil) {
			auto& fac = static_cast<const ruis::render::metal::factory&>(this->fac());
			layer.device = fac.get_device();
		}
		return layer;
	}
	return nil;
}

id<MTLTexture> context::ensure_window_depth_texture(const r4::vector2<uint32_t>& dims)
{
	if (this->m_window_depth_texture != nil && this->m_window_depth_dims == dims) {
		return this->m_window_depth_texture;
	}

	auto& fac = static_cast<const ruis::render::metal::factory&>(this->fac());

	MTLTextureDescriptor* descriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float
		width:(NSUInteger)dims.x()
		height:(NSUInteger)dims.y()
		mipmapped:NO];
	descriptor.usage = MTLTextureUsageRenderTarget;
	this->m_window_depth_texture = [fac.get_device() newTextureWithDescriptor:descriptor];
	this->m_window_depth_dims = dims;
	return this->m_window_depth_texture;
}

static uint8_t topology_key(ruis::render::vertex_array::mode mode)
{
	switch (mode) {
	case ruis::render::vertex_array::mode::triangle_strip:
		return 3;
	case ruis::render::vertex_array::mode::line_loop:
		return 2;
	default:
		return 0;
	}
}

static MTLPrimitiveType topology_for(ruis::render::vertex_array::mode mode)
{
	switch (mode) {
	case ruis::render::vertex_array::mode::triangle_strip:
		return MTLPrimitiveTypeTriangleStrip;
	case ruis::render::vertex_array::mode::line_loop:
		// Metal has no line-loop primitive; not supported
		throw std::logic_error("metal::context: line_loop rendering mode is not supported");
	default:
		return MTLPrimitiveTypeTriangle;
	}
}

static MTLPrimitiveTopologyClass topology_class_for(ruis::render::vertex_array::mode mode)
{
	switch (mode) {
	case ruis::render::vertex_array::mode::line_loop:
		throw std::logic_error("metal::context: line_loop rendering mode is not supported");
	default:
		return MTLPrimitiveTopologyClassTriangle;
	}
}

static void shader_names(shader_kind kind, const char** vs, const char** fs)
{
	switch (kind) {
	case shader_kind::color:
		*vs = "color_vertex";
		*fs = "color_fragment";
		break;
	case shader_kind::pos_clr:
		*vs = "pos_clr_vertex";
		*fs = "pos_clr_fragment";
		break;
	case shader_kind::color_pos_lum:
		*vs = "color_pos_lum_vertex";
		*fs = "color_pos_lum_fragment";
		break;
	case shader_kind::pos_tex:
		*vs = "pos_tex_vertex";
		*fs = "pos_tex_fragment";
		break;
	case shader_kind::color_pos_tex:
		*vs = "color_pos_tex_vertex";
		*fs = "color_pos_tex_fragment";
		break;
	case shader_kind::color_pos_tex_alpha:
		*vs = "color_pos_tex_alpha_vertex";
		*fs = "color_pos_tex_alpha_fragment";
		break;
	default:
		throw std::logic_error("metal::context: unsupported shader kind");
	}
}

pipeline_key context::make_key(
	const ruis::render::vertex_array& va, //
	shader_kind kind
) const
{
	pipeline_key key{
		.shader_kind = uint8_t(kind),
		.topology = topology_key(va.rendering_mode),
		.depth_enabled = uint8_t(this->m_depth_enabled),
		.rtv_format = static_cast<uint8_t>(this->m_frame_stack.empty() ? MTLPixelFormatBGRA8Unorm : this->m_frame_stack.back().color_format),
		.blend_key = this->m_blend_enabled ? this->blend_key_bits() : 0
	};
	return key;
}

static id<MTLRenderPipelineState> create_pipeline(const context& self, const pipeline_key& key)
{
	auto& fac = static_cast<const ruis::render::metal::factory&>(self.fac());
	id<MTLDevice> device = fac.get_device();
	id<MTLLibrary> lib = fac.get_library();

	auto kind = shader_kind(key.shader_kind);

	const char* vs_name = nullptr;
	const char* fs_name = nullptr;
	shader_names(kind, &vs_name, &fs_name);

	id<MTLFunction> vs = [lib newFunctionWithName:@(vs_name)];
	id<MTLFunction> fs = [lib newFunctionWithName:@(fs_name)];
	if (vs == nil) {
		throw std::runtime_error(std::string("metal::context: missing shader function: ") + vs_name);
	}
	if (fs == nil) {
		throw std::runtime_error(std::string("metal::context: missing shader function: ") + fs_name);
	}

	MTLRenderPipelineDescriptor* pd = [MTLRenderPipelineDescriptor new];
	pd.vertexFunction = vs;
	pd.fragmentFunction = fs;
	pd.inputPrimitiveTopology = topology_class_for(static_cast<ruis::render::vertex_array::mode>(key.topology));
	pd.rasterSampleCount = 1;
	pd.depthAttachmentPixelFormat = (key.depth_enabled != 0) ? MTLPixelFormatDepth32Float : MTLPixelFormatInvalid;
	pd.stencilAttachmentPixelFormat = MTLPixelFormatInvalid;

	MTLRenderPipelineColorAttachmentDescriptor* color_attachment = pd.colorAttachments[0];
	color_attachment.pixelFormat = (MTLPixelFormat)key.rtv_format;

	if (key.blend_key != 0) {
		const uint8_t src_color = uint8_t(key.blend_key & 0xff);
		const uint8_t dst_color = uint8_t((key.blend_key >> 8) & 0xff);
		const uint8_t src_alpha = uint8_t((key.blend_key >> 16) & 0xff);
		const uint8_t dst_alpha = uint8_t((key.blend_key >> 24) & 0xff);
		color_attachment.blendingEnabled = YES;
		color_attachment.sourceRGBBlendFactor = to_blend_factor(ruis::render::context::blend_factor(src_color));
		color_attachment.destinationRGBBlendFactor = to_blend_factor(ruis::render::context::blend_factor(dst_color));
		color_attachment.rgbBlendOperation = MTLBlendOperationAdd;
		color_attachment.sourceAlphaBlendFactor = to_blend_factor(ruis::render::context::blend_factor(src_alpha));
		color_attachment.destinationAlphaBlendFactor = to_blend_factor(ruis::render::context::blend_factor(dst_alpha));
		color_attachment.alphaBlendOperation = MTLBlendOperationAdd;
	} else {
		color_attachment.blendingEnabled = NO;
	}

	id<MTLRenderPipelineState> state = [device newRenderPipelineStateWithDescriptor:pd error:nil];
	if (state == nil) {
		throw std::runtime_error("metal::context::create_pipeline(): pipeline creation failed");
	}
	return state;
}

id<MTLRenderPipelineState> context::get_pipeline(const pipeline_key& key)
{
	auto it = this->m_pipeline_cache.find(key);
	if (it != this->m_pipeline_cache.end()) {
		return it->second;
	}
	auto state = create_pipeline(*this, key);
	this->m_pipeline_cache[key] = state;
	return state;
}

uint32_t context::blend_key_bits() const
{
	auto factor_bits = [](blend_factor f) -> uint32_t {
		return uint32_t(f) & 0xff;
	};
	return factor_bits(this->m_src_color_factor) |
		(factor_bits(this->m_dst_color_factor) << 8) |
		(factor_bits(this->m_src_alpha_factor) << 16) |
		(factor_bits(this->m_dst_alpha_factor) << 24);
}

id<MTLDepthStencilState> context::ensure_depth_stencil_state()
{
	if (this->m_depth_stencil_state != nil) {
		return this->m_depth_stencil_state;
	}
	auto& fac = static_cast<const ruis::render::metal::factory&>(this->fac());
	MTLDepthStencilDescriptor* ds_desc = [MTLDepthStencilDescriptor new];
	ds_desc.depthCompareFunction = MTLCompareFunctionLess;
	ds_desc.depthWriteEnabled = YES;
	this->m_depth_stencil_state = [fac.get_device() newDepthStencilStateWithDescriptor:ds_desc];
	return this->m_depth_stencil_state;
}

// =============================================================================
// frame lifecycle
// =============================================================================

void context::begin_frame_for(ruis::render::frame_buffer* fb)
{
	auto it = this->m_pending_clears.find(fb);
	bool clear_color = false;
	bool clear_depth = false;
	if (it != this->m_pending_clears.end()) {
		clear_color = it->second.color;
		clear_depth = it->second.depth;
		this->m_pending_clears.erase(it);
	}

	auto& fac = static_cast<const ruis::render::metal::factory&>(this->fac());
	auto queue = fac.get_queue();

	id<MTLTexture> color_texture = nil;
	id<MTLTexture> depth_texture = nil;
	CAMetalLayer* layer = nil;
	id<CAMetalDrawable> drawable = nil;
	MTLPixelFormat color_format = MTLPixelFormatBGRA8Unorm;

	if (fb != nullptr) {
		auto& fb_color = static_cast<texture_2d&>(*fb->color);
		color_texture = fb_color.texture;
		color_format = fb_color.pixel_format;
		if (fb->depth) {
			auto& fb_depth = static_cast<texture_depth&>(*fb->depth);
			depth_texture = fb_depth.texture;
		}
	} else {
		layer = this->get_metal_layer();
		if (layer == nil) {
			throw std::runtime_error("metal::context::begin_frame_for(): no CAMetalLayer on the native window");
		}
		drawable = [layer nextDrawable];
		if (drawable == nil) {
			throw std::runtime_error("metal::context::begin_frame_for(): CAMetalLayer returned no drawable");
		}
		color_texture = drawable.texture;
		color_format = layer.pixelFormat;
		depth_texture = this->ensure_window_depth_texture(r4::vector2<uint32_t>(
			uint32_t(layer.drawableSize.width),
			uint32_t(layer.drawableSize.height)
		));
	}

	auto& frame = this->m_frame_stack.emplace_back();
	frame.fb = fb;
	frame.command_buffer = [queue commandBuffer];
	frame.encoder = nil;
	frame.layer = layer;
	frame.drawable = drawable;
	frame.color_texture = color_texture;
	frame.depth_texture = depth_texture;
	frame.color_format = color_format;

	MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];

	{
		MTLRenderPassColorAttachmentDescriptor* att = [MTLRenderPassColorAttachmentDescriptor new];
		att.texture = color_texture;
		att.level = 0;
		if (clear_color) {
			att.loadAction = MTLLoadActionClear;
			att.clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 0.0);
		} else {
			att.loadAction = MTLLoadActionLoad;
		}
		att.storeAction = MTLStoreActionStore;
		[pass.colorAttachments setObject:att atIndexedSubscript:0];
	}

	if (depth_texture != nil) {
		MTLRenderPassDepthAttachmentDescriptor* depth_att = [MTLRenderPassDepthAttachmentDescriptor new];
		depth_att.texture = depth_texture;
		depth_att.level = 0;
		if (clear_depth) {
			depth_att.loadAction = MTLLoadActionClear;
			depth_att.clearDepth = 1.0;
		} else {
			depth_att.loadAction = MTLLoadActionLoad;
		}
		depth_att.storeAction = MTLStoreActionStore;
		pass.depthAttachment = depth_att;
	}

	frame.encoder = [frame.command_buffer renderCommandEncoderWithDescriptor:pass];
}

id<MTLRenderCommandEncoder> context::ensure_frame()
{
	auto* fb = this->get_framebuffer().get();
	if (this->m_frame_stack.empty() || this->m_frame_stack.back().fb != fb) {
		this->begin_frame_for(fb);
	}
	return this->m_frame_stack.back().encoder;
}

utki::shared_ref<ruis::render::frame_buffer> context::make_framebuffer(
	std::shared_ptr<ruis::render::texture_2d> color, //
	std::shared_ptr<ruis::render::texture_depth> depth, //
	std::shared_ptr<ruis::render::texture_stencil> stencil
)
{
	return utki::make_shared<frame_buffer>(
		this->get_shared_ref(), //
		std::move(color), //
		std::move(depth), //
		std::move(stencil)
	);
}

void context::teardown_frame()
{
	if (this->m_frame_stack.empty()) {
		return;
	}
	auto& frame = this->m_frame_stack.back();
	if (frame.encoder != nil) {
		[frame.encoder endEncoding];
		frame.encoder = nil;
	}
	if (frame.command_buffer != nil) {
		[frame.command_buffer commit];
		frame.command_buffer = nil;
	}
	this->m_frame_stack.pop_back();
}

void context::flush_frame(bool present)
{
	if (this->m_frame_stack.empty()) {
		return;
	}
	auto& frame = this->m_frame_stack.back();
	if (frame.encoder != nil) {
		[frame.encoder endEncoding];
		frame.encoder = nil;
	}
	if (present && frame.layer != nil && frame.drawable != nil) {
		[frame.command_buffer presentDrawable:frame.drawable];
	}
	if (frame.command_buffer != nil) {
		[frame.command_buffer commit];
		frame.command_buffer = nil;
	}
	this->m_frame_stack.pop_back();
}

// =============================================================================
// draw
// =============================================================================

void context::draw(
	shader_kind kind, //
	const ruis::render::vertex_array& va,
	const texture_2d* texture,
	const uniforms_struct* uniforms
)
{
	auto encoder = this->ensure_frame();

	auto key = this->make_key(va, kind);
	auto pipeline = this->get_pipeline(key);

	// viewport — always set per draw so the state matches the framework
	auto vrect = this->m_viewport_rect;
	if (vrect.d.x() > 0 && vrect.d.y() > 0) {
		MTLViewport vp = { double(vrect.p.x()), double(vrect.p.y()), double(vrect.d.x()), double(vrect.d.y()), 0.0, 1.0 };
		[encoder setViewport:vp];
	}

	// scissor — when disabled, cover the whole viewport
	auto sr = this->m_scissor_enabled ? this->m_scissor_rect : this->m_viewport_rect;
	MTLScissorRect scissor = { NSUInteger(sr.p.x()), NSUInteger(sr.p.y()), NSUInteger(sr.d.x()), NSUInteger(sr.d.y()) };
	[encoder setScissorRect:scissor];

	// bind vertex buffers — position buffer in slot 1, a1 in slot 2
	auto& vb0 = static_cast<const vertex_buffer&>(va.buffers[0].get());
	[encoder setVertexBuffer:vb0.buffer offset:0 atIndex:1];
	if (va.buffers.size() > 1 && kind != shader_kind::color) {
		auto& vb1 = static_cast<const vertex_buffer&>(va.buffers[1].get());
		[encoder setVertexBuffer:vb1.buffer offset:0 atIndex:2];
	}

	// bind the index buffer
	auto& ib = static_cast<const ruis::render::metal::index_buffer&>(va.indices.get());
	id<MTLBuffer> index_buffer = ib.buffer;
	size_t index_count = ib.count;
	[encoder setVertexBuffer:index_buffer offset:0 atIndex:3];

	// uniforms — vertex buffer slot 0, fragment buffer slot 0
	[encoder setVertexBytes:uniforms length:sizeof(uniforms_struct) atIndex:0];
	[encoder setFragmentBytes:uniforms length:sizeof(uniforms_struct) atIndex:0];

	// texture + sampler
	if (texture != nullptr) {
		[encoder setFragmentTexture:texture->texture atIndex:0];
		[encoder setFragmentSamplerState:texture->sampler atIndex:0];
	}

	[encoder setRenderPipelineState:pipeline];
	if (this->m_depth_enabled) {
		[encoder setDepthStencilState:this->ensure_depth_stencil_state()];
	}

	auto mode = va.rendering_mode;
	auto topology = topology_for(mode);

	[encoder drawPrimitives:topology
		vertexStart:0
		vertexCount:(NSUInteger)index_count
		instanceCount:1];
}

// =============================================================================
// state control
// =============================================================================

void context::set_framebuffer_internal(ruis::render::frame_buffer* fb)
{
	auto* old_fb = this->get_framebuffer().get();

	if (fb == old_fb) {
		return;
	}

	// teardown every non-window frame (cache frames), keeping the window frame
	// (if any) at the bottom of the stack
	while (!this->m_frame_stack.empty() && this->m_frame_stack.back().fb != nullptr) {
		this->teardown_frame();
	}

	// ensure the frame for the target frame buffer is on top
	if (fb != nullptr || !this->m_frame_stack.empty()) {
		this->ensure_frame();
	}
}

void context::clear_framebuffer_color()
{
	auto* fb = this->get_framebuffer().get();
	this->m_pending_clears[fb].color = true;
}

void context::clear_framebuffer_depth()
{
	auto* fb = this->get_framebuffer().get();
	this->m_pending_clears[fb].depth = true;
}

void context::clear_framebuffer_stencil()
{
	// Metal has no stencil attachment; clear is a no-op.
}

r4::vector2<uint32_t> context::to_window_coords(const ruis::vec2& point) const
{
	auto vp = this->get_viewport();
	auto p = ruis::vec2(point.x() + 1, 1 - point.y());
	p /= 2;
	p.comp_multiply(vp.d.to<ruis::real>());
	p = max(p, ruis::vec2(0, 0));
	p = min(p, vp.d.to<ruis::real>());
	p = round(p);
	return p.to<uint32_t>() + vp.p;
}

bool context::is_scissor_enabled() const noexcept
{
	return this->m_scissor_enabled;
}

void context::enable_scissor(bool enable)
{
	this->m_scissor_enabled = enable;
}

r4::rectangle<uint32_t> context::get_scissor() const
{
	return this->m_scissor_rect;
}

void context::set_scissor(const r4::rectangle<uint32_t>& r)
{
	this->m_scissor_rect = r;
}

r4::rectangle<uint32_t> context::get_viewport() const
{
	return this->m_viewport_rect;
}

void context::set_viewport(const r4::rectangle<uint32_t>& r)
{
	this->m_viewport_rect = r;
}

void context::enable_blend(bool enable)
{
	this->m_blend_enabled = enable;
}

void context::set_blend_func(
	blend_factor src_color, //
	blend_factor dst_color,
	blend_factor src_alpha, //
	blend_factor dst_alpha
)
{
	this->m_src_color_factor = src_color;
	this->m_dst_color_factor = dst_color;
	this->m_src_alpha_factor = src_alpha;
	this->m_dst_alpha_factor = dst_alpha;
}

bool context::is_depth_enabled() const noexcept
{
	return this->m_depth_enabled;
}

void context::enable_depth(bool enable)
{
	this->m_depth_enabled = enable;
}

void context::swap_frame_buffers()
{
	// teardown any stray non-window frames
	while (!this->m_frame_stack.empty() && this->m_frame_stack.back().fb != nullptr) {
		this->teardown_frame();
	}

	// flush the window frame (if any); if the frame stack is empty, nothing was drawn
	if (!this->m_frame_stack.empty()) {
		this->flush_frame(true);
	}
}

} // namespace ruis::render::metal
