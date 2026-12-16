// Fuzzes the Unicode-aware helpers of Nazara/Core/StringExt. The input is split at the first NUL byte
// into two strings (lhs, rhs) so the two-argument comparisons see independent lengths.
#include "fuzz_common.hpp"
#include <Nazara/Core/StringExt.hpp>
#include <string_view>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	NzFuzzInit();
	std::string_view all(reinterpret_cast<const char*>(data), size);
	std::size_t sep = all.find('\0');
	std::string_view lhs = all.substr(0, sep);
	std::string_view rhs = (sep == std::string_view::npos) ? std::string_view() : all.substr(sep + 1);
	try
	{
		Nz::EndsWith(lhs, rhs, Nz::CaseIndependent{});
		Nz::EndsWith(lhs, rhs, Nz::UnicodeAware{});
		Nz::EndsWith(lhs, rhs, Nz::CaseIndependent{}, Nz::UnicodeAware{});
		Nz::StartsWith(lhs, rhs, Nz::CaseIndependent{});
		Nz::StartsWith(lhs, rhs, Nz::UnicodeAware{});
		Nz::StartsWith(lhs, rhs, Nz::CaseIndependent{}, Nz::UnicodeAware{});
		Nz::StringEqual(lhs, rhs, Nz::UnicodeAware{});
		Nz::StringEqual(lhs, rhs, Nz::CaseIndependent{}, Nz::UnicodeAware{});
		Nz::MatchPattern(lhs, rhs);
		Nz::ComputeCharacterCount(lhs);
		Nz::ToLower(lhs, Nz::UnicodeAware{});
		Nz::ToUpper(lhs, Nz::UnicodeAware{});
		Nz::TrimLeft(lhs, Nz::UnicodeAware{});
		Nz::TrimRight(lhs, Nz::UnicodeAware{});
		Nz::GetWord(lhs, rhs.size() % 8, Nz::UnicodeAware{});
		Nz::GetWord(lhs, rhs.size() % 8);
		Nz::Substring(lhs, rhs.size() % 16, 4, Nz::UnicodeAware{});
		Nz::GetCharacterPosition(lhs, rhs.size() % 16);
		Nz::FromUtf32String(Nz::ToUtf32String(lhs));
		Nz::FromUtf16String(Nz::ToUtf16String(lhs));
	}
	catch (const std::exception&) // utfcpp throws on invalid UTF-8
	{
	}
	return 0;
}
