// Fuzzes Nz::SoundStream::OpenFromMemory and a bounded Read loop: the streaming decoders (drwav /
// drmp3 / libflac / libvorbis / libopus) behind Nazara's SoundStream loaders.
#include "fuzz_audio_common.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	NzAudioFuzzInit();
	if (size == 0) // ResourceLoader::LoadFromMemory asserts size != 0 ("no data to load", ResourceLoader.inl)
		return -1;
	try
	{
		std::shared_ptr<Nz::SoundStream> stream = Nz::SoundStream::OpenFromMemory(data, size);
		if (!stream)
			return 0;
		std::size_t channels = stream->GetChannels().size();
		if (channels == 0)
			return 0;
		constexpr Nz::UInt64 FramesPerRead = 1024;
		std::vector<std::byte> out(FramesPerRead * channels * 8); // 8 bytes covers every AudioFormat sample
		Nz::UInt64 cursor = 0;
		for (int i = 0; i < 64; ++i)
		{
			auto result = stream->Read(cursor, out.data(), FramesPerRead);
			if (result.IsErr() || result.GetValue().readFrame == 0)
				break;
			cursor = result.GetValue().cursorPosition;
		}
	}
	catch (const std::exception&)
	{
	}
	return 0;
}
