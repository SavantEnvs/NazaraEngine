// Fuzzes the exported text parsers Nz::OBJParser::Parse and Nz::MTLParser::Parse over an in-memory stream.
// (Mesh::LoadFromMemory never reaches MTLParser: the OBJ loader opens .mtl files by path.)
#include "fuzz_common.hpp"
#include <Nazara/Core/MemoryView.hpp>
#include <Nazara/Core/Formats/MTLParser.hpp>
#include <Nazara/Core/Formats/OBJParser.hpp>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	NzFuzzInit();
	try
	{
		{
			Nz::MemoryView stream(data, size);
			Nz::MTLParser parser;
			parser.Parse(stream);
		}
		{
			Nz::MemoryView stream(data, size);
			Nz::OBJParser parser;
			parser.Parse(stream);
		}
	}
	catch (const std::exception&)
	{
	}
	return 0;
}
