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

#include <Metal/Metal.hpp>

// Metal headers pull in <assert.h>; the utki headers below need the
// assert macro undefined so utki::assert() resolves to the function, not the macro.
#undef assert

#include <r4/rectangle.hpp>
#include <r4/vector.hpp>
#include <QuartzCore/QuartzCore.hpp>

#include <ruis/render/context.hpp>
#include <ruis/render/frame_buffer.hpp>
#include <ruis/render/texture_2d.hpp>
#include <ruis/render/texture_depth.hpp>
#include <utki/shared.hpp>

#include <memory>
#include <unordered_map>
#include <vector>

namespace CA { class MetalLayer; class MetalDrawable; }
namespace MTL {
class Device;
class CommandQueue;
class Library;
class Function;
class CommandBuffer;
class BlitCommandEncoder;
class RenderCommandEncoder;
class RenderPipelineState;
class DepthStencilState;
class Texture;
class RenderPipelineDescriptor;
class RenderPipelineColorAttachmentDescriptor;
class RenderPassDescriptor;
class RenderPassColorAttachmentDescriptor;
class RenderPassDepthAttachmentDescriptor;
class DepthStencilDescriptor;
class TextureDescriptor;
class SamplerDescriptor;
class Buffer;
} // namespace MTL

namespace ruis::render::metal {

class factory;
class frame_buffer;
class texture_2d;
class texture_depth;
class index_buffer;
class vertex_buffer;
class vertex_array;

// the shader kinds supported by the Metal renderer (see shader_base.hpp)
enum class shader_kind : uint8_t;
struct uniforms_struct;


// a cache key for pipeline states
struct pipeline_key {
	uint8_t shader_kind = 0;     // shader_kind enum
	uint8_t topology = 0;        // 0 = triangle, 2 = line_loop, 3 = triangle_strip
	uint8_t depth_enabled = 0;
	uint8_t rtv_format = 0;      // low bits of the render target pixel format
	uint32_t blend_key = 0;      // packed blend factors, 0 = no blending

	bool operator==(const pipeline_key& other) const noexcept
	{
		return shader_kind == other.shader_kind &&
			topology == other.topology &&
			depth_enabled == other.depth_enabled &&
			rtv_format == other.rtv_format &&
			blend_key == other.blend_key;
	}
};

struct pipeline_key_hash {
	uint64_t operator()(const pipeline_key& key) const noexcept
	{
		uint64_t hash = 0;
		auto hash_combine = [&hash](uint64_t value) {
			hash ^= static_cast<uint64_t>(value) + 0x9e3779b97f4a7c15ULL + (hash << 6) + (hash >> 2);
		};
		hash_combine(key.shader_kind);
		hash_combine(key.topology);
		hash_combine(key.depth_enabled);
		hash_combine(key.rtv_format);
		hash_combine(key.blend_key);
		return hash;
	}
};

// one active Metal frame (command buffer + render pass).
// A frame corresponds to the framebuffer it was created for: nullptr means window.
struct active_frame {
	// the frame buffer being drawn into (nullptr = window)
	ruis::render::frame_buffer* fb = nullptr;
	MTL::CommandBuffer* command_buffer = nullptr;
	MTL::RenderCommandEncoder* encoder = nullptr;
	// the CAMetalLayer (for window rendering)
	CA::MetalLayer* layer = nullptr;
	CA::MetalDrawable* drawable = nullptr;
	// the color texture being drawn into
	MTL::Texture* color_texture = nullptr;
	MTL::Texture* depth_texture = nullptr;
	uint32_t color_format = 0;
};

// per-framebuffer pending clear requests. The requests are stored relative to
// the frame buffer that is current when the clear is requested: they apply only
// to the frame created for that frame buffer, never to the window or vice versa.
struct pending_clears {
	bool color = false;
	bool depth = false;
};

// the Metal rendering context.
//
// Frames are created lazily by the draw call (one per current frame buffer)
// and kept on a stack, so nested frame buffers (widget caches) can coexist
// with the window frame. The window frame owns the CAMetalDrawable and is
// presented in swap_frame_buffers().
class context : public ruis::render::context
{
	std::vector<active_frame> frame_stack;

	// per-context pipeline state cache
	std::unordered_map<pipeline_key, NS::SharedPtr<MTL::RenderPipelineState>, pipeline_key_hash> pipeline_cache;

	NS::SharedPtr<MTL::DepthStencilState> depth_stencil_state;
	bool blend_enabled = false;
	bool depth_enabled = false; // depth testing is off until a widget explicitly enables it
	bool scissor_enabled = false;
	r4::rectangle<uint32_t> scissor_rect{};
	r4::rectangle<uint32_t> viewport_rect{};

	// blend state
	ruis::render::context::blend_factor src_color_factor = ruis::render::context::blend_factor::one;
	ruis::render::context::blend_factor dst_color_factor = ruis::render::context::blend_factor::zero;
	ruis::render::context::blend_factor src_alpha_factor = ruis::render::context::blend_factor::one;
	ruis::render::context::blend_factor dst_alpha_factor = ruis::render::context::blend_factor::zero;

	// pending clears, keyed by active frame buffer (nullptr = window)
	std::unordered_map<const void*, ruis::render::metal::pending_clears> pending_clears;

	// cached depth texture for window frames (recreated when dims change)
	r4::vector2<uint32_t> window_depth_dims{};
	NS::SharedPtr<MTL::Texture> window_depth_texture;

	// the window's CAMetalLayer, owned by the native_window - must not be nullptr
	CA::MetalLayer& metal_layer;

	CA::MetalLayer& get_metal_layer() const noexcept;

	NS::SharedPtr<MTL::Texture> ensure_window_depth_texture(const r4::vector2<uint32_t>& dims);

	void begin_frame_for(ruis::render::frame_buffer* fb);
	MTL::RenderCommandEncoder* ensure_frame();
	void teardown_frame();
	void flush_frame(bool present);

	NS::SharedPtr<MTL::DepthStencilState> ensure_depth_stencil_state();
	NS::SharedPtr<MTL::RenderPipelineState> get_pipeline(const pipeline_key& key);
	pipeline_key make_key(const ruis::render::vertex_array& va, shader_kind kind) const;
	uint32_t blend_key_bits() const;

public:
	/**
	 * @brief Create the Metal rendering context.
	 * @param native_window - the window the context renders into.
	 * @param metal_layer - the CAMetalLayer of the window. Must be the one held
	 *                      by the passed native_window - must not be nullptr.
	 * @param factory - the shared factory (owns the Metal device and queue).
	 */
	context(
		utki::shared_ref<ruis::render::native_window> native_window, //
		CA::MetalLayer& metal_layer, //
		utki::shared_ref<const ruis::render::factory> factory
	);

	context(const context&) = delete;
	context& operator=(const context&) = delete;

	context(context&&) = delete;
	context& operator=(context&&) = delete;

	~context() override;

	// the full draw call. Called by the shaders in this library.
	void draw(
		shader_kind kind, //
		const ruis::render::vertex_array& va,
		const texture_2d* texture,
		const uniforms_struct* uniforms
	);

	// ruis::render::context overrides

	utki::shared_ref<ruis::render::frame_buffer> make_framebuffer( //
		std::shared_ptr<ruis::render::texture_2d> color,
		std::shared_ptr<ruis::render::texture_depth> depth,
		std::shared_ptr<ruis::render::texture_stencil> stencil
	) override;

	void set_framebuffer_internal(ruis::render::frame_buffer* fb) override;

	void clear_framebuffer_color() override;

	void clear_framebuffer_depth() override;

	void clear_framebuffer_stencil() override;

	r4::vector2<uint32_t> to_window_coords(const ruis::vec2& point) const override;

	bool is_scissor_enabled() const noexcept override;

	void enable_scissor(bool enable) override;

	r4::rectangle<uint32_t> get_scissor() const override;

	void set_scissor(const r4::rectangle<uint32_t>& r) override;

	r4::rectangle<uint32_t> get_viewport() const override;

	void set_viewport(const r4::rectangle<uint32_t>& r) override;

	void enable_blend(bool enable) override;

	void set_blend_func(
		blend_factor src_color, //
		blend_factor dst_color,
		blend_factor src_alpha, //
		blend_factor dst_alpha
	) override;

	bool is_depth_enabled() const noexcept override;

	void enable_depth(bool enable) override;

	void swap_frame_buffers() override;
};

} // namespace ruis::render::metal
