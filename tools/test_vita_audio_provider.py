#!/usr/bin/env python3
from __future__ import annotations

import pathlib
import os
import subprocess
import tempfile
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]


class VitaAudioProviderTest(unittest.TestCase):
    def test_real_output_thread_setup_and_deadlines(self) -> None:
        with tempfile.TemporaryDirectory(prefix="renegade-mixer-start-") as temporary:
            executable = pathlib.Path(temporary) / "mixer-start"
            staged = (ROOT / "staging/wwaudio/WWAudio.cpp").read_text(encoding="latin-1")
            start = staged.index("WWAudioClass::Initialize\n(")
            body = staged[start:staged.index("\n}", start) + 2]
            current = "void " + body.replace("WWAudioClass::Initialize", "DriverSetup::Initialize", 1)
            guard = "MMSLockClass driver_setup;"
            self.assertEqual(current.count(guard), 1)
            previous = current.replace(guard, "").replace("DriverSetup::Initialize", "DriverSetup::Previous", 1)
            (executable.parent / "driver_setup.inc").write_text(current + "\n" + previous + "\n")
            command = [
                "g++", "-std=c++17", "-O1", "-Wall", "-Wextra", "-Werror",
                "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                "-fno-omit-frame-pointer", "-pthread", "-D_UNIX=1",
                "-Wl,--wrap=pthread_create,--wrap=pthread_cond_wait,--wrap=nanosleep",
                f"-I{ROOT / 'port/audio/miles'}",
                f"-I{ROOT / 'port/audio/vita'}",
                f"-I{ROOT / 'port/compatibility/include'}",
                f"-I{ROOT / 'staging'}", f"-I{temporary}",
                str(ROOT / "tools/vita_audio_startup_test.cpp"),
                str(ROOT / "port/audio/vita/renegade_wave_decoder.cpp"),
                "-o", str(executable),
            ]
            subprocess.run(command, cwd=ROOT, check=True)
            result = subprocess.run([str(executable)], cwd=ROOT, check=True, timeout=30,
                                    stdout=subprocess.PIPE, text=True)
            self.assertIn("mixer startup and deadline checks passed", result.stdout)

    def test_decoder_allocation_failure_preserves_previous_output(self) -> None:
        source = r'''
        #include "renegade_wave_decoder.h"
        #include "mss.h"
        #include "renegade_miles_runtime_stats.h"
        #include <cstdlib>
        #include <new>
        #include <cstring>
        static bool fail_next = false;
        void *operator new(std::size_t n) {
            if (fail_next) { fail_next=false; throw std::bad_alloc(); }
            if (void *p=std::malloc(n ? n : 1)) return p;
            throw std::bad_alloc();
        }
        void operator delete(void *p) noexcept { std::free(p); }
        void operator delete(void *p, std::size_t) noexcept { std::free(p); }
        void *operator new[](std::size_t n) { return ::operator new(n); }
        void operator delete[](void *p) noexcept { std::free(p); }
        void operator delete[](void *p, std::size_t) noexcept { std::free(p); }
        static const unsigned char *file_data=nullptr;
        static U32 file_bytes=0, file_position=0; static int closes=0;
        U32 AILCALLBACK Open(const char*,AIL_FILE_HANDLE *h) { *h=1; file_position=0; return 1; }
        void AILCALLBACK Close(AIL_FILE_HANDLE) { ++closes; }
        S32 AILCALLBACK Seek(AIL_FILE_HANDLE,S32 offset,U32 type) {
            if(type==AIL_FILE_SEEK_END) return file_bytes;
            file_position=offset; return file_position;
        }
        U32 AILCALLBACK Read(AIL_FILE_HANDLE,void *out,U32 bytes) {
            if(bytes>file_bytes-file_position) bytes=file_bytes-file_position;
            std::memcpy(out,file_data+file_position,bytes);file_position+=bytes;return bytes;
        }
        int main() {
            const unsigned char wave[] = {
                'R','I','F','F',38,0,0,0,'W','A','V','E',
                'f','m','t',' ',16,0,0,0,1,0,1,0,0x44,0xac,0,0,
                0x88,0x58,1,0,2,0,16,0,'d','a','t','a',2,0,0,0,1,0
            };
            RenegadeVitaAudio::DecodedWave decoded;
            decoded.channels=1; decoded.sample_rate=123; decoded.samples={77};
            RenegadeVitaAudio::WaveInfo info; info.sample_rate=456;
            const char *error=nullptr;
            fail_next=true;
            if (RenegadeVitaAudio::Decode_Wave_With_Info(wave,sizeof(wave),&decoded,&info,&error)) return 1;
            if (!error || std::strcmp(error,"WAVE decode allocation failed")) return 2;
            if (decoded.samples.size()!=1 || decoded.samples[0]!=77 || decoded.sample_rate!=123 || info.sample_rate!=456) return 3;
            if (!RenegadeVitaAudio::Decode_Wave_With_Info(wave,sizeof(wave),&decoded,&info,&error)) return 4;
            if (decoded.samples[0]!=1 || decoded.sample_rate!=44100) return 5;
            AIL_startup();
            file_data=wave; file_bytes=sizeof(wave);
            AIL_set_file_callbacks(Open,Close,Seek,Read);
            HSAMPLE sample=AIL_allocate_sample_handle(nullptr);
            if(!sample) return 6;
            fail_next=true;
            if(AIL_open_stream_by_sample(nullptr,sample,"fixture.wav",0)) return 7;
            if(closes!=1 || std::strcmp(AIL_last_error(),"stream image allocation failed")) return 8;
            HSTREAM stream=AIL_open_stream_by_sample(nullptr,sample,"fixture.wav",0);
            if(!stream || closes!=2) return 9;
            AIL_close_stream(stream);
            if(Renegade_Miles_Prepare_Opening_Stream("../fixture.wav")) return 10;
            if(Renegade_Miles_Prepare_Opening_Stream("fixture.wav")!=file_bytes || closes!=3) return 11;
            stream=AIL_open_stream_by_sample(nullptr,sample,"another.wav",0);
            if(!stream || closes!=4) return 12;
            AIL_close_stream(stream);
            stream=AIL_open_stream_by_sample(nullptr,sample,"fixture.wav",0);
            if(!stream || closes!=4 || !Renegade_Miles_Clear_Opening_Stream()) return 13;
            AIL_close_stream(stream);
            if(!Renegade_Miles_Prepare_Opening_Stream("fixture.wav")) return 14;
            AIL_set_file_callbacks(Open,Close,Seek,Read);
            stream=AIL_open_stream_by_sample(nullptr,sample,"fixture.wav",0);
            if(!stream || closes!=6 || Renegade_Miles_Clear_Opening_Stream()) return 15;
            AIL_close_stream(stream); AIL_release_sample_handle(sample); AIL_shutdown();
        }
        '''
        with tempfile.TemporaryDirectory(prefix="renegade-wave-oom-") as temporary:
            cpp = pathlib.Path(temporary) / "oom.cpp"
            binary = pathlib.Path(temporary) / "oom"
            cpp.write_text(source)
            subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pthread", "-D_UNIX=1", "-DRENEGADE_OPENING_STREAM_TEST=1", "-DRENEGADE_MILES_MANUAL_MIX=1", "-I" + str(ROOT / "port/audio/vita"), "-I" + str(ROOT / "port/audio/miles"), "-I" + str(ROOT / "port/compatibility/include"), str(cpp), str(ROOT / "port/audio/vita/renegade_wave_decoder.cpp"), str(ROOT / "port/audio/vita/renegade_miles_provider.cpp"), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)

    def test_decoder_and_manual_mixer(self) -> None:
        with tempfile.TemporaryDirectory(prefix="renegade-vita-audio-") as temporary:
            executable = pathlib.Path(temporary) / "vita-audio-provider-test"
            command = [
                "g++",
                "-std=c++17",
                "-O2",
                "-fsanitize=address,undefined",
                "-fno-omit-frame-pointer",
                "-Wall",
                "-Wextra",
                "-Werror",
                "-pthread",
                "-D_UNIX=1",
                "-DRENEGADE_MILES_MANUAL_MIX=1",
                f"-I{ROOT / 'port/audio/miles'}",
                f"-I{ROOT / 'port/audio/vita'}",
                f"-I{ROOT / 'port/compatibility/include'}",
                str(ROOT / "tools/vita_audio_provider_test.cpp"),
                str(ROOT / "port/audio/vita/renegade_wave_decoder.cpp"),
                str(ROOT / "port/audio/vita/renegade_miles_provider.cpp"),
                "-o",
                str(executable),
            ]
            subprocess.run(command, cwd=ROOT, check=True)
            completed = subprocess.run(
                [str(executable)], cwd=ROOT, check=True, capture_output=True, text=True,
                env={**os.environ, "ASAN_OPTIONS": "detect_leaks=1:halt_on_error=1",
                     "UBSAN_OPTIONS": "halt_on_error=1:print_stacktrace=1"},
            )
            self.assertIn("vita_audio_provider=passed", completed.stdout)
            self.assertIn("vita_audio_continuous_lifecycle=passed", completed.stdout)
            self.assertIn("vita_audio_empty_pcm=passed", completed.stdout)


if __name__ == "__main__":
    unittest.main()
