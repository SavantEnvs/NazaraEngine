// Fuzzes Nz::Image::LoadFromMemory (STB/DDS/PCX/GIF loaders, format probing) then the pixel helpers
// that read the decoded buffer: HasAlpha, ConvertTo, FlipVertically.
#include "fuzz_common.hpp"
#include <Nazara/Core/Image.hpp>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	NzFuzzInit();
	if (size == 0) // ResourceLoader::LoadFromMemory asserts size != 0 ("no data to load", ResourceLoader.inl)
		return -1;
	try
	{
		std::shared_ptr<Nz::Image> img = Nz::Image::LoadFromMemory(data, size);
		if (!img)
			return 0;
		volatile bool alpha = img->HasAlpha();
		(void) alpha;
		if (img->ConvertTo(Nz::PixelFormat::RGBA8))
		{
			img->HasAlpha();
			img->FlipVertically();
		}
	}
	catch (const std::exception&)
	{
	}
	return 0;
}
