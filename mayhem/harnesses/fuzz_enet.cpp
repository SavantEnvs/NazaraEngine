// Fuzzes the ENet reliable-UDP protocol in Nazara/Network: a fresh ENetHost listens on loopback for
// each input, the input is split into datagrams (2-byte little-endian length prefix each) that a
// UdpSocket sends to the host, and ENetHost::Service processes them after every datagram
// (ReceiveIncomingCommands -> HandleConnect / fragments / acks in ENetPeer).
#define NZ_FUZZ_NETWORK
#include "fuzz_common.hpp"
#include <Nazara/Network/ENetHost.hpp>
#include <Nazara/Network/UdpSocket.hpp>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	NzFuzzInit();
	Nz::ENetHost host;
	if (!host.Create(Nz::IpAddress(127, 0, 0, 1, 0), 4, 4))
		return 0;
	Nz::IpAddress target = host.GetBoundAddress();
	Nz::UdpSocket client;
	if (!client.Create(Nz::NetProtocol::IPv4))
		return 0;
	client.Bind(Nz::IpAddress(127, 0, 0, 1, 0));

	Nz::ENetEvent event;
	std::size_t pos = 0;
	int datagrams = 0;
	while (pos + 2 <= size && datagrams < 64)
	{
		std::size_t len = data[pos] | (std::size_t(data[pos + 1]) << 8);
		pos += 2;
		if (len > size - pos)
			len = size - pos;
		std::size_t sent;
		if (len > 0) // UdpSocket::Send asserts a non-empty buffer (UdpSocket.cpp)
			client.Send(target, data + pos, len, &sent);
		pos += len;
		datagrams++;
		for (int i = 0; i < 4 && host.Service(&event, 0) > 0; ++i)
			event.packet.Reset();
	}
	host.Flush();
	return 0;
}
