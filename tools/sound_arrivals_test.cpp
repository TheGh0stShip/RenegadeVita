// Sounds that arrive while they play: nothing waits for the storage, and once
// the data is there everything is as if it had been there from the start.
#include "mss.h"
#include "renegade_miles_runtime_stats.h"
#include "renegade_miles_test.h"
#include "renegade_sound_arrivals.h"
#include "renegade_sound_index.h"
#include "renegade_wave_decoder.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <unistd.h>
#include <vector>

#define CHECK(condition) do { if (!(condition)) { \
	std::fprintf(stderr, "sound arrivals: %s:%d: %s\n", __FILE__, __LINE__, #condition); std::exit(1); } } while (0)

typedef std::vector<uint8_t> Bytes;

// Every open and read of the process passes here.
static pthread_t game_thread;
static std::atomic<bool> hold{false}, refuse{false};
static std::atomic<unsigned> game_opens{0U}, game_reads{0U}, reads{0U}, holding{0U};

extern "C" ssize_t __real_pread(int, void *, size_t, off_t);
extern "C" ssize_t __wrap_pread(int fd, void *to, size_t bytes, off_t at)
{
	if (pthread_equal(pthread_self(), game_thread)) ++game_reads;
	++reads;
	++holding;
	while (hold.load()) usleep(200);
	--holding;
	if (refuse.load()) return -1;
	return __real_pread(fd, to, bytes, at);
}
extern "C" int __real_open(const char *, int, ...);
extern "C" int __wrap_open(const char *path, int flags, ...)
{
	if (pthread_equal(pthread_self(), game_thread)) ++game_opens;
	return __real_open(path, flags);
}

static void Put(Bytes &data, uint32_t value, unsigned bytes)
{
	for (unsigned i = 0U; i < bytes; ++i) data.push_back(static_cast<uint8_t>(value >> 8U * i));
}
static void Put(Bytes &data, const char *text) { data.insert(data.end(), text, text + std::strlen(text)); }

static Bytes Tone(unsigned frames, unsigned rate, unsigned channels, double step)
{
	Bytes data;
	Put(data, "RIFF"); Put(data, 36U + frames * channels * 2U, 4U); Put(data, "WAVEfmt ");
	Put(data, 16U, 4U); Put(data, 1U, 2U); Put(data, channels, 2U); Put(data, rate, 4U);
	Put(data, rate * channels * 2U, 4U); Put(data, channels * 2U, 2U); Put(data, 16U, 2U);
	Put(data, "data"); Put(data, frames * channels * 2U, 4U);
	for (unsigned i = 0U; i < frames * channels; ++i)
		Put(data, static_cast<uint32_t>(static_cast<int>(9000.0 * std::sin(1.0 + i * step))), 2U);
	return data;
}

static uint32_t Directory_Key(std::string name)
{
	uint32_t crc = 0xffffffffU;
	for (char c : name) {
		crc ^= static_cast<uint8_t>(std::toupper(static_cast<unsigned char>(c)));
		for (unsigned bit = 0U; bit < 8U; ++bit) crc = (crc >> 1U) ^ ((crc & 1U) ? 0xedb88320U : 0U);
	}
	return ~crc;
}

struct Member { std::string name; Bytes data; uint32_t start; };

// The layout of the retail archives.
static void Write_Archive(const std::string &path, std::vector<Member> &members)
{
	Bytes file;
	Put(file, "MIX1"); Put(file, 0U, 4U); Put(file, 0U, 4U); Put(file, 0U, 4U);
	for (Member &member : members) {
		member.start = static_cast<uint32_t>(file.size());
		file.insert(file.end(), member.data.begin(), member.data.end());
		while (file.size() % 8U) file.push_back(0U);
	}
	const uint32_t directory = static_cast<uint32_t>(file.size());
	std::vector<const Member *> sorted;
	for (const Member &member : members) sorted.push_back(&member);
	std::sort(sorted.begin(), sorted.end(), [](const Member *a, const Member *b) {
		return Directory_Key(a->name) < Directory_Key(b->name); });
	Put(file, static_cast<uint32_t>(members.size()), 4U);
	for (const Member *member : sorted) {
		Put(file, Directory_Key(member->name), 4U);
		Put(file, member->start, 4U);
		Put(file, static_cast<uint32_t>(member->data.size()), 4U);
	}
	const uint32_t names = static_cast<uint32_t>(file.size());
	Put(file, static_cast<uint32_t>(members.size()), 4U);
	for (const Member &member : members) {
		file.push_back(static_cast<uint8_t>(member.name.size() + 1U));
		Put(file, member.name.c_str());
		file.push_back(0U);
	}
	for (unsigned i = 0U; i < 4U; ++i) {
		file[4U + i] = static_cast<uint8_t>(directory >> 8U * i);
		file[8U + i] = static_cast<uint8_t>(names >> 8U * i);
	}
	FILE *out = std::fopen(path.c_str(), "wb");
	CHECK(out && std::fwrite(file.data(), 1U, file.size(), out) == file.size() && std::fclose(out) == 0);
}

static std::string archive;
static std::vector<Member> members;

static const Member &Find(const char *name)
{
	for (const Member &member : members) if (member.name == name) return member;
	std::abort();
}

// The game's side of a stream: its ordinary callbacks and the place.
static unsigned callback_opens = 0U;
static bool as_image = false;
static size_t position = 0U;
static U32 AILCALLBACK Open(const char *name, AIL_FILE_HANDLE *handle)
{
	++callback_opens;
	position = 0U;
	*handle = reinterpret_cast<AIL_FILE_HANDLE>(&Find(name));
	return 1U;
}
static void AILCALLBACK Close(AIL_FILE_HANDLE) {}
static S32 AILCALLBACK Seek(AIL_FILE_HANDLE handle, S32 offset, U32 type)
{
	const Member &member = *reinterpret_cast<const Member *>(handle);
	position = type == AIL_FILE_SEEK_END ? member.data.size() + offset : type == AIL_FILE_SEEK_BEGIN ? offset : position + offset;
	return static_cast<S32>(position);
}
static U32 AILCALLBACK Read(AIL_FILE_HANDLE handle, void *buffer, U32 bytes)
{
	const Member &member = *reinterpret_cast<const Member *>(handle);
	bytes = std::min<U32>(bytes, static_cast<U32>(member.data.size() - position));
	std::memcpy(buffer, member.data.data() + position, bytes);
	position += bytes;
	return bytes;
}
static int Place(const char *name, RenegadeSoundPlace *place)
{
	const Member &member = Find(name);
	place->bytes = member.data.size();
	if (as_image) {
		place->image = new unsigned char[member.data.size()];
		std::memcpy(place->image, member.data.data(), member.data.size());
	} else {
		std::strcpy(place->archive, archive.c_str());
		place->start = member.start;
	}
	return 1;
}

static RenegadeSoundArrivalStats Stats()
{
	RenegadeSoundArrivalStats stats;
	Renegade_Sound_Arrivals_Get_Stats(&stats);
	return stats;
}
static void Wait_For_Index()
{
	while (Stats().index_scanning) usleep(500);
}
// Every query passes the provider's lock and so delivers.
static void Wait_Arrived(uint32_t arrived)
{
	for (unsigned i = 0U; i < 20000U && Stats().arrived < arrived; ++i) usleep(500);
	CHECK(Stats().arrived >= arrived);
}

static std::vector<int16_t> Mix(size_t frames)
{
	std::vector<int16_t> output(frames * 2U);
	for (size_t at = 0U; at < frames; at += 256U)
		CHECK(Renegade_Miles_Mix_For_Test(output.data() + at * 2U, std::min<size_t>(256U, frames - at)));
	return output;
}
static bool Silent(const std::vector<int16_t> &mix)
{
	return std::all_of(mix.begin(), mix.end(), [](int16_t v) { return v == 0; });
}

// Music is read piece by piece, also without arrivals, and its voice waits for
// the first piece: compared from the first sound on.
static bool Same(const std::vector<int16_t> &a, const std::vector<int16_t> &b, bool music)
{
	if (!music) return a == b;
	const auto begin = [](const std::vector<int16_t> &mix) {
		return static_cast<size_t>(std::find_if(mix.begin(), mix.end(), [](int16_t v) { return v != 0; }) - mix.begin()) & ~size_t(1);
	};
	const size_t first = begin(a), second = begin(b), length = std::min(a.size() - first, b.size() - second);
	if (length < 4000U) return false;
	for (size_t i = 0U; i < length; ++i) if (std::abs(a[first + i] - b[second + i]) > 1) return false;
	return true;
}

struct Voice {
	HSAMPLE sample = AIL_allocate_sample_handle(nullptr);
	HSTREAM stream = nullptr;
	explicit Voice(const char *name)
	{
		AIL_init_sample(sample);
		stream = AIL_open_stream_by_sample(nullptr, sample, name, 0);
		CHECK(stream != nullptr);
	}
	~Voice() { AIL_close_stream(stream); AIL_release_sample_handle(sample); }
	void Play(unsigned loops = 1U, S32 rate = 0)
	{
		AIL_set_stream_volume(stream, 90);
		AIL_set_stream_pan(stream, 30);
		AIL_set_stream_loop_count(stream, loops);
		if (rate != 0) AIL_set_stream_playback_rate(stream, rate);
		AIL_start_stream(stream);
	}
	S32 Length() const { S32 length = -1, at = -1; AIL_stream_ms_position(stream, &length, &at); return length; }
	S32 Position() const { S32 length = -1, at = -1; AIL_stream_ms_position(stream, &length, &at); return at; }
};

static void Test_Index()
{
	RenegadeSoundFormat format;
	const Member &wave = Find("Step.wav");
	Renegade_Sound_Arrivals_Set_Mode(RENEGADE_SOUNDS_ARRIVE);
	// Nobody knows it yet: read at once, and the archive is scanned.
	CHECK(!Renegade_Sound_Describe("step.wav", archive.c_str(), wave.start, wave.data.size(), &format));
	Wait_For_Index();
	RenegadeSoundArrivalStats stats = Stats();
	CHECK(stats.index_archives == 1U && stats.index_entries == members.size() - 1U); // all but notes.txt
	for (const Member &member : members) {
		if (member.name == "notes.txt") continue;
		const bool known = Renegade_Sound_Describe(member.name.c_str(), archive.c_str(), member.start, member.data.size(), &format);
		CHECK(known);
		RenegadeVitaAudio::WaveInfo info;
		CHECK(RenegadeVitaAudio::Inspect_Wave(member.data.data(), std::min<size_t>(4096U, member.data.size()), &info, nullptr, true, true));
		CHECK(format.rate == info.sample_rate && format.channels == info.channels && format.bits == info.bits_per_sample &&
			format.samples == info.sample_frames && format.type == static_cast<unsigned>(info.encoding));
	}
	// Names have no case, and a member of another archive is another sound.
	CHECK(Renegade_Sound_Describe("sTEP.WAV", archive.c_str(), wave.start, wave.data.size(), &format));
	CHECK(!Renegade_Sound_Describe("step.wav", archive.c_str(), wave.start + 8U, wave.data.size(), &format));
	CHECK(!Renegade_Sound_Describe("step.wav", archive.c_str(), wave.start, wave.data.size() - 2U, &format));
	Wait_For_Index();
}

static void Test_Saved_Index(const std::string &file)
{
	// The scan has written the file, and the next start of the title reads it.
	AIL_shutdown();
	AIL_startup();
	AIL_set_file_callbacks(Open, Close, Seek, Read);
	Renegade_Sound_Arrivals_Set_Places(Place);
	Renegade_Sound_Index_Open(file.c_str());
	Wait_For_Index();
	const unsigned before = reads.load();
	Renegade_Sound_Index_Add_Archive(archive.c_str());
	Wait_For_Index();
	CHECK(reads.load() == before && Stats().index_archives == 1U);
	CHECK(game_opens.load() == 0U && game_reads.load() == 0U);
}

static void Test_Stream(const char *name, unsigned loops, S32 rate, bool image)
{
	as_image = image;
	const bool music = std::strstr(name, ".mp3") != nullptr;
	Renegade_Miles_Begin_Pcm_Cache(4U << 20U);
	// What it is when the provider reads and decodes at once.
	Renegade_Sound_Arrivals_Set_Mode(RENEGADE_SOUNDS_READ_AT_ONCE);
	callback_opens = 0U;
	std::vector<int16_t> expected;
	S32 length, played_ms, played_rate;
	{
		Voice voice(name);
		CHECK(callback_opens >= 1U);
		voice.Play(loops, rate);
		length = voice.Length();
		played_rate = AIL_stream_playback_rate(voice.stream);
		if (music) usleep(300000);
		expected = Mix(6000U);
		played_ms = voice.Position();
		CHECK(!Silent(expected));
	}
	Renegade_Miles_Begin_Pcm_Cache(4U << 20U);
	Renegade_Sound_Arrivals_Set_Mode(RENEGADE_SOUNDS_ARRIVE);
	const auto before = Stats();
	const uint32_t arrived = before.arrived;
	hold.store(!image);
	callback_opens = 0U;
	{
		Voice voice(name);
		// The game thread has opened and read nothing, and knows everything.
		CHECK(callback_opens == 0U && game_opens.load() == 0U && game_reads.load() == 0U);
		CHECK(voice.Length() == length);
		voice.Play(loops, rate);
		CHECK(AIL_stream_playback_rate(voice.stream) == played_rate);
		if (!image) {
			CHECK(Silent(Mix(2048U)));
			CHECK(voice.Position() == 0 && Stats().waiting == 1U);
			// Volume changes and pauses reach a voice that still waits.
			AIL_set_stream_volume(voice.stream, 20);
			AIL_pause_stream(voice.stream, 1);
			AIL_pause_stream(voice.stream, 0);
			AIL_set_stream_volume(voice.stream, 90);
			hold.store(false);
		}
		Wait_Arrived(arrived + 1U);
		const auto after = Stats();
		if (after.late_peak_us > before.late_peak_us) {
			CHECK(after.late_peak_key == RenegadeVitaAudio::SoundIndex::Key(name));
			CHECK(after.late_peak_archive == !image && after.late_peak_bytes > 0U);
		} else {
			CHECK(after.late_peak_key == before.late_peak_key);
			CHECK(after.late_peak_bytes == before.late_peak_bytes);
			CHECK(after.late_peak_archive == before.late_peak_archive);
		}
		if (music) usleep(300000);
		CHECK(Same(Mix(6000U), expected, music));
		CHECK((music || voice.Position() == played_ms) && voice.Length() == length);
	}
	// The second time its decoded data is still there.
	const bool cached = Find(name).data.size() <= 256U * 1024U && !music;
	if (cached) {
		const uint32_t replayed = Stats().replayed;
		const unsigned read = reads.load();
		Voice voice(name);
		voice.Play(loops, rate);
		CHECK(Mix(6000U) == expected && reads.load() == read && Stats().replayed == replayed + 1U);
	}
	CHECK(callback_opens == 0U && game_opens.load() == 0U && game_reads.load() == 0U);
	as_image = false;
}

// WWAudio keeps small sounds and plays from their image, 2D and 3D.
static std::vector<int16_t> Play_Resident(const Bytes &data, const unsigned char *image, S32 *length)
{
	HSAMPLE sample = AIL_allocate_sample_handle(nullptr);
	AIL_init_sample(sample);
	CHECK(AIL_set_named_sample_file(sample, nullptr, image, static_cast<S32>(data.size()), 0));
	AIL_set_sample_loop_count(sample, 1U);
	AIL_start_sample(sample);
	S32 at;
	AIL_sample_ms_position(sample, length, &at);
	const uint32_t waited = Stats().waited;
	for (unsigned i = 0U; i < 4000U && Stats().waiting != 0U && waited != 0U; ++i) usleep(500);
	const std::vector<int16_t> mix = Mix(3000U);
	AIL_release_sample_handle(sample);
	return mix;
}

static void Test_Resident()
{
	for (const char *name : { "Step.wav", "tiny.wav" }) {
		const Member &wave = Find(name);
		Renegade_Miles_Begin_Pcm_Cache(4U << 20U);
		Renegade_Sound_Arrivals_Set_Mode(RENEGADE_SOUNDS_READ_AT_ONCE);
		S32 length, later;
		RenegadeSoundFormat format;
		CHECK(Renegade_Sound_Load_Begin(name, archive.c_str(), wave.start, wave.data.size(), &format) == nullptr);
		const std::vector<int16_t> expected = Play_Resident(wave.data, wave.data.data(), &length);
		CHECK(!Silent(expected));

		Renegade_Miles_Begin_Pcm_Cache(4U << 20U);
		Renegade_Sound_Arrivals_Set_Mode(RENEGADE_SOUNDS_ARRIVE);
		hold.store(true);
		RenegadeSoundLoad *load = Renegade_Sound_Load_Begin(name, archive.c_str(), wave.start, wave.data.size(), &format);
		CHECK(load != nullptr && Renegade_Sound_Load_Image(load) != nullptr);
		CHECK(format.rate == 22050U && format.channels == 1U && format.bits == 16U);
		HPROENUM next = HPROENUM_FIRST;
		HPROVIDER provider = 0;
		char *provider_name = nullptr;
		CHECK(AIL_enumerate_3D_providers(&next, &provider, &provider_name));
		H3DSAMPLE spatial = AIL_allocate_3D_sample_handle(provider);
		CHECK(spatial && AIL_set_3D_sample_file_bounded(spatial, Renegade_Sound_Load_Image(load), wave.data.size()));
		CHECK(AIL_3D_sample_length(spatial) == wave.data.size() - 44U);
		AIL_set_3D_sample_offset(spatial, 200U);
		AIL_start_3D_sample(spatial);
		CHECK(Silent(Mix(512U)) && AIL_3D_sample_offset(spatial) == 200U);
		hold.store(false);
		// Two voices of one load.
		(void)Play_Resident(wave.data, Renegade_Sound_Load_Image(load), &later);
		CHECK(later == length && AIL_3D_sample_offset(spatial) != 200U);
		AIL_end_3D_sample(spatial);
		AIL_release_3D_sample_handle(spatial);
		CHECK(Play_Resident(wave.data, Renegade_Sound_Load_Image(load), &later) == expected && later == length);
		CHECK(std::memcmp(Renegade_Sound_Load_Image(load), wave.data.data(), wave.data.size()) == 0);
		Renegade_Sound_Load_Release(load);

		// One that has been read already is only decoded elsewhere.
		Renegade_Miles_Begin_Pcm_Cache(4U << 20U);
		Renegade_Sound_Arrivals_Set_Mode(RENEGADE_SOUNDS_LOADING);
		unsigned char *image = new unsigned char[wave.data.size()];
		std::memcpy(image, wave.data.data(), wave.data.size());
		load = Renegade_Sound_Load_Adopt(name, image, wave.data.size());
		CHECK((load != nullptr) == (wave.data.size() > 4096U));
		CHECK(Play_Resident(wave.data, image, &later) == expected && later == length);
		if (load != nullptr) Renegade_Sound_Load_Release(load);
		else delete[] image;
	}
	CHECK(game_opens.load() == 0U && game_reads.load() == 0U);
}

static void Test_Refused_Storage()
{
	Renegade_Miles_Begin_Pcm_Cache(4U << 20U);
	Renegade_Sound_Arrivals_Set_Mode(RENEGADE_SOUNDS_ARRIVE);
	const Member &wave = Find("Step.wav");
	const uint32_t failed = Stats().failed;
	refuse.store(true);
	RenegadeSoundFormat format;
	RenegadeSoundLoad *load = Renegade_Sound_Load_Begin("Step.wav", archive.c_str(), wave.start, wave.data.size(), &format);
	CHECK(load != nullptr);
	S32 length = 0, at = -1;
	HSAMPLE sample = AIL_allocate_sample_handle(nullptr);
	CHECK(AIL_set_named_sample_file(sample, nullptr, Renegade_Sound_Load_Image(load), static_cast<S32>(wave.data.size()), 0));
	AIL_start_sample(sample);
	Voice stream("shot.wav");
	stream.Play();
	for (unsigned i = 0U; i < 4000U && Stats().failed < failed + 2U; ++i) usleep(500);
	CHECK(Stats().failed == failed + 2U);
	// Silent, but as long as before: the engine ends it by the clock.
	CHECK(Silent(Mix(1024U)));
	AIL_sample_ms_position(sample, &length, &at);
	CHECK(length == static_cast<S32>((wave.data.size() - 44U) / 2U * 1000U / 22050U) && at == 0 && stream.Length() > 0);
	refuse.store(false);
	// The next play reads it again.
	CHECK(!Silent(Play_Resident(wave.data, Renegade_Sound_Load_Image(load), &length)));
	AIL_release_sample_handle(sample);
	Renegade_Sound_Load_Release(load);
}

static void Test_Endings()
{
	Renegade_Sound_Arrivals_Set_Mode(RENEGADE_SOUNDS_ARRIVE);
	const Member &wave = Find("Step.wav");
	RenegadeSoundFormat format;
	for (unsigned round = 0U; round < 60U; ++round) {
		Renegade_Miles_Begin_Pcm_Cache(round % 3U ? 4U << 20U : 0U);
		if (round % 4U == 0U) hold.store(true);
		RenegadeSoundLoad *load = Renegade_Sound_Load_Begin("Step.wav", archive.c_str(), wave.start, wave.data.size(), &format);
		CHECK(load != nullptr);
		HSAMPLE sample = AIL_allocate_sample_handle(nullptr);
		CHECK(AIL_set_named_sample_file(sample, nullptr, Renegade_Sound_Load_Image(load), static_cast<S32>(wave.data.size()), 0));
		AIL_start_sample(sample);
		{
			Voice stream(round % 2U ? "shot.wav" : "long.wav");
			stream.Play();
			(void)Mix(256U);
			if (round % 5U == 0U) usleep(300);
		}
		// Released while it is read, waits or has just arrived.
		Renegade_Sound_Load_Release(load);
		(void)Mix(256U);
		AIL_release_sample_handle(sample);
		hold.store(false);
	}
	const auto let_go_soon = [](void *) -> void * { usleep(20000); hold.store(false); return nullptr; };
	pthread_t release;
	// The file callbacks change while a sound is read and decoded: nobody picks
	// it up any more. Its owner keeps the load and plays it again.
	{
		const Member &large = Find("long.wav");
		Renegade_Miles_Begin_Pcm_Cache(4U << 20U);
		hold.store(true);	// before the thread can begin to read
		RenegadeSoundLoad *load = Renegade_Sound_Load_Begin("long.wav", archive.c_str(), large.start, large.data.size(), &format);
		CHECK(load != nullptr);
		HSAMPLE sample = AIL_allocate_sample_handle(nullptr);
		CHECK(AIL_set_named_sample_file(sample, nullptr, Renegade_Sound_Load_Image(load), static_cast<S32>(large.data.size()), 0));
		AIL_start_sample(sample);
		while (holding.load() == 0U) usleep(100);
		CHECK(pthread_create(&release, nullptr, let_go_soon, nullptr) == 0);
		AIL_set_file_callbacks(Open, Close, Seek, Read);
		pthread_join(release, nullptr);
		AIL_release_sample_handle(sample);
		S32 length = 0;
		CHECK(!Silent(Play_Resident(large.data, Renegade_Sound_Load_Image(load), &length)));
		Renegade_Sound_Load_Release(load);
	}
	// The provider ends while the thread is busy.
	hold.store(true);
	RenegadeSoundLoad *load = Renegade_Sound_Load_Begin("Step.wav", archive.c_str(), wave.start, wave.data.size(), &format);
	CHECK(load != nullptr);
	{
		Voice stream("long.wav");
		stream.Play();
		while (holding.load() == 0U) usleep(100);
	}
	CHECK(pthread_create(&release, nullptr, let_go_soon, nullptr) == 0);
	AIL_shutdown();
	pthread_join(release, nullptr);
	Renegade_Sound_Load_Release(load);
}

int main(int argc, char **argv)
{
	CHECK(argc >= 2);
	game_thread = pthread_self();
	const std::string folder = argv[1];
	archive = folder + "/Always.dat";
	const std::string index = folder + "/index.bin";
	members.push_back({ "Step.wav", Tone(5000U, 22050U, 1U, 0.05), 0U });
	members.push_back({ "tiny.wav", Tone(900U, 22050U, 1U, 0.11), 0U });
	members.push_back({ "notes.txt", Bytes(100U, 'a'), 0U });
	members.push_back({ "shot.wav", Tone(9000U, 44100U, 2U, 0.02), 0U });
	members.push_back({ "loop.wav", Tone(1500U, 48000U, 1U, 0.07), 0U });
	members.push_back({ "long.wav", Tone(200000U, 48000U, 2U, 0.013), 0U });
	for (int i = 2; i < argc; ++i) {
		FILE *file = std::fopen(argv[i], "rb");
		CHECK(file);
		Bytes data;
		for (int c; (c = std::fgetc(file)) != EOF;) data.push_back(static_cast<uint8_t>(c));
		std::fclose(file);
		members.push_back({ i == 2 ? "small.mp3" : "music.mp3", data, 0U });
	}
	Write_Archive(archive, members);

	AIL_startup();
	AIL_set_file_callbacks(Open, Close, Seek, Read);
	Renegade_Sound_Arrivals_Set_Places(Place);
	Renegade_Sound_Index_Open(index.c_str());
	Test_Index();
	Test_Saved_Index(index);
	for (const bool image : { false, true }) {
		Test_Stream("shot.wav", 1U, 0, image);
		Test_Stream("loop.wav", 0U, 0, image);  // for ever
		Test_Stream("loop.wav", 3U, 31000, image);
		Test_Stream("long.wav", 1U, 0, image);
	}
	for (int i = 2; i < argc; ++i) Test_Stream(i == 2 ? "small.mp3" : "music.mp3", 1U, 0, false);
	Test_Resident();
	Test_Refused_Storage();
	Test_Endings();
	std::printf("sound_arrivals=passed mpeg=%d\n", argc - 2);
	return 0;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
