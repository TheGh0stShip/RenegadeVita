#pragma once
#include <arpa/inet.h>
#include <psp2/net/netctl.h>

// NetCtl reports the current WLAN adapter, whereas resolving the device
// hostname can return no usable LAN address. WWNet stores network byte order.
inline unsigned long Renegade_Vita_LAN_Address(unsigned long *addresses, unsigned long capacity)
{
	if (!addresses || !capacity) return 0;
	SceNetCtlInfo info{};
	if (sceNetCtlInetGetInfo(SCE_NETCTL_INFO_GET_IP_ADDRESS, &info) < 0 ||
		info.ip_address[sizeof(info.ip_address) - 1] != 0) return 0;
	struct in_addr ip{};
	if (inet_pton(AF_INET, info.ip_address, &ip) != 1) return 0;
	const unsigned first = ntohl(ip.s_addr) >> 24;
	if (first == 0 || first == 127 || first >= 224) return 0;
	addresses[0] = ip.s_addr;
	return 1;
}
