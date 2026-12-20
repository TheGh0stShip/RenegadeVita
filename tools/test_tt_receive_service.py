"""Exercise the original and staged queue methods and staged WWNet receive loop."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def add_packet(folder):
    source = (folder / "wwnet/rhost.cpp").read_text(encoding="latin1")
    start = source.index("void cRemoteHost::Add_Packet(")
    return source[start:source.index("\n}", start) + 2]


class ReceiveTest(unittest.TestCase):
    def test_order_and_service(self):
        staged = ROOT / "staging"
        src = (staged / "wwnet/connect.cpp").read_text(encoding="latin1")
        start = src.index('WWPROFILE("Receive Packets");') + len('WWPROFILE("Receive Packets");')
        receive = src[start:src.index("\n\t}\n\n   /*", start)]
        start = src.index("void cConnection::Service_TT_Transport()")
        transport = src[start:src.index("\n}", start) + 2].replace("cConnection::", "")
        code = r"""
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <deque>
#include <vector>
#include <utility>
#define WWASSERT assert
using BYTE = unsigned char;
enum { RELIABLE_SEND_LIST, UNRELIABLE_SEND_LIST, RELIABLE_RCV_LIST, UNRELIABLE_RCV_LIST };
unsigned comparisons;
struct cPacket {
    int id, seq;
    int Get_Id() const { ++comparisons; return id; }
};
template<class T> struct SLNode {
    T *data;
    SLNode *next;
    T *Data() { return data; }
    SLNode *Next() { return next; }
};
struct Queue {
    using Node = SLNode<cPacket>;
    std::deque<Node> nodes;
    Node *head=nullptr, *tail=nullptr;
    Node *Head() { return head; }
    Node *Tail() { return tail; }
    void Add_Tail(cPacket *p) {
        nodes.push_back({p,nullptr});
        (tail ? tail->next : head) = &nodes.back();
        tail = &nodes.back();
    }
    void Insert_Before(cPacket *p,cPacket *before) {
        Node **at=&head;
        while ((*at)->data!=before) at=&(*at)->next;
        nodes.push_back({p,*at});
        *at=&nodes.back();
    }
    ~Queue() { for(auto &node:nodes) delete node.data; }
};
struct Host {
    int LastReliableSendId=-2, LastUnreliableSendId=-2;
    Queue PacketList[4];
    void original(cPacket &,BYTE);
    void staged(cPacket &,BYTE);
};
""" + add_packet(ROOT / "upstream/CnC_Renegade/Code").replace("cRemoteHost::Add_Packet", "Host::original") + "\n" + add_packet(staged).replace("cRemoteHost::Add_Packet", "Host::staged") + r"""
struct Connection {
    unsigned now=0, remaining=0, cost=0, group=1, count=0;
    unsigned TTReadYields=0, TTReadPeak=0, TTReadMaxMs=0;
    unsigned TTExtraReads=0, TTExtraPackets=0, ThisFrameTimeMs=0, flushes=0;
    bool IsDestroy=false, CanProcess=true, established=true;
    bool Is_Established() const { return established; }
    void Flush(bool urgent) { assert(urgent); ++flushes; }
    bool IsServer=false;
    struct { bool Present=true; } TTServerInfo;
    int Sock=0;
    Connection &PacketManager=*this;
    bool Has_Receive_Remainder(int) { return remaining && count%group; }
    unsigned TIMEGETTIME() { return now; }
    bool Receive_Packet() {
        if (!remaining) return false;
        --remaining; ++count; now+=cost; return true;
    }
    void read() {
""" + receive + r"""
    }
""" + transport + r"""
};
int main() {
    for (int type=0; type<4; ++type) for (bool mixed : {false,true}) {
        if (mixed && type<2) continue;
        unsigned calls[2]={};
        const int n=mixed?300:4096;
        std::vector<std::pair<int,int>> result[2];
        for(int mode=0;mode<2;++mode) {
            Host h;
            comparisons=0;
            for(int i=0;i<n;++i) {
                cPacket p{mixed ? ((i*47)%31) : i,i};
                if(mode) h.staged(p,type); else h.original(p,type);
            }
            calls[mode]=comparisons;
            for(auto node=h.PacketList[type].Head();node;node=node->Next())
                result[mode].emplace_back(node->data->id,node->data->seq);
        }
        assert(result[0]==result[1] && int(result[1].size())==n);
        assert(std::is_sorted(result[1].begin(),result[1].end()));
        if(!mixed && type>=2) {
            printf("queue=%d packets=%d ID reads=%u -> %u\n",type,n,calls[0],calls[1]);
            assert(calls[0]>10000000 && calls[1]<4u*n);
        }
    }
    Connection burst;
    burst.remaining=1000; burst.group=5;
    burst.read();
    assert(burst.count==260 && burst.TTReadYields==1);
    for(int i=0;i<3;++i) burst.read();
    assert(burst.count==1000 && burst.remaining==0 && burst.TTReadPeak==260);
    Connection slow;
    slow.now=0xfffffff8u; slow.cost=3; slow.remaining=21; slow.group=4;
    slow.read();
    assert(slow.count==8 && slow.TTReadMaxMs==24);
    slow.read(); slow.read(); slow.read();
    assert(slow.count==21 && slow.TTReadYields==2);
    Connection extra;
    extra.remaining=500; extra.group=5; extra.now=31;
    extra.Service_TT_Transport();
    assert(!extra.count && !extra.flushes);
    extra.now=32;
    extra.Service_TT_Transport();
    assert(extra.count==130 && extra.flushes==1 && extra.TTExtraPackets==130);
    extra.cost=2; extra.ThisFrameTimeMs=0xfffffff0u;
    extra.Service_TT_Transport();
    assert(extra.count==135 && extra.flushes==2 && extra.TTExtraReads==2);
    for(int guard=0;guard<5;++guard) {
        Connection off;
        off.remaining=128; off.now=150;
        off.IsServer=guard==0; off.TTServerInfo.Present=guard!=1;
        off.IsDestroy=guard==2; off.CanProcess=guard!=3; off.established=guard!=4;
        off.Service_TT_Transport();
        assert(!off.count && !off.flushes && !off.TTExtraReads);
    }
    for(bool server : {false,true}) {
        Connection stock;
        stock.IsServer=server; stock.TTServerInfo.Present=server;
        stock.remaining=1000; stock.cost=50; stock.read();
        assert(stock.count==1000 && !stock.TTReadYields);
    }
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "receive"
            subprocess.run(["g++", "-std=c++17", "-O2", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", exe],
                           input=code, text=True, check=True)
            subprocess.run([exe], timeout=15, check=True)
