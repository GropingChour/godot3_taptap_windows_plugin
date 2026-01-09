#include "taptap.h"

extern "C" void GDN_EXPORT godot_gdnative_init(godot_gdnative_init_options *o) {
	godot::Godot::gdnative_init(o);
}

extern "C" void GDN_EXPORT godot_gdnative_terminate(godot_gdnative_terminate_options *o) {
	godot::Godot::gdnative_terminate(o);
}

extern "C" void GDN_EXPORT godot_nativescript_init(void *handle) {
	godot::Godot::nativescript_init(handle);

	// Register TapTap singleton
	godot::register_class<godot::TapTap>();
}

extern "C" void GDN_EXPORT godot_gdnative_singleton() {
	// This function is called to create the singleton instance when Singleton is enabled in .gdnlib
	// The singleton will be automatically created by Godot
}