// Exercise the actual load pass with small directed sector graphs. The
// independent reference follows each edge once, with no door or size filter.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>

using uint32 = uint32_t;
template<class T> struct DynamicVectorClass : std::vector<T> {
	explicit DynamicVectorClass(int count = 0) { this->reserve(count); }
	int Length() const { return int(this->capacity()); }
	int Count() const { return int(this->size()); }
	bool Add(T t) { this->push_back(t); return true; }
};

struct PathfindSectorClass {
	std::vector<uint32> links;
	int Get_Portal_Count() const { return int(links.size()); }
	uint32 Get_Portal_ID(int i) const { return links[i]; }
	static bool RegionReady;
#include "region_mark.inc"
#include "region_query.inc"
};
bool PathfindSectorClass::RegionReady;
struct PathfindPortalClass {
	PathfindSectorClass *to;
	PathfindSectorClass *Peek_Dest_Sector(PathfindSectorClass *) const { return to; }
};
struct PathfindClass {
	enum { WAYPATH_PORTAL_ID_START = 64000, TEMP_PORTAL_ID_START = 128000 };
	DynamicVectorClass<PathfindSectorClass *> m_SectorList;
	DynamicVectorClass<PathfindPortalClass> m_PortalList, m_WaypathPortalList;
	void Prepare_Load_Region();
	PathfindClass *Get_Instance() { return this; }
	PathfindPortalClass *Peek_Portal(uint32 id)
	{
		return id < WAYPATH_PORTAL_ID_START ? &m_PortalList[id] : &m_WaypathPortalList[id - WAYPATH_PORTAL_ID_START];
	}
	void Link(unsigned a, unsigned b, bool waypath)
	{
		auto &list = waypath ? m_WaypathPortalList : m_PortalList;
		m_SectorList[a]->links.push_back((waypath ? WAYPATH_PORTAL_ID_START : 0) + list.size());
		list.Add({m_SectorList[b]});
	}
};

#include "region_build.inc"

int main()
{
	using Sector = PathfindSectorClass;
	std::mt19937 rng(7319);
	unsigned tested = 0, rejected = 0;
	for (unsigned trial = 0; trial < 1200; ++trial) {
		PathfindClass db;
		const unsigned n = 3 + rng() % 44;
		std::vector<Sector> sectors(n);
		Sector unknown;
		for (auto &sector : sectors) db.m_SectorList.Add(&sector);
		std::vector<std::vector<unsigned>> edges(n);
		const unsigned links = rng() % (4*n);
		for (unsigned i = 0; i < links; ++i) {
			unsigned a = rng()%n, b = rng()%n;
			db.Link(a, b, (rng() & 3) == 0);
			edges[a].push_back(b);
		}
		db.Prepare_Load_Region();
		assert(Sector::RegionReady);
		for (unsigned i = 0; i < n; ++i) {
			std::vector<bool> seen(n);
			std::vector<unsigned> todo{i};
			seen[i] = true;
			for (unsigned k = 0; k < todo.size(); ++k) {
				for (auto j : edges[todo[k]]) {
					if (!seen[j]) todo.push_back(j);
					seen[j] = true;
				}
			}
			for (unsigned j = 0; j < n; ++j) {
				++tested;
				if (Sector::Known_Disconnected(&sectors[i], &sectors[j])) {
					assert(!seen[j]);
					++rejected;
				}
			}
			assert(!Sector::Known_Disconnected(&sectors[i], &unknown));
			assert(!Sector::Known_Disconnected(&unknown, &sectors[i]));
		}
	}
	assert(rejected > 10000);
	Sector a, b;
	PathfindClass db;
	db.m_SectorList.Add(&a);
	db.m_SectorList.Add(&b);
	db.Link(0,0,true);
	db.Link(0,0,false);
	db.Link(1,0,true);
	db.Prepare_Load_Region();
	assert(Sector::Known_Disconnected(&a, &b));
	assert(!Sector::Known_Disconnected(&b, &a));
	Sector::RegionReady = false;
	assert(!Sector::Known_Disconnected(&a, &b));
	db.Link(0,1,false);
	db.Prepare_Load_Region();
	assert(!Sector::Known_Disconnected(&a, &b));
	a.links.push_back(128000);
	db.Prepare_Load_Region();
	assert(!Sector::RegionReady);
	a.links.back() = 63999;
	db.Prepare_Load_Region();
	assert(!Sector::RegionReady);
	std::printf("PASS portal region %u tested %u excluded\n", tested, rejected);
}
