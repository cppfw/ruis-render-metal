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

// metal-cpp headers pull in <assert.h>; the utki headers below need the
// assert macro undefined so utki::assert() resolves to the function, not the macro.
#undef assert

#include <utki/shared.hpp>

namespace CA {
class MetalLayer;
} // namespace CA

namespace MTL {
class Device;
} // namespace MTL

namespace ruis::render {
class native_window;
} // namespace ruis::render

namespace ruis::render::metal {

class factory;

/**
 * @brief Provides the Metal resources the renderer needs for a single window.
 *
 * This is the Metal counterpart of the Vulkan surface provider: a single
 * MTL::Device (owned by the factory) is shared across all windows of an
 * application, while the per-window CA::MetalLayer is created by the platform
 * layer (e.g. the AppKit/UIKit view in the ruisapp glue). This surface provider
 * holds a non-owning reference to the layer (the window view owns it).
 *
 * It is created in the application glue (like the VK_KHR_win32_surface is
 * created in the Windows glue) and passed to the render context. The factory
 * and the context share the same device through the glue.
 */
class surface
{
public:
	/**
	 * @brief Create a surface provider for the given window.
	 * @param factory - the shared factory (owns the Metal device and queue).
	 * @param window - the window the surface belongs to. Keeps the window
	 *                 (and thus the MetalLayer) alive as long as the surface.
	 * @param layer - the CA::MetalLayer of the window, owned by the window view.
	 *                Must not be nullptr.
	 */
	surface(
		const factory& factory, //
		const utki::shared_ref<ruis::render::native_window>& window, //
		CA::MetalLayer* layer
	);

	surface(const surface&) = delete;
	surface& operator=(const surface&) = delete;
	surface(surface&&) = delete;
	surface& operator=(surface&&) = delete;

	~surface() = default;

	/**
	 * @brief The shared Metal device (owned by the factory).
	 */
	MTL::Device* get_device() const;

	/**
	 * @brief The window's CAMetalLayer (non-owning).
	 */
	CA::MetalLayer* get_layer() const noexcept
	{
		return this->layer_;
	}

private:
	const factory& factory_;
	const utki::shared_ref<ruis::render::native_window> window_;
	CA::MetalLayer* layer_;
};

} // namespace ruis::render::metal
