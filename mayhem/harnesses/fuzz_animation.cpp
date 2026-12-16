// Fuzzes Nz::Animation::LoadFromMemory (MD5Anim parser and skeletal animation building).
#include "fuzz_common.hpp"
#include <Nazara/Core/Animation.hpp>
#include <Nazara/Core/Skeleton.hpp>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	NzFuzzInit();
	if (size == 0) // ResourceLoader::LoadFromMemory asserts size != 0 ("no data to load", ResourceLoader.inl)
		return -1;
	try
	{
		// AnimationParams::IsValid() requires a reference skeleton; the MD5Anim loader takes the joint
		// layout from the file, so one fixed, read-only skeleton serves every input.
		static const Nz::Skeleton* skeleton = []
		{
			Nz::Skeleton* s = new Nz::Skeleton;
			s->Create(1);
			return s;
		}();
		Nz::AnimationParams params;
		params.skeleton = skeleton;
		std::shared_ptr<Nz::Animation> anim = Nz::Animation::LoadFromMemory(data, size, params);
		if (anim)
		{
			volatile std::size_t n = anim->GetFrameCount() + anim->GetJointCount();
			(void) n;
		}
	}
	catch (const std::exception&)
	{
	}
	return 0;
}
