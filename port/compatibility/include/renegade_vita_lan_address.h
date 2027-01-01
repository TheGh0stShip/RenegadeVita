#pragma once
#include <arpa/inet.h>
#include <psp2/net/netctl.h>
#include <psp2/sysmodule.h>
#include <string.h>

#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
int A30_Vita_Log(const char *format, ...) __attribute__((format(printf, 1, 2)));
#endif

// The pinned Vita newlib uses this same initializer for gethostname and
// socket. It owns the network heap and NetCtl lifetime. Our WSAStartup
// shim only implements WinSock's return convention.
extern "C" int _vita_net_init(void);

// NetCtl reports the current WLAN adapter, whereas resolving the device
// hostname can return no usable LAN address. WWNet stores network byte order.
inline unsigned long Renegade_Vita_LAN_Address(unsigned long *addresses, unsigned long capacity)
{
	if (!addresses || !capacity) return 0;
	const auto unavailable = [](const char *step, int result) -> unsigned long {
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
		A30_Vita_Log("A4 LAN: adapter step=%s code=%08x\n", step, unsigned(result));
#else
		(void)step;
		(void)result;
#endif
		return 0;
	};
	// Newlib can remember an earlier attempt even when loading failed.
	// Never call a NetCtl import while the module is absent.
	const int init = _vita_net_init();
	if (init != 0) return unavailable("newlib", init);
	const int module = sceSysmoduleIsLoaded(SCE_SYSMODULE_NET);
	if (module != 0) return unavailable("module", module);
	SceNetCtlInfo info{};
	const int query = sceNetCtlInetGetInfo(SCE_NETCTL_INFO_GET_IP_ADDRESS, &info);
	if (query < 0) return unavailable("netctl", query);
	// NetCtl returns a union. Bytes beyond the string terminator can be
	// nonzero even when the IPv4 string is complete.
	if (!memchr(info.ip_address, 0, sizeof(info.ip_address))) return unavailable("length", 0);
	struct in_addr ip{};
	if (inet_pton(AF_INET, info.ip_address, &ip) != 1) return unavailable("parse", 0);
	const unsigned first = ntohl(ip.s_addr) >> 24;
	if (first == 0 || first == 127 || first >= 224) return unavailable("unusable", 0);
	addresses[0] = ip.s_addr;
	return 1;
}
