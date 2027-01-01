#pragma once

#include <stddef.h>
#include <stdint.h>

// Both original LAN edit controls accept nine characters. Use the same
// portable subset for a console-derived default and leave the field editable.
namespace RenegadeVitaPlayerName {
constexpr size_t Max = 9;
inline bool LetterOrDigit(unsigned char ch)
{
	return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
		(ch >= '0' && ch <= '9');
}

inline void Suggest(char (&out)[Max + 1], const char *console, bool tv,
	uint32_t host_address)
{
	size_t n = 0;
	// The name comes from the system parameter, never an online account.
	if (console) {
		for (size_t i = 0; i < 16 && console[i] && n < Max - 3; ++i) {
			const unsigned char ch = static_cast<unsigned char>(console[i]);
			if (LetterOrDigit(ch)) out[n++] = static_cast<char>(ch);
		}
	}
	if (!n) {
		const char *fallback = tv ? "PSTV" : "Vita";
		while (*fallback) out[n++] = *fallback++;
	}
	// Repeated system names are common. A bijection modulo 36^2 keeps
	// suggestions distinct on a /24 without storing a hardware identifier.
	// WWNet still arbitrates manual names and collisions on larger subnets.
	constexpr char symbols[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
	const unsigned tag = ((host_address % 1296u) * 673u + 371u) % 1296u;
	out[n++] = '-';
	out[n++] = symbols[tag / 36u];
	out[n++] = symbols[tag % 36u];
	out[n] = 0;
}
} // namespace RenegadeVitaPlayerName

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
