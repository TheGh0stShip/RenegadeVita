#pragma once
#include <arpa/inet.h>
#include <psp2/net/netctl.h>
#include <psp2/sysmodule.h>

// The pinned Vita newlib uses this same initializer for gethostname and
// socket. It owns the network heap and NetCtl lifetime. Our WSAStartup
// shim only implements WinSock's return convention.
extern "C" int _vita_net_init(void);

// NetCtl reports the current WLAN adapter, whereas resolving the device
// hostname can return no usable LAN address. WWNet stores network byte order.
inline unsigned long Renegade_Vita_LAN_Address(unsigned long *addresses, unsigned long capacity)
{
	if (!addresses || !capacity) return 0;
	// Newlib can remember an earlier attempt even when loading failed.
	// Never call a NetCtl import while the module is absent.
	if (_vita_net_init() != 0 || sceSysmoduleIsLoaded(SCE_SYSMODULE_NET) != 0)
		return 0;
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
