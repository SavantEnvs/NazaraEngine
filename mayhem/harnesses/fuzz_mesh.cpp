// Fuzzes Nz::Mesh::LoadFromMemory (OBJ, MD2 and MD5Mesh loaders, submesh generation), animated and static.
#include "fuzz_common.hpp"
#include <Nazara/Core/Mesh.hpp>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	NzFuzzInit();
	if (size == 0) // ResourceLoader::LoadFromMemory asserts size != 0 ("no data to load", ResourceLoader.inl)
		return -1;
	try
	{
		Nz::MeshParams params;
		Nz::Mesh::LoadFromMemory(data, size, params);
		params.animated = false;
		Nz::Mesh::LoadFromMemory(data, size, params);
	}
	catch (const std::exception&)
	{
	}
	return 0;
}
