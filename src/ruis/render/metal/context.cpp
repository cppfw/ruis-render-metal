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

#include "context.hpp"

#include <algorithm>
#include <cstring>
#include <limits>
#include <unordered_map>
#include <utility>

#include <ruis/render/frame_buffer.hpp>
#include <utki/shared.hpp>

#include "factory.hpp"
#include "metal.hpp"
#include "shader_base.hpp"
#include "frame_buffer.hpp"
#include "index_buffer.hpp"
#include "vertex_buffer.hpp"
#include "texture_2d.hpp"
#include "texture_depth.hpp"
#include "vertex_array.hpp"

namespace ruis::render::metal {

context::context(
	utki::shared_ref<ruis::render::native_window> native_window, //
	CA::MetalLayer& metal_layer, //
	utki::shared_ref<const ruis::render::factory> factory
) :
	ruis::render::context(
		std::move(native_window), //
		std::move(factory), //
		// Metal has NDC with +Y up and the frame buffer origin at the top-left;
		// the framework is y-down, so flip the Y axis.
		{
			.initial_matrix = ruis::mat4()
				.set_identity().scale(2, -2, 1).translate(-0.5, -0.5, 0)
		} // clang-format on
	),
	metal_layer(metal_layer)
{}

context::~context()
{
	// finish any pending frames without presenting
	while (!this->frame_stack.empty()) {
		this->teardown_frame();
	}
}

// =============================================================================
// helpers
// =============================================================================

CA::MetalLayer& context::get_metal_layer() const noexcept
{
	// the layer may have no device yet (before the first frame); assign it once
	if (this->metal_layer.device() == nullptr) {
		auto& fac = static_cast<const ruis::render::metal::factory&>(this->fac());
		this->metal_layer.setDevice(fac.get_device());
	}
	return this->metal_layer;
}

NS::SharedPtr<MTL::Texture> context::ensure_window_depth_texture(const r4::vector2<uint32_t>& dims)
{
	if (this->window_depth_texture && this->window_depth_dims == dims) {
		return this->window_depth_texture;
	}

	auto& fac = static_cast<const ruis::render::metal::factory&>(this->fac());

	auto descriptor = NS::RetainPtr(MTL::TextureDescriptor::texture2DDescriptor(MTL::PixelFormatDepth32Float, dims.x(), dims.y(), false));
	descriptor->setUsage(MTL::TextureUsageRenderTarget);
	// The texture's storage mode decides whether its memory is shared between the CPU and the GPU
	// (MTL::StorageModeShared) or private to the GPU (MTL::StorageModePrivate), i.e. completely
	// inaccessible to the CPU. Depth/stencil textures cannot be allocated with the shared mode on
	// all devices (e.g. the iOS simulator), and private storage is all they need anyway, since only
	// the GPU ever writes or reads depth attachments.
	descriptor->setStorageMode(MTL::StorageModePrivate);
	this->window_depth_texture = NS::TransferPtr(fac.get_device()->newTexture(descriptor.get()));
	this->window_depth_dims = dims;
	return this->window_depth_texture;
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

static MTL::PrimitiveType topology_for(ruis::render::vertex_array::mode mode)
{
	switch (mode) {
	case ruis::render::vertex_array::mode::triangle_strip:
		return MTL::PrimitiveTypeTriangleStrip;
	case ruis::render::vertex_array::mode::line_loop:
		// Metal has no line-loop primitive; not supported
		throw std::logic_error("metal::context: line_loop rendering mode is not supported");
	default:
		return MTL::PrimitiveTypeTriangle;
	}
}

static MTL::PrimitiveTopologyClass topology_class_for(ruis::render::vertex_array::mode mode)
{
	switch (mode) {
	case ruis::render::vertex_array::mode::line_loop:
		throw std::logic_error("metal::context: line_loop rendering mode is not supported");
	default:
		return MTL::PrimitiveTopologyClassTriangle;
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
		.depth_enabled = uint8_t(this->depth_enabled),
		.rtv_format = static_cast<uint8_t>(this->frame_stack.empty() ? MTL::PixelFormatRGBA8Unorm : this->frame_stack.back().color_format),
		.blend_key = this->blend_enabled ? this->blend_key_bits() : 0
	};
	return key;
}

static NS::SharedPtr<MTL::RenderPipelineState> create_pipeline(const context& self, const pipeline_key& key)
{
	auto& fac = static_cast<const ruis::render::metal::factory&>(self.fac());
	auto* device = fac.get_device();
	auto lib = fac.get_library();

	auto kind = shader_kind(key.shader_kind);

	const char* vs_name = nullptr;
	const char* fs_name = nullptr;
	shader_names(kind, &vs_name, &fs_name);

	auto vs = lib->newFunction(NS::String::string(vs_name, NS::UTF8StringEncoding));
	auto fs = lib->newFunction(NS::String::string(fs_name, NS::UTF8StringEncoding));
	if (vs == nullptr) {
		throw std::runtime_error(std::string("metal::context: missing shader function: ") + vs_name);
	}
	if (fs == nullptr) {
		throw std::runtime_error(std::string("metal::context: missing shader function: ") + fs_name);
	}

	auto pd = NS::TransferPtr(MTL::RenderPipelineDescriptor::alloc()->init());
	pd->setVertexFunction(vs);
	pd->setFragmentFunction(fs);
	pd->setInputPrimitiveTopology(topology_class_for(static_cast<ruis::render::vertex_array::mode>(key.topology)));
	pd->setRasterSampleCount(1);
	pd->setDepthAttachmentPixelFormat((key.depth_enabled != 0) ? MTL::PixelFormatDepth32Float : MTL::PixelFormatInvalid);
	pd->setStencilAttachmentPixelFormat(MTL::PixelFormatInvalid);

	auto color_attachment = pd->colorAttachments()->object(0);
	color_attachment->setPixelFormat((MTL::PixelFormat)key.rtv_format);

	if (key.blend_key != 0) {
		const uint8_t src_color = uint8_t(key.blend_key & 0xff);
		const uint8_t dst_color = uint8_t((key.blend_key >> 8) & 0xff);
		const uint8_t src_alpha = uint8_t((key.blend_key >> 16) & 0xff);
		const uint8_t dst_alpha = uint8_t((key.blend_key >> 24) & 0xff);
		color_attachment->setBlendingEnabled(true);
		color_attachment->setSourceRGBBlendFactor(to_blend_factor(ruis::render::context::blend_factor(src_color)));
		color_attachment->setDestinationRGBBlendFactor(to_blend_factor(ruis::render::context::blend_factor(dst_color)));
		color_attachment->setRgbBlendOperation(MTL::BlendOperationAdd);
		color_attachment->setSourceAlphaBlendFactor(to_blend_factor(ruis::render::context::blend_factor(src_alpha)));
		color_attachment->setDestinationAlphaBlendFactor(to_blend_factor(ruis::render::context::blend_factor(dst_alpha)));
		color_attachment->setAlphaBlendOperation(MTL::BlendOperationAdd);
	} else {
		color_attachment->setBlendingEnabled(false);
	}

	NS::Error* pipeline_error = nullptr;
	auto state = NS::TransferPtr(device->newRenderPipelineState(pd.get(), &pipeline_error));
	if (!state.get()) {
		throw std::runtime_error(
			"metal::context::create_pipeline(): pipeline creation failed: " +
			(pipeline_error != nullptr ? std::string(pipeline_error->localizedDescription()->utf8String()) : "unknown error")
		);
	}
	return state;
}

NS::SharedPtr<MTL::RenderPipelineState> context::get_pipeline(const pipeline_key& key)
{
	auto it = this->pipeline_cache.find(key);
	if (it != this->pipeline_cache.end()) {
		return it->second;
	}
	auto state = create_pipeline(*this, key);
	this->pipeline_cache[key] = state;
	return state;
}

uint32_t context::blend_key_bits() const
{
	auto factor_bits = [](blend_factor f) -> uint32_t {
		return uint32_t(f) & 0xff;
	};
	return factor_bits(this->src_color_factor) |
		(factor_bits(this->dst_color_factor) << 8) |
		(factor_bits(this->src_alpha_factor) << 16) |
		(factor_bits(this->dst_alpha_factor) << 24);
}

NS::SharedPtr<MTL::DepthStencilState> context::ensure_depth_stencil_state()
{
	if (this->depth_stencil_state.get() != nullptr) {
		return this->depth_stencil_state;
	}
	auto& fac = static_cast<const ruis::render::metal::factory&>(this->fac());
	auto ds_desc = NS::TransferPtr(MTL::DepthStencilDescriptor::alloc()->init());
	ds_desc->setDepthCompareFunction(MTL::CompareFunctionLess);
	ds_desc->setDepthWriteEnabled(true);
	this->depth_stencil_state = NS::TransferPtr(fac.get_device()->newDepthStencilState(ds_desc.get()));
	return this->depth_stencil_state;
}

// =============================================================================
// frame lifecycle
// =============================================================================

void context::begin_frame_for(ruis::render::frame_buffer* fb)
{
	auto it = this->pending_clears.find(fb);
	bool clear_color = false;
	bool clear_depth = false;
	if (it != this->pending_clears.end()) {
		clear_color = it->second.color;
		clear_depth = it->second.depth;
		this->pending_clears.erase(it);
	}

	auto& fac = static_cast<const ruis::render::metal::factory&>(this->fac());
	auto queue = fac.get_queue();

	MTL::Texture* color_texture = nullptr;
	MTL::Texture* depth_texture = nullptr;
	CA::MetalLayer* layer = nullptr;
	CA::MetalDrawable* drawable = nullptr;
	MTL::PixelFormat color_format = MTL::PixelFormatRGBA8Unorm;

	if (fb != nullptr) {
		auto& fb_color = static_cast<texture_2d&>(*fb->color);
		color_texture = fb_color.texture.get();
		color_format = fb_color.pixel_format;
		if (fb->depth) {
			auto& fb_depth = static_cast<texture_depth&>(*fb->depth);
			depth_texture = fb_depth.texture.get();
		}
	} else {
		layer = &this->get_metal_layer();
		drawable = layer->nextDrawable();
		if (drawable == nullptr) {
			// The drawable pool is exhausted: every in-flight drawable has not been
			// presented/returned yet (e.g. several windows rendering in the same frame
			// under GPU load). Skip this frame instead of crashing: the window keeps its
			// previously presented frame and a fresh drawable will be available on a later
			// cycle. No frame is pushed, so the subsequent draws in this frame are
			// skipped and swap_frame_buffers() presents nothing.
			return;
		}
		color_texture = drawable->texture();
		color_format = layer->pixelFormat();
		auto depth = ensure_window_depth_texture(r4::vector2<uint32_t>(
			uint32_t(layer->drawableSize().width),
			uint32_t(layer->drawableSize().height)
		));
		depth_texture = depth.get();
	}

	auto& frame = this->frame_stack.emplace_back();
	frame.fb = fb;
	frame.command_buffer = queue->commandBuffer();
	frame.encoder = nullptr;
	frame.layer = layer;
	frame.drawable = drawable;
	frame.color_texture = color_texture;
	frame.depth_texture = depth_texture;
	frame.color_format = static_cast<uint32_t>(color_format);

	auto pass = NS::TransferPtr(MTL::RenderPassDescriptor::alloc()->init());

	{
		auto att = NS::TransferPtr(MTL::RenderPassColorAttachmentDescriptor::alloc()->init());
		att->setTexture(color_texture);
		att->setLevel(0);
		if (clear_color) {
			att->setLoadAction(MTL::LoadActionClear);
			att->setClearColor(MTL::ClearColor(0.0, 0.0, 0.0, 0.0));
		} else {
			att->setLoadAction(MTL::LoadActionLoad);
		}
		att->setStoreAction(MTL::StoreActionStore);
		pass->colorAttachments()->setObject(att.get(), 0);
	}

	if (depth_texture != nullptr) {
		auto depth_att = NS::TransferPtr(MTL::RenderPassDepthAttachmentDescriptor::alloc()->init());
		depth_att->setTexture(depth_texture);
		depth_att->setLevel(0);
		if (clear_depth) {
			depth_att->setLoadAction(MTL::LoadActionClear);
			depth_att->setClearDepth(1.0);
		} else {
			depth_att->setLoadAction(MTL::LoadActionLoad);
		}
		depth_att->setStoreAction(MTL::StoreActionStore);
		pass->setDepthAttachment(depth_att.get());
	}

	frame.encoder = frame.command_buffer->renderCommandEncoder(pass.get());
}

MTL::RenderCommandEncoder* context::ensure_frame()
{
	auto* fb = this->get_framebuffer().get();
	if (this->frame_stack.empty() || this->frame_stack.back().fb != fb) {
		this->begin_frame_for(fb);
	}
	// begin_frame_for() may have skipped the frame (no drawable available for the
	// window), in which case there is no current frame for this frame buffer.
	if (this->frame_stack.empty() || this->frame_stack.back().fb != fb) {
		return nullptr;
	}
	return this->frame_stack.back().encoder;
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
	if (this->frame_stack.empty()) {
		return;
	}
	auto& frame = this->frame_stack.back();
	if (frame.encoder != nullptr) {
		frame.encoder->endEncoding();
		frame.encoder = nullptr;
	}
	if (frame.command_buffer != nullptr) {
		frame.command_buffer->commit();
		frame.command_buffer = nullptr;
	}
	this->frame_stack.pop_back();
}

void context::flush_frame(bool present)
{
	if (this->frame_stack.empty()) {
		return;
	}
	auto& frame = this->frame_stack.back();
	if (frame.encoder != nullptr) {
		frame.encoder->endEncoding();
		frame.encoder = nullptr;
	}
	if (present && frame.layer != nullptr && frame.drawable != nullptr) {
		frame.command_buffer->presentDrawable(frame.drawable);
	}
	if (frame.command_buffer != nullptr) {
		frame.command_buffer->commit();
		frame.command_buffer = nullptr;
	}
	this->frame_stack.pop_back();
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
	if (encoder == nullptr) {
		// No frame could be begun for the current frame buffer (e.g. the window's
		// drawable pool is exhausted); skip this draw.
		return;
	}

	auto key = this->make_key(va, kind);
	auto pipeline = this->get_pipeline(key);

	// viewport — always set per draw so the state matches the framework
	auto vrect = this->viewport_rect;
	if (vrect.d.x() > 0 && vrect.d.y() > 0) {
		MTL::Viewport vp{
			double(vrect.p.x()), //
			double(vrect.p.y()), //
			double(vrect.d.x()), //
			double(vrect.d.y()), //
			0.0, //
			1.0
		};
		encoder->setViewport(vp);
	}

	// scissor — when disabled, cover the whole viewport
	auto sr = this->scissor_enabled ? this->scissor_rect : this->viewport_rect;
	MTL::ScissorRect scissor{
		NS::UInteger(sr.p.x()), //
		NS::UInteger(sr.p.y()), //
		NS::UInteger(sr.d.x()), //
		NS::UInteger(sr.d.y())
	};
	encoder->setScissorRect(scissor);

	// bind vertex buffers — position buffer in slot 1, a1 in slot 2
	auto& vb0 = static_cast<const vertex_buffer&>(va.buffers[0].get());
	encoder->setVertexBuffer(vb0.get_buffer(), 0, 1);
	if (va.buffers.size() > 1 && kind != shader_kind::color) {
		auto& vb1 = static_cast<const vertex_buffer&>(va.buffers[1].get());
		encoder->setVertexBuffer(vb1.get_buffer(), 0, 2);
	}

	// bind the index buffer
	auto& ib = static_cast<const ruis::render::metal::index_buffer&>(va.indices.get());
	auto index_buffer = ib.get_buffer();
	auto index_count = ib.count;
	encoder->setVertexBuffer(index_buffer, 0, 3);

	// uniforms — vertex buffer slot 0, fragment buffer slot 0
	encoder->setVertexBytes(uniforms, sizeof(uniforms_struct), 0);
	encoder->setFragmentBytes(uniforms, sizeof(uniforms_struct), 0);

	// texture + sampler
	if (texture != nullptr) {
		encoder->setFragmentTexture(texture->texture.get(), 0);
		encoder->setFragmentSamplerState(texture->sampler.get(), 0);
	}

	encoder->setRenderPipelineState(pipeline.get());
	if (this->depth_enabled) {
		encoder->setDepthStencilState(this->ensure_depth_stencil_state().get());
	}

	auto mode = va.rendering_mode;
	auto topology = topology_for(mode);

	encoder->drawPrimitives(
		topology, //
		0, //
		NS::UInteger(index_count), //
		1 //
	);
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
	while (!this->frame_stack.empty() && this->frame_stack.back().fb != nullptr) {
		this->teardown_frame();
	}

	// Do NOT begin the frame for the target frame buffer here. Frames are
	// created lazily by the draw call via ensure_frame(), and ensure_frame()
	// decides which frame to begin by reading cur_fb. cur_fb is only updated
	// by set_framebuffer() AFTER set_framebuffer_internal() returns, so an
	// ensure_frame() here would see the stale (previous) cur_fb and begin a
	// duplicate, wrong frame -- leaking render passes and corrupting the frame
	// that gets presented. Tearing down the non-window frames above is all that
	// is needed to keep the stack consistent; the next draw to the target frame
	// buffer will begin the correct frame.
}

void context::clear_framebuffer_color()
{
	auto* fb = this->get_framebuffer().get();
	this->pending_clears[fb].color = true;
}

void context::clear_framebuffer_depth()
{
	auto* fb = this->get_framebuffer().get();
	this->pending_clears[fb].depth = true;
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
	return this->scissor_enabled;
}

void context::enable_scissor(bool enable)
{
	this->scissor_enabled = enable;
}

r4::rectangle<uint32_t> context::get_scissor() const
{
	return this->scissor_rect;
}

void context::set_scissor(const r4::rectangle<uint32_t>& r)
{
	this->scissor_rect = r;
}

r4::rectangle<uint32_t> context::get_viewport() const
{
	return this->viewport_rect;
}

void context::set_viewport(const r4::rectangle<uint32_t>& r)
{
	this->viewport_rect = r;
}

void context::enable_blend(bool enable)
{
	this->blend_enabled = enable;
}

void context::set_blend_func(
	blend_factor src_color, //
	blend_factor dst_color,
	blend_factor src_alpha, //
	blend_factor dst_alpha
)
{
	this->src_color_factor = src_color;
	this->dst_color_factor = dst_color;
	this->src_alpha_factor = src_alpha;
	this->dst_alpha_factor = dst_alpha;
}

bool context::is_depth_enabled() const noexcept
{
	return this->depth_enabled;
}

void context::enable_depth(bool enable)
{
	this->depth_enabled = enable;
}

void context::swap_frame_buffers()
{
	// teardown any stray non-window frames
	while (!this->frame_stack.empty() && this->frame_stack.back().fb != nullptr) {
		this->teardown_frame();
	}

	// flush the window frame (if any); if the frame stack is empty, nothing was drawn
	if (!this->frame_stack.empty()) {
		this->flush_frame(true);
	}
}

} // namespace ruis::render::metal
