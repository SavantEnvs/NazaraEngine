// Shared setup for the Audio harnesses: the Audio module is initialised once with noAudio (no playback
// device), as upstream's unit tests do (tests/UnitTests/main.cpp). Module state is read-only afterwards.
#pragma once
#include <Nazara/Audio/Audio.hpp>
#include <Nazara/Audio/SoundBuffer.hpp>
#include <Nazara/Audio/SoundStream.hpp>
#include <Nazara/Core/Log.hpp>
#include <Nazara/Core/Modules.hpp>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <vector>

static inline void NzAudioFuzzInit()
{
	static Nz::Modules<Nz::Audio>* modules = []
	{
		Nz::Audio::Config config;
		config.noAudio = true;
		auto* m = new Nz::Modules<Nz::Audio>(config); // never destroyed: avoids exit-time teardown cost
		Nz::Log::Enable(false); // set once; loaders log every rejected input
		return m;
	}();
	(void) modules;
}

