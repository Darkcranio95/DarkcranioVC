// Driving round things. The game's own drivers only swerve "a bit left or a bit
// right" of a car they are closing in on, don't see walls, and forget the car in
// front of them as soon as they stand still. A driver handled here tries a set of
// curves ahead ten times a second and takes the best free one. If there is none he
// backs up to where there is one, or takes another road.
// Used by tow trucks, police, ambulances, fire trucks and everybody who weaves through
// traffic. Ordinary drivers use it to get round something, see PassBlockage in SmartRoad.inl.
// Included from SmartTow.inl, inside namespace SmartAI.

#define PILOT_LOCK 0.5f       // how far the wheels turn, the game's own limit
#define PILOT_PATH 32         // m looked ahead, at most
#define PILOT_BLOCKS 48
#define PILOT_CURVES 24
struct Pilot;
static Pilot *PilotOf(CVehicle *car);
static void BeginPass(CVehicle *car, Pilot &pilot, CVehicle *other, uint32 now);
static bool ChaseDetour(CVehicle *car, float &left);
static bool WayBack(CVehicle *car, CVector &spot);
static bool InEvent(CVehicle *car);

#define PILOT_PLANS 4         // cars that may plan in the same frame

// the car that is planning
static float axles = 3.2f;    // m between them
static float grip = 6.0f;     // m/s2 it dares to take sideways
static float brakes = 7.0f;   // twice the m/s2 it counts on for stopping

struct Pilot {
	int32 car;
	uint32 next;                  // plans again then
	uint32 steered;               // the wheel was his this frame
	float steer, limit, shift;    // the plan: wheels, top speed in m/s, sideways offset
	bool backing, reverses;
	CVector backFrom;
	float backLength, backSteer;
	uint32 backUntil;
	bool inLine;                  // several back up one behind the other: wait for the next one
	int backs;                    // tries since he last got anywhere
	uint32 blocked;               // since when, 0 = free
	uint32 rolled;                // when he last moved, or didn't want to
	CVector was;                  // where he last got somewhere
	int detours;
	CVector dead[2];              // ends he had to back out of, not worth another go
	int numDead;
	uint32 passUntil, passNext;   // an ordinary driver going round something
	int32 passing;                // that car
	uint8 why;                    // WHY_*, for the car check
	uint32 missedSince;           // the point he steers for is behind him
	CVector stoodAt;              // hasn't got away from here
	uint32 stoodSince;
	CVector stillAt;              // the same for a few centimetres
	uint32 stillSince;
	uint8 stands;                 // STAND_*, the reason
	uint32 stuckSince, stuckLast; // standing without a good reason since then
	int32 heldBy;                 // the car he stopped for last
	uint32 heldAt;
	uint32 holdSince, holdLast, holdFree; // waits in front of a junction
	int holdJunction, enterJunction;
	int32 holdFor;                // this one is in the way there
	uint32 enterUntil;            // his turn, may not be in yet
	int32 ignores;                // goes first, doesn't stop for this one
	uint32 ignoresUntil;
	int8 oldSpeed;
	bool home;                    // off the road, goes back the way he came
	uint32 forward;               // no use reversing that way until then
	CVector triedAt;              // worked himself free here so many times
	int tries;
};
static Pilot pilots[NUMVEHICLES]; // by vehicle pool slot

// seen from above; angles count from the x axis, left is positive
struct Pose { float x, y, h; };
struct Body { float length, width, middle; };
struct Block { float x, y, fx, fy, length, width, vx, vy, reach; bool walks; };
static Block blocks[PILOT_BLOCKS];
static int numBlocks;

struct Arc {
	bool fixed;                   // hold the wheels, or else follow the line at an offset
	float steer, shift, look;
	float first, sharpest, free, cost;
	int hit;                      // index in blocks, -1 nothing, -2 wall
	bool checked;
};
static Pose way[PILOT_PATH + 1];

static void
AddBlock(const CVector &pos, const CVector &fwd, float length, float width, const CVector &speed, bool walks)
{
	if (numBlocks == PILOT_BLOCKS)
		return;
	Block &b = blocks[numBlocks++];
	float l = Max(0.01f, fwd.Magnitude2D());
	b.x = pos.x;
	b.y = pos.y;
	b.fx = fwd.x / l;
	b.fy = fwd.y / l;
	b.length = length;
	b.width = width;
	b.vx = speed.x * 50.0f;
	b.vy = speed.y * 50.0f;
	b.reach = Sqrt(sq(length) + sq(width));
	b.walks = walks;
}

// Telegraph poles and the like belong to the map. The few lines CheckMap draws along the car
// go past something that thin. True if this is one, foot: where it stands at the height z.
static bool
MapPost(CEntity *entity, float z, CVector &foot, float &half)
{
	CColModel *col = entity->GetColModel();
	if (!entity->bUsesCollision || !col || col->boundingSphere.radius > 30.0f || col->numTriangles > 200)
		return false;
	float low = z - 0.4f - entity->GetPosition().z, high = low + 0.9f;
	float x0 = 1000.0f, y0 = 1000.0f, x1 = -1000.0f, y1 = -1000.0f;
	#define REACHES(ax, ay, bx, by) { x0 = Min(x0, ax); y0 = Min(y0, ay); x1 = Max(x1, bx); y1 = Max(y1, by); }
	for (int i = 0; i < col->numBoxes; i++) {
		CColBox &box = col->boxes[i];
		if (box.max.z > low && box.min.z < high)
			REACHES(box.min.x, box.min.y, box.max.x, box.max.y)
	}
	for (int i = 0; i < col->numSpheres; i++) {
		CColSphere &ball = col->spheres[i];
		if (ball.center.z + ball.radius > low && ball.center.z - ball.radius < high)
			REACHES(ball.center.x - ball.radius, ball.center.y - ball.radius, ball.center.x + ball.radius, ball.center.y + ball.radius)
	}
	for (int i = 0; i < col->numTriangles; i++) {
		CVector v[3] = { col->vertices[col->triangles[i].a].Get(), col->vertices[col->triangles[i].b].Get(), col->vertices[col->triangles[i].c].Get() };
		for (int k = 0; k < 3; k++) {
			const CVector &a = v[k], &b = v[(k + 1) % 3];
			if (a.z >= low && a.z <= high)
				REACHES(a.x, a.y, a.x, a.y)
			for (int j = 0; j < 2; j++) {
				float at = j ? high : low;
				if ((a.z - at) * (b.z - at) < 0.0f) {
					CVector p = a + (b - a) * ((at - a.z) / (b.z - a.z));
					REACHES(p.x, p.y, p.x, p.y)
				}
			}
		}
	}
	#undef REACHES
	float size = Max(x1 - x0, y1 - y0);
	if (x1 < x0 || size > 1.4f)
		return false;
	foot = entity->GetMatrix() * CVector((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, low);
	half = Max(0.15f, size * 0.5f);
	return true;
}

// Is this a lamp post, a traffic light or a tree, and where does it stand? Hardly any of them has
// its foot where its position is, the light over the road is up to 7.5 m away from it.
static bool
ObjectPost(CObject *o, float z, CVector &foot, float &half)
{
	int mi = o->GetModelIndex();
	float right = 0.0f, ahead = 0.0f;
	if (mi == MI_TRAFFICLIGHTS) {
		right = 2.95f;
		ahead = 0.14f;
	} else if (mi == MI_TRAFFICLIGHTS_MIAMI) {
		right = 4.84f;
		ahead = 1.3f;
	} else if (mi == MI_TRAFFICLIGHTS_TWOVERTICAL) {
		right = 7.5f;
		ahead = 0.14f;
	} else if (mi == MI_SINGLESTREETLIGHTS1)
		right = 0.69f;
	else if (mi == MI_SINGLESTREETLIGHTS3) {
		right = 1.11f;
		ahead = 0.14f;
	} else if (!(mi == MI_SINGLESTREETLIGHTS2 || mi == MI_DOUBLESTREETLIGHTS || mi == MI_STREETLAMP1
		|| mi == MI_STREETLAMP2 || IsTreeModel(mi)))
		return false;
	// what it has at the height of a car, or else what is known of it
	if (!MapPost(o, z, foot, half)) {
		foot = o->GetPosition() + o->GetRight() * right + o->GetForward() * ahead;
		half = 0.3f;
	}
	return true;
}

// everything solid nearby that isn't part of the map, and what is too thin there
static void
FindBlocks(CVehicle *car, CVehicle *skip, bool chasing)
{
	numBlocks = 0;
	CVector me = car->GetPosition();
	CVehiclePool *cars = CPools::GetVehiclePool();
	for (int i = cars->GetSize() - 1; i >= 0; i--) {
		CVehicle *v = cars->GetSlot(i);
		if (!v || v == car || v == skip || Ghost(car, v) || chasing && v == FindPlayerVehicle() || Abs(v->GetPosition().z - me.z) > 3.5f
			|| (v->GetPosition() - me).MagnitudeSqr2D() > sq(45.0f))
			continue;
		CBox &box = v->GetColModel()->boundingBox;
		AddBlock(v->GetPosition() + v->GetForward() * ((box.max.y + box.min.y) * 0.5f), v->GetForward(),
			(box.max.y - box.min.y) * 0.5f, (box.max.x - box.min.x) * 0.5f, v->GetMoveSpeed(), false);
	}
	CEntity *around[40];
	int16 many = 0;
	CWorld::FindObjectsInRange(me, 20.0f, true, &many, ARRAY_SIZE(around), around, true, false, false, false, false);
	for (int i = 0; i < many; i++) {
		CVector foot;
		float half;
		if (MapPost(around[i], me.z, foot, half) && (foot - me).MagnitudeSqr2D() < sq(20.0f))
			AddBlock(foot, CVector(0.0f, 1.0f, 0.0f), half, half, CVector(0.0f, 0.0f, 0.0f), false);
	}
	CPedPool *peds = CPools::GetPedPool();
	for (int i = peds->GetSize() - 1; i >= 0; i--) {
		CPed *p = peds->GetSlot(i);
		if (!p || p->bInVehicle || chasing && p == FindPlayerPed() || Abs(p->GetPosition().z - me.z) > 2.5f
			|| (p->GetPosition() - me).MagnitudeSqr2D() > sq(25.0f))
			continue;
		AddBlock(p->GetPosition(), CVector(0.0f, 1.0f, 0.0f), 0.35f, 0.35f, p->GetMoveSpeed(), true);
	}
	CObjectPool *objects = CPools::GetObjectPool();
	for (int i = objects->GetSize() - 1; i >= 0; i--) {
		CObject *o = objects->GetSlot(i);
		if (!o || !o->bUsesCollision || (o->GetPosition() - me).MagnitudeSqr2D() > sq(30.0f))
			continue;
		// posts: only the foot counts, not the arm over the road
		int mi = o->GetModelIndex();
		CVector foot = o->GetPosition();
		float half = 0.3f;
		bool post = ObjectPost(o, me.z, foot, half);
		if (post && !IsTreeModel(mi) && o->GetUp().z < 0.7f)
			continue; // knocked over: drive over it
		if (!post && (o->m_fMass < 100.0f || Abs(foot.z - me.z) > 3.0f))
			continue; // bins, cones and boxes just get pushed over
		CBox &box = o->GetColModel()->boundingBox;
		if (!post && box.max.z - box.min.z > 3.5f) {
			MapPost(o, me.z, foot, half); // some other thing with an arm perhaps
			post = true;
		}
		if (post)
			AddBlock(foot, CVector(0.0f, 1.0f, 0.0f), half, half, CVector(0.0f, 0.0f, 0.0f), false);
		else
			AddBlock(foot, o->GetForward(), Max(box.max.y, -box.min.y), Max(box.max.x, -box.min.x), o->GetMoveSpeed(), false);
	}
}

// Do the two boxes touch, with some room between them and the block moved on by "after" seconds?
static bool
Touches(const Pose &p, float length, float width, float middle, const Block &b, float after, float room)
{
	float c = Cos(p.h), s = Sin(p.h);
	float dx = b.x + b.vx * after - (p.x + c * middle), dy = b.y + b.vy * after - (p.y + s * middle);
	length += room;
	width += room;
	if (sq(dx) + sq(dy) > sq(length + width + b.reach))
		return false;
	float cc = Abs(c * b.fx + s * b.fy), ss = Abs(c * b.fy - s * b.fx);
	return Abs(dx * c + dy * s) < length + b.length * cc + b.width * ss
		&& Abs(dy * c - dx * s) < width + b.length * ss + b.width * cc
		&& Abs(dx * b.fx + dy * b.fy) < b.length + length * cc + width * ss
		&& Abs(dy * b.fx - dx * b.fy) < b.width + length * ss + width * cc;
}

// How far the block sticks into the box round the car, below 0 not at all.
static float
Inside(const Pose &p, const Body &body, const Block &b)
{
	float c = Cos(p.h), s = Sin(p.h), cc = Abs(c * b.fx + s * b.fy), ss = Abs(c * b.fy - s * b.fx);
	float dx = b.x - (p.x + c * body.middle), dy = b.y - (p.y + s * body.middle);
	return Min(body.length + b.length * cc + b.width * ss - Abs(dx * c + dy * s), body.width + b.length * ss + b.width * cc - Abs(dy * c - dx * s));
}

// Those he touches already. The boxes are bigger than what is in them, so he may be a good bit
// into one: any way is free then on which it does not get worse.
static void
FindTouched(const Pose &from, const Body &body, float *into)
{
	for (int i = 0; i < numBlocks; i++)
		into[i] = blocks[i].walks ? -1.0f : Inside(from, body, blocks[i]);
}

// one metre on (or back), turning about the rear axle
static void
Roll(Pose &p, float steer, float step)
{
	float x = p.x - Cos(p.h) * axles * 0.5f, y = p.y - Sin(p.h) * axles * 0.5f;
	float turn = step * Tan(steer) / axles;
	x += Cos(p.h + turn * 0.5f) * step;
	y += Sin(p.h + turn * 0.5f) * step;
	p.h += turn;
	p.x = x + Cos(p.h) * axles * 0.5f;
	p.y = y + Sin(p.h) * axles * 0.5f;
}

// Follows one curve till something is in the way. Fills in "way", "free" and the cost.
static void
TryCurve(const Pose &from, const Body &body, float goal, float speed, int length, Arc &c, const Pilot &pilot)
{
	float pace = Max(speed, 4.0f);
	float lock = Min(PILOT_LOCK, Atan2(axles * grip, sq(speed))); // no more than the tyres hold
	float gx = Cos(goal), gy = Sin(goal);
	Pose p = from;
	float into[PILOT_BLOCKS];
	FindTouched(from, body, into);
	way[0] = p;
	c.hit = -1;
	c.sharpest = 0.0f;
	c.checked = false;
	int s;
	for (s = 1; s <= length; s++) {
		float steer = c.steer;
		if (!c.fixed || s > (int)c.look) {
			// aim at the line towards the goal, moved sideways
			float along = (p.x - from.x) * gx + (p.y - from.y) * gy;
			float look = c.fixed ? 6.0f : c.look;
			float tx = from.x + gx * (along + look) - gy * c.shift - p.x;
			float ty = from.y + gy * (along + look) + gx * c.shift - p.y;
			float off = CGeneral::LimitRadianAngle(Atan2(ty, tx) - p.h);
			steer = Abs(off) > HALFPI ? (off > 0.0f ? lock : -lock)
				: Atan2(2.0f * axles * Sin(off), Max(1.0f, Sqrt(sq(tx) + sq(ty))));
		}
		steer = Clamp(steer, -lock, lock);
		if (s == 1)
			c.first = steer;
		if (s <= 8)
			c.sharpest = Max(c.sharpest, Abs(steer));
		Roll(p, steer, 1.0f);
		way[s] = p;
		// little room right at the start, he may be standing against something
		float room = Min(0.35f, s * 0.1f - 0.05f);
		for (int i = 0; i < numBlocks && c.hit == -1; i++)
			if (Touches(p, body.length, body.width, body.middle, blocks[i], Min(s / pace, 2.5f), room)
				&& (into[i] < 0.0f || Inside(p, body, blocks[i]) > into[i] + 0.03f))
				c.hit = i;
		if (c.hit != -1)
			break;
	}
	c.free = s - 1;
	const Pose &end = way[s - 1];
	float aside = Abs((end.y - from.y) * gx - (end.x - from.x) * gy);
	// has to turn round: what counts is which way he faces afterwards
	bool round = Abs(CGeneral::LimitRadianAngle(from.h - goal)) > 1.9f;
	c.cost = (length - c.free) * (round ? 1.5f : 4.0f) + aside * (round ? 0.2f : 0.8f)
		+ Abs(CGeneral::LimitRadianAngle(end.h - goal)) * (round ? 14.0f : 4.0f)
		+ Abs(c.first - pilot.steer) * 2.0f + Abs(c.shift - pilot.shift) * 0.25f
		+ (c.shift < 0.0f ? 0.5f : 0.0f); // rather pass on the left
}

static bool
SoftGround(uint8 s)
{
	return s == SURFACE_GRASS || s == SURFACE_GRAVEL || s == SURFACE_MUD_DRY
		|| s == SURFACE_SAND || s == SURFACE_SAND_BEACH;
}

// Would a wheel go on grass or sand with the car there?
static bool
OnSoftGround(const Pose &p, const Body &body, float end, float z)
{
	CColPoint point;
	CEntity *entity = nil;
	for (int side = -1; side <= 1; side += 2) {
		float along = body.middle + end * body.length, w = side * body.width;
		CVector at(p.x + Cos(p.h) * along - Sin(p.h) * w, p.y + Sin(p.h) * along + Cos(p.h) * w, z + 2.0f);
		if (CWorld::ProcessVerticalLine(at, z - 3.0f, point, entity, true, false, false, false, false, false, nil)
			&& SoftGround(point.surfaceB))
			return true;
	}
	return false;
}

// Walls, drops and pavements along "way". Shortens the free distance.
static void
CheckMap(CVehicle *car, const Body &body, Arc &c, float dir)
{
	c.checked = true;
	float height = 0.9f, z = car->GetPosition().z - height;
	int last = Min((int)c.free, 18);
	CColPoint point;
	CEntity *entity = nil;
	int step = dir > 0.0f ? 3 : 2;
	// Ordinary traffic treats grass and sand like a wall, police after somebody and the
	// events don't care. Who is on it already may drive off it.
	bool keepOff = car->AutoPilot.m_nCarMission == MISSION_CRUISE && car->VehicleCreatedBy == RANDOM_VEHICLE
		&& !car->m_bSirenOrAlarm && !IsTowTruck(car) && !InEvent(car)
		&& !OnSoftGround(way[0], body, 1.0f, z) && !OnSoftGround(way[0], body, -1.0f, z);
	for (int s = 0; s < last; s += step) {
		int e = Min(s + step, last);
		const Pose &a = way[s], &b = way[e];
		CVector ground(b.x, b.y, z + 2.0f);
		if (!CWorld::ProcessVerticalLine(ground, z - 3.0f, point, entity, true, false, false, false, false, false, nil)
			|| Abs(point.point.z - z) > 1.5f) {
			c.free = s;
			c.hit = -2;
			break;
		}
		float next = point.point.z;
		if (OffRoadSurface(point.surfaceB))
			c.cost += 1.5f;
		if (keepOff && OnSoftGround(b, body, dir, next)) {
			c.free = s;
			c.hit = -2;
			break;
		}
		// the front of the truck, middle and both sides
		float nose = dir * body.length + body.middle;
		for (int side = -1; side <= 1; side++) {
			// he may be touching something already, let him scrape along it to get away
			float w = side * (s ? body.width + 0.1f : body.width * 0.75f);
			CVector from(a.x + Cos(a.h) * nose * (s ? 1.0f : 0.3f) - Sin(a.h) * w, a.y + Sin(a.h) * nose * (s ? 1.0f : 0.3f) + Cos(a.h) * w, z + height);
			CVector to(b.x + Cos(b.h) * nose - Sin(b.h) * w, b.y + Sin(b.h) * nose + Cos(b.h) * w, next + height);
			if (CWorld::ProcessLineOfSight(from, to, point, entity, true, false, false, false, false, false)
				&& Abs(point.normal.z) < 0.6f) {
				c.free = s;
				c.hit = -2;
			}
		}
		// and across the other end, which swings out in a bend
		float tail = -dir * body.length + body.middle, w = body.width + 0.05f;
		CVector left(b.x + Cos(b.h) * tail - Sin(b.h) * w, b.y + Sin(b.h) * tail + Cos(b.h) * w, next + height);
		CVector right(b.x + Cos(b.h) * tail + Sin(b.h) * w, b.y + Sin(b.h) * tail - Cos(b.h) * w, next + height);
		if (s && CWorld::ProcessLineOfSight(left, right, point, entity, true, false, false, false, false, false)
			&& Abs(point.normal.z) < 0.6f) {
			c.free = s;
			c.hit = -2;
		}
		if (c.hit == -2)
			break;
		z = next;
	}
}

// Nothing in the way? Then no curve has to be picked, he steers gently for where he wants
// to go. Picking the best one ten times a second made him jerk the wheel left and right.
static bool
ClearAhead(CVehicle *car, const Pose &from, const Body &body, float goal, float speed, int length, const Pilot &pilot, Arc &c)
{
	if (Abs(CGeneral::LimitRadianAngle(from.h - goal)) > 0.8f)
		return false;
	c.fixed = false;
	c.steer = c.shift = 0.0f;
	c.look = Clamp(speed * 1.5f, 12.0f, 22.0f);
	// only what is near counts: something far off is no reason to jerk the wheel yet
	int reach = Min(length, (int)(speed * 1.5f) + 6);
	TryCurve(from, body, goal, speed, reach, c, pilot);
	if (c.hit != -1)
		return false;
	CheckMap(car, body, c, 1.0f);
	if (c.hit != -1)
		return false;
	c.free = length;
	return true;
}

static Arc
BestCurve(CVehicle *car, const Pose &from, const Body &body, float goal, float speed, int length, const Pilot &pilot, bool map)
{
	static const float shifts[] = { 0.0f, 1.8f, -1.8f, 3.5f, -3.5f, 5.2f, -5.2f, 7.0f, -7.0f };
	static const float locks[] = { 0.5f, -0.5f, 0.25f, -0.25f };
	Arc all[PILOT_CURVES];
	int num = 0;
	for (int k = 0; k < 2; k++)
		for (int i = 0; i < ARRAY_SIZE(shifts); i++) {
			Arc &c = all[num++];
			c.fixed = false;
			c.steer = 0.0f;
			c.shift = shifts[i] * (pilot.numDead ? 1.5f : 1.0f); // has to go round more
			c.look = (k ? 9.0f : 5.0f) + speed * 0.3f;
		}
	for (int i = 0; i < ARRAY_SIZE(locks); i++) {
		Arc &c = all[num++];
		c.fixed = true;
		c.steer = locks[i];
		c.shift = 0.0f;
		c.look = 5.0f;
	}
	for (int i = 0; i < num; i++)
		TryCurve(from, body, goal, speed, length, all[i], pilot);
	// the map is slow to ask, only for the ones that would win
	for (int tries = 0; ; tries++) {
		int best = 0;
		for (int i = 1; i < num; i++)
			if (all[i].cost < all[best].cost)
				best = i;
		if (!map || all[best].checked || tries == num)
			return all[best];
		Arc c = all[best];
		TryCurve(from, body, goal, speed, length, c, pilot); // for "way"
		float free = c.free;
		CheckMap(car, body, c, 1.0f);
		c.cost += (free - c.free) * 4.0f;
		all[best] = c;
	}
}

// how far he can go back like that, "way" is where he ends up
static int
BackRoom(const Pose &from, const Body &body, float steer, int length)
{
	Pose p = from;
	float into[PILOT_BLOCKS];
	FindTouched(from, body, into);
	way[0] = p;
	for (int s = 1; s <= length; s++) {
		Roll(p, steer, -1.0f);
		way[s] = p;
		for (int i = 0; i < numBlocks; i++)
			if (Touches(p, body.length, body.width, body.middle, blocks[i], Min(s / 2.0f, 2.5f), Min(0.35f, s * 0.1f - 0.15f))
				&& (into[i] < 0.0f || Inside(p, body, blocks[i]) > into[i] + 0.03f))
				return s - 1;
	}
	return length;
}

// Nothing free ahead: from which spot behind him would there be?
static bool
PlanBack(CVehicle *car, const Pose &from, const Body &body, bool loaded, float goal, float free, Pilot &pilot, uint32 now)
{
	static const float locks[] = { 0.0f, 0.5f, -0.5f, 0.25f, -0.25f };
	static uint32 frame;
	if (frame == CTimer::GetFrameCounter())
		return false; // a lot of work, one car at a time
	frame = CTimer::GetFrameCounter();
	bool round = Abs(CGeneral::LimitRadianAngle(from.h - goal)) > 1.9f;
	int length = round ? 9 : pilot.numDead ? 30 : 16;
	Body rear = body;
	if (loaded) {
		// the car on the hook comes along
		rear.length += 2.5f;
		rear.middle -= 2.5f;
	}
	struct Spot { Pose pose; float cost, free, steer; int back; bool checked; } all[40];
	int num = 0;
	int least = Min(2 + pilot.backs * 2, loaded ? 2 : 8); // further every time
	for (int i = 0; i < ARRAY_SIZE(locks); i++) {
		if (loaded && Abs(locks[i]) > 0.3f)
			continue; // or it folds up
		int room = BackRoom(from, rear, locks[i], loaded ? 4 : 14);
		if (room < 2)
			continue;
		Arc c;
		c.free = room;
		c.cost = 0.0f;
		c.hit = -1;
		CheckMap(car, rear, c, -1.0f);
		room = (int)c.free;
		Pose spots[15];
		memcpy(spots, way, sizeof(spots));
		for (int s = Min(least, room); s <= room; s += 2) {
			Arc ahead = BestCurve(car, spots[s], body, goal, 2.0f, length, pilot, false);
			Spot &spot = all[num++];
			spot.pose = spots[s];
			spot.cost = ahead.cost + s * 0.7f;
			spot.free = ahead.free;
			spot.steer = locks[i];
			spot.back = s;
			spot.checked = false;
		}
	}
	// walls again only for the likely ones
	Spot *best = nil;
	for (int tries = 0; tries < 6; tries++) {
		best = nil;
		for (int i = 0; i < num; i++)
			if (!best || all[i].cost < best->cost)
				best = &all[i];
		if (!best || best->checked)
			break;
		Arc ahead = BestCurve(car, best->pose, body, goal, 2.0f, length, pilot, true);
		best->cost = ahead.cost + best->back * 0.7f;
		best->free = ahead.free;
		best->checked = true;
	}
	// a three-point turn goes a few metres at a time
	if (!best || best->free < (round ? 4.0f : free + 3.0f))
		return false;
	pilot.backLength = best->back;
	pilot.backSteer = best->steer;
	pilot.backing = true;
	pilot.inLine = false;
	pilot.rolled = now;
	pilot.backFrom = car->GetPosition();
	pilot.backUntil = now + 1500 + best->back * 600;
	if (++pilot.backs >= 2) {
		// second time here: a dead end
		CVector ahead = car->GetForward();
		pilot.dead[pilot.numDead++ & 1] = pilot.backFrom + ahead * (body.length + body.middle + 1.8f);
	}
	return true;
}

// the next car behind this one, bumper to bumper no more than that far
static CVehicle*
CarBehind(CVehicle *car, float reach)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	CVector fwd = car->GetForward(), right = car->GetRight();
	CBox &own = car->GetColModel()->boundingBox;
	CVehicle *found = nil;
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *other = pool->GetSlot(i);
		if (!other || other == car)
			continue;
		CVector d = car->GetPosition() - other->GetPosition();
		float back = DotProduct2D(d, fwd);
		if (Abs(d.z) > 3.0f || back < 0.0f || back > 25.0f)
			continue;
		CBox &box = other->GetColModel()->boundingBox;
		float cc = Abs(DotProduct2D(other->GetForward(), fwd)), ss = Abs(DotProduct2D(other->GetForward(), right));
		float gap = back + own.min.y - box.max.y * cc - box.max.x * ss;
		if (gap < reach && Abs(DotProduct2D(d, right)) < own.max.x + box.max.x * cc + box.max.y * ss) {
			found = other;
			reach = gap;
		}
	}
	return found;
}

// He has to back out, but they have closed up behind him: everybody in the line
// backs up a few metres, the last one first.
static bool
MakeRoom(CVehicle *car, uint32 now)
{
	CVehicle *line[12];
	int num = 0;
	for (CVehicle *next = car; next; next = CarBehind(next, 6.0f)) {
		// only drivers who can: in traffic, facing the same way, not in the middle of something
		if (num == ARRAY_SIZE(line) || !next->pDriver || next->pDriver->IsPlayer() || next->pDriver->m_nPedState != PED_DRIVING
			|| next->VehicleCreatedBy != RANDOM_VEHICLE || !(next->IsCar() || next->IsBike())
			|| next->GetMoveSpeed().MagnitudeSqr() > sq(0.03f) || next->AutoPilot.m_nCruiseSpeed == 0
			|| (next != car && (next->AutoPilot.m_nCarMission != MISSION_CRUISE || PilotOf(next)->backing
				|| DotProduct2D(next->GetForward(), car->GetForward()) < 0.3f)))
			return false;
		line[num++] = next;
	}
	if (num < 2)
		return false;
	for (int i = 0; i < num; i++) {
		CVehicle *one = line[i];
		Pilot &pilot = *PilotOf(one);
		if (one->AutoPilot.m_nCarMission == MISSION_CRUISE && !pilot.passUntil
			&& one->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_AVOID_CARS)
			BeginPass(one, pilot, one, now);
		// the last one goes a bit further, or the first one gets nowhere
		pilot.backLength = 4.5f + i * 0.3f;
		pilot.backSteer = 0.0f;
		pilot.backFrom = one->GetPosition();
		pilot.backUntil = now + 5000 + num * 500;
		pilot.rolled = now;
		pilot.backing = pilot.inLine = true;
		pilot.next = now;
	}
	return true;
}

// the stretch ahead is shut: as if it was much longer, then look for a way again
static void
Detour(CVehicle *car)
{
	int a = car->AutoPilot.m_nCurrentRouteNode, b = car->AutoPilot.m_nNextRouteNode;
	int links[2] = { -1, -1 };
	uint8 was[2];
	for (int k = 0; k < 2; k++) {
		CPathNode &node = ThePaths.m_pathNodes[k ? b : a];
		for (int i = 0; i < node.numLinks; i++)
			if (ThePaths.ConnectedNode(node.firstLink + i) == (k ? a : b))
				links[k] = node.firstLink + i;
	}
	for (int k = 0; k < 2; k++)
		if (links[k] != -1) {
			was[k] = ThePaths.m_distances[links[k]];
			ThePaths.m_distances[links[k]] = 255; // the most it can hold
		}
	car->AutoPilot.m_nCarMission = CCarCtrl::JoinCarWithRoadSystemGotoCoors(car, car->AutoPilot.m_vecDestinationCoors, false) ?
		MISSION_GOTOCOORDS_STRAIGHT : MISSION_GOTOCOORDS;
	for (int k = 0; k < 2; k++)
		if (links[k] != -1)
			ThePaths.m_distances[links[k]] = was[k];
}

static Pilot*
PilotOf(CVehicle *car)
{
	int32 handle = CPools::GetVehiclePool()->GetIndex(car);
	Pilot *pilot = &pilots[(handle >> 8) % NUMVEHICLES];
	if (pilot->car != handle) {
		memset(pilot, 0, sizeof(*pilot));
		pilot->car = handle;
		pilot->was = car->GetPosition();
	}
	return pilot;
}

// going for you or for another car, and near enough to ram it
static bool
Ramming(CVehicle *car)
{
	int mission = car->AutoPilot.m_nCarMission;
	return mission == MISSION_RAMPLAYER_CLOSE || mission == MISSION_BLOCKPLAYER_CLOSE
		|| mission == MISSION_RAMCAR_CLOSE || mission == MISSION_BLOCKCAR_CLOSE;
}

// nil: the game drives this one itself
static Pilot*
FindPilot(CVehicle *car)
{
	if (car->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_AVOID_CARS || !Enabled || !(car->IsCar() || car->IsBike()) || !car->pDriver
		|| car->pDriver->IsPlayer() || car->GetModelIndex() == MI_RHINO) // that one goes through everything
		return nil;
	switch (car->AutoPilot.m_nCarMission) {
	case MISSION_CRUISE:
	case MISSION_GOTOCOORDS:
	case MISSION_GOTOCOORDS_STRAIGHT:
	case MISSION_RAMPLAYER_FARAWAY:
	case MISSION_RAMPLAYER_CLOSE:
	case MISSION_BLOCKPLAYER_FARAWAY:
	case MISSION_BLOCKPLAYER_CLOSE:
	case MISSION_RAMCAR_FARAWAY:
	case MISSION_RAMCAR_CLOSE:
	case MISSION_BLOCKCAR_FARAWAY:
	case MISSION_BLOCKCAR_CLOSE:
		break;
	default:
		return nil;
	}
	// cars of story missions keep driving the way the mission was made for
	if (!IsTowTruck(car) && (!SmartDriving || car->VehicleCreatedBy != RANDOM_VEHICLE))
		return nil;
	return PilotOf(car);
}

// size and nerve of the driver who is about to plan
static Body
PrepareCar(CVehicle *car)
{
	CBox &box = car->GetColModel()->boundingBox;
	Body body = { (box.max.y - box.min.y) * 0.5f, (box.max.x - box.min.x) * 0.5f, (box.max.y + box.min.y) * 0.5f };
	axles = Max(1.8f, body.length * 1.15f);
	bool hurry = car->m_bSirenOrAlarm || (car->bIsLawEnforcer && car->AutoPilot.m_nCarMission != MISSION_CRUISE);
	grip = hurry ? 9.0f : 6.0f;
	brakes = hurry ? 12.0f : 7.0f;
	return body;
}

// Called where the game would work out how to swerve. goal: the way he wants to go.
bool
PilotSteer(CVehicle *car, float goal, float &angle)
{
	Pilot *found = FindPilot(car);
	if (!found)
		return false;
	Pilot &pilot = *found;
	uint32 now = CTimer::GetTimeInMilliseconds();
	CVector pos = car->GetPosition(), fwd = car->GetForward();
	Pose here = { pos.x, pos.y, Atan2(fwd.y, fwd.x) };
	float speed = DotProduct(car->GetMoveSpeed(), fwd) * 50.0f;

	static uint32 frame;
	static int plans;
	if (frame != CTimer::GetFrameCounter()) {
		frame = CTimer::GetFrameCounter();
		plans = 0;
	}
	bool ramming = Ramming(car);
	if ((now >= pilot.next && (plans < PILOT_PLANS || now - pilot.next > 200)) || pilot.next > now + 1000) {
		plans++;
		pilot.next = now + 100;
		if ((pos - pilot.was).MagnitudeSqr2D() > sq(22.0f)) {
			pilot.was = pos;
			pilot.backs = pilot.detours = pilot.numDead = 0;
		}
		CVehicle *skip = nil; // the car he comes for or has on the hook
		bool loaded = false;
		for (int j = 0; j < TOW_JOBS; j++)
			if (towJobs[j].stage != TOW_NONE && towJobs[j].truck == pilot.car) {
				skip = CPools::GetVehiclePool()->GetAt(towJobs[j].car);
				loaded = towJobs[j].stage == TOW_LEAVE;
			}
		int mission = car->AutoPilot.m_nCarMission;
		bool chasing = mission == MISSION_RAMPLAYER_FARAWAY || mission == MISSION_RAMPLAYER_CLOSE
			|| mission == MISSION_BLOCKPLAYER_FARAWAY || mission == MISSION_BLOCKPLAYER_CLOSE;
		if (mission == MISSION_RAMCAR_FARAWAY || mission == MISSION_RAMCAR_CLOSE
			|| mission == MISSION_BLOCKCAR_FARAWAY || mission == MISSION_BLOCKCAR_CLOSE)
			skip = car->AutoPilot.m_pTargetCar;
		FindBlocks(car, skip, chasing);
		Body body = PrepareCar(car);
		// what lies behind the place he is heading for doesn't matter
		float left = 1000.0f;
		if (ramming)
			left = ((chasing ? FindPlayerCoors() : skip ? skip->GetPosition() : pos) - pos).Magnitude2D();
		else if (mission == MISSION_GOTOCOORDS_STRAIGHT)
			left = (car->AutoPilot.m_vecDestinationCoors - pos).Magnitude2D();
		if (ChaseDetour(car, left))
			ramming = false;

		for (int i = 0; i < Min(pilot.numDead, 2); i++)
			AddBlock(pilot.dead[i], CVector(0.0f, 1.0f, 0.0f), 1.0f, 1.0f, CVector(0.0f, 0.0f, 0.0f), false);

		CVector spot;
		if ((!pilot.backing || pilot.reverses) && now >= pilot.forward && WayBack(car, spot)) {
			// out of a narrow place backwards, along the way he came in
			float rx = pos.x - fwd.x * axles * 0.5f, ry = pos.y - fwd.y * axles * 0.5f;
			float dx = spot.x - rx, dy = spot.y - ry, off = CGeneral::LimitRadianAngle(Atan2(dy, dx) - here.h - PI);
			if (!pilot.backing)
				pilot.rolled = now;
			pilot.backing = pilot.reverses = true;
			pilot.inLine = false;
			pilot.backSteer = Clamp(-Atan2(2.0f * axles * Sin(off), Max(2.0f, Sqrt(sq(dx) + sq(dy)))), -PILOT_LOCK, PILOT_LOCK);
			pilot.backFrom = pos;
			pilot.backLength = 4.0f;
			pilot.backUntil = now + 2000;
		} else
			pilot.reverses = false;
		if (pilot.backing) {
			Body rear = body;
			if (loaded) {
				rear.length += 2.5f;
				rear.middle -= 2.5f;
			}
			pilot.limit = pilot.inLine && BackRoom(here, rear, pilot.backSteer, 1) < 1 ? 0.0f : 100.0f;
			bool jammed = now > pilot.rolled + (pilot.inLine ? 4000 : 700);
			if (Abs(speed) > 0.2f)
				pilot.rolled = now;
			if ((pos - pilot.backFrom).Magnitude2D() >= pilot.backLength || now >= pilot.backUntil || jammed
				|| (!pilot.inLine && BackRoom(here, rear, pilot.backSteer, 1) < 1)) {
				if (pilot.reverses)
					pilot.forward = now + 1500; // a bit forward, then again
				pilot.backing = pilot.inLine = pilot.reverses = false;
				pilot.rolled = now;
				pilot.steer = 0.0f;
			}
		}
		if (!pilot.backing) {
			float ahead = Max(speed, 0.0f);
			int length = pilot.numDead ? 30 : Clamp((int)(sq(ahead) / brakes) + 12, 16, PILOT_PATH);
			length = Clamp((int)left, 4, length);
			if (Abs(CGeneral::LimitRadianAngle(here.h - goal)) > 1.9f)
				length = Min(length, 9); // turning round needs little of the road
			Arc best;
			if (IsTowTruck(car) || !ClearAhead(car, here, body, goal, ahead, length, pilot, best))
				best = BestCurve(car, here, body, goal, ahead, length, pilot, true);
			pilot.steer = best.first;
			pilot.shift = best.shift;
			// able to stop before whatever ends it, and slow enough for the bend
			pilot.limit = best.free >= length ? 100.0f : Sqrt(brakes * Max(0.0f, best.free - 1.0f));
			if (best.sharpest > 0.05f)
				pilot.limit = Min(pilot.limit, Sqrt(grip * axles / Tan(best.sharpest)));
			// an ordinary driver crawls past people, there may be medics round what he passes
			for (int i = 0; i < numBlocks && pilot.passUntil; i++) {
				float dx = blocks[i].x - here.x, dy = blocks[i].y - here.y;
				float along = dx * Cos(here.h) + dy * Sin(here.h), aside = Abs(dy * Cos(here.h) - dx * Sin(here.h));
				if (blocks[i].walks && along > -body.length && along < body.length + 9.0f && aside < body.width + 2.5f)
					pilot.limit = Min(pilot.limit, 3.0f);
			}

			// foot down and still not moving: caught on something
			if (ahead > 0.3f || pilot.limit < 1.0f || !pilot.rolled || car->AutoPilot.m_nTempAction != TEMPACT_NONE
				|| car->AutoPilot.m_nCruiseSpeed < 3 || (ramming && left < 8.0f))
				pilot.rolled = now;
			if (now - pilot.rolled > 700) {
				pilot.rolled = now;
				PlanBack(car, here, body, loaded, goal, -10.0f, pilot, now);
			} else if (best.free >= 3.0f)
				pilot.blocked = 0;
			else if (ahead < 1.5f) {
				pilot.limit = 0.0f;
				if (!pilot.blocked)
					pilot.blocked = now;
				uint32 waited = now - pilot.blocked;
				// somebody who will be gone in a moment
				bool passing = best.hit >= 0 && sq(blocks[best.hit].vx) + sq(blocks[best.hit].vy)
					> (blocks[best.hit].walks ? 0.1f : 1.0f);
				bool there = left < 12.0f && !IsTowTruck(car); // near enough, somebody stands on the spot
				if (waited % 2500 > 2400 && !there)
					car->PlayCarHorn();
				if (!there && waited > (passing ? 1500u : 200u) && pilot.backs < 4 && waited % 300 < 100
					&& PlanBack(car, here, body, loaded, goal, best.free, pilot, now))
					pilot.blocked = 0;
				else if (!there && !loaded && !passing && waited > 500 && waited % 300 < 100 && MakeRoom(car, now))
					pilot.blocked = 0;
				else if (!there && (waited > 2000 || pilot.backs >= 4) && !loaded && pilot.detours < 2
					&& car->AutoPilot.m_nCarMission == MISSION_GOTOCOORDS) {
					pilot.detours++;
					pilot.backs = 0;
					pilot.blocked = 0;
					Detour(car);
				} else if (waited > 4000)
					pilot.backs = 0; // start over
			}
		}
	}
	pilot.steered = now;
	angle = here.h + (pilot.backing ? pilot.backSteer : pilot.steer);
	return true;
}

// the game's own way of getting unstuck, blind backing up, would only get in between
void
PilotTakesOver(CVehicle *car)
{
	if (!FindPilot(car))
		return;
	car->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	// after ramming he backs off on purpose
	if (car->AutoPilot.m_nTempAction == TEMPACT_REVERSE && !Ramming(car))
		car->AutoPilot.m_nTempAction = TEMPACT_NONE;
}

void
PilotPedals(CVehicle *car, float &gas, float &brake, bool &handbrake)
{
	Pilot *pilot = FindPilot(car);
	if (!pilot || pilot->steered != CTimer::GetTimeInMilliseconds())
		return;
	float speed = DotProduct(car->GetMoveSpeed(), car->GetForward()) * 50.0f;
	handbrake = false;
	if (pilot->backing) {
		bool wait = pilot->limit < 0.1f;
		gas = wait || speed > 0.5f || speed < -3.0f ? 0.0f : -0.5f;
		brake = wait || speed > 0.5f ? 0.6f : 0.0f;
	} else if (speed < -0.5f) {
		gas = 0.0f;
		brake = 0.6f;
	} else if (pilot->limit < 0.1f) {
		gas = 0.0f;
		brake = 1.0f;
	} else if (speed > pilot->limit) {
		gas = 0.0f;
		brake = Clamp((speed - pilot->limit) * 0.2f, brake, 1.0f);
	} else if (speed > pilot->limit - 2.0f)
		gas = Min(gas, 0.3f);
	if (car->IsBike())
		brake = Min(brake, 0.5f); // or he goes over the handlebars
}
