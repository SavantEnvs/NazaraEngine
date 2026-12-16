// Fuzzes Nz::IpAddress::BuildFromAddress (IPv4/IPv6/port text parser) and the ToString round trip.
#include "fuzz_common.hpp"
#include <Nazara/Network/IpAddress.hpp>
#include <string>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	NzFuzzInit();
	std::string str(reinterpret_cast<const char*>(data), size); // BuildFromAddress takes a C string
	Nz::IpAddress ip;
	if (!ip.BuildFromAddress(str.c_str()))
		return 0;
	std::string text = ip.ToString();
	ip.IsLoopback();
	Nz::IpAddress again;
	again.BuildFromAddress(text.c_str());
	again.ToString(false);
	return 0;
}
