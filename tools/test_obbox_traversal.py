"""Replay original and staged boolean-tree traversal on the same bounded queries."""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def method(root, name):
    src = (ROOT / root / 'ww3d2/aabtree.cpp').read_text(encoding='latin1')
    begin = src.index('bool AABTreeClass::Intersect_OBBox_Recursive(')
    return src[begin:src.index('\n}', begin) + 2].replace('Intersect_OBBox_Recursive', name)


class TreeTest(unittest.TestCase):
    def test_any_hit(self):
        code = r"""
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdint>
struct Vector3 {
    float X,Y,Z;
    static void Add(Vector3 a,Vector3 b,Vector3 *v){ *v={a.X+b.X,a.Y+b.Y,a.Z+b.Z}; }
    static void Subtract(Vector3 a,Vector3 b,Vector3 *v){ *v={a.X-b.X,a.Y-b.Y,a.Z-b.Z}; }
};
struct OBBoxIntersectionTestClass {
    struct {Vector3 Center,Extent;} BoundingBox;
    int mask;
    bool Cull(Vector3 low,Vector3 high){
        Vector3 a,b;
        Vector3::Subtract(BoundingBox.Center,BoundingBox.Extent,&a);
        Vector3::Add(BoundingBox.Center,BoundingBox.Extent,&b);
        return a.X>high.X || b.X<low.X || a.Y>high.Y || b.Y<low.Y || a.Z>high.Z || b.Z<low.Z;
    }
};
struct AABTreeClass {
    struct CullNodeStruct {
        Vector3 Min, Max;
        int id;
        bool Is_Leaf(){return id>=255;}
        int Get_Front_Child(){return 2*id+1;}
        int Get_Back_Child(){return 2*id+2;}
    } Nodes[511];
    unsigned leaves=0;
    bool Intersect_OBBox_With_Polys(CullNodeStruct *node,OBBoxIntersectionTestClass &q){
        ++leaves;
        return (node->id & q.mask) == q.mask;
    }
    bool original(CullNodeStruct *,OBBoxIntersectionTestClass &);
    bool staged(CullNodeStruct *,OBBoxIntersectionTestClass &);
};
""" + method("upstream/CnC_Renegade/Code", "original") + "\n" + method("staging", "staged") + r"""
int main(){
    AABTreeClass tree;
    for(int i=0; i<511; ++i){
        int base=1;
        while(2*base<=i+1)base*=2;
        float width=256.f/base, start=width*(i+1-base);
        tree.Nodes[i]={{start,-1,-1},{start+width,1,1},i};
    }
    OBBoxIntersectionTestClass queries[2048];
    bool expected[2048]={};
    for(int i=0;i<2048;++i){
        auto &q=queries[i];
        q.BoundingBox={{float((i*37)%300-22),i%11==0?2.f:0.f,i%13==0?-2.f:0.f},
                       {float(i%17),float(i%2),float(i%3)}};
        q.mask=i%4==0?1024:i%31;
    }
    unsigned counts[2]={};
    long long ns[2][200];
    for(int r=0;r<200;++r) for(int k=0;k<2;++k){
        int m=k^(r&1);
        tree.leaves=0;
        auto start=std::chrono::steady_clock::now();
        for(int i=0;i<2048;++i){
            bool hit=m?tree.staged(tree.Nodes,queries[i]):tree.original(tree.Nodes,queries[i]);
            if(m)assert(hit==expected[i]);else expected[i]=hit;
        }
        ns[m][r]=std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now()-start).count();
        counts[m]=tree.leaves;
    }
    for(int m=0;m<2;++m){
        std::sort(ns[m],ns[m]+200);
        printf("mode=%d leaves=%u batch_ns p50/p95/p99/max=%lld/%lld/%lld/%lld\n",
            m,counts[m],ns[m][99],ns[m][189],ns[m][197],ns[m][199]);
    }
    assert(counts[1]>0 && counts[1]<counts[0]);
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "obbox"
            flags = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"] if os.getenv("OBBOX_SANITIZE") else []
            subprocess.run(["g++", "-std=c++17", "-O2", *flags, "-x", "c++", "-", "-o", exe],
                           input=code, text=True, check=True)
            subprocess.run([exe], timeout=15, check=True)
