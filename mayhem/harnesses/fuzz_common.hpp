// Shared setup for the Nazara fuzz harnesses: the engine modules are initialised once per process
// (Core, plus Network when NZ_FUZZ_NETWORK is defined). Module state is read-only for the harnesses.
#pragma once
#include <Nazara/Core/Modules.hpp>
#include <Nazara/Core/Core.hpp>
#include <Nazara/Core/Log.hpp>
#ifdef NZ_FUZZ_NETWORK
#include <Nazara/Network/Network.hpp>
using NzFuzzModules = Nz::Modules<Nz::Network>;
#else
using NzFuzzModules = Nz::Modules<Nz::Core>;
#endif
#include <cstddef>
#include <cstdint>
#include <memory>

static inline void NzFuzzInit()
{
	static NzFuzzModules* modules = []
	{
		NzFuzzModules* m = new NzFuzzModules; // never destroyed: avoids exit-time teardown cost
		Nz::Log::Enable(false); // set once; loaders log every rejected input, which only slows fuzzing
		return m;
	}();
	(void) modules;
}
