# metal-cpp is header-only and vendored; it is not a .cpp source we compile,
# but the headers must be on the include path so the renderer's sources find
# them. NOTE: this must be set before including prorab.mk, because prorab.mk
# evaluates this_cppflags from CPPFLAGS at the end of the file.
CPPFLAGS += -isystem ../src_deps/metal-cpp

include prorab.mk
include prorab-license.mk
include prorab-clang-format.mk
include prorab-install-dbgsrc.mk

$(eval $(call prorab-config, ../config))

this_src_dir := ruis/render/metal

this_name := ruis-render-metal$(this_dbg)

this_soname := $(shell cat $(d)soname.txt)

this_srcs += $(call prorab-src-dir, $(this_src_dir))

this_ldlibs += -framework Metal
this_ldlibs += -framework QuartzCore
this_ldlibs += -framework Foundation

this_ldlibs += -l ruis$(this_dbg)
this_ldlibs += -l utki$(this_dbg)
this_ldlibs += -l rasterimage$(this_dbg)

$(eval $(prorab-build-lib))

this_license_file := ../LICENSE
$(eval $(prorab-license))

$(eval $(prorab-clang-format))

$(eval $(prorab-install-dbgsrc))
