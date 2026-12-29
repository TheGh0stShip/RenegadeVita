#pragma once

#include <cstdint>
#include <vector>

// Dialogue options are static until the next level load. Keep the original
// order, including repeated and untranslated remarks. Translation and sound
// choice remain live. No conversation or definition pointers survive here.
class A35RemarkIndex {
public:
	static constexpr unsigned kMaxTexts = 4096U;
	static constexpr unsigned kMaxDefinitions = 128U;

	// Observe the load-time walk without suppressing any of its work. An
	// oversized sequence must fall back in full, never replay a prefix.
	template<class Enumerate, class Visit>
	void Collect(int definition, Enumerate enumerate, Visit visit)
	{
		const auto begin = static_cast<uint16_t>(texts.size());
		bool fits = spans.size() < kMaxDefinitions;
		enumerate([&](int text) {
			if (fits && texts.size() < kMaxTexts) texts.push_back(text);
			else fits = false;
			visit(text);
		});
		if (fits) spans.push_back({definition, begin, static_cast<uint16_t>(texts.size())});
		else texts.resize(begin);
	}

	template<class Visit>
	bool Replay(int definition, Visit visit) const
	{
		for (const Span &span : spans) {
			if (span.definition != definition) continue;
			for (unsigned i = span.begin; i < span.end; ++i) visit(texts[i]);
			return true;
		}
		return false;
	}

private:
	struct Span {
		int definition;
		uint16_t begin, end;
	};
	std::vector<Span> spans;
	std::vector<int> texts;
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
