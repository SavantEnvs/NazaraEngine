// Fuzzes Nz::SoundBuffer::LoadFromMemory: format probing and whole-file decoding through the drwav /
// drmp3 / libflac / libvorbis / libopus loaders and Nazara's channel-mapping and sample-conversion glue.
#include "fuzz_audio_common.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	NzAudioFuzzInit();
	if (size == 0) // ResourceLoader::LoadFromMemory asserts size != 0 ("no data to load", ResourceLoader.inl)
		return -1;
	try
	{
		if (std::shared_ptr<Nz::SoundBuffer> buffer = Nz::SoundBuffer::LoadFromMemory(data, size))
		{
			volatile Nz::UInt64 frames = buffer->GetFrameCount();
			(void) frames;
		}
	}
	catch (const std::exception&)
	{
	}
	return 0;
}
