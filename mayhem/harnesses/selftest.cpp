// Known-answer checks of the Nazara Core/Network/Audio APIs the fuzz targets exercise. Built by
// mayhem/build.sh, run by mayhem/test.sh. Prints one "PASS <name>" / "FAIL <name>" line per check.
#include <Nazara/Core/Modules.hpp>
#include <Nazara/Audio/Audio.hpp>
#include <Nazara/Audio/SoundBuffer.hpp>
#include <Nazara/Audio/SoundStream.hpp>
#include <Nazara/Core/Animation.hpp>
#include <Nazara/Core/Image.hpp>
#include <Nazara/Core/Mesh.hpp>
#include <Nazara/Core/StringExt.hpp>
#include <Nazara/Network/Network.hpp>
#include <Nazara/Network/IpAddress.hpp>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

static int failures = 0;
static void Check(const char* name, bool ok)
{
	std::printf("%s %s\n", ok ? "PASS" : "FAIL", name);
	if (!ok)
		failures++;
}

static std::vector<char> ReadAll(const char* path)
{
	std::ifstream f(path, std::ios::binary);
	return std::vector<char>(std::istreambuf_iterator<char>(f), {});
}

int main(int argc, char** argv)
{
	if (argc < 2)
	{
		std::fprintf(stderr, "usage: %s <data dir>\n", argv[0]);
		return 2;
	}
	std::string dir = argv[1];
	Nz::Audio::Config audioConfig;
	audioConfig.noAudio = true; // no playback device, as upstream's unit tests do
	Nz::Modules<Nz::Audio, Nz::Network> nazara(audioConfig);

	Nz::IpAddress ip;
	Check("ip_v4_parse", ip.BuildFromAddress("127.0.0.1:80") && ip.GetPort() == 80 && ip.IsLoopback() && ip.ToString() == "127.0.0.1:80");
	Nz::IpAddress ip6;
	Check("ip_v6_parse", ip6.BuildFromAddress("[::1]:443") && ip6.GetPort() == 443 && ip6.IsLoopback());
	Nz::IpAddress bad;
	Check("ip_reject", !bad.BuildFromAddress("300.1.2.3"));

	Check("str_endswith_unicode", Nz::EndsWith("Héllo wörld", "wörld", Nz::UnicodeAware{}) && !Nz::EndsWith("ö", "wörld", Nz::UnicodeAware{}));
	Check("str_endswith_ci", Nz::EndsWith("Hello World", "WORLD", Nz::CaseIndependent{}));
	Check("str_startswith_ci_unicode", Nz::StartsWith("ÉCOLE normale", "école", Nz::CaseIndependent{}, Nz::UnicodeAware{}));
	Check("str_toupper_unicode", Nz::ToUpper("straße é", Nz::UnicodeAware{}) == "STRASSE É" || Nz::ToUpper("straße é", Nz::UnicodeAware{}) == "STRAßE É");
	Check("str_charcount", Nz::ComputeCharacterCount("héllo") == 5);
	std::string sentence = "\nSay hello\tto    Nazara\u00A0Engine\n\t!  "; // cases from upstream's StringExtTest
	Check("str_getword", Nz::GetWord(sentence, 2) == "to" && Nz::GetWord(sentence, 3) == "Nazara\u00A0Engine" && Nz::GetWord(sentence, 4, Nz::UnicodeAware{}) == "Engine" && Nz::GetWord(sentence, 6, Nz::UnicodeAware{}).empty());
	Check("str_matchpattern", Nz::MatchPattern("texture.png", "*.png") && !Nz::MatchPattern("texture.png", "*.jpg"));

	std::vector<char> png = ReadAll((dir + "/image.png").c_str());
	std::shared_ptr<Nz::Image> img = Nz::Image::LoadFromMemory(png.data(), png.size());
	Check("image_png_load", img && img->GetWidth() > 0 && img->GetHeight() > 0);
	std::vector<char> sizeText = ReadAll((dir + "/image.size").c_str());
	std::string dims = img ? std::to_string(img->GetWidth()) + "x" + std::to_string(img->GetHeight()) + "\n" : std::string();
	Check("image_png_size", img && dims == std::string(sizeText.begin(), sizeText.end()));
	Check("image_png_alpha", img && img->HasAlpha());
	Check("image_garbage_rejected", Nz::Image::LoadFromMemory("not an image", 12) == nullptr);

	std::vector<char> obj = ReadAll((dir + "/cube.obj").c_str());
	Nz::MeshParams meshParams;
	meshParams.animated = false;
	std::shared_ptr<Nz::Mesh> mesh = Nz::Mesh::LoadFromMemory(obj.data(), obj.size(), meshParams);
	Check("mesh_obj_load", mesh && mesh->GetSubmeshCount() == 1 && mesh->GetVertexCount() > 0);

	// tone_mono16.wav: 400 frames of a 16-bit mono sine at 8000 Hz.
	std::vector<char> wav = ReadAll((dir + "/tone_mono16.wav").c_str());
	std::shared_ptr<Nz::SoundBuffer> sound = Nz::SoundBuffer::LoadFromMemory(wav.data(), wav.size());
	Check("sound_wav_load", sound && sound->GetFrameCount() == 400 && sound->GetSampleRate() == 8000 && sound->GetChannels().size() == 1 && sound->GetFormat() == Nz::AudioFormat::Signed16);
	std::shared_ptr<Nz::SoundStream> stream = Nz::SoundStream::OpenFromMemory(wav.data(), wav.size());
	bool streamOk = stream && stream->GetFrameCount() == 400 && stream->GetSampleRate() == 8000;
	if (streamOk)
	{
		// sample 1 is sin(0.3) * 12000 = 3546 as int16 (the wave writer truncates toward zero)
		std::vector<float> frames(400 * 2); // room for 400 frames of any AudioFormat up to 8 bytes
		auto r = stream->Read(0, frames.data(), 400);
		streamOk = r.IsOk() && r.GetValue().readFrame == 400;
		if (streamOk && stream->GetFormat() == Nz::AudioFormat::Floating32)
			streamOk = frames[0] == 0.f && frames[1] > 0.1081f && frames[1] < 0.1083f;
		else if (streamOk && stream->GetFormat() == Nz::AudioFormat::Signed16)
			streamOk = reinterpret_cast<const Nz::Int16*>(frames.data())[1] == 3546;
		else
			streamOk = false;
	}
	Check("sound_stream_wav_read", streamOk);

	std::printf("SUMMARY failures=%d\n", failures);
	return failures == 0 ? 0 : 1;
}
