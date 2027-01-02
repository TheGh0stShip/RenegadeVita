// Differential replay for the original AABox / OBBox triangle sweeps. Built
// once against the recorded input to the patch and once against live staging.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include "colmath.h"
#include "aabox.h"
#include "obbox.h"
#include "tri.h"

namespace {
uint32_t seed = 0x804ffe41u;
uint32_t next_word() {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

float value() { return (int(next_word() % 4097) - 2048) * (1.0f / 512); }
Vector3 vector() {
    const float x = value();
    const float y = value();
    const float z = value();
    return Vector3(x, y, z);
}

void record(bool hit, const CastResultStruct &result) {
    // Compare all named fields including signed zero and untouched values.
    const uint32_t flags[] = {unsigned(hit), unsigned(result.StartBad),
        result.SurfaceType, unsigned(result.ComputeContactPoint)};
    const float fields[] = {result.Fraction, result.Normal.X, result.Normal.Y, result.Normal.Z,
        result.ContactPoint.X, result.ContactPoint.Y, result.ContactPoint.Z};
    std::fwrite(flags, sizeof(flags), 1, stdout);
    std::fwrite(fields, sizeof(fields), 1, stdout);
}

template<class Sweep>
void sample(Sweep sweep, const TriClass &tri, bool contact, bool omit_normal) {
    CastResultStruct first;
    sweep(tri, &first);
    const float limits[] = {1.0f, first.Fraction, std::nextafter(first.Fraction, 0.0f),
                            std::nextafter(first.Fraction, 1.0f), 0.25f};
    TriClass test = tri;
#ifdef TEST_LAZY_NORMAL
    if (omit_normal) test.N = nullptr;
#endif
    for (float limit : limits) {
        CastResultStruct result;
        result.Fraction = limit;
        result.Normal.Set(0, 1, 0);
        result.ContactPoint.Set(5, -4, 1);
        result.ComputeContactPoint = contact;
        result.SurfaceType = 14;
        const bool hit = sweep(test, &result);
        record(hit, result);
    }
}
}

int main() {
    for (int i = 0; i < 40000; ++i) {
        const Vector3 center = vector() * ((i & 16) ? 128.0f : 1.0f);
        Vector3 extent = vector();
        extent.Set(std::fabs(extent.X), std::fabs(extent.Y), std::fabs(extent.Z));
        Vector3 move = vector();
        Vector3 delta = (i & 32) ? vector() : Vector3(0, 0, 0);
        Vector3 a = center + vector();
        Vector3 b = center + vector();
        Vector3 c = center + vector();
        Matrix3 basis(true);
        if (i & 64) {
            basis.Rotate_X(value());
            basis.Rotate_Z(value());
        }
        switch (i % 8) {
            case 0: case 1: {
                // Begin flush or within an epsilon, or arrive at half travel.
                const float z = extent.Z + ((i & 1) ? 0.5f : (i & 256) ? 0.00001f : 0.0f);
                a = center + Vector3(-8, -8, z);
                b = center + Vector3(8, -8, z);
                c = center + Vector3(0, 8, z);
                move.Set(0, 0, 1);
                break;
            }
            case 2: c = a; break;
            case 3: move.Set(0, 0, 0); break;
            case 4: extent.Y = 0; break;
            case 5: move *= 16; break;
        }
        Vector3 normal;
        TriClass tri = {&normal, {&a, &b, &c}};
        tri.Compute_Normal();
        const AABoxClass aa(center, extent);
        const OBBoxClass ob(center, extent, basis);
        sample([&](const TriClass &t, CastResultStruct *r) {
            return CollisionMath::Collide(aa, move, t, r);
        }, tri, i & 128, i & 8);
        sample([&](const TriClass &t, CastResultStruct *r) {
            return CollisionMath::Collide(ob, move, t, delta, r);
        }, tri, i & 128, i & 8);
    }
    return std::ferror(stdout) || std::fflush(stdout) != 0;
}
