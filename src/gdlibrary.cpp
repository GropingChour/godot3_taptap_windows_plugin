#include "godot3taptap.h"
#include "ZipArchiver.h"

using namespace godot;

extern "C" void GDN_EXPORT godot_gdnative_init(godot_gdnative_init_options *o) {
	godot::Godot::gdnative_init(o);
}

extern "C" void GDN_EXPORT godot_gdnative_terminate(godot_gdnative_terminate_options *o) {
	godot::Godot::gdnative_terminate(o);
}

extern "C" void GDN_EXPORT godot_nativescript_init(void *handle) {
	godot::Godot::nativescript_init(handle);

	// Register the Godot3Taptap class
	godot::register_class<godot::Godot3Taptap>();
	
	// Register the ZipArchiver class
	godot::register_class<godot::ZipArchiver>();
}