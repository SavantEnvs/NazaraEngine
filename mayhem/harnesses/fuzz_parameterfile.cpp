// Fuzzes Nz::ParameterFile, the tokenizer/parser behind .passlist files, with the same schema the
// Graphics PipelinePassList loader declares (src/Nazara/Graphics/Formats/PipelinePassListLoader.cpp):
// nested blocks, identifiers, strings, numbers, lists and optional blocks. The Graphics loader itself
// needs a render device, so the schema is mirrored here and the values are only collected.
#include "fuzz_common.hpp"
#include <Nazara/Core/MemoryView.hpp>
#include <Nazara/Core/ParameterFile.hpp>
#include <string>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	NzFuzzInit();
	Nz::MemoryView stream(data, size);
	Nz::ParameterFile file(stream);
	std::vector<std::string> values;
	try
	{
		std::string finalOutput;
		file.Parse(
			"passlist", [&](Nz::ParameterFileSection section, std::string passListName)
			{
				values.push_back(std::move(passListName));
				section.Block(
					"attachment", [&](Nz::ParameterFileSection s, std::string name)
					{
						std::string format;
						double height = 1.0;
						double width = 1.0;
						s.Block("format", &format, "height", &height, "width", &width);
						values.push_back(name + format + std::to_string(width * height));
					},
					"attachmentproxy", [&](std::string name, std::string target)
					{
						values.push_back(name + target);
					},
					"attachmentview", [&](Nz::ParameterFileSection s, std::string name)
					{
						std::string target, format, planes;
						s.Block("attachment", &target, "format", &format, "planes", &planes);
						values.push_back(name + target + format + planes);
					},
					"pass", [&](Nz::ParameterFileSection s, std::string name)
					{
						std::string clearDepth, dsIn, dsOut;
						s.Block(
							"cleardepth", &clearDepth,
							"depthstencilinput", &dsIn,
							"depthstenciloutput", &dsOut,
							"impl", [&](Nz::ParameterFileSection implSection, std::string impl)
							{
								values.push_back(impl);
								implSection.Block(Nz::ParameterFile::OptionalBlock,
									Nz::ParameterFile::List, [&](Nz::ParameterFile::Identifier key, std::string value)
									{
										values.push_back(key.value + value);
									});
							},
							"input", [&](std::string in, std::string attachment)
							{
								values.push_back(in + attachment);
							},
							"output", [&](Nz::ParameterFileSection outSection, std::string out, std::string attachment)
							{
								std::string clearColor;
								outSection.Block(Nz::ParameterFile::OptionalBlock, "clearcolor", &clearColor);
								values.push_back(out + attachment + clearColor);
							},
							"flag", [&](std::string flag)
							{
								values.push_back(std::move(flag));
							});
						values.push_back(name + clearDepth + dsIn + dsOut);
					},
					"output", &finalOutput);
			});
	}
	catch (...) // ParameterFile reports syntax errors by throwing
	{
	}
	return 0;
}
