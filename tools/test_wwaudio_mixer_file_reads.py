"""Run both original WWAudio file loaders against a contended mixer lock."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.original_owner_source_replay import replay_to_patch


def loaders(source):
    for owner in ('SoundBufferClass', 'StreamSoundBufferClass'):
        start = source.index('bool\n' + owner + '::Load_From_File (FileClass &file)')
        yield source[start:source.index('\n}', start) + 2]


FIXTURE = r"""
#include <cassert>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#define WWPROFILE(name)
#define WWASSERT(expr) assert(expr)
#define TRUE 1
static std::recursive_mutex mixer;
struct MMSLockClass {
    std::lock_guard<std::recursive_mutex> lock{mixer};
};
static bool output_can_run() {
    bool mixed = false;
    std::thread worker([&] {
        if (mixer.try_lock()) {
            mixed = true;
            mixer.unlock();
        }
    });
    worker.join();
    return mixed;
}
struct FileClass {
    bool opened = false, short_read = false;
    int opens = 0, closes = 0, requested = 0;
    const char *File_Name() { return "test.wav"; }
    bool Is_Open() { return opened; }
    int Open() { assert(output_can_run()); ++opens; opened = true; return 1; }
    int Size() { assert(output_can_run()); return 8; }
    int Read(unsigned char *p, int size) {
        assert(opened && output_can_run());
        requested = size;
        int count = short_read ? 3 : 8;
        std::memcpy(p, "12345678", count);
        return count;
    }
    void Close() { assert(output_can_run()); ++closes; opened = false; }
};
struct SoundBufferClass {
    unsigned char *m_Buffer = nullptr;
    unsigned long m_Length = 0;
    std::vector<unsigned char> stats;
    ~SoundBufferClass() { delete[] m_Buffer; }
    bool Load_From_File(FileClass &);
    void Free_Buffer() {
        assert(!output_can_run());
        delete[] m_Buffer; m_Buffer = nullptr; m_Length = 0;
    }
    void Set_Filename(const char *s) { assert(!std::strcmp(s, "test.wav")); }
    void Determine_Stats(unsigned char *p, unsigned long n) {
        assert(!output_can_run());
        MMSLockClass nested;
        stats.clear();
        if (p) stats.assign(p, p+n);
    }
};
struct StreamSoundBufferClass : SoundBufferClass {
    bool Load_From_File(FileClass &);
};
"""

CHECK = r"""
int main() {
    for (bool already_open : {false, true}) {
        FileClass file;
        file.opened = already_open;
        SoundBufferClass sample;
        assert(sample.Load_From_File(file));
        assert(file.requested == 8 && sample.m_Length == 8);
        assert(sample.stats.size() == 8 && !std::memcmp(sample.m_Buffer, "12345678", 8));
        file.short_read = true;
        assert(!sample.Load_From_File(file));
        assert(!sample.m_Buffer && !sample.m_Length && sample.stats.empty());
        StreamSoundBufferClass stream;
        assert(stream.Load_From_File(file));
        assert(!stream.m_Buffer && stream.m_Length == 8 && file.requested == 4096);
        assert(stream.stats.size() == 4096 && !std::memcmp(stream.stats.data(), "123", 3));
        for (unsigned i=3; i<4096; ++i) assert(stream.stats[i] == 0);
        assert(file.opened == already_open);
        assert(file.opens == (already_open ? 0 : 3) && file.opens == file.closes);
    }
}
"""


class AudioFileReadTest(unittest.TestCase):
    def test_stream_callback_ownership(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            replay_to_patch(root, 'wwaudio', ('WWAudio.cpp',),
                            'wwaudio-a35-file-pointer-width.patch')
            source = (root / 'WWAudio.cpp').read_text(encoding='latin1')
            callbacks = []
            for name in ('File_Open_Callback', 'File_Close_Callback'):
                start = source.index('AILCALLBACK\nWWAudioClass::' + name)
                start = source.rindex('\n', 0, start) + 1
                callbacks.append(source[start:source.index('\n}', start) + 2])
            cpp = root / 'stream.cpp'
            cpp.write_text(r"""
#include <cassert>
#include <cstdint>
#include <cstddef>
#define AILCALLBACK
using U32 = uint32_t;
using AIL_FILE_HANDLE = uintptr_t;
static int acquired, returned, mode;
struct FileClass {
    bool Open() { return mode == 2; }
};
struct WWAudioClass {
    static WWAudioClass *Get_Instance() { static WWAudioClass audio; return &audio; }
    FileClass *Get_File(const char *) {
        if (!mode) return nullptr;
        ++acquired;
        return new FileClass;
    }
    void Return_File(FileClass *file) { assert(file); ++returned; delete file; }
    static U32 File_Open_Callback(const char *, AIL_FILE_HANDLE *);
    static void File_Close_Callback(AIL_FILE_HANDLE);
};
""" + '\n'.join(callbacks) + r"""
int main() {
    for (int i = 0; i < 3000; ++i) {
        mode = i % 3;
        AIL_FILE_HANDLE handle = 0;
        auto ok = WWAudioClass::File_Open_Callback("test.wav", &handle);
        assert(bool(ok) == (mode == 2) && bool(handle) == bool(ok));
        if (ok) {
            assert(acquired == returned + 1);
            WWAudioClass::File_Close_Callback(handle);
        }
    }
    assert(acquired == 2000 && returned == acquired);
}
""")
            subprocess.run(['g++', '-std=c++17', '-no-pie',
                            '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                            str(cpp), '-o', str(root / 'stream')], check=True)
            subprocess.run([str(root / 'stream')], check=True, timeout=20)

    def test_mixer_available_during_file_io(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            replay_to_patch(root, 'wwaudio', ('SoundBuffer.cpp',),
                            'wwaudio-a36-mixer-file-reads.patch')
            source = (root / 'SoundBuffer.cpp').read_text(encoding='latin1')
            cpp = root / 'audio-read.cpp'
            cpp.write_text('\n'.join([FIXTURE, *loaders(source), CHECK]))
            subprocess.run(['g++', '-std=c++17', '-pthread', '-no-pie',
                            '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                            str(cpp), '-o', str(root / 'audio-read')], check=True)
            subprocess.run([str(root / 'audio-read')], check=True, timeout=20)
