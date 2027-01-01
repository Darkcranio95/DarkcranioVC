// On foot. The game sends everybody straight at his goal and only does something once he
// has walked into a thing. Here everybody on foot looks ahead:
//   - a way round walls, objects, cars and people who stand, searched on a small grid
//   - round a whole block over the path network when the goal is far away
//   - past people who move, a little to the side in time
//   - a look for cars before the road, and a quick step or a stop on it
// All of it only changes where Seek() heads for and how fast. What a ped wants stays
// with the game and the other features. Included after SmartRoad.inl.

#define WALK_CELL 0.5f
#define WALK_BODY 0.38f         // free room needed around the middle of a cell
#define WALK_FEET 1.04f         // the ped's middle above the ground
#define WALK_CACHE 16384
#define WALK_SPAN 72            // cells across the search
#define WALK_HEAP 4096
#define WALK_POINTS 10
#define WALK_ROUTE 10
#define WALK_BOXES 40
#define WALK_LOOKS 90           // new cells per frame for all checks together
#define WALK_SEARCH 60          // and for the search

enum { CELL_WALL = 1, CELL_HOLE = 2, CELL_ROAD = 4, CELL_LATER = 8 };

// what the ground is like at one spot, kept for a few seconds
struct WalkCell {
	int16 x, y, level;
	uint16 until;
	float z;
	uint8 flags;
};

struct WalkBox {
	CVector2D at, ahead;
	float length, width, z;
};

struct WalkBoxes {
	WalkBox box[WALK_BOXES];
	int count;
	int bumps;                // the first ones are what he has just bumped into
};

struct Walker {
	int32 handle;
	CVector way[WALK_POINTS], goal; // round something
	uint8 points, at;
	bool partial;                   // the way only leads near the goal
	bool asked, hop, givesUp;
	bool round;                     // too much in the way, ask the path network
	CVector plan, final;            // where the search should lead, and where he wants to in the end
	uint32 check, noWay;            // next look ahead, leaves it to the game until then
	CVector route[WALK_ROUTE], routeGoal;
	uint8 routes, routeAt;
	uint32 routeNext;
	float turn;                     // past somebody
	uint32 turnNext;
	CVector2D bump[3];              // the last few, or he goes to and fro between two of them
	uint32 bumpUntil[3], bumpAt;
	uint8 bumpNext;
	uint8 bumps;
	uint32 roadNext, waits, hold, hurry, lookAgain;
	float walk, run, pace;          // how fast this one is, an old lady takes twice as long to cross
	CVector stood;
	uint32 stoodAt, unstuckAt, strolled, idle;
	uint32 letSince, letAt;         // stops to let others pass
	uint8 unstuck;
};

static WalkCell walkCells[WALK_CACHE];
static Walker walkers[NUMPEDS];
static int walkLooks;

// the search, one at a time, over as many frames as it needs
static struct {
	int32 ped;              // -1 none
	CVector start, goal;
	float x0, y0;
	bool calm, onRoad;
	WalkBoxes boxes;
	int target, best, steps, lastGain, count;
	uint16 bestLeft;
} walkPlan;
static uint32 walkHeap[WALK_HEAP];
static uint16 walkCost[WALK_SPAN * WALK_SPAN];
static uint8 walkFrom[WALK_SPAN * WALK_SPAN], walkDone[WALK_SPAN * WALK_SPAN];
static float walkZ[WALK_SPAN * WALK_SPAN];
static uint32 walkRouteNext;
static int walkNext;

static const int8 walkDx[8] = { 1, 1, 0, -1, -1, -1, 0, 1 };
static const int8 walkDy[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };

static Walker&
WalkerOf(CPed *ped)
{
	int32 handle = CPools::GetPedPool()->GetIndex(ped);
	Walker &w = walkers[(handle >> 8) % NUMPEDS];
	if (w.handle != handle) {
		memset(&w, 0, sizeof(w));
		w.handle = handle;
		w.stood = ped->GetPosition();
		w.stoodAt = CTimer::GetTimeInMilliseconds();
		w.walk = 1.1f;
		w.run = 6.0f;
	}
	return w;
}

// does he find his own way? Story characters walk the way the missions expect it.
bool
Walks(CPed *ped)
{
	return SmartWalking && Enabled && !ped->IsPlayer() && ped->CharCreatedBy == RANDOM_CHAR && !ped->InVehicle()
		&& !ped->bIsSwimming && !Wades(ped);
}

// in a hurry: medics, firemen, the crew, anybody who chases or runs
static bool
Urgent(CPed *ped)
{
	return ped->m_nMoveState == PEDMOVE_RUN || ped->m_nMoveState == PEDMOVE_SPRINT || ped->bIsRunning
		|| ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || ped->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS || Fleeing(ped);
}

// ------------------------------------------------------------- the ground

static WalkCell&
CellAt(int x, int y, float z, int &budget)
{
	static WalkCell later = { 0, 0, 0, 0, 0.0f, CELL_LATER };
	uint16 now = CTimer::GetTimeInMilliseconds() >> 7;
	int level = Floor(z / 1.5f);
	WalkCell &cell = walkCells[((uint32)x * 73 ^ (uint32)y * 19349 ^ (uint32)level * 8311) % WALK_CACHE];
	if (cell.x == x && cell.y == y && cell.level == level && cell.until != 0 && (int16)(cell.until - now) > 0)
		return cell;
	if (budget <= 0) {
		later.z = z;
		return later;
	}
	budget--;
	cell.x = x;
	cell.y = y;
	cell.level = level;
	cell.flags = 0;
	cell.z = z;
	cell.until = now + 60; // 8 seconds
	CVector at((x + 0.5f) * WALK_CELL, (y + 0.5f) * WALK_CELL, z + 1.0f);
	CColPoint point;
	CEntity *entity = nil;
	if (!CWorld::ProcessVerticalLine(at, z - 1.6f, point, entity, true, false, false, false, false, false, nil)) {
		cell.flags = CELL_HOLE;
		cell.until = now + 16;
	} else {
		cell.z = point.point.z;
		if (!OffRoadSurface(point.surfaceB))
			cell.flags |= CELL_ROAD;
		float water;
		if (CWaterLevel::GetWaterLevelNoWaves(at.x, at.y, cell.z + 1.0f, &water) && water > cell.z + 0.5f)
			cell.flags |= CELL_HOLE;
		at.z = cell.z + 0.8f; // he steps onto anything lower than 0.4
		if (CWorld::TestSphereAgainstWorld(at, WALK_BODY, nil, true, false, false, true, false, false))
			cell.flags |= CELL_WALL;
	}
	if (cell.until == 0)
		cell.until = 1;
	return cell;
}

static int
CellIndex(float v)
{
	return Floor(v / WALK_CELL);
}

static void
AddBox(WalkBoxes &boxes, const CVector &at, CVector ahead, float length, float width)
{
	if (boxes.count >= WALK_BOXES)
		return;
	WalkBox &box = boxes.box[boxes.count++];
	ahead.z = 0.0f;
	if (ahead.Magnitude2D() < 0.1f)
		ahead = CVector(0.0f, 1.0f, 0.0f);
	ahead.Normalise();
	box.at = CVector2D(at);
	box.ahead = CVector2D(ahead);
	box.length = length;
	box.width = width;
	box.z = at.z;
}

// The box around a helicopter is as wide as its widest part and also covers the place to get in.
// So slice by slice, from the balls it collides with.
static void
AddHeli(WalkBoxes &boxes, CPed *ped, CVehicle *heli)
{
	const float slice = 1.5f;
	CColModel *col = heli->GetColModel();
	CVector door = CPed::GetPositionToOpenCarDoor(heli, ped->m_vehDoor) - heli->GetPosition();
	float doorAt = DotProduct(door, heli->GetForward()), doorSide = Abs(DotProduct(door, heli->GetRight()));
	for (float y = col->boundingBox.min.y; y < col->boundingBox.max.y; y += slice) {
		float end = Min(y + slice, col->boundingBox.max.y), half = 0.0f;
		for (int k = 0; k < col->numSpheres; k++) {
			const CColSphere &ball = col->spheres[k];
			if (ball.center.y + ball.radius > y && ball.center.y - ball.radius < end)
				half = Max(half, Abs(ball.center.x) + ball.radius);
		}
		if (col->numSpheres == 0)
			half = col->boundingBox.max.x;
		if (half == 0.0f)
			continue;
		half += 0.42f;
		if (doorAt > y - 0.8f && doorAt < end + 0.8f)
			half = Min(half, Max(doorSide - 0.35f, 0.5f));
		AddBox(boxes, heli->GetMatrix() * CVector(0.0f, (y + end) * 0.5f, 0.0f), heli->GetForward(),
			(end - y) * 0.5f + (y == col->boundingBox.min.y || end == col->boundingBox.max.y ? 0.42f : 0.05f), half);
	}
}

// cars that stand and people who stand, and where he bumped into something
static void
FindBoxes(CPed *ped, Walker &w, const CVector &middle, float range, WalkBoxes &boxes)
{
	boxes.count = 0;
	for (int i = 0; i < 3; i++)
		if (CTimer::GetTimeInMilliseconds() < w.bumpUntil[i])
			AddBox(boxes, CVector(w.bump[i].x, w.bump[i].y, ped->GetPosition().z), CVector(0.0f, 1.0f, 0.0f), 0.5f, 0.5f);
	boxes.bumps = boxes.count;
	CVehiclePool *cars = CPools::GetVehiclePool();
	for (int i = cars->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = cars->GetSlot(i);
		if (!car || !car->bUsesCollision || Abs(car->GetPosition().z - middle.z) > 3.0f
			|| (car->GetPosition() - middle).MagnitudeSqr2D() > sq(range + 4.0f) || car->GetMoveSpeed().MagnitudeSqr() > sq(0.03f))
			continue;
		CBox &size = car->GetColModel()->boundingBox;
		if (car == ped->m_carInObjective && ped->m_nPedState == PED_SEEK_CAR && IsHeli(car) && car->GetUp().z > 0.7f) {
			AddHeli(boxes, ped, car); // its true shape, the doors are close to it
			continue;
		}
		CVector centre = car->GetMatrix() * ((size.min + size.max) * 0.5f);
		float half = Abs(car->GetUp().z) > 0.5f ? (size.max.x - size.min.x) * 0.5f : (size.max.z - size.min.z) * 0.5f;
		AddBox(boxes, centre, car->GetForward(), (size.max.y - size.min.y) * 0.5f + 0.42f, half + 0.42f);
	}
	CEntity *goal = ped->m_nPedState == PED_SEEK_ENTITY ? (CEntity*)ped->m_pSeekTarget : nil;
	for (int i = 0; i < ped->m_numNearPeds; i++) {
		CPed *other = ped->m_nearPeds[i];
		if (!other || other == goal || other == ped->m_pedInObjective || other->InVehicle() || other->DyingOrDead()
			|| other->GetMoveSpeed().MagnitudeSqr2D() > sq(0.012f) || (other->GetPosition() - middle).MagnitudeSqr2D() > sq(range + 1.0f)
			|| Abs(other->GetPosition().z - middle.z) > 2.0f)
			continue;
		AddBox(boxes, other->GetPosition(), CVector(0.0f, 1.0f, 0.0f), 0.55f, 0.55f);
	}
}

static bool
InBox(const WalkBoxes &boxes, float x, float y)
{
	for (int i = 0; i < boxes.count; i++) {
		const WalkBox &box = boxes.box[i];
		float dx = x - box.at.x, dy = y - box.at.y;
		if (Abs(dx * box.ahead.x + dy * box.ahead.y) < box.length && Abs(dx * box.ahead.y - dy * box.ahead.x) < box.width)
			return true;
	}
	return false;
}

// he has tried that spot, no use telling him that it looks free
static bool
InBump(const WalkBoxes &boxes, float x, float y)
{
	for (int i = 0; i < boxes.bumps; i++)
		if (Abs(x - boxes.box[i].at.x) < 0.45f && Abs(y - boxes.box[i].at.y) < 0.45f)
			return true;
	return false;
}

static void
RememberBump(Walker &w, const CVector2D &at, uint32 until)
{
	uint32 now = CTimer::GetTimeInMilliseconds();
	int i = w.bumpNext;
	for (int k = 0; k < 3; k++)
		if (now < w.bumpUntil[k] && (w.bump[k] - at).MagnitudeSqr() < sq(0.3f))
			i = k; // that one again
	if (i == w.bumpNext)
		w.bumpNext = (i + 1) % 3;
	w.bump[i] = at;
	w.bumpUntil[i] = until;
}

// Nothing solid between two spots less than a step or two apart? For somebody who touches a wall:
// the cells there count as wall, but on his side of it he can walk.
static bool
SameSide(const CVector &a, const CVector &b)
{
	CVector low(0.0f, 0.0f, 0.5f), high(0.0f, 0.0f, 1.0f);
	return CWorld::GetIsLineOfSightClear(a + low, b + low, true, false, false, true, false, false, false)
		&& CWorld::GetIsLineOfSightClear(a + high, b + high, true, false, false, true, false, false, false);
}

// Can he walk straight there? "stop" is how far he gets, "again" where it goes on behind it.
static bool
WayFree(const CVector &from, const CVector &to, float upTo, const WalkBoxes &boxes, int &budget, float *stop = nil, float *again = nil)
{
	CVector2D dir(to.x - from.x, to.y - from.y);
	float length = dir.Magnitude(), z = from.z, blocked = -1.0f, free = 0.0f;
	if (length < 0.1f)
		return true;
	dir /= length;
	float end = Min(length - 0.6f, upTo);
	for (float d = 0.4f; d < end || (blocked >= 0.0f && again && d < end + 6.0f && d < length - 0.6f); d += 0.4f) {
		float x = from.x + dir.x * d, y = from.y + dir.y * d;
		WalkCell &cell = CellAt(CellIndex(x), CellIndex(y), z, budget);
		if (cell.flags & CELL_LATER)
			break; // not this time
		bool bad = (cell.flags & (CELL_WALL | CELL_HOLE)) || cell.z - z > 0.45f || cell.z - z < -0.8f || InBox(boxes, x, y);
		if (d < 0.7f && bad && !(cell.flags & CELL_HOLE) && Abs(cell.z - z) < 0.45f && !InBump(boxes, x, y)
			&& SameSide(from, CVector(x + dir.x * 0.2f, y + dir.y * 0.2f, from.z)))
			bad = false; // he already stands next to it
		if (!(cell.flags & CELL_HOLE) && Abs(cell.z - z) < 1.0f)
			z = cell.z;
		if (blocked < 0.0f) {
			if (!bad)
				continue;
			blocked = d;
			if (stop)
				*stop = d;
			if (!again)
				return false;
			*again = -1.0f;
		} else if (bad)
			free = 0.0f;
		else if ((free += 0.4f) >= 0.8f) {
			*again = d;
			return false;
		}
	}
	return blocked < 0.0f;
}

// ------------------------------------------------------------- the search

static CVector
PlanSpot(int i)
{
	return CVector(walkPlan.x0 + (i % WALK_SPAN + 0.5f) * WALK_CELL, walkPlan.y0 + (i / WALK_SPAN + 0.5f) * WALK_CELL, walkZ[i]);
}

static uint16
PlanLeft(int i)
{
	int dx = Abs(i % WALK_SPAN - walkPlan.target % WALK_SPAN), dy = Abs(i / WALK_SPAN - walkPlan.target / WALK_SPAN);
	return 12 * Max(dx, dy) + 5 * Min(dx, dy); // a little too much, finds a good way sooner than the best one
}

static void
PlanPush(int i, int cost, uint8 from, float z)
{
	if (walkPlan.count >= WALK_HEAP - 1 || cost >= walkCost[i])
		return;
	walkCost[i] = cost;
	walkFrom[i] = from;
	walkZ[i] = z;
	uint32 key = (uint32)Min(cost + PlanLeft(i), 0xFFFF) << 16 | i;
	int at = walkPlan.count++;
	while (at > 0 && walkHeap[(at - 1) / 2] > key) {
		walkHeap[at] = walkHeap[(at - 1) / 2];
		at = (at - 1) / 2;
	}
	walkHeap[at] = key;
}

static int
PlanPop(void)
{
	int i = walkHeap[0] & 0xFFFF;
	uint32 key = walkHeap[--walkPlan.count];
	int at = 0;
	for (int next = 1; next < walkPlan.count; next = at * 2 + 1) {
		if (next + 1 < walkPlan.count && walkHeap[next + 1] < walkHeap[next])
			next++;
		if (walkHeap[next] >= key)
			break;
		walkHeap[at] = walkHeap[next];
		at = next;
	}
	walkHeap[at] = key;
	return i;
}

static void
StartPlan(CPed *ped, Walker &w)
{
	CVector foot = ped->GetPosition();
	foot.z -= WALK_FEET;
	CVector middle = (foot + w.plan) * 0.5f;
	const float half = WALK_SPAN * WALK_CELL * 0.5f;
	walkPlan.x0 = (CellIndex(middle.x) - WALK_SPAN / 2) * WALK_CELL;
	walkPlan.y0 = (CellIndex(middle.y) - WALK_SPAN / 2) * WALK_CELL;
	walkPlan.ped = w.handle;
	walkPlan.start = foot;
	walkPlan.goal = w.plan;
	walkPlan.calm = !Urgent(ped);
	FindBoxes(ped, w, CVector(middle.x, middle.y, ped->GetPosition().z), half, walkPlan.boxes);
	walkPlan.count = walkPlan.steps = walkPlan.lastGain = 0;
	memset(walkCost, 0xFF, sizeof(walkCost));
	memset(walkDone, 0, sizeof(walkDone));
	#define PLAN_AT(v, o) Max(0, Min(WALK_SPAN - 1, (int)(((v) - (o)) / WALK_CELL)))
	int first = PLAN_AT(foot.y, walkPlan.y0) * WALK_SPAN + PLAN_AT(foot.x, walkPlan.x0);
	walkPlan.target = PLAN_AT(w.plan.y, walkPlan.y0) * WALK_SPAN + PLAN_AT(w.plan.x, walkPlan.x0);
	#undef PLAN_AT
	walkPlan.best = first;
	walkPlan.bestLeft = PlanLeft(first);
	int budget = 1;
	walkPlan.onRoad = (CellAt(CellIndex(foot.x), CellIndex(foot.y), foot.z, budget).flags & CELL_ROAD) != 0;
	PlanPush(first, 0, 8, foot.z);
}

static void
EndPlan(CPed *ped, Walker &w)
{
	static uint16 cells[WALK_SPAN * 8];
	int n = 0;
	for (int i = walkPlan.best; n < (int)ARRAY_SIZE(cells); ) {
		cells[n++] = i;
		if (walkFrom[i] > 7)
			break;
		i -= walkDx[walkFrom[i]] + walkDy[walkFrom[i]] * WALK_SPAN;
	}
	uint32 now = CTimer::GetTimeInMilliseconds();
	float left = (PlanSpot(walkPlan.best) - walkPlan.goal).Magnitude2D(), whole = (walkPlan.start - walkPlan.goal).Magnitude2D();
	w.asked = false;
	w.points = w.at = 0;
	w.goal = walkPlan.goal;
	w.partial = left > 0.8f;
	// he can jump over it and the way round is long
	if (w.hop && (left > 1.5f || walkCost[walkPlan.best] * 0.05f > whole + 9.0f)) {
		w.noWay = now + 1500; // time to jump
		return;
	}
	bool between = (w.plan - w.final).MagnitudeSqr2D() > sq(1.0f);
	if (left > (between ? 0.9f : 2.5f))
		left = Max(left, 2.6f); // no use
	if (left > 2.5f && w.routes) {
		// not to this point of the route, then to the next one
		w.check = now;
		if (++w.routeAt >= w.routes) {
			w.routes = 0;
			w.noWay = now + 500;
		}
		return;
	}
	if (left > 2.5f && now >= w.routeNext && (between || whole > 4.0f) && !w.round) {
		w.round = true;
		w.check = now;
		return;
	}
	w.round = false;
	if (n < 2 || (left > 2.5f && left > whole - 1.0f)) {
		w.noWay = now + 700 + (CGeneral::GetRandomNumber() & 255);
		w.givesUp = true;
		return;
	}
	w.hop = false;
	// only the corners of it
	int unlimited = 400;
	CVector at = walkPlan.start;
	for (int i = n - 1; i > 0 && w.points < WALK_POINTS; ) {
		int next = i - 1;
		for (int step = 2, tries = 0; next - step >= 0 && tries < 40; tries++) {
			if (!WayFree(at, PlanSpot(cells[next - step]), 40.0f, walkPlan.boxes, unlimited))
				break;
			next -= step;
		}
		if (next > 0 && WayFree(at, PlanSpot(cells[next - 1]), 40.0f, walkPlan.boxes, unlimited))
			next--;
		i = next;
		at = PlanSpot(cells[i]);
		w.way[w.points++] = at;
	}
	w.stood = ped->GetPosition();
	w.stoodAt = now;
	w.check = now + 200;
}

static void
UpdatePlan(void)
{
	int budget = WALK_SEARCH;
	for (int jobs = 0; jobs < 6 && budget > 0; jobs++) {
		CPed *ped = walkPlan.ped == -1 ? nil : CPools::GetPedPool()->GetAt(walkPlan.ped);
		if (!ped) {
			// who is next? People in a hurry first, then whoever is near you
			walkPlan.ped = -1;
			CPedPool *pool = CPools::GetPedPool();
			CVector me = FindPlayerCoors();
			float bestScore = 0.0f;
			for (int k = 0; k < pool->GetSize(); k++) {
				CPed *other = pool->GetSlot(k);
				if (!other || !Walks(other) || !WalkerOf(other).asked)
					continue;
				float score = (other->GetPosition() - me).Magnitude() + (Urgent(other) ? 0.0f : 60.0f) + (k + walkNext) % NUMPEDS * 0.5f;
				if (!ped || score < bestScore) {
					ped = other;
					bestScore = score;
				}
			}
			walkNext += 37;
			if (!ped)
				return;
			StartPlan(ped, WalkerOf(ped));
		}
		Walker &w = WalkerOf(ped);
		bool over = false;
		for (int n = 0; n < 500 && budget > 0; n++) {
			if (walkPlan.count == 0 || walkPlan.steps > 2600 || (walkPlan.bestLeft < 60 && walkPlan.steps - walkPlan.lastGain > 250)
				|| walkPlan.steps - walkPlan.lastGain > 1500) {
				over = true;
				break;
			}
			int i = PlanPop();
			if (walkDone[i])
				continue;
			int x = i % WALK_SPAN, y = i / WALK_SPAN;
			int left = PlanLeft(i);
			if (left < walkPlan.bestLeft) {
				walkPlan.bestLeft = left;
				walkPlan.best = i;
				walkPlan.lastGain = walkPlan.steps;
			}
			if (left == 0) {
				over = true;
				break;
			}
			CVector spot = PlanSpot(i);
			bool nearStart = (spot - walkPlan.start).MagnitudeSqr2D() < sq(0.8f);
			int cx = CellIndex(walkPlan.x0 + 0.1f), cy = CellIndex(walkPlan.y0 + 0.1f);
			bool open[8], later = false;
			float z[8];
			uint8 flags[8];
			for (int d = 0; d < 8; d += 2) {
				for (int e = d; e < d + 2; e++) {
					int nx = x + walkDx[e], ny = y + walkDy[e];
					open[e] = false;
					if (nx < 0 || ny < 0 || nx >= WALK_SPAN || ny >= WALK_SPAN)
						continue;
					WalkCell &cell = CellAt(cx + nx, cy + ny, spot.z, budget);
					if (cell.flags & CELL_LATER)
						later = true;
					flags[e] = cell.flags;
					z[e] = cell.z;
					CVector spotThere(walkPlan.x0 + (nx + 0.5f) * WALK_CELL, walkPlan.y0 + (ny + 0.5f) * WALK_CELL, cell.z);
					bool wall = (cell.flags & CELL_WALL) || InBox(walkPlan.boxes, spotThere.x, spotThere.y);
					open[e] = !(cell.flags & CELL_HOLE) && cell.z - spot.z < 0.45f && cell.z - spot.z > -0.7f
						&& (!wall || (nearStart && !InBump(walkPlan.boxes, spotThere.x, spotThere.y) && SameSide(walkPlan.start, spotThere)));
				}
			}
			if (later) {
				// on with it in the next frame
				uint16 cost = walkCost[i];
				uint8 from = walkFrom[i];
				walkCost[i] = 0xFFFF;
				PlanPush(i, cost, from, spot.z);
				return;
			}
			walkDone[i] = 1;
			walkPlan.steps++;
			for (int d = 0; d < 8; d++) {
				if (!open[d] || ((d & 1) && (!open[d - 1] || !open[(d + 1) & 7])))
					continue;
				int next = i + walkDx[d] + walkDy[d] * WALK_SPAN;
				if (walkDone[next])
					continue;
				int cost = walkCost[i] + (d & 1 ? 14 : 10);
				if (walkPlan.calm && !walkPlan.onRoad && (flags[d] & CELL_ROAD))
					cost += 9; // stays on the pavement if he can
				PlanPush(next, cost, d, z[d]);
			}
		}
		if (over) {
			EndPlan(ped, w);
			walkPlan.ped = -1;
		}
	}
}

// Round the block: the path network knows the way, he only has to get from point to point.
static bool
AskRoute(CPed *ped, Walker &w, const CVector &goal, uint32 now)
{
	walkRouteNext = now + 60;
	w.routeNext = now + 1500;
	w.routes = w.routeAt = 0;
	CPathNode *nodes[40];
	int16 count = 0;
	float dist = 0.0f;
	ThePaths.DoPathSearch(PATH_PED, ped->GetPosition(), -1, goal, nodes, &count, ARRAY_SIZE(nodes), nil, &dist, 60.0f, -1);
	if (count < 2 || dist > 250.0f)
		return false;
	for (int i = 0; i < count && w.routes < WALK_ROUTE; i++)
		w.route[w.routes++] = nodes[i]->GetPosition();
	w.routeGoal = goal;
	return true;
}

// ------------------------------------------------------------- the road

// How long until a car gets him, if he starts now at this speed? 99 if none does.
// "canStop": every one of them sees him in time to brake.
static float
CarComes(CPed *ped, const CVector &from, const CVector2D &dir, float width, float speed, bool &canStop, float room = 0.75f)
{
	float first = 99.0f, over = speed > 0.1f ? width / speed + 0.3f : 1.2f;
	canStop = true;
	CVehiclePool *cars = CPools::GetVehiclePool();
	for (int i = cars->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = cars->GetSlot(i);
		if (!car || car->IsBoat() || Abs(car->GetPosition().z - from.z) > 4.0f || car == ped->m_carInObjective)
			continue;
		CVector2D v = CVector2D(car->GetMoveSpeed()) * 50.0f;
		CVector2D away(from.x - car->GetPosition().x, from.y - car->GetPosition().y);
		float fast = v.Magnitude();
		if (fast < 1.0f || away.MagnitudeSqr() > sq(12.0f + fast * over + width))
			continue;
		CVector2D ahead = v / fast, driven(0.0f, 0.0f);
		CBox &size = car->GetColModel()->boundingBox;
		float halfLength = size.max.y, halfWidth = size.max.x + room;
		float straight = away.x * ahead.x + away.y * ahead.y - halfLength;
		// it may be in the middle of a turn
		float bend = Clamp(car->GetTurnSpeed().z * 50.0f, -1.2f, 1.2f), s = Sin(bend * 0.15f), c = Cos(bend * 0.15f);
		if (Abs(bend) < 0.05f) {
			s = 0.0f;
			c = 1.0f;
		}
		for (float t = 0.0f; t < over; t += 0.15f) {
			if (t > 0.0f) {
				driven += ahead * (fast * 0.15f);
				if (t < 1.5f)
					ahead = CVector2D(ahead.x * c - ahead.y * s, ahead.x * s + ahead.y * c);
			}
			float walked = Min(speed * t, width);
			CVector2D gap = away + dir * walked - driven;
			float along = gap.x * ahead.x + gap.y * ahead.y, side = Abs(gap.x * ahead.y - gap.y * ahead.x);
			if (side < halfWidth && along > -halfLength - 0.3f && along < halfLength + 0.6f + fast * 0.2f) {
				first = Min(first, t);
				if (straight < fast * fast * 0.1f + fast * 0.7f + 2.0f)
					canStop = false;
				break;
			}
		}
	}
	return first;
}

// Stops at the kerb while something comes, hurries or stops once he is out there.
static void
WatchRoad(CPed *ped, Walker &w, const CVector &foot, const CVector &next, uint32 now)
{
	if (now < w.roadNext)
		return;
	w.roadNext = now + 140;
	if (Fleeing(ped) || ped->m_nWaitState != WAITSTATE_FALSE)
		return;
	CVector2D dir(next.x - foot.x, next.y - foot.y);
	float left = dir.Magnitude();
	if (left < 0.3f)
		return;
	dir /= left;
	bool urgent = Urgent(ped) || IgnoreTrafficLights();
	int budget = 60;
	bool onRoad = (CellAt(CellIndex(foot.x), CellIndex(foot.y), foot.z, budget).flags & CELL_ROAD) != 0;
	float z = foot.z, in = onRoad ? 0.0f : -1.0f, out = -1.0f;
	for (float d = 0.5f; d < 24.0f; d += 0.5f) {
		WalkCell &cell = CellAt(CellIndex(foot.x + dir.x * d), CellIndex(foot.y + dir.y * d), z, budget);
		if (cell.flags & (CELL_LATER | CELL_HOLE))
			break;
		z = cell.z;
		if (in < 0.0f) {
			if (cell.flags & CELL_ROAD)
				in = d;
			else if (d > 1.4f)
				break;
		} else if (!(cell.flags & CELL_ROAD)) {
			out = d;
			break;
		}
	}
	if (in < 0.0f) {
		w.waits = 0;
		return;
	}
	float width = Min(out > 0.0f ? out : 12.0f, left + 1.0f), walk = urgent ? w.run : w.walk;
	float jog = w.run * 0.55f; // it takes a moment until he runs
	bool canStop, stops;
	// the light for people is about to change, or it has
	if (!urgent && ped->m_nPedState == PED_WANDER_PATH && ped->m_pLastPathNode && ped->m_pNextPathNode
		&& CTrafficLights::LightForPeds() != PED_LIGHTS_WALK && ThePaths.TestForPedTrafficLight(ped->m_pLastPathNode, ped->m_pNextPathNode)) {
		if (onRoad)
			w.hurry = now + 400;
		else if (width > 4.0f) {
			ped->SetWaitState(WAITSTATE_TRAFFIC_LIGHTS, nil);
			return;
		}
	}
	float hit = CarComes(ped, foot, dir, width, walk, canStop);
	if (hit > 90.0f) {
		w.waits = 0;
		return;
	}
	if (onRoad) {
		// faster gets him across?
		if (!urgent && CarComes(ped, foot, dir, width, jog, stops) > 90.0f)
			w.hurry = now + 700;
		else if (CarComes(ped, foot, dir, 0.0f, 0.0f, stops, 1.0f) > 90.0f)
			w.hold = now + 400;
		else if (!urgent)
			w.hurry = now + 700;
		return;
	}
	if (!w.waits)
		w.waits = now;
	uint32 waited = now - w.waits;
	if (urgent) {
		// no patience, but nobody runs under a car
		if (hit < 1.6f && waited < 2500)
			w.hold = now + 250;
		return;
	}
	if (waited > 20000 || (waited > 6000 && canStop))
		return; // they will brake
	if (ped->m_randomSeed % 3 == 0 && CarComes(ped, foot, dir, width, jog, stops) > 90.0f) {
		w.hurry = now + (uint32)(width / jog * 1000.0f) + 400;
		return;
	}
	w.hold = now + 300;
	int time = 900 + (CGeneral::GetRandomNumber() & 511);
	ped->SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &time);
}

// He has looked left and right. Is it still no good?
bool
KeepsLooking(CPed *ped)
{
	if (!Walks(ped))
		return false;
	Walker &w = WalkerOf(ped);
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (!w.waits || now - w.waits > 30000)
		return false;
	if (now < w.lookAgain)
		return true;
	w.lookAgain = now + 200;
	CVector foot = ped->GetPosition();
	CVector2D dir(ped->m_vecSeekPos.x - foot.x, ped->m_vecSeekPos.y - foot.y);
	float left = dir.Magnitude();
	if (left < 0.3f)
		return false;
	bool canStop;
	uint32 waited = now - w.waits;
	if (CarComes(ped, foot, dir / left, Min(left + 1.0f, 14.0f), w.walk, canStop) > 90.0f || waited > 20000 || (waited > 6000 && canStop)) {
		w.roadNext = now + 600;
		return false;
	}
	return true;
}

// ------------------------------------------------------------- walking

// Where should he head for now? False: straight at his goal, as the game does it.
bool
FindWay(CPed *ped, const CVector &goal, CVector &next)
{
	if (!Walks(ped) || ped->m_nPedState == PED_FOLLOW_PATH || GetPedAttractorManager()->IsInQueue(ped, ped->m_attractor))
		return false;
	uint32 now = CTimer::GetTimeInMilliseconds();
	Walker &w = WalkerOf(ped);
	CVector foot = ped->GetPosition();
	foot.z -= WALK_FEET;
	CVector to(goal.x, goal.y, foot.z);
	float dist = (to - foot).Magnitude2D();
	bool urgent = Urgent(ped);

	// he goes somewhere else now
	if (w.points && !w.asked && (w.final - goal).MagnitudeSqr2D() > sq(Max(1.5f, dist * 0.2f))) {
		if ((w.final - goal).MagnitudeSqr2D() > sq(8.0f)) {
			w.points = 0;
			w.check = Min(w.check, now);
		} else if (!w.routes && (w.plan - w.final).MagnitudeSqr2D() < 1.0f) {
			w.asked = true; // follows the old way until the new one is there
			w.plan = to;
		}
		w.final = goal;
	}

	// did he get anywhere?
	if ((ped->GetPosition() - w.stood).MagnitudeSqr2D() > sq(0.35f) || ped->m_nWaitState != WAITSTATE_FALSE || now < w.hold
		|| ped->m_nMoveState < PEDMOVE_WALK) {
		w.stood = ped->GetPosition();
		w.stoodAt = now;
	} else if (now - w.stoodAt > 450 + (urgent ? 200 : (uint32)(350.0f / w.walk))) {
		w.stoodAt = now;
		Unstick(ped);
	}

	if (now >= w.check && now >= w.noWay) {
		w.check = now + (urgent ? 160 : 260) + (CGeneral::GetRandomNumber() & 63);
		int budget = Min(walkLooks, 30), before = budget;
		// close to a thick wall the middle of his cell can be inside it, so look right under him then
		CColPoint point;
		CEntity *ground = nil;
		if ((CellAt(CellIndex(foot.x), CellIndex(foot.y), foot.z, budget).flags & CELL_HOLE)
			&& !CWorld::ProcessVerticalLine(ped->GetPosition(), foot.z - 0.6f, point, ground, true, false, false, false, false, false, nil)) {
			// nothing under him, so nothing is known about this place
			w.points = w.routes = 0;
			w.asked = false;
			w.check = now + 300;
			return false;
		}
		WalkBoxes boxes;
		float look = urgent ? 13.0f : 8.0f, range = Min(dist, look) + 1.0f;
		FindBoxes(ped, w, ped->GetPosition(), range, boxes);
		if (w.points) {
			// a short cut, or is something in the way of the way?
			if (w.at + 1 < w.points && WayFree(foot, w.way[w.at + 1], 14.0f, boxes, budget))
				w.at++;
			else if (!w.asked && !WayFree(foot, w.way[w.at], 6.0f, boxes, budget))
				w.asked = true; // goes on until there is a better one
		}
		// point by point along the route, as long as it can't be seen from here
		CVector aim = to;
		if (w.routes && ((w.routeGoal - goal).MagnitudeSqr2D() > sq(12.0f) && now >= w.routeNext))
			w.routes = 0;
		if (w.routes) {
			while (w.routeAt < w.routes && (w.route[w.routeAt] - foot).MagnitudeSqr2D() < sq(2.5f))
				w.routeAt++;
			while (w.routeAt + 1 < w.routes && WayFree(foot, w.route[w.routeAt + 1], 16.0f, boxes, budget)
				&& (w.route[w.routeAt + 1] - foot).MagnitudeSqr2D() < sq(16.0f))
				w.routeAt++;
			if (w.routeAt >= w.routes || (dist < 18.0f && Abs(goal.z - ped->GetPosition().z) < 2.5f && WayFree(foot, to, 18.0f, boxes, budget))) {
				w.routes = 0;
				w.points = 0;
			} else {
				aim = w.route[w.routeAt];
				aim.z = foot.z;
			}
		}
		if (!w.points || w.routes == 0) {
			float stop = 0.0f, again = -1.0f, far = (aim - foot).Magnitude2D();
			// a floor above or below him: only the path network knows the stairs
			float rise = Abs(goal.z - ped->GetPosition().z);
			bool storey = !w.routes && rise > 2.5f && rise > dist * 0.6f;
			if (storey && !w.points)
				w.round = true;
			if (!storey && WayFree(foot, aim, look, boxes, budget, &stop, &again)) {
				if (far < look || !w.points) {
					w.points = 0;
					w.asked = w.givesUp = w.hop = w.round = false;
				}
			} else if (!w.points && !w.asked) {
				w.asked = true;
				w.plan = aim;
				w.final = goal;
				if ((far > 24.0f || w.round) && !w.routes) {
					// behind the thing, or round the block
					if (!w.round && again > 0.0f && again - stop < 7.0f)
						w.plan = foot + (aim - foot) * (again / far);
					else if (now >= w.routeNext && now < walkRouteNext) {
						w.asked = false; // one at a time
						w.check = now + 40;
					} else if (now >= w.routeNext && AskRoute(ped, w, goal, now)) {
						w.asked = w.round = false;
						w.check = now;
					} else if (far > 14.0f)
						w.plan = foot + (aim - foot) * (14.0f / far);
				}
				// low enough to jump over it?
				w.hop = false;
				if (urgent && again > 0.0f && again - stop < 2.5f) {
					CVector over = foot + (aim - foot) * (again / far), low(0.0f, 0.0f, 1.3f), high(0.0f, 0.0f, 1.8f);
					w.hop = CWorld::GetIsLineOfSightClear(foot + low, over + low, true, true, false, true, false, false, false)
						&& CWorld::GetIsLineOfSightClear(foot + high, over + high, true, true, false, true, false, false, false);
				}
			}
		}
		walkLooks -= before - budget;
	}

	next = to;
	bool found = false;
	if (w.points) {
		if (ped->m_nWaitState == WAITSTATE_STUCK)
			ped->ClearWaitState(); // he knows how to get on now
		CVector from = w.at ? w.way[w.at - 1] : w.stood;
		CVector d = w.way[w.at] - foot;
		float off = d.MagnitudeSqr2D();
		bool there = off < sq(urgent ? 0.8f : 0.55f) || (w.at && DotProduct2D(d, w.way[w.at] - from) <= 0.0f);
		// not round the end of a wall yet, only close to it
		if (there && off > sq(0.3f) && w.at + 1 < w.points && !SameSide(foot, w.way[w.at + 1]))
			there = false;
		if (there) {
			if (++w.at >= w.points) {
				w.points = 0;
				w.check = now;
			}
		}
		if (w.points) {
			next = w.way[w.at];
			found = true;
		}
	} else if (w.routes && w.routeAt < w.routes) {
		next = w.route[w.routeAt];
		found = true;
	}
	next.z = goal.z;
	WatchRoad(ped, w, foot, next, now);
	return found;
}

bool
OnDetour(CPed *ped)
{
	if (ped->m_nPedState != PED_SEEK_POS && ped->m_nPedState != PED_SEEK_ENTITY && ped->m_nPedState != PED_SEEK_CAR)
		return false;
	if (!Walks(ped) || !ped->IsPedInControl())
		return false;
	Walker &w = WalkerOf(ped);
	return w.points > 0 || w.routes > 0;
}

// on the way there, somebody stands on the very spot
bool
NearEnough(CPed *ped, const CVector &goal, float dist)
{
	if (dist > 1.7f || ped->m_nPedState != PED_WANDER_PATH || !Walks(ped))
		return false;
	Walker &w = WalkerOf(ped);
	CVector foot = ped->GetPosition();
	int budget = 1;
	WalkCell &cell = CellAt(CellIndex(goal.x), CellIndex(goal.y), foot.z - WALK_FEET, budget);
	if (cell.flags & CELL_WALL)
		return true;
	for (int i = 0; i < ped->m_numNearPeds; i++)
		if (ped->m_nearPeds[i] && (ped->m_nearPeds[i]->GetPosition() - goal).MagnitudeSqr2D() < sq(0.8f))
			return true;
	return CTimer::GetTimeInMilliseconds() < Max(w.bumpUntil[0], Max(w.bumpUntil[1], w.bumpUntil[2]));
}

// the game picked a speed for him
// The crew sprints for anything that is not next to them, and they do not get tired like you.
bool
CrewSprints(CPed *ped, float dist)
{
	return Enabled && Crew && IsCrew(ped) && !Fighting(ped) && dist > (ped->m_nMoveState == PEDMOVE_SPRINT ? 5.0f : 9.0f);
}

int
WalkPace(CPed *ped, int pace)
{
	if (pace == PEDMOVE_RUN && CrewSprints(ped, (ped->m_vecSeekPos - ped->GetPosition()).Magnitude2D()))
		pace = PEDMOVE_SPRINT;
	if (!Walks(ped))
		return pace;
	Walker &w = WalkerOf(ped);
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (now < w.hold)
		return PEDMOVE_STILL;
	if (now < w.hurry && pace == PEDMOVE_WALK)
		return PEDMOVE_RUN;
	return pace;
}

// The heading he turns to: the one he wants, or a little to the side past somebody.
static float DrunkSway(CPed *ped); // SmartNight.inl

float
WalkHeading(CPed *ped)
{
	float want = ped->m_fRotationDest;
	if (!Walks(ped) || ped->m_nMoveState < PEDMOVE_WALK || ped->m_nMoveState == PEDMOVE_THROWN || ped->m_nWaitState != WAITSTATE_FALSE)
		return want;
	switch (ped->m_nPedState) {
	case PED_WANDER_PATH:
	case PED_SEEK_POS:
	case PED_SEEK_ENTITY:
	case PED_SEEK_CAR:
	case PED_FLEE_POS:
	case PED_FLEE_ENTITY:
	case PED_FOLLOW_PATH:
		break;
	default:
		return want;
	}
	want += DrunkSway(ped);
	Walker &w = WalkerOf(ped);
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (now < w.turnNext)
		return want + w.turn;
	w.turnNext = now + 110 + (CGeneral::GetRandomNumber() & 31);
	CVector foot = ped->GetPosition();
	float left = (ped->m_vecSeekPos - foot).Magnitude2D();
	foot.z -= WALK_FEET;
	bool flees = Fleeing(ped), urgent = Urgent(ped);
	if (!flees && left < 0.9f) {
		w.turn = 0.0f;
		return want;
	}

	// how fast is he really? Only once he walks steadily
	float pace = ped->m_moved.Magnitude() * 50.0f;
	if (Abs(pace - w.pace) < 0.1f && pace > 0.4f) {
		if (ped->m_nMoveState == PEDMOVE_WALK && pace < 2.6f)
			w.walk += (pace - w.walk) * 0.3f;
		else if (ped->m_nMoveState == PEDMOVE_RUN && pace > 3.0f && pace < 9.0f)
			w.run += (pace - w.run) * 0.3f;
	}
	w.pace = pace;
	const float speed = ped->m_nMoveState == PEDMOVE_WALK ? w.walk : ped->m_nMoveState == PEDMOVE_RUN ? w.run : w.run * 1.5f;
	const float ahead = urgent ? 0.9f : 1.9f;
	CPed *others[10];
	int count = 0;
	bool standing = false;
	for (int i = 0; i < ped->m_numNearPeds && count < (int)ARRAY_SIZE(others); i++) {
		CPed *other = ped->m_nearPeds[i];
		if (!other || other->InVehicle() || other->DyingOrDead() || other == ped->m_pSeekTarget || other == ped->m_pedInObjective
			|| Abs(other->GetPosition().z - ped->GetPosition().z) > 1.5f
			|| (other->GetPosition() - ped->GetPosition()).MagnitudeSqr2D() > sq(2.0f + (speed + 1.5f) * ahead))
			continue;
		others[count++] = other;
	}
	WalkBoxes boxes;
	FindBoxes(ped, w, ped->GetPosition(), 2.5f, boxes);

	static const float turns[] = { 0.0f, -14.0f, 14.0f, -28.0f, 28.0f, -44.0f, 44.0f, -62.0f, 62.0f, -80.0f, 80.0f };
	float best = 0.0f, bestCost = 1000.0f;
	int budget = Min(walkLooks, 8), before = budget;
	bool here = (CellAt(CellIndex(foot.x), CellIndex(foot.y), foot.z, budget).flags & CELL_ROAD) != 0;
	for (int k = 0; k < (int)ARRAY_SIZE(turns); k++) {
		float turn = DEGTORAD(turns[k]), heading = want + turn;
		CVector2D dir(-Sin(heading), Cos(heading));
		// people meet on the right
		float cost = Abs(turns[k]) / 70.0f + (turns[k] > 0.0f ? 0.08f : 0.0f);
		if (Abs(turn - w.turn) < 0.01f)
			cost -= 0.15f;
		if (cost >= bestCost)
			continue;
		for (int i = 0; i < count; i++) {
			CVector2D gap(others[i]->GetPosition().x - foot.x, others[i]->GetPosition().y - foot.y);
			CVector2D v = CVector2D(others[i]->GetMoveSpeed()) * 50.0f - dir * speed;
			float vv = v.MagnitudeSqr(), t = vv < 0.01f ? 0.0f : -(gap.x * v.x + gap.y * v.y) / vv;
			if (t <= 0.0f)
				continue; // it only gets wider
			t = Min(t, ahead);
			float miss = (gap + v * t).Magnitude();
			if (miss < 0.8f)
				cost += (0.8f - miss) * 3.0f + (1.0f - t / ahead) * 1.5f;
		}
		for (int s = 0; s < 2; s++) {
			float d = s ? (urgent ? 2.2f : 1.4f) : 0.7f;
			if (!flees && d > left)
				break;
			float x = foot.x + dir.x * d, y = foot.y + dir.y * d;
			WalkCell &cell = CellAt(CellIndex(x), CellIndex(y), foot.z, budget);
			bool bad = !(cell.flags & CELL_LATER) && ((cell.flags & (CELL_WALL | CELL_HOLE)) || Abs(cell.z - foot.z) > 0.9f);
			if (bad || InBox(boxes, x, y))
				cost += s ? 1.3f : 3.0f;
			else if (k && !urgent && !here && (cell.flags & CELL_ROAD))
				cost += 1.0f; // doesn't step off the pavement for it
		}
		if (cost < bestCost) {
			bestCost = cost;
			best = turn;
		}
	}
	walkLooks -= before - budget;
	w.turn = best;
	if (bestCost > 2.6f) {
		// no way through there
		for (int i = 0; i < count; i++)
			if (others[i]->GetMoveSpeed().MagnitudeSqr2D() < sq(0.012f))
				standing = true;
		if (!standing && count && !urgent) {
			if (now - w.letAt > 1500)
				w.letSince = now;
			w.letAt = now;
			if (now - w.letSince < 700)
				w.hold = now + 250; // lets them pass, but not for ever
		}
		if (!flees)
			w.check = Min(w.check, now);
	}
	return want + w.turn;
}

// He can't get on. Whatever is in front of him, he goes round it, or somewhere else.
bool
Unstick(CPed *ped)
{
	if (!Walks(ped) || Fleeing(ped))
		return false;
	Walker &w = WalkerOf(ped);
	uint32 now = CTimer::GetTimeInMilliseconds();
	w.unstuck = now - w.unstuckAt < 9000 ? w.unstuck + 1 : 1;
	w.unstuckAt = now;
	if (w.unstuck > 3) {
		w.points = w.routes = 0;
		if (!Urgent(ped)) {
			w.givesUp = true; // gets a new way in a moment, see UpdateWalking
			w.noWay = now + 500;
			return true;
		}
		w.unstuck = 0;
	}
	CVector2D dir(-Sin(ped->m_fRotationCur), Cos(ped->m_fRotationCur));
	RememberBump(w, CVector2D(ped->GetPosition()) + dir * 0.75f, now + 5000);
	w.points = 0;
	w.check = w.noWay = w.turnNext = 0;
	return true;
}

// He walked into something in spite of all that. True: he deals with it himself.
bool
Bumped(CPed *ped, CEntity *what)
{
	if (!Walks(ped))
		return false;
	Walker &w = WalkerOf(ped);
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (Fleeing(ped))
		return false;
	if (what->IsVehicle() && ped->m_nPedState == PED_SEEK_CAR && what == ped->m_carInObjective && IsHeli((CVehicle*)what)) {
		w.check = Min(w.check, now); // on along its side, not all the way round it
		return true;
	}
	if (ped->m_vecDamageNormal.z > 0.7f && !what->IsPed())
		return true; // a slope or a step
	if (now < w.noWay && !w.hop)
		return false;
	if (w.hop && !what->IsPed() && !what->IsVehicle() && DotProduct2D(ped->m_vecDamageNormal, ped->GetForward()) < -0.8f
		&& ped->CanPedJumpThis(what, &ped->m_vecDamageNormal)) {
		ped->SetJump();
		return true;
	}
	if (now - w.bumpAt < 400)
		return true;
	w.bumps = now - w.bumpAt < 3000 ? w.bumps + 1 : 1;
	w.bumpAt = now;
	w.turnNext = 0;
	if (what->IsPed()) {
		if (w.bumps > 2)
			w.check = Min(w.check, now);
		return true;
	}
	if (w.bumps > 6) {
		w.bumps = 0;
		w.points = 0;
		w.noWay = now + 500;
		return false; // the game's own way, for a moment
	}
	if (w.points && now - w.stoodAt < 400) {
		w.check = Min(w.check, now);
		return true; // brushes past it on the way round, that's all
	}
	if (w.bumps >= 2) {
		CVector2D side(ped->m_vecDamageNormal);
		if (side.MagnitudeSqr() > 0.01f) {
			RememberBump(w, CVector2D(ped->GetPosition()) - side / side.Magnitude() * 0.7f, now + 5000);
		}
		w.points = 0;
	}
	w.check = Min(w.check, now);
	return true;
}

// The one who was run over lies under a car or behind something: as near as the medic can get will do.
float
MedicReach(CPed *medic)
{
	if (!Walks(medic))
		return 1.0f;
	Walker &w = WalkerOf(medic);
	if (w.partial && !w.points && (w.goal - medic->m_vecSeekPos).MagnitudeSqr2D() < sq(1.0f))
		return 2.6f;
	return 1.0f;
}

// debug menu
void
ToggleWalking(void)
{
	SmartWalking = !SmartWalking;
	TowSays(SmartWalking ? "Smart walking on." : "Smart walking off, everybody walks like in the original.", true);
}

static void
ResetWalking(void)
{
	memset(walkers, 0, sizeof(walkers));
	memset(walkCells, 0, sizeof(walkCells));
	walkPlan.ped = -1;
	walkRouteNext = 0;
}

// ------------------------------------------------------------- out of your way
// The crew stands within 2 m of you, eight of them are a closed ring. Whoever is in the way when you walk
// steps to the side, and if he can't, you get past him anyway.

#define STEP_MS 900
#define STEP_FAR 1.25f

static bool
YourWay(CPlayerPed *player, CVector2D &dir)
{
	if (player->InVehicle() || player->bIsSwimming || !player->IsPedInControl())
		return false;
	// what you press, not how he moves: he stands still when he is blocked
	CPad *pad = CPad::GetPad(0);
	float side = pad->GetPedWalkLeftRight(), ahead = pad->GetPedWalkUpDown();
	if (Abs(side) + Abs(ahead) < 30.0f)
		return false;
	float heading = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -side, ahead) - TheCamera.Orientation;
	dir = CVector2D(-Sin(heading), Cos(heading));
	return true;
}

static bool
StepAway(int i, CPed *ped, CPlayerPed *player, const CVector2D &dir, bool fast, uint32 now)
{
	static const float turns[] = { 80.0f, 55.0f, 105.0f, 30.0f, -80.0f, -55.0f, -105.0f, -30.0f, 0.0f };
	CVector foot = ped->GetPosition(), me = player->GetPosition();
	foot.z -= WALK_FEET;
	CVector2D right(dir.y, -dir.x), off(foot.x - me.x, foot.y - me.y);
	float side = off.x * right.x + off.y * right.y >= 0.0f ? 1.0f : -1.0f; // on the side where he stands already
	WalkBoxes boxes;
	FindBoxes(ped, WalkerOf(ped), ped->GetPosition(), 3.0f, boxes);
	CVector best(0.0f, 0.0f, 0.0f);
	float bestCost = 2.0f;
	for (int k = 0; k < (int)ARRAY_SIZE(turns); k++) {
		float turn = DEGTORAD(turns[k]) * side, ahead = Cos(turn), out = Sin(turn);
		CVector2D way(dir.x * ahead + right.x * out, dir.y * ahead + right.y * out);
		CVector spot(foot.x + way.x * STEP_FAR, foot.y + way.y * STEP_FAR, foot.z);
		int budget = 1;
		WalkCell &cell = CellAt(CellIndex(spot.x), CellIndex(spot.y), foot.z, budget);
		if ((cell.flags & (CELL_WALL | CELL_HOLE | CELL_LATER)) || Abs(cell.z - foot.z) > 0.5f || !SameSide(foot, spot))
			continue;
		CVector2D there(spot.x - me.x, spot.y - me.y);
		float clear = Abs(there.x * right.x + there.y * right.y);
		float cost = Max(0.95f - clear, 0.0f) * 2.0f + k * 0.03f;
		for (int b = boxes.bumps; b < boxes.count; b++) {
			const WalkBox &box = boxes.box[b];
			float dx = spot.x - box.at.x, dy = spot.y - box.at.y;
			if (Abs(dx * box.ahead.x + dy * box.ahead.y) < box.length && Abs(dx * box.ahead.y - dy * box.ahead.x) < box.width)
				cost += box.length > 0.6f ? 3.0f : 0.7f; // a car, or a mate who has to move as well
		}
		if (cost < bestCost) {
			bestCost = cost;
			best = spot;
		}
	}
	if (bestCost >= 2.0f)
		return false;
	best.z = ped->GetPosition().z;
	DropOrder(ped);
	ped->SetObjectiveTimer(STEP_MS); // the follow code would call him back at once
	ped->SetSeek(best, 0.35f);
	// the game's own way to go round something: straight there, and no quarrel about the bump
	ped->m_actionX = best.x;
	ped->m_actionY = best.y;
	ped->m_nPedStateTimer = now + STEP_MS;
	ped->SetMoveState(fast ? PEDMOVE_RUN : PEDMOVE_WALK);
	WalkerOf(ped).points = 0;
	WalkerOf(ped).hurry = fast ? now + STEP_MS : 0;
	crewStep[i] = now + STEP_MS;
	return true;
}

static void
CrewMakesWay(uint32 now)
{
	static CVector youWere;
	static uint32 youWereAt;
	CPlayerPed *player = FindPlayerPed();
	CVector2D dir;
	if (!Crew || !CrewStepsAside || !YourWay(player, dir)) {
		memset(crewTouch, 0, sizeof(crewTouch));
		youWereAt = now;
		return;
	}
	// a crowd shuffles about and pushes you back and forth
	static CVector2D youWent;
	CVector2D gone(player->GetPosition().x - youWere.x, player->GetPosition().y - youWere.y);
	if (gone.x * dir.x + gone.y * dir.y > 0.6f || dir.x * youWent.x + dir.y * youWent.y < 0.5f || gone.Magnitude() > 3.0f) {
		youWent = dir;
		youWere = player->GetPosition();
		youWereAt = now;
	}
	bool stuck = now > youWereAt && now - youWereAt > 900;
	float speed = player->GetMoveSpeed().Magnitude2D() * 50.0f;
	bool fast = player->m_nMoveState == PEDMOVE_RUN || player->m_nMoveState == PEDMOVE_SPRINT;
	for (int i = 0; i < CREW_SIZE; i++) {
		CPed *ped = CrewPed(i);
		if (!ped || ped->InVehicle() || ped->DyingOrDead() || ped->bIsSwimming || ped->m_attachedTo
			|| Abs(ped->GetPosition().z - player->GetPosition().z) > 1.2f) {
			crewTouch[i] = 0;
			continue;
		}
		CVector2D off(ped->GetPosition().x - player->GetPosition().x, ped->GetPosition().y - player->GetPosition().y);
		float dist = off.Magnitude(), ahead = off.x * dir.x + off.y * dir.y, side = Abs(off.x * dir.y - off.y * dir.x);
		if ((crewThin[i] > now || stuck) && dist < 0.8f)
			crewThin[i] = now + 200; // until you are out of him again
		if (ahead <= 0.0f || side > 0.75f || dist > 1.2f + 0.2f * Min(speed, 8.0f)) {
			crewTouch[i] = 0;
			continue;
		}
		if (dist > 0.95f)
			crewTouch[i] = 0;
		else if (!crewTouch[i])
			crewTouch[i] = now;
		else if (now - crewTouch[i] > 450)
			crewThin[i] = now + 200;
		if ((crewStep[i] > now && crewStep[i] - now < 2000) || !ped->IsPedInControl() || Fighting(ped)
			|| ped->m_nPedState == PED_ATTACK || ped->m_nPedState == PED_AIM_GUN || (ped->m_nPedState == PED_SEEK_CAR && dist > 0.95f))
			continue;
		if (StepAway(i, ped, player, dir, fast || (crewTouch[i] && now - crewTouch[i] > 200), now))
			CrewNote(i, "steps out of your way");
	}
}

// every frame
static void
UpdateWalking(void)
{
	walkLooks = WALK_LOOKS;
	if (!SmartWalking)
		return;
	UpdatePlan();
	// strollers who can't get to the next point of their path take another one
	CPedPool *pool = CPools::GetPedPool();
	for (int i = CTimer::GetFrameCounter() & 15; i < pool->GetSize(); i += 16) {
		CPed *ped = pool->GetSlot(i);
		if (!ped || !Walks(ped))
			continue;
		Walker &w = WalkerOf(ped);
		uint32 now = CTimer::GetTimeInMilliseconds();
		if (ped->m_nPedState == PED_IDLE && w.strolled && ped->m_objective == OBJECTIVE_NONE && ped->m_nWaitState == WAITSTATE_FALSE
			&& Ours(ped) && !ped->m_attractor && !InQueue(ped) && !InBeach(ped) && !InRoadside(ped) && !InAccident(ped)) {
			// the game leaves him there for good when he sees no path from where he stands
			if (!w.idle)
				w.idle = now;
			else if (now - w.idle > 600) {
				w.idle = 0;
				ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
			}
			continue;
		}
		w.idle = 0;
		if (ped->m_nPedState != PED_WANDER_PATH) {
			if (ped->m_nPedState != PED_CHAT && ped->m_nPedState != PED_LOOK_ENTITY && ped->m_nPedState != PED_IDLE)
				w.strolled = 0;
			continue;
		}
		w.strolled = now;
		if (w.givesUp && ped->IsPedInControl() && ped->m_nWaitState == WAITSTATE_FALSE) {
			w.givesUp = w.asked = false;
			w.points = w.routes = 0;
			w.noWay = 0;
			ped->SetWanderPath((ped->m_nPathDir + 3 + CGeneral::GetRandomNumber() % 3) & 7);
		}
	}
}
