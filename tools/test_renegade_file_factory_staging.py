"""Write-only rooted files are staged in memory and written once at Close,
with bytes, returns and cursors identical to direct writes."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'staging'
UPSTREAM = ROOT / 'upstream/CnC_Renegade/Code'


class RenegadeFileFactoryStagingTests(unittest.TestCase):
    def test_split_archive_reads_preserve_prefix_and_stop_on_error(self):
        from tools.test_campaign_and_round_binding import run_cpp
        source = (STAGE / 'wwlib/rawfile.cpp').read_text('latin1')
        start = source.index('int RawFileClass::Read(void * buffer, int size)')
        read = source[start:source.index('\n}', start)+2]
        run_cpp(r"""
#include <cassert>
#include <cstring>
#define TRUE 1
#define READ 1
#define _UNIX 1
struct Reader { int position=0, end=8, calls=0; bool fault=false; };
int fread(void *buffer,int unit,int size,Reader &r) {
    assert(++r.calls<=5 && unit==1 && size>0);
    int n=r.end-r.position;
    if (n>3) n=3;
    if (n>size) n=size;
    memcpy(buffer,"abcdefgh"+r.position,n);
    r.position+=n;
    return n;
}
bool feof(Reader &r){return !r.fault && r.position==r.end;}
bool ferror(Reader &r){return r.fault && r.position==r.end;}
int GetLastError(){return 1;}
struct RawFileClass {
    int BiasLength=-1, errors=0;
    bool opened=false;
    Reader Handle;
    const char *Filename="member";
    bool Is_Open(){return opened;}
    bool Open(int){return opened=true;}
    void Close(){opened=false;}
    int Seek(int){return Handle.position;}
    void Error(int,bool,const char*){++errors;}
    int Read(void*,int);
};
""" + read + r"""
int main(){
    RawFileClass raw;
    char data[10]=".........";
    assert(raw.Read(data,8)==8 && !raw.opened);
    assert(!memcmp(data,"abcdefgh.",9) && raw.Handle.calls==3);
    raw.Handle={}; raw.opened=true; raw.BiasLength=5;
    memset(data,'.',9);
    assert(raw.Read(data,8)==5 && raw.opened && raw.Handle.position==5);
    assert(!memcmp(data,"abcde....",9) && raw.Read(data,1)==0);
    raw.BiasLength=-1; raw.Handle={0,4,0,true};
    assert(raw.Read(data,8)==4 && raw.errors==1 && raw.Handle.calls==2);
    raw.Handle={0,4,0,false};
    assert(raw.Read(data,8)==4 && raw.errors==1 && raw.Handle.calls==3);
}
""")

    def build_and_run(self, flags):
        with tempfile.TemporaryDirectory(prefix='renegade-staging-') as folder:
            binary = Path(folder) / 'test'
            subprocess.run(['g++', '-std=c++17', *flags, '-g', '-D_UNIX=1', '-DRENEGADE_VITA_PORT=1',
                            '-DNDEBUG=1', '-fno-strict-aliasing', '-w',
                            '-include', str(ROOT / 'port/compatibility/include/msvc_compat.h'),
                            '-I' + str(ROOT / 'port/compatibility/include'),
                            '-I' + str(ROOT / 'port/filesystem'),
                            '-I' + str(STAGE / 'wwlib'), '-I' + str(STAGE / 'wwmath'),
                            '-I' + str(UPSTREAM / 'wwdebug'), '-I' + str(UPSTREAM / 'wwlib'),
                            str(ROOT / 'tools/renegade_file_factory_staging_test.cpp'),
                            str(ROOT / 'port/filesystem/renegade_file_factory.cpp'),
                            str(ROOT / 'port/filesystem/renegade_paths.cpp'),
                            str(STAGE / 'wwlib/rawfile.cpp'), str(STAGE / 'wwlib/bufffile.cpp'),
                            str(STAGE / 'wwlib/ramfile.cpp'),
                            str(STAGE / 'wwlib/wwstring.cpp'), str(STAGE / 'wwlib/chunkio.cpp'),
                            '-o', str(binary)], check=True)
            (Path(folder) / 'build').mkdir()
            completed = subprocess.run([str(binary)], cwd=folder,
                                       capture_output=True, text=True, timeout=300)
            self.assertEqual(completed.returncode, 0, completed.stderr)
            self.assertIn('write staging PASS', completed.stdout)

    def test_sanitized(self):
        self.build_and_run(['-O1', '-fsanitize=address,undefined', '-fno-omit-frame-pointer'])

    def test_optimized(self):
        self.build_and_run(['-O2'])

    def test_vita_rename_refuses_existing_destination(self):
        # sceIoRename does not replace; repeated saves to one slot must still land.
        self.build_and_run(['-O1', '-fsanitize=address,undefined', '-fno-omit-frame-pointer',
                            '-DRENEGADE_TEST_REFUSING_RENAME=1'])

    def test_only_write_only_opens_stage(self):
        source = (ROOT / 'port/filesystem/renegade_file_factory.cpp').read_text()
        self.assertIn('const bool write_only = rights == FileClass::WRITE;', source)
        self.assertIn('} else if (write_only) {', source)
        destructor = source[source.index('RenegadeRootedFileClass::~RenegadeRootedFileClass(void)'):]
        self.assertIn('if (Staging) Close();', destructor[:destructor.index('\n}\n')])


if __name__ == '__main__':
    unittest.main()
