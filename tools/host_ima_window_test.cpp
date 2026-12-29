// Exercise the actual loader, provider ownership and both mixer specializations.
#include "../port/audio/vita/renegade_miles_provider.cpp"
#include <cassert>

namespace {
using Bytes = std::vector<uint8_t>;
using Clock = std::chrono::steady_clock;
using Times = std::vector<double>;

void Put(Bytes &out, size_t at, uint32_t value, size_t count = 4)
{
	for (size_t i = 0; i < count; ++i) out.at(at+i) = value >> (8*i);
}

Bytes Fixture(unsigned channels, unsigned blocks)
{
	const size_t align = channels * 512U;
	Bytes b(60U + align * blocks);
	std::memcpy(b.data(), "RIFF", 4);
	Put(b, 4, b.size()-8);
	std::memcpy(b.data()+8, "WAVEfmt ", 8);
	Put(b, 16, 20);
	Put(b, 20, 17, 2);
	Put(b, 22, channels, 2);
	Put(b, 24, 22050);
	Put(b, 28, 22050 * align / 1017);
	Put(b, 32, align, 2);
	Put(b, 34, 4, 2);
	Put(b, 36, 2, 2);
	Put(b, 38, 1017, 2);
	std::memcpy(b.data()+40, "fact", 4);
	Put(b, 44, 4);
	Put(b, 48, 1017 * blocks - 877);
	std::memcpy(b.data()+52, "data", 4);
	Put(b, 56, b.size()-60);
	for (size_t i = 60; i < b.size(); ++i) b[i] = (i * 101 + i / 257) & 255;
	for (unsigned i = 0; i < blocks; ++i) {
		for (unsigned c = 0; c < channels; ++c) b[62+i*align+4*c] = (i+37*c)%89;
	}
	return b;
}

std::unique_ptr<uint8_t[]> Copy(const Bytes &b)
{
	std::unique_ptr<uint8_t[]> image(new uint8_t[b.size()]);
	std::memcpy(image.get(), b.data(), b.size());
	return image;
}

void Load(RenegadeMilesSample &sample, const Bytes &b, bool keep, Times *timing = nullptr)
{
	RenegadeArchiveReader reader;
	RenegadeSoundLoad load;
	load.image = Copy(b);
	load.keep = keep;
	load.state = RenegadeSoundLoad::Present;
	load.bytes = b.size();
	const uint8_t *original = load.image.get();
	const auto started = Clock::now();
	std::unique_ptr<RenegadeMilesPreparedSource> prepared(Prepare_Sound_Load(load, reader));
	if (timing) timing->push_back(std::chrono::duration<double, std::micro>(Clock::now()-started).count());
	assert(prepared && (keep ? load.image.get() == original : !load.image));
	if (keep) assert(!prepared->ima && !std::memcmp(original, b.data(), b.size()));
	assert(Publish_Stream_Source_Locked(&sample, prepared.get()));
	assert(sample.pcm && !sample.mpeg && !sample.pcm->cached);
}

struct Result {
	int16_t audio[2*kOutputFrames];
	RenegadeMilesMixSummary summary;
};

void Mix(RenegadeMilesSample &voice, Result &result, Times *timing)
{
	assert(g_samples.push_back(&voice));
	const auto start = Clock::now();
	Mix_Locked(result.audio, kOutputFrames, &result.summary);
	if (timing) timing->push_back(std::chrono::duration<double, std::micro>(Clock::now()-start).count());
	g_samples.clear();
}

void Compare(const Bytes &b, bool benchmark)
{
	assert(!g_pcm_live_bytes);
	RenegadeMilesSample whole, blocks;
	Load(whole, b, true);
	Load(blocks, b, false);
	const auto &w = whole.wave;
	const auto &v = blocks.wave;
	assert(w.channels == v.channels && w.sample_rate == v.sample_rate);
	assert(w.fact_sample_frames == v.fact_sample_frames && w.estimated_sample_frames == v.estimated_sample_frames);
	assert(w.untrimmed_sample_frames == v.untrimmed_sample_frames && w.trimmed_sample_frames == v.trimmed_sample_frames);
	assert(whole.encoded_data_bytes == blocks.encoded_data_bytes);
	const size_t count = Sample_Frame_Count(&whole);
	assert(count && count == Sample_Frame_Count(&blocks));
	assert(whole.pcm->wave.Frame_Count() == count);
	auto &ima = blocks.pcm->ima;
	if (!ima) {
		assert(!benchmark && whole.pcm->wave.samples == blocks.pcm->wave.samples);
		std::puts("fallback");
		return;
	}
	assert(blocks.pcm->wave.samples.empty() && !ima->Pair(count));
	const size_t resident = Pcm_Bytes(blocks.pcm), full = Pcm_Bytes(whole.pcm);
	assert(resident < full && resident <= b.size()+4608);
	assert(g_pcm_live_bytes == full+resident);
	for (size_t frame = 0; frame < count; ++frame) {
		const int16_t *pair = ima->Pair(frame);
		for (size_t j = 0; j < 2; ++j) {
			const size_t offset = std::min(frame+j,count-1)*v.channels;
			for (size_t c = 0; c < v.channels; ++c)
				assert(pair[j*v.channels+c] == whole.pcm->wave.samples[offset+c]);
		}
	}
	std::printf("window %zu %zu %zu %zu\n", b.size(), count, full, resident);
	Times times[2], opens[2];
	for (size_t i = 0; i < (benchmark ? 1000U : 40U); ++i) {
		const double cursor = i%5 == 0 ? count-1.25 : (i*7919U)%count + 0.75;
		for (auto *s : {&whole, &blocks}) {
			s->loop_count = s->loops_remaining = i % 3;
			s->streaming = i % 2;
			s->playing = true;
			s->cursor = cursor;
			s->playback_rate = (i%3 == 0 ? 22050 : i%3 == 1 ? 48000 : 64000);
			s->volume = i%17 ? 99 : 0;
			s->pan = i%127;
		}
		Result results[2] = {};
		for (unsigned j : {unsigned(i%2), unsigned(1-i%2)})
			Mix(j ? blocks : whole, results[j], &times[j]);
		assert(!std::memcmp(results[0].audio, results[1].audio, sizeof(results[0].audio)));
		assert(!std::memcmp(&results[0].summary, &results[1].summary, sizeof(results[0].summary)));
		assert(whole.cursor == blocks.cursor && whole.playing == blocks.playing);
		assert(whole.loops_remaining == blocks.loops_remaining);
	}
	Clear_Sample_Image_Locked(&whole);
	assert(g_pcm_live_bytes == resident);
	Clear_Sample_Image_Locked(&blocks);
	assert(!g_pcm_live_bytes);
	if (!benchmark) return;
	for (unsigned i = 0; i < 100; ++i) {
		for (unsigned j : {i%2, 1-i%2}) {
			Load(whole, b, !j, &opens[j]);
			Clear_Sample_Image_Locked(&whole);
		}
	}
	for (Times *t : {&opens[0], &opens[1], &times[0], &times[1]}) {
		std::sort(t->begin(), t->end());
		for (unsigned q : {50U,95U,99U,100U}) std::printf("%.3f ", t->at(t->size()*q/100-1));
		std::puts("");
	}
}

void Reject(const Bytes &b)
{
	auto image = Copy(b);
	const uint8_t *ptr = image.get();
	DecodedWave metadata;
	WaveInfo info;
	metadata.channels = 42;
	info.channels = 43;
	assert(!ImaPlayback::Try_Open(image, b.size(), metadata, info));
	assert(ptr == image.get() && metadata.channels == 42 && info.channels == 43);
}
void Cached(const Bytes &b)
{
	g_pcm_cache_budget = 8U * 1024U * 1024U;
	RenegadeMilesSample a, other;
	for (auto *voice : {&a, &other}) {
		auto image = Copy(b);
		RenegadeMilesPreparedSource prepared;
		assert(Prepare_Stream_Source(image, b.size(), &prepared));
		assert(!image && prepared.ima);
		assert(Publish_Stream_Source_Locked(voice, &prepared));
	}
	assert(a.pcm == other.pcm && a.pcm->ima && a.pcm->cached);
	assert(g_pcm_cache_bytes == Pcm_Bytes(a.pcm) && g_pcm_cache_bytes == g_pcm_live_bytes);
	const int16_t first = a.pcm->ima->Pair(3)[0];
	Clear_Pcm_Cache();
	assert(!g_pcm_cache_bytes && g_pcm_live_bytes);
	assert(other.pcm->ima->Pair(12561));
	Clear_Sample_Image_Locked(&other);
	assert(a.pcm->ima->Pair(3)[0] == first);
	Clear_Sample_Image_Locked(&a);
	assert(!g_pcm_live_bytes);
	g_pcm_cache_budget = 0;
}
} // namespace

int main(int argc, char **argv)
{
	g_pcm_cache_budget = 0;
	if (argc == 2 && !std::strcmp(argv[1], "--archive")) {
		uint32_t size;
		while (std::fread(&size, sizeof(size), 1, stdin) == 1) {
			assert(size <= kMaximumWaveBytes);
			Bytes image(size);
			assert(std::fread(image.data(), 1, size, stdin) == size);
			Compare(image, false);
		}
		return 0;
	}
	assert(argc == 1 || (argc == 2 && !std::strcmp(argv[1], "--bench")));
	for (unsigned channels : {1U, 2U}) {
		const unsigned n = channels == 1 ? 920 : 460;
		Bytes b = Fixture(channels, n);
		Compare(b, argc == 2);
		Cached(b);
		assert(!g_pcm_live_bytes);
		Put(b, 48, n*1017);
		Compare(b, false);
		Put(b, 48, n*1017+1);
		if (channels == 1) Compare(b, false); else Reject(b);
		Put(b, 48, 0);
		Reject(b);
		Put(b, 48, n*1017-1);
		Put(b, 56, b.size()-61);
		if (channels == 1) {
			Compare(b, false);
			Put(b, 56, b.size()-60-512+62);
			Put(b, 48, n*1017+6600);
			Compare(b, false);
		} else {
			Put(b, 48, n*1017-8);
			Compare(b, false);
		}
		Put(b, 56, b.size()-60-512*channels+2);
		Reject(b);
		Put(b, 56, b.size()-60);
		b[b.size()-512*channels+4*(channels-1)+2] = 89;
		Reject(b);
		RenegadeMilesPreparedSource invalid;
		auto bad = Copy(b);
		assert(!Prepare_Stream_Source(bad, b.size(), &invalid) && bad);
		Bytes padded = Fixture(channels, 2);
		padded.resize(400000);
		Reject(padded);
		Bytes small = Fixture(channels, 100);
		auto image = Copy(small);
		RenegadeMilesPreparedSource ordinary;
		assert(Prepare_Stream_Source(image, small.size(), &ordinary));
		assert(image && !ordinary.ima && ordinary.wave.Frame_Count());
	}
	assert(!g_pcm_live_bytes);
	std::puts("IMA equivalence PASS");
}
