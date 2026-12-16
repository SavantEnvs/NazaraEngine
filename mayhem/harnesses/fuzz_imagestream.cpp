// Fuzzes Nz::ImageStream::OpenFromMemory (the GIF/LZW streaming decoder) and DecodeNextFrame.
#include "fuzz_common.hpp"
#include <Nazara/Core/ImageStream.hpp>
#include <Nazara/Core/PixelFormat.hpp>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	NzFuzzInit();
	if (size == 0) // ResourceLoader::LoadFromMemory asserts size != 0 ("no data to load", ResourceLoader.inl)
		return -1;
	try
	{
		std::shared_ptr<Nz::ImageStream> stream = Nz::ImageStream::OpenFromMemory(data, size);
		if (!stream)
			return 0;
		Nz::Vector2ui dims = stream->GetSize();
		// The caller owns the frame buffer and sizes it from GetSize()/GetPixelFormat(); cap it so a
		// header claiming 65535x65535 does not turn into a multi-GB allocation (an OOM, not a bug).
		if (dims.x == 0 || dims.y == 0 || std::uint64_t(dims.x) * dims.y > 1024 * 1024)
			return 0;
		std::vector<std::uint8_t> frame(Nz::PixelFormatInfo::ComputeSize(stream->GetPixelFormat(), dims.x, dims.y, 1));
		for (int i = 0; i < 16; ++i)
		{
			if (!stream->DecodeNextFrame(frame.data(), nullptr))
				break;
		}
		stream->Seek(0);
		stream->DecodeNextFrame(frame.data(), nullptr);
	}
	catch (const std::exception&)
	{
	}
	return 0;
}
