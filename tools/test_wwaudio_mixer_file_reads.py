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
