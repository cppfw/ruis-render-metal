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

#include "surface.hpp"

#include "factory.hpp"

namespace ruis::render::metal {

surface::surface(
	const factory& factory, //
	const utki::shared_ref<ruis::render::native_window>& window, //
	CA::MetalLayer* layer
) :
	factory_(factory),
	window_(window),
	layer_(layer)
{
	if (this->layer_ == nullptr) {
		throw std::runtime_error("metal::surface: layer must not be nullptr");
	}
}

MTL::Device* surface::get_device() const
{
	return this->factory_.get_device();
}

} // namespace ruis::render::metal
