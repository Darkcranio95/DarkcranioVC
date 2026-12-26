// The police have lost you. They know where you were last and which way you went, nothing
// more, and look for you from there: into alleys and corners, behind and into parked cars.
// Everybody takes another spot, and what one of them has had a look at is done for all.
// Those in cars take the streets round it, farther out. The longer it takes, the wider it gets.
// Who sees you is still decided in CopSight. Included after SmartWalk.inl, inside namespace SmartAI.

#define SEARCH_SPOTS 96
#define SEARCH_ROADS 56
#define SEARCHERS 24
#define SEARCH_CARS 14
#define SEARCH_FOOT 75.0f        // m, not farther than that from where you were
#define SEARCH_GATHER 9000       // by then they fan out, wherever they are
#define SEARCH_SLOW 6.0f         // m, from here he walks up to an alley or a car
#define SEARCH_AGAIN 20000       // looks there once more after that long

enum { SPOT_NEW, SPOT_OPEN, SPOT_ALLEY, SPOT_CAR };

struct SearchSpot {
	CVector at;
	int32 car;                   // the parked car he looks behind
	uint32 done;                 // when somebody had a look, 0 nobody yet
	uint8 kind;
};

static struct {
	bool on, byCar;
	CVector from, way;           // last seen there, going that way (no length: standing)
	uint32 since, tick, cars, asked;
	SearchSpot spot[SEARCH_SPOTS], road[SEARCH_ROADS];
	int spots, roads, corner, look, carSpots;
} search;

struct Searcher {
	int32 who;
	bool drives, stands, fanned; // fanned: has been where you were last, goes his own way now
	uint32 used, until, closer, old; // old: when his spot was looked at before he picked it
	int spot;                    // -1 none
	float closest, facing;
};
static Searcher searchers[SEARCHERS];

static Searcher&
SearcherOf(int32 who, bool drives)
{
	uint32 now = CTimer::GetTimeInMilliseconds();
	Searcher *oldest = searchers;
	for (int i = 0; i < SEARCHERS; i++) {
		if (searchers[i].used && searchers[i].who == who && searchers[i].drives == drives) {
			searchers[i].used = now;
			return searchers[i];
		}
		if (searchers[i].used < oldest->used)
			oldest = &searchers[i];
	}
	memset(oldest, 0, sizeof(*oldest));
	oldest->who = who;
	oldest->drives = drives;
	oldest->used = now;
	oldest->spot = -1;
	return *oldest;
}

static bool
AddSpot(SearchSpot *list, int &count, int most, const CVector &at, float apart, int kind)
{
	if (count >= most)
		return false;
	for (int i = 0; i < count; i++)
		if ((list[i].at - at).MagnitudeSqr() < sq(apart))
			return false;
	SearchSpot &s = list[count++];
	s.at = at;
	s.car = -1;
	s.done = 0;
	s.kind = kind;
	return true;
}

static void
BeginSearch(const CopSight::Sighting &seen)
{
	memset(&search, 0, sizeof(search));
	memset(searchers, 0, sizeof(searchers));
	search.on = true;
	search.from = seen.at;
	search.since = seen.since;
	search.byCar = seen.byCar;
	search.way = seen.speed;
	search.way.z = 0.0f;
	if (search.way.Magnitude() > 0.02f)
		search.way.Normalise();
	else
		search.way = CVector(0.0f, 0.0f, 0.0f);

	// pavements and footpaths, the near ones first
	static const float rings[] = { 0.0f, 22.0f, 45.0f, SEARCH_FOOT };
	for (int ring = 0; ring < 3; ring++)
		for (int i = ThePaths.m_numCarPathNodes; i < ThePaths.m_numPathNodes; i++) {
			CPathNode &node = ThePaths.m_pathNodes[i];
			CVector at = node.GetPosition();
			float dist = (at - search.from).Magnitude2D();
			if (node.numLinks < 1 || dist < rings[ring] || dist >= rings[ring + 1] || Abs(at.z - search.from.z) > 9.0f)
				continue;
			AddSpot(search.spot, search.spots, SEARCH_SPOTS - 34, at, 8.0f, SPOT_NEW);
			// long stretches in the middle as well
			int next = ThePaths.ConnectedNode(node.firstLink);
			CVector there = ThePaths.m_pathNodes[next].GetPosition();
			if ((there - at).MagnitudeSqr2D() > sq(17.0f) && !ThePaths.ConnectionCrossesRoad(node.firstLink))
				AddSpot(search.spot, search.spots, SEARCH_SPOTS - 34, (at + there) * 0.5f, 8.0f, SPOT_NEW);
		}

	float reach = search.byCar ? 200.0f : 110.0f;
	for (float inner = 0.0f; inner < reach; inner += 50.0f)
		for (int i = 0; i < ThePaths.m_numCarPathNodes; i++) {
			CPathNode &node = ThePaths.m_pathNodes[i];
			float dist = (node.GetPosition() - search.from).Magnitude2D();
			if (node.numLinks < 1 || node.bWaterPath || node.bDisabled || dist < inner || dist >= Min(inner + 50.0f, reach)
				|| Abs(node.GetZ() - search.from.z) > 15.0f)
				continue;
			AddSpot(search.road, search.roads, SEARCH_ROADS, node.GetPosition(), 26.0f, SPOT_OPEN);
		}
}

// Walls on more than one side of it?
static bool
IsNarrow(const CVector &at)
{
	CVector from = at + CVector(0.0f, 0.0f, 1.0f);
	int walls = 0;
	for (int i = 0; i < 8; i++) {
		float angle = i * PI / 4.0f;
		if (!Clear(from, from + CVector(Cos(angle) * 5.5f, Sin(angle) * 5.5f, 0.3f)))
			walls++;
	}
	return walls >= 4;
}

// Corners the footpaths don't lead to: yards, gaps between houses. One at a time.
static void
LookForCorner(void)
{
	if (search.corner >= 60)
		return;
	int i = search.corner++;
	float angle = (i % 12) * PI / 6.0f + (i / 12) * 0.26f, far = 7.0f + (i / 12) * 8.0f;
	CVector at = search.from + CVector(Cos(angle) * far, Sin(angle) * far, 0.0f);
	int budget = 1;
	WalkCell &cell = CellAt(CellIndex(at.x), CellIndex(at.y), search.from.z - 1.0f, budget);
	if (cell.flags & (CELL_WALL | CELL_HOLE | CELL_LATER | CELL_ROAD))
		return;
	at.z = cell.z + 0.2f;
	if (!IsNarrow(at))
		return;
	// only where somebody can get to from a place he knows
	for (int k = 0; k < search.spots; k++) {
		CVector d = search.spot[k].at - at;
		if (Abs(d.z) < 2.0f && d.MagnitudeSqr2D() < sq(16.0f)
			&& Clear(search.spot[k].at + CVector(0.0f, 0.0f, 1.0f), at + CVector(0.0f, 0.0f, 1.0f))) {
			AddSpot(search.spot, search.spots, SEARCH_SPOTS - SEARCH_CARS, at, 5.0f, SPOT_ALLEY);
			return;
		}
	}
}

// the side of a parked car that can't be seen from where you were
static void
LookForCars(void)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0 && search.carSpots < SEARCH_CARS && search.spots < SEARCH_SPOTS; i--) {
		CVehicle *car = pool->GetSlot(i);
		if (!car || !car->IsCar() || (car->pDriver && !car->pDriver->IsPlayer()) || car->GetStatus() == STATUS_WRECKED
			|| car->bIsLawEnforcer || car->GetMoveSpeed().MagnitudeSqr() > sq(0.02f) || car->GetUp().z < 0.7f)
			continue;
		CVector pos = car->GetPosition(), d = pos - search.from;
		if (d.MagnitudeSqr2D() > sq(55.0f) || Abs(d.z) > 5.0f)
			continue;
		int32 handle = pool->GetIndex(car);
		bool known = false;
		for (int k = 0; k < search.spots && !known; k++)
			known = search.spot[k].car == handle;
		if (known)
			continue;
		CVector right = car->GetRight();
		float out = car->GetColModel()->boundingBox.max.x + 0.8f;
		if (DotProduct2D(d, right) < 0.0f)
			out = -out;
		for (int side = 0; side < 2; side++, out = -out) {
			CVector at = pos + right * out;
			int budget = 1;
			WalkCell &cell = CellAt(CellIndex(at.x), CellIndex(at.y), pos.z - 0.8f, budget);
			if (cell.flags & (CELL_WALL | CELL_HOLE | CELL_LATER))
				continue;
			at.z = cell.z + 0.2f;
			if (AddSpot(search.spot, search.spots, SEARCH_SPOTS, at, 1.0f, SPOT_CAR)) {
				search.spot[search.spots - 1].car = handle;
				search.carSpots++;
			}
			break;
		}
	}
}

// Whatever a policeman has had a good look at needs no second one.
static void
LookAround(const CVector &eyes, const CVector *facing, CEntity *own, uint32 now)
{
	int tries = 5;
	for (int n = 0; n < search.spots && tries > 0; n++) {
		SearchSpot &s = search.spot[(search.look + n) % search.spots];
		if (s.done && now - s.done < SEARCH_AGAIN)
			continue;
		CVector d = s.at - eyes;
		float dist = d.Magnitude2D(), sees = s.kind == SPOT_CAR ? 2.5f : s.kind == SPOT_ALLEY ? 8.0f : 15.0f;
		if (dist > sees || Abs(d.z) > 4.0f || (facing && DotProduct2D(d, *facing) < 0.2f * dist && dist > 1.5f))
			continue;
		tries--;
		if (Clear(eyes, s.at + CVector(0.0f, 0.0f, 1.0f)))
			s.done = now;
	}
	if (search.spots)
		search.look = (search.look + 7) % search.spots;
	if (own) // from the car he sees the street
		for (int i = 0; i < search.roads; i++)
			if ((search.road[i].at - eyes).MagnitudeSqr2D() < sq(12.0f))
				search.road[i].done = now;
}

// true while they look for you
static bool
Searching(void)
{
	CopSight::Sighting seen;
	if (!Enabled || !LostSearch || !CopSight::LastSeen(seen)) {
		search.on = false;
		return false;
	}
	if (!search.on || search.since != seen.since)
		BeginSearch(seen);
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (now < search.tick && search.tick - now <= 1000)
		return true;
	search.tick = now + 100;

	// getting to know the place, a little at a time
	int left = 3;
	for (int i = 0; i < search.spots && left > 0; i++)
		if (search.spot[i].kind == SPOT_NEW) {
			search.spot[i].kind = IsNarrow(search.spot[i].at) ? SPOT_ALLEY : SPOT_OPEN;
			left--;
		}
	LookForCorner();
	LookForCorner();
	if (now >= search.cars) {
		search.cars = now + 3000;
		LookForCars();
	}
	for (int i = 0; i < search.spots; i++)
		if (search.spot[i].car != -1) {
			CVehicle *car = CPools::GetVehiclePool()->GetAt(search.spot[i].car);
			if (!car || (car->GetPosition() - search.spot[i].at).MagnitudeSqr2D() > sq(5.0f))
				search.spot[i].done = now; // driven off
		}

	CPedPool *pool = CPools::GetPedPool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *cop = pool->GetSlot(i);
		if (!cop || cop->m_nPedType != PEDTYPE_COP || cop->DyingOrDead()
			|| (cop->GetPosition() - search.from).MagnitudeSqr2D() > sq(220.0f))
			continue;
		if (cop->InVehicle()) {
			if (cop->m_pMyVehicle->pDriver == cop)
				LookAround(cop->m_pMyVehicle->GetPosition() + CVector(0.0f, 0.0f, 1.0f), nil, cop->m_pMyVehicle, now);
		} else {
			CVector facing = cop->GetForward();
			LookAround(cop->GetPosition() + CVector(0.0f, 0.0f, 0.7f), &facing, nil, now);
		}
	}
	return true;
}

// The next one for him: near, not looked at, likely, and away from what the others do.
static int
PickSpot(Searcher &me, const CVector &pos, uint32 now)
{
	SearchSpot *list = me.drives ? search.road : search.spot;
	int count = me.drives ? search.roads : search.spots, best = -1;
	float lost = (now - search.since) * 0.001f, bestCost = 100000.0f;
	float reach = !me.drives ? Min(SEARCH_FOOT, 10.0f + lost * 1.0f)
		: search.byCar ? Min(200.0f, 50.0f + lost * 12.0f) : Min(110.0f, 60.0f + lost * 2.0f);
	for (int i = 0; i < count; i++) {
		SearchSpot &s = list[i];
		CVector out = s.at - search.from;
		float far = out.Magnitude2D(), cost = (s.at - pos).Magnitude2D();
		if (far > reach && far > 12.0f)
			continue;
		if (cost < (me.drives ? 18.0f : s.done ? 4.0f : 0.0f))
			continue; // he is there
		if (s.done) {
			// everything new first, then what was looked at longest ago
			cost += 60.0f + Max(0.0f, (SEARCH_AGAIN - (float)(now - s.done)) * 0.004f);
		}
		if (s.kind == SPOT_ALLEY)
			cost -= 14.0f;
		else if (s.kind == SPOT_CAR)
			cost -= 9.0f;
		if (me.drives)
			cost = cost * 0.5f + Abs(far - reach * 0.8f) * 0.5f; // the edge of it, so you don't get out
		if (far > 1.0f)
			cost -= DotProduct2D(out, search.way) / far * (me.drives ? 30.0f : 10.0f);
		for (int k = 0; k < SEARCHERS; k++) {
			Searcher &o = searchers[k];
			if (&o == &me || !o.used || o.drives != me.drives || now - o.used > 1500 || o.spot < 0)
				continue;
			CVector his = list[o.spot].at;
			float apart = (his - s.at).Magnitude2D(), room = me.drives ? 45.0f : 14.0f;
			if (o.spot == i)
				cost += 400.0f;
			else if (apart < room)
				cost += (room - apart) * 2.0f;
			his -= search.from;
			float a = his.Magnitude2D();
			if (a > 5.0f && far > 5.0f) // another direction than his
				cost += Max(0.0f, DotProduct2D(his, out) / (a * far)) * (me.drives ? 25.0f : 8.0f);
		}
		if (cost < bestCost) {
			bestCost = cost;
			best = i;
		}
	}
	return best;
}

static bool
NextSpot(Searcher &me, const CVector &pos, uint32 now)
{
	SearchSpot *list = me.drives ? search.road : search.spot;
	if (me.spot >= 0) {
		SearchSpot &s = list[me.spot];
		float dist = (s.at - pos).Magnitude2D();
		if (dist < me.closest - 0.7f) {
			me.closest = dist;
			me.closer = now;
		}
		bool there = dist < (me.drives ? 11.0f : 1.4f);
		// can't get there, or somebody had a look meanwhile. He looks behind a car all the same once he is close
		if (there || now - me.closer > (me.drives ? 9000u : 4000u) || now >= me.until)
			s.done = now;
		else if (!s.done || s.done == me.old || (!me.drives && s.kind != SPOT_OPEN && dist < 5.0f))
			return true;
		bool look = there && !me.drives;
		me.spot = -1;
		if (look) {
			me.stands = true;
			me.until = now + (s.kind == SPOT_OPEN ? 1400 : 2100);
			return false;
		}
	}
	if (me.stands) {
		if (now < me.until)
			return false;
		me.stands = false;
	}
	me.spot = PickSpot(me, pos, now);
	me.old = me.spot >= 0 ? list[me.spot].done : 0;
	me.closest = 1000.0f;
	me.closer = now;
	me.until = now + (me.drives ? 40000 : 20000);
	return me.spot >= 0;
}

// An officer on foot who has lost you: where to, and how fast. PEDMOVE_NONE leaves it to the game.
int
SearchOnFoot(CPed *cop, CVector &spot)
{
	if (!Searching() || !search.spots)
		return PEDMOVE_NONE;
	uint32 now = CTimer::GetTimeInMilliseconds();
	Searcher &me = SearcherOf(CPools::GetPedPool()->GetIndex(cop), false);
	bool stood = me.stands;
	if (!me.fanned) {
		// first to where you were, they spread out from there
		if ((search.from - cop->GetPosition()).MagnitudeSqr2D() > sq(7.0f) && now - search.since < SEARCH_GATHER) {
			spot = search.from;
			return PEDMOVE_RUN;
		}
		me.fanned = me.stands = true;
		me.until = now + 1200 + (cop->m_randomSeed & 1023);
	}
	if (NextSpot(me, cop->GetPosition(), now)) {
		SearchSpot &s = search.spot[me.spot];
		spot = s.at;
		spot.z += 0.8f;
		// runs over there, then slowly round the corner
		return (s.at - cop->GetPosition()).MagnitudeSqr2D() < sq(s.kind == SPOT_OPEN ? 3.0f : SEARCH_SLOW) ? PEDMOVE_WALK : PEDMOVE_RUN;
	}
	if (me.stands) {
		if (!stood)
			me.facing = cop->m_fRotationCur;
		// to one side, then the other
		int left = me.until - now;
		cop->m_fRotationDest = CGeneral::LimitRadianAngle(me.facing + (left % 1400 > 700 ? 1.3f : -1.3f));
	}
	return PEDMOVE_STILL;
}

// The same for a police car. True: drive there.
bool
SearchByCar(CVehicle *car, CVector &spot)
{
	if (!Searching() || !search.roads)
		return false;
	Searcher &me = SearcherOf(CPools::GetVehiclePool()->GetIndex(car), true);
	if (!NextSpot(me, car->GetPosition(), CTimer::GetTimeInMilliseconds()))
		return false;
	spot = search.road[me.spot].at;
	return true;
}

// You were on foot: some of them get out near there and go on without the car.
bool
SearchGetsOut(CVehicle *car)
{
	if (!Searching() || search.byCar || CTimer::GetTimeInMilliseconds() - search.since > 60000)
		return false;
	CWanted *wanted = FindPlayerPed()->m_pWanted;
	return wanted->m_CurrentCops < wanted->m_MaxCops && ((car->m_randomSeed & 1) || wanted->m_CurrentCops == 0)
		&& (car->GetPosition() - search.from).MagnitudeSqr() < sq(24.0f);
}
