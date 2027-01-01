// At the side of the road: breakdowns, traffic stops, and taxis picking people up.
// Included from SmartWorld.inl, inside namespace SmartAI, after SmartTow.inl.
//
// The drivers cruise as usual. Leaving the road and getting back onto it is
// positioned by this code, like the last few metres of the tow truck.

#define ROAD_TRAIL 128

// ------------------------------------------------------------- shared

// a car moving along a curve through up to three points
struct Glide {
	CVector at[3], dir[3];
	int legs;              // 0: not moving
	float len[2];
	uint32 start, last, time, held;
	bool stopping;         // slows to a halt, otherwise pulls away
};

static CVector
Flat(CVector v)
{
	v.z = 0.0f;
	v.Normalise();
	return v;
}

static CVector
RightOf(const CVector &heading)
{
	return CVector(heading.y, -heading.x, 0.0f);
}

static void
Curve(const CVector &a, const CVector &da, const CVector &b, const CVector &db, float len, float t, CVector &pos, CVector &tangent)
{
	float t2 = t * t, t3 = t2 * t;
	CVector ma = da * len, mb = db * len;
	pos = a * (2.0f * t3 - 3.0f * t2 + 1.0f) + ma * (t3 - 2.0f * t2 + t)
		+ b * (3.0f * t2 - 2.0f * t3) + mb * (t3 - t2);
	tangent = a * (6.0f * t2 - 6.0f * t) + ma * (3.0f * t2 - 4.0f * t + 1.0f)
		+ b * (6.0f * t - 6.0f * t2) + mb * (3.0f * t2 - 2.0f * t);
	if (tangent.Magnitude2D() < 0.1f)
		tangent = db;
}

static void
StartGlide(Glide &g, int points, const CVector *at, const CVector *dir, float speed, bool stopping, uint32 begin, uint32 now)
{
	g.legs = points - 1;
	float total = 0.0f;
	for (int i = 0; i < points; i++) {
		g.at[i] = at[i];
		g.dir[i] = dir[i];
		if (i)
			total += g.len[i - 1] = Max(0.5f, (at[i] - at[i - 1]).Magnitude2D());
	}
	g.start = begin;
	g.last = now;
	g.held = 0;
	g.time = (uint32)Max(1500.0f, 2000.0f * total / speed);
	g.stopping = stopping;
}

// somebody or something just ahead of where the car is about to be
static bool
Blocked(CVehicle *car, CVehicle *partner, const CVector &pos, const CVector &heading)
{
	if (InTheWay(car, partner, pos, heading, 1.0f))
		return true;
	CVector h = Flat(heading), r = RightOf(h);
	CColModel *col = car->GetColModel();
	CPedPool *pool = CPools::GetPedPool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *ped = pool->GetSlot(i);
		if (!ped || ped->InVehicle())
			continue;
		CVector d = ped->GetPosition() - pos;
		float x = DotProduct(d, r), y = DotProduct(d, h);
		if (Abs(x) < col->boundingBox.max.x + 0.3f && y > 0.0f && y < col->boundingBox.max.y + 1.2f && Abs(d.z) < 2.0f)
			return true;
	}
	return false;
}

// false once the car has arrived
static bool
RunGlide(CVehicle *car, CVehicle *partner, Glide &g, uint32 now)
{
	if (!g.legs)
		return false;
	uint32 dt = now - g.last;
	g.last = now;
	Stop(car);
	if (now <= g.start) {
		car->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		return true;
	}
	float u = Min(1.0f, (now - g.start) / (float)g.time);
	float total = g.len[0] + (g.legs > 1 ? g.len[1] : 0.0f);
	float s = (g.stopping ? u * (2.0f - u) : u * u) * total;
	float speed = total * (g.stopping ? 2.0f * (1.0f - u) : 2.0f * u) / (g.time * 0.001f);
	int leg = g.legs > 1 && s > g.len[0] ? 1 : 0;
	float t = Min(1.0f, (s - (leg ? g.len[0] : 0.0f)) / g.len[leg]);
	CVector pos, tangent;
	Curve(g.at[leg], g.dir[leg], g.at[leg + 1], g.dir[leg + 1], g.len[leg], t, pos, tangent);
	if (g.held < 6000 && Blocked(car, partner, pos, tangent)) {
		if (g.held % 2000 < dt)
			car->PlayCarHorn();
		g.start += dt;
		g.held += dt;
		car->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		return true;
	}
	PlaceTruck(car, pos, tangent, speed);
	if (u < 1.0f)
		return true;
	car->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	g.legs = 0;
	return false;
}

static bool
Ground(const CVector &p, float &z, uint8 &surface)
{
	CColPoint point;
	CEntity *entity = nil;
	CVector top = p;
	top.z += 1.5f;
	if (!CWorld::ProcessVerticalLine(top, p.z - 3.0f, point, entity, true, false, false, false, false, false, nil))
		return false;
	z = point.point.z;
	surface = point.surfaceB;
	return true;
}

// a flat piece of ground beside the road with nothing on it
static bool
RoomToPark(const CVector &centre, const CVector &h, float w, float l)
{
	CVector r = RightOf(h);
	for (int i = -1; i <= 1; i++)
		for (int j = -1; j <= 1; j++) {
			CVector p = centre + h * (i * l) + r * (j * w);
			float z, water;
			uint8 surface;
			if (!Ground(p, z, surface) || !OffRoadSurface(surface) || Abs(z - centre.z) > 0.4f
				|| (CWaterLevel::GetWaterLevelNoWaves(p.x, p.y, z, &water) && water > z))
				return false;
		}
	for (int j = -2; j <= 2; j++)
		for (int up = 0; up < 2; up++) {
			CVector side = r * (j * w * 0.5f) + CVector(0.0f, 0.0f, up ? 0.9f : 0.35f);
			if (!CWorld::GetIsLineOfSightClear(centre - h * (l + 0.6f) + side, centre + h * (l + 0.6f) + side,
				true, true, true, true, false, false, false))
				return false;
		}
	return true;
}

// nothing solid along the curve a car would take between two spots
static bool
WayClear(CVehicle *car, const CVector &from, const CVector &to, const CVector &h)
{
	CVector r = RightOf(h);
	float w = car->GetColModel()->boundingBox.max.x;
	float len = (to - from).Magnitude2D();
	CVector last;
	for (int i = 0; i <= 8; i++) {
		CVector pos, tangent;
		Curve(from, h, to, h, len, i / 8.0f, pos, tangent);
		float z;
		uint8 surface;
		if (!Ground(pos, z, surface))
			return false;
		pos.z = z + 0.6f;
		if (i) {
			if (Abs(pos.z - last.z) > 0.8f)
				return false;
			for (int j = -1; j <= 1; j++) {
				CWorld::pIgnoreEntity = car;
				bool clear = CWorld::GetIsLineOfSightClear(last + r * (j * w), pos + r * (j * w),
					true, true, false, true, false, false, false);
				CWorld::pIgnoreEntity = nil;
				if (!clear)
					return false;
			}
		}
		last = pos;
	}
	return true;
}

// Where can this car leave the road, some way ahead on the right?
// lane: the point on the road level with the parking place.
static bool
PlanPull(CVehicle *car, CVector &lane, CVector &goal)
{
	CVector h = Flat(car->GetForward()), r = RightOf(h), start = car->GetPosition();
	CColModel *col = car->GetColModel();
	float w = col->boundingBox.max.x, l = col->boundingBox.max.y;
	float height = ((CAutomobile*)car)->m_fHeightAboveRoad;
	static const float ahead[] = { 18.0f, 24.0f, 31.0f };
	for (int n = 0; n < ARRAY_SIZE(ahead); n++) {
		// the road has to go straight that far
		CVector p = start;
		float z = start.z - height;
		uint8 surface;
		bool straight = true;
		for (float k = 4.0f; straight && k <= ahead[n]; k += 4.0f) {
			p = start + h * k;
			p.z = z + 1.0f;
			float next;
			straight = Ground(p, next, surface) && !OffRoadSurface(surface) && Abs(next - z) < 1.2f;
			z = next;
		}
		if (!straight)
			return false;
		CVector base = start + h * ahead[n];
		base.z = z + 1.0f;
		for (float d = 2.0f; d <= 11.0f; d += 0.5f) {
			float za, zb, zc;
			uint8 sa, sb;
			if (!Ground(base + r * (d - w), za, sa) || !OffRoadSurface(sa)
				|| !Ground(base + r * (d + w), zb, sb) || !OffRoadSurface(sb))
				continue;
			CVector c = base + r * (d + 0.25f);
			if (!Ground(c, zc, sa))
				continue;
			c.z = zc;
			if (!RoomToPark(c, h, w, l))
				continue;
			c.z = zc + height;
			if (!WayClear(car, start, c, h))
				continue;
			lane = base;
			lane.z = z + height;
			goal = c;
			return true;
		}
	}
	return false;
}

// is somebody coming along the lane this car wants to get back onto?
static bool
TrafficComing(CVehicle *car, CVehicle *partner)
{
	CVector h = Flat(car->GetForward()), r = RightOf(h);
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *other = pool->GetSlot(i);
		if (!other || other == car || other == partner || other->GetMoveSpeed().MagnitudeSqr() < sq(0.05f))
			continue;
		CVector d = other->GetPosition() - car->GetPosition();
		float x = DotProduct(d, r), y = DotProduct(d, h);
		if (y > -22.0f && y < 8.0f && x > -12.0f && x < -0.5f && Abs(d.z) < 3.0f)
			return true;
	}
	return false;
}

// ordinary traffic again
static bool FindRoadAgain(CVehicle *car);
static void GoHome(CVehicle *car);
static bool OpenWay(CVehicle *car, const CVector &to);
static bool IsChasing(CVehicle *car);

static void
ReleaseCar(CVehicle *car, int speed)
{
	if (car->VehicleCreatedBy == MISSION_VEHICLE)
		Claim(car, false);
	car->bCollisionProof = false;
	car->m_bSirenOrAlarm = false;
	if (!car->pDriver || car->pDriver->IsPlayer() || car->GetStatus() == STATUS_WRECKED)
		return;
	car->SetStatus(STATUS_PHYSICS);
	CCarCtrl::JoinCarWithRoadSystem(car);
	bool sees = !SmartDriving || FindRoadAgain(car); // the line above only looks for the nearest one
	car->AutoPilot.m_nCarMission = MISSION_CRUISE;
	car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
	car->AutoPilot.m_nCruiseSpeed = speed;
	car->AutoPilot.m_nTempAction = TEMPACT_NONE;
	if (!sees && car->bIsLawEnforcer)
		GoHome(car);
}

// drives off, but stays ours so the game does not remove it yet
static void
SpeedOff(CVehicle *car)
{
	ReleaseCar(car, 26);
	car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	Claim(car, true);
}

// stands, looking at something
static void
StandFacing(CPed *ped, const CVector &spot)
{
	ped->ClearObjective();
	ped->m_prevObjective = OBJECTIVE_NONE;
	ped->SetIdle();
	ped->SetMoveState(PEDMOVE_STILL);
	ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(spot.x, spot.y, ped->GetPosition().x, ped->GetPosition().y);
}

static void
WalkTo(CPed *ped, const CVector &spot)
{
	ped->ClearObjective();
	ped->m_prevObjective = OBJECTIVE_NONE;
	ped->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, spot);
}

static void
WanderOff(CPed *ped)
{
	if (ped->DyingOrDead() || ped->InVehicle() || Fighting(ped) || Fleeing(ped))
		return;
	ped->ClearObjective();
	ped->m_prevObjective = OBJECTIVE_NONE;
	ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
}

// a civilian car just driving along
static bool
Candidate(CVehicle *car, float nearest, float farthest)
{
	if (!CanCrash(car) || car->IsTaxi() || car->IsLimo() || car->m_nNumPassengers > 0 || car->m_nNumGettingIn
		|| car->GetUp().z < 0.95f)
		return false;
	float dist = (car->GetPosition() - FindPlayerCoors()).Magnitude();
	return dist >= nearest && dist <= farthest;
}

// ------------------------------------------------------------- breakdowns and traffic stops

enum { RD_IDLE, RD_FOLLOW, RD_SEEK, RD_PULL, RD_OUT, RD_WALK, RD_TALK, RD_BACK, RD_LEAVE, RD_HOOD, RD_TOW, RD_MEND };

static struct {
	int stage;
	bool stop;                    // a traffic stop, otherwise a breakdown
	int32 car, police, driver, cop;
	uint32 until, next, retry, last;
	uint32 asked;                 // from the debug menu, keep trying till then
	bool askedStop;
	CVector lane, window;
	bool pulled, bolt, moved, left;
	bool forced;                  // from the debug menu, say when it cannot be done
	Glide glide[2];
	CVector trail[ROAD_TRAIL];    // where the speeder has been
	float trailAt[ROAD_TRAIL], copAt, held;
	int trailHead, trailCount;
} road;

static void
ResetRoadEvent(void)
{
	memset(&road, 0, sizeof(road));
	road.car = road.police = road.driver = road.cop = -1;
}

static CVehicle*
RoadCar(int32 handle)
{
	return handle == -1 ? nil : CPools::GetVehiclePool()->GetAt(handle);
}

static CPed*
RoadPed(int32 handle)
{
	return handle == -1 ? nil : CPools::GetPedPool()->GetAt(handle);
}

static void
StopTalking(CPed *cop)
{
	CAnimBlendAssociation *talk = RpAnimBlendClumpGetAssociation(cop->GetClump(), ANIM_STD_CHAT);
	if (talk) {
		talk->blendDelta = -8.0f;
		talk->flags |= ASSOC_DELETEFADEDOUT;
	}
}

static void
FinishRoadEvent(uint32 now)
{
	road.stage = RD_IDLE;
	road.car = road.police = road.driver = road.cop = -1;
	road.glide[0].legs = road.glide[1].legs = 0;
	road.next = now + 120000 + (CGeneral::GetRandomNumber() & 0x1FFFF);
}

// something came in between: everybody is on their own again
static void
AbortRoadEvent(uint32 now)
{
	CVehicle *car = RoadCar(road.car), *police = RoadCar(road.police);
	CPed *driver = RoadPed(road.driver), *cop = RoadPed(road.cop);
	// the tow truck has its own claim on the car
	if (car && !(tow->stage != TOW_NONE && tow->car == road.car))
		ReleaseCar(car, 12);
	if (police)
		ReleaseCar(police, 12);
	if (driver)
		WanderOff(driver);
	if (cop && !cop->DyingOrDead() && !cop->InVehicle()) {
		StopTalking(cop);
		WanderOff(cop);
	}
	FinishRoadEvent(now);
}

static void
PushTrail(const CVector &p)
{
	float at = 0.0f;
	if (road.trailCount) {
		int last = (road.trailHead + ROAD_TRAIL - 1) % ROAD_TRAIL;
		at = road.trailAt[last] + (p - road.trail[last]).Magnitude2D();
	}
	road.trail[road.trailHead] = p;
	road.trailAt[road.trailHead] = at;
	road.trailHead = (road.trailHead + 1) % ROAD_TRAIL;
	if (road.trailCount < ROAD_TRAIL)
		road.trailCount++;
}

static bool
TrailPoint(float s, CVector &pos, CVector &heading)
{
	for (int i = road.trailCount - 1; i > 0; i--) {
		int a = (road.trailHead + ROAD_TRAIL * 2 - road.trailCount + i - 1) % ROAD_TRAIL;
		int b = (a + 1) % ROAD_TRAIL;
		if (s >= road.trailAt[a] && s <= road.trailAt[b] && road.trailAt[b] > road.trailAt[a]) {
			float t = (s - road.trailAt[a]) / (road.trailAt[b] - road.trailAt[a]);
			pos = road.trail[a] * (1.0f - t) + road.trail[b] * t;
			heading = road.trail[b] - road.trail[a];
			return true;
		}
	}
	return false;
}

// a police car behind this one, where you don't see it appear
static CAutomobile*
PoliceBehind(CVehicle *car)
{
	CVector h = Flat(car->GetForward());
	static const float back[] = { 38.0f, 30.0f, 23.0f, 17.0f };
	for (int i = 0; i < ARRAY_SIZE(back); i++) {
		CVector pos = car->GetPosition() - h * back[i];
		float z;
		uint8 surface;
		CVector probe = pos;
		probe.z += 1.0f;
		if (!Ground(probe, z, surface) || OffRoadSurface(surface) || Abs(z - pos.z) > 2.5f)
			continue;
		pos.z = z + 1.0f;
		if ((pos - FindPlayerCoors()).Magnitude() < 70.0f && TheCamera.IsSphereVisible(pos, 4.0f))
			continue;
		int16 num = 0;
		CWorld::FindObjectsKindaColliding(pos, 3.0f, true, &num, 2, nil, false, true, true, false, false);
		CWorld::pIgnoreEntity = car;
		bool clear = CWorld::GetIsLineOfSightClear(pos, car->GetPosition(), true, false, false, false, false, false, false);
		CWorld::pIgnoreEntity = nil;
		if (num || !clear)
			continue;
		CAutomobile *police = new CAutomobile(MI_POLICE, RANDOM_VEHICLE);
		police->GetForward() = h;
		police->GetRight() = RightOf(h);
		police->GetUp() = CVector(0.0f, 0.0f, 1.0f);
		pos.z = z + police->GetDistanceFromCentreOfMassToBaseOfModel();
		police->SetPosition(pos);
		police->SetMoveSpeed(car->GetMoveSpeed());
		police->SetStatus(STATUS_PHYSICS);
		police->bEngineOn = true;
		CWorld::Add(police);
		CCarAI::AddPoliceCarOccupants(police);
		if (!police->pDriver) {
			Delete(police);
			return nil;
		}
		return police;
	}
	return nil;
}

static bool
StartStop(float nearest, float farthest, uint32 now)
{
	if (AtJunction(FindPlayerCoors()))
		return false;
	if (!CStreaming::HasModelLoaded(MI_POLICE) || !CStreaming::HasModelLoaded(MI_COP)) {
		CStreaming::RequestModel(MI_POLICE, 0);
		CStreaming::RequestModel(MI_COP, 0);
		return false;
	}
	if (FreePedSlots() < 10 || CPools::GetVehiclePool()->GetNoOfFreeSpaces() < 8)
		return false;
	CVehiclePool *pool = CPools::GetVehiclePool();
	int size = pool->GetSize(), first = CGeneral::GetRandomNumber() % size;
	for (int n = 0; n < size; n++) {
		CVehicle *car = pool->GetSlot((first + n) % size);
		if (!Candidate(car, nearest, farthest) || !OnLongRoad(car))
			continue;
		CAutomobile *police = PoliceBehind(car);
		if (!police)
			continue;
		if (car->GetStatus() == STATUS_SIMPLE)
			ToRealPhysics(car);
		Claim(car, true);
		Claim(police, true);
		TrackSpeeder(car);
		car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		car->AutoPilot.m_nCruiseSpeed = 14;
		police->m_bSirenOrAlarm = true;
		Stop(police);
		road.stage = RD_FOLLOW;
		road.stop = true;
		road.car = pool->GetIndex(car);
		road.police = pool->GetIndex(police);
		road.driver = CPools::GetPedPool()->GetIndex(car->pDriver);
		road.cop = CPools::GetPedPool()->GetIndex(police->pDriver);
		road.until = now + 45000;
		road.retry = 0;
		road.forced = road.asked != 0;
		road.pulled = road.moved = road.left = false;
		road.bolt = AmbientCrime && CGeneral::GetRandomNumber() % 4 == 0;
		road.trailHead = road.trailCount = 0;
		road.copAt = road.held = 0.0f;
		PushTrail(police->GetPosition());
		PushTrail(car->GetPosition());
		return true;
	}
	return false;
}

static bool
StartBreakdown(float nearest, float farthest, uint32 now)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int size = pool->GetSize(), first = CGeneral::GetRandomNumber() % size;
	for (int n = 0; n < size; n++) {
		CVehicle *car = pool->GetSlot((first + n) % size);
		if (!Candidate(car, nearest, farthest) || car->m_fHealth < 600.0f)
			continue;
		if (car->GetStatus() == STATUS_SIMPLE)
			ToRealPhysics(car);
		Claim(car, true);
		car->m_fHealth = 350.0f; // smokes, does not burn
		car->AutoPilot.m_nCruiseSpeed = 7;
		road.stage = RD_SEEK;
		road.stop = false;
		road.car = pool->GetIndex(car);
		road.police = road.cop = -1;
		road.driver = CPools::GetPedPool()->GetIndex(car->pDriver);
		road.until = now + 14000;
		road.retry = now + 1500;
		road.pulled = road.bolt = road.moved = road.left = false;
		return true;
	}
	return false;
}

// back onto the road, false if there is no way and the driving does it
static bool
PullAway(CVehicle *car, Glide &g, float speed, uint32 begin, uint32 now)
{
	CVector h = Flat(car->GetForward());
	CVector to = road.lane + h * 14.0f;
	float z;
	uint8 surface;
	if (!road.pulled || !Ground(to, z, surface) || OffRoadSurface(surface))
		return false;
	to.z = z + ((CAutomobile*)car)->m_fHeightAboveRoad;
	if (!WayClear(car, car->GetPosition(), to, h))
		return false;
	CVector at[2] = { car->GetPosition(), to };
	CVector dir[2] = { h, h };
	car->bCollisionProof = true;
	StartGlide(g, 2, at, dir, speed, false, begin, now);
	return true;
}

// the police car runs along the speeder's own trail
static void
Follow(CVehicle *car, CVehicle *police, uint32 dt)
{
	int last = (road.trailHead + ROAD_TRAIL - 1) % ROAD_TRAIL;
	float ahead = (car->GetPosition() - road.trail[last]).Magnitude2D();
	float head = road.trailAt[last] + ahead;
	if (ahead > 2.0f)
		PushTrail(car->GetPosition());
	float gap = head - road.copAt;
	float speed = car->GetMoveSpeed().Magnitude() * 50.0f;
	speed = gap > 13.0f ? speed + 6.0f : speed;
	float to = Max(road.copAt, Min(head - 9.0f, road.copAt + speed * dt * 0.001f));
	CVector pos, heading;
	Stop(police);
	if (to <= road.copAt + 0.001f || !TrailPoint(to, pos, heading)) {
		police->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		return;
	}
	if (road.held < 4000.0f && Blocked(police, car, pos, heading)) {
		road.held += dt;
		police->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		return;
	}
	road.copAt = to;
	PlaceTruck(police, pos, heading, speed);
}

static void
UpdateRoadEvent(uint32 now)
{
	uint32 dt = Min(now - road.last, (uint32)100);
	road.last = now;
	if (road.stage == RD_IDLE)
		return;
	CVehicle *car = RoadCar(road.car), *police = RoadCar(road.police);
	CPed *driver = RoadPed(road.driver), *cop = RoadPed(road.cop);
	CPlayerPed *player = FindPlayerPed();
	if (!car || !driver || !player || car->GetStatus() == STATUS_WRECKED || driver->DyingOrDead() || Fleeing(driver)
		|| driver->bFleeWhenStanding || CTheScripts::IsPlayerOnAMission() || CGame::IsInInterior()
		|| (car->pDriver && car->pDriver != driver)
		|| (player->m_pMyVehicle == car && (player->InVehicle() || player->EnteringCar()))
		// a bolting speeder may be far off before the officer is back in his seat
		|| (!(road.bolt && road.stage == RD_BACK) && (car->GetPosition() - FindPlayerCoors()).MagnitudeSqr() > sq(170.0f))) {
		AbortRoadEvent(now);
		return;
	}
	if (road.stop && (!police || !cop || police->GetStatus() == STATUS_WRECKED || cop->DyingOrDead() || Fighting(cop)
		|| (police->pDriver && police->pDriver != cop) || player->m_pWanted->GetWantedLevel() > 0)) {
		AbortRoadEvent(now);
		return;
	}
	if (road.stop && (road.stage == RD_WALK || road.stage == RD_TALK) && cop->InVehicle()) {
		AbortRoadEvent(now);
		return;
	}
	bool late = now >= road.until;
	float length = car->GetColModel()->boundingBox.max.y, width = car->GetColModel()->boundingBox.max.x;

	switch (road.stage) {
	case RD_FOLLOW: {
		Follow(car, police, dt);
		float gap = (car->GetPosition() - police->GetPosition()).Magnitude2D();
		if (late) {
			if (road.forced)
				TowSays("No room to pull off the road here, police gave up.", true);
			AbortRoadEvent(now);
			break;
		}
		if (gap > 24.0f || now < road.retry)
			break;
		// he has seen the lights
		car->AutoPilot.m_nCruiseSpeed = 9;
		road.retry = now + 200;
		CVector goal;
		if (!PlanPull(car, road.lane, goal))
			break;
		CVector h = Flat(car->GetForward());
		float behind = -car->GetColModel()->boundingBox.min.y + police->GetColModel()->boundingBox.max.y + 2.0f;
		CVector stand = goal - h * behind;
		float z;
		uint8 surface;
		float height = ((CAutomobile*)police)->m_fHeightAboveRoad;
		if (!Ground(stand, z, surface))
			break;
		stand.z = z;
		if (!RoomToPark(stand, h, police->GetColModel()->boundingBox.max.x, police->GetColModel()->boundingBox.max.y))
			break;
		stand.z = z + height;
		float speed = Max(6.0f, Min(11.0f, car->GetMoveSpeed().Magnitude() * 50.0f));
		CVector at[2] = { car->GetPosition(), goal };
		CVector dir[2] = { h, h };
		StartGlide(road.glide[0], 2, at, dir, speed, true, now, now);
		CVector way[3] = { police->GetPosition(), car->GetPosition(), stand };
		CVector face[3] = { Flat(police->GetForward()), h, h };
		StartGlide(road.glide[1], 3, way, face, speed, true, now + 400, now);
		car->bCollisionProof = police->bCollisionProof = true;
		road.pulled = true;
		road.stage = RD_PULL;
		break;
	}
	case RD_SEEK: {
		if (now < road.retry)
			break;
		road.retry = now + 200;
		CVector goal;
		if (PlanPull(car, road.lane, goal)) {
			CVector h = Flat(car->GetForward());
			CVector at[2] = { car->GetPosition(), goal };
			CVector dir[2] = { h, h };
			StartGlide(road.glide[0], 2, at, dir, Max(5.0f, Min(8.0f, car->GetMoveSpeed().Magnitude() * 50.0f)), true, now, now);
			car->bCollisionProof = true;
			road.pulled = true;
			road.stage = RD_PULL;
		} else if (late) {
			Stop(car); // no room anywhere, it dies where it is
			road.stage = RD_PULL;
		}
		break;
	}
	case RD_PULL: {
		bool first = RunGlide(car, police, road.glide[0], now);
		bool second = police && RunGlide(police, car, road.glide[1], now);
		if (first || second || car->GetMoveSpeed().Magnitude() > 0.05f)
			break;
		car->bCollisionProof = false;
		Stop(car);
		if (road.stop) {
			police->bCollisionProof = false;
			police->m_bSirenOrAlarm = false;
			Stop(police);
			Order(cop, OBJECTIVE_LEAVE_CAR, police);
		} else
			Order(driver, OBJECTIVE_LEAVE_CAR, car);
		road.until = now + 12000;
		road.stage = RD_OUT;
		break;
	}
	case RD_OUT: {
		CPed *walker = road.stop ? cop : driver;
		Stop(car);
		if (late) {
			AbortRoadEvent(now);
			break;
		}
		if (walker->InVehicle() || !walker->IsPedInControl())
			break;
		CVector h = Flat(car->GetForward());
		// the driver's window, on the road side; or the front of the car
		road.window = road.stop ? car->GetPosition() - RightOf(h) * (width + 0.55f) + h * 0.6f
			: car->GetPosition() + h * (length + 0.6f);
		WalkTo(walker, road.window);
		road.until = now + 10000;
		road.stage = RD_WALK;
		break;
	}
	case RD_WALK: {
		CPed *walker = road.stop ? cop : driver;
		Stop(car);
		if (!late && (walker->GetPosition() - road.window).Magnitude2D() > 1.0f)
			break;
		StandFacing(walker, car->GetPosition());
		if (road.stop) {
			CAnimManager::BlendAnimation(cop->GetClump(), ASSOCGRP_STD, ANIM_STD_CHAT, 4.0f);
			cop->Say(SOUND_PED_CHAT);
			road.until = now + 8000;
			road.stage = RD_TALK;
		} else {
			CAutomobile *broken = (CAutomobile*)car;
			if (broken->m_aCarNodes[CAR_BONNET] && broken->Damage.GetDoorStatus(DOOR_BONNET) == DOOR_STATUS_OK)
				broken->OpenDoor(CAR_BONNET, DOOR_BONNET, 1.0f);
			driver->Say(SOUND_PED_ANNOYED_DRIVER);
			road.until = now + 8000;
			road.stage = RD_HOOD;
		}
		break;
	}
	case RD_TALK: {
		Stop(car);
		bool bolts = road.bolt && crime.kind == CRIME_IDLE && now + 4000 >= road.until;
		if (bolts) {
			// off he goes, with the officer still standing there
			road.left = PullAway(car, road.glide[0], 14.0f, now, now);
			if (!road.left)
				SpeedOff(car);
			cop->Say(SOUND_PED_ARREST_COP);
		} else if (!late)
			break;
		road.bolt = bolts;
		StopTalking(cop);
		cop->ClearObjective();
		cop->m_prevObjective = OBJECTIVE_NONE;
		Order(cop, OBJECTIVE_ENTER_CAR_AS_DRIVER, police);
		road.until = now + 15000;
		road.stage = RD_BACK;
		break;
	}
	case RD_BACK: {
		CPed *walker = road.stop ? cop : driver;
		CVehicle *mine = road.stop ? police : car;
		if (road.stop && road.bolt) {
			if (road.left && !RunGlide(car, police, road.glide[0], now)) {
				road.left = false;
				SpeedOff(car);
			}
		} else
			Stop(car);
		if (road.stop && police->pDriver == cop && !road.bolt)
			Stop(police);
		if (late) {
			AbortRoadEvent(now);
			break;
		}
		if (mine->pDriver != walker || walker->m_nPedState != PED_DRIVING || road.left)
			break;
		if (road.stop && road.bolt) {
			// the chase is on
			ReleaseCar(police, 12);
			ReleaseCar(car, 26);
			if (car->pDriver == driver && crime.kind == CRIME_IDLE)
				BeginChase(police, car, now);
			FinishRoadEvent(now);
			break;
		}
		if (TrafficComing(car, police) && now + 7000 < road.until)
			break;
		if (!PullAway(car, road.glide[0], 9.0f, now + 500, now))
			ReleaseCar(car, 12);
		if (road.stop && !PullAway(police, road.glide[1], 9.0f, now + 2500, now))
			ReleaseCar(police, 12);
		road.stage = RD_LEAVE;
		break;
	}
	case RD_LEAVE: {
		for (int i = 0; i < 2; i++) {
			CVehicle *v = i ? police : car;
			if (v && road.glide[i].legs && !RunGlide(v, i ? car : police, road.glide[i], now))
				ReleaseCar(v, 12);
		}
		if (!road.glide[0].legs && !road.glide[1].legs)
			FinishRoadEvent(now);
		break;
	}
	case RD_HOOD:
		if (!late)
			break;
		if (tow->stage == TOW_NONE)
			TowRequest(car, nil, false);
		if (tow->stage != TOW_NONE && tow->car == road.car) {
			road.until = now + 300000;
			road.stage = RD_TOW;
		} else {
			road.until = now + 12000; // no truck: he gets it going himself
			road.stage = RD_MEND;
		}
		break;

	case RD_TOW: {
		if (tow->stage == TOW_NONE || tow->car != road.car) {
			// the truck never made it
			Claim(car, true);
			road.until = now + 3000;
			road.stage = RD_MEND;
			break;
		}
		CVehicle *truck = TowTruck();
		if (!road.moved && truck && (truck->GetPosition() - car->GetPosition()).Magnitude2D() < 35.0f) {
			// out of its way
			WalkTo(driver, car->GetPosition() + RightOf(Flat(car->GetForward())) * (width + 2.0f));
			road.moved = true;
		}
		if (tow->stage >= TOW_LIFT || late) {
			WanderOff(driver);
			FinishRoadEvent(now);
		}
		break;
	}
	case RD_MEND:
		if (!late)
			break;
		((CAutomobile*)car)->Damage.SetEngineStatus(0);
		if (((CAutomobile*)car)->m_aCarNodes[CAR_BONNET]
			&& ((CAutomobile*)car)->Damage.GetDoorStatus(DOOR_BONNET) == DOOR_STATUS_OK)
			((CAutomobile*)car)->OpenDoor(CAR_BONNET, DOOR_BONNET, 0.0f);
		car->m_fHealth = 800.0f;
		driver->ClearObjective();
		driver->m_prevObjective = OBJECTIVE_NONE;
		Order(driver, OBJECTIVE_ENTER_CAR_AS_DRIVER, car);
		road.until = now + 15000;
		road.stage = RD_BACK;
		break;
	}
}

// ------------------------------------------------------------- taxis

enum { CAB_NONE, CAB_HAIL, CAB_PULL, CAB_BOARD, CAB_LEAVE };

static struct {
	int stage;
	int32 taxi, ped;
	uint32 until, next, asked;
	CVector who;               // where the fare stands
	CVector lane, stop, dir;   // level with him: on the taxi's lane, and at the curb
	Glide glide;
} cab;

static bool JunctionBetween(const CVector &from, const CVector &to);

static void
ResetCab(void)
{
	memset(&cab, 0, sizeof(cab));
	cab.taxi = cab.ped = -1;
}

static void
FinishCab(uint32 now, bool rode)
{
	CVehicle *taxi = RoadCar(cab.taxi);
	CPed *ped = RoadPed(cab.ped);
	if (taxi) {
		((CAutomobile*)taxi)->SetTaxiLight(false);
		if (cab.stage != CAB_HAIL)
			ReleaseCar(taxi, 12); // stands at the curb
		else {
			if (taxi->VehicleCreatedBy == MISSION_VEHICLE)
				Claim(taxi, false);
			if (taxi->pDriver && !taxi->pDriver->IsPlayer()) {
				taxi->AutoPilot.m_nCruiseSpeed = 12;
				taxi->AutoPilot.m_nTempAction = TEMPACT_NONE;
			}
		}
	}
	if (!rode && ped && ped->m_nPedState != PED_DRIVING)
		WanderOff(ped);
	cab.stage = CAB_NONE;
	cab.taxi = cab.ped = -1;
	cab.next = now + (rode ? 45000 : 10000);
}

// Does the taxi come past somebody standing there, in the lane next to him?
// lane: the spot on the taxi's lane level with him, dir: which way the lane goes.
static bool
CabComesBy(CVehicle *taxi, const CVector &who, CVector &lane, CVector &dir)
{
	CAutoPilot &p = taxi->AutoPilot;
	CVector pos = taxi->GetPosition(), h = Flat(taxi->GetForward());
	int from = p.m_nCurrentRouteNode, node = p.m_nNextRouteNode;
	int stretch = p.m_nCurrentPathNodeInfo, way = p.m_nCurrentDirection, number = p.m_nCurrentLane;
	for (int i = 0; i < 5; i++) {
		if (i == 1) {
			stretch = p.m_nNextPathNodeInfo;
			way = p.m_nNextDirection;
			number = p.m_nNextLane;
		} else if (i > 1) {
			// he hasn't picked that far ahead yet, but as long as no road branches off there is only one way
			if (node < 0 || node >= ThePaths.m_numCarPathNodes || ThePaths.m_pathNodes[node].numLinks != 2)
				return false;
			int k = ThePaths.m_pathNodes[node].firstLink;
			if (ThePaths.ConnectedNode(k) == from)
				k++;
			from = node;
			node = ThePaths.ConnectedNode(k);
			stretch = ThePaths.m_carPathConnections[k];
			way = from >= node ? 1 : -1;
		}
		CCarPathLink &link = ThePaths.m_carPathLinks[stretch];
		int lanes = way == 1 ? link.numLeftLanes : link.numRightLanes;
		if (i > 1)
			number = lanes - 1;
		// the outermost lane has the highest number
		if (lanes <= 0 || number != lanes - 1)
			return false;
		dir = Flat(CVector(link.GetDirX() * way, link.GetDirY() * way, 0.0f));
		// he doesn't turn off before he gets there
		if (DotProduct(dir, h) < 0.94f)
			return false;
		CVector r = RightOf(dir), at(link.GetX(), link.GetY(), who.z);
		at += r * ((number + link.OneWayLaneOffset()) * LANE_WIDTH);
		if (Abs(DotProduct2D(pos - at, r)) > 1.8f)
			return false; // the road bends, or he isn't in that lane yet
		float along = DotProduct2D(who - at, dir);
		if (along <= 2.0f) {
			lane = at + dir * along;
			return DotProduct2D(who - lane, r) > 1.5f;
		}
	}
	return false;
}

// Where the curb is, and room for the taxi next to it?
static bool
CabCurb(CVehicle *taxi, const CVector &who, CVector &lane, const CVector &dir, CVector &stop)
{
	CVector r = RightOf(dir);
	CColModel *col = taxi->GetColModel();
	float w = col->boundingBox.max.x, l = col->boundingBox.max.y, height = ((CAutomobile*)taxi)->m_fHeightAboveRoad;
	float side = DotProduct2D(who - lane, r), z, next, curb = 0.0f;
	uint8 surface;
	lane.z = who.z;
	if (!Ground(lane, z, surface) || OffRoadSurface(surface))
		return false;
	float road = z;
	for (float d = 0.5f; d <= 9.0f && curb == 0.0f; d += 0.25f) {
		CVector at = lane + r * d;
		at.z = z + 0.5f;
		if (!Ground(at, next, surface))
			return false;
		if (OffRoadSurface(surface) || next - z > 0.07f)
			curb = d;
		z = next;
	}
	// he has to stand behind it, not on the road and not far back
	if (curb < w || side < curb - 0.3f || side > curb + 5.0f)
		return false;
	// and it has to run along there, not be a bump on some yard
	for (float k = -2.0f; k <= 2.0f; k += 4.0f) {
		CVector at = lane + dir * k;
		at.z = road + 0.8f;
		if (!Ground(at, z, surface))
			return false;
		at += r * (curb + 0.5f);
		if (!Ground(at, next, surface) || (!OffRoadSurface(surface) && next - z < 0.05f))
			return false;
	}
	float shift = Max(0.0f, curb - w - 0.45f);
	stop = lane + r * shift - dir * 0.3f;
	// road all the way along there, no corner of the pavement sticking out
	for (float k = -12.0f; k <= l + 0.5f; k += 2.0f) {
		CVector at = stop + dir * k + r * (w * (k < -5.0f ? 0.0f : 1.0f));
		at.z = road + 0.8f;
		if (!Ground(at, next, surface) || OffRoadSurface(surface) || Abs(next - road) > 0.5f)
			return false;
	}
	stop.z = road + height;
	lane.z = road + height;
	return true;
}

// parked cars there, or somebody coming up on that side
static bool
CurbTaken(CVehicle *taxi)
{
	CVector r = RightOf(cab.dir), pos = taxi->GetPosition();
	CBox &own = taxi->GetColModel()->boundingBox;
	float shift = DotProduct2D(cab.stop - cab.lane, r);
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *other = pool->GetSlot(i);
		if (!other || other == taxi || Abs(other->GetPosition().z - cab.stop.z) > 3.0f)
			continue;
		CBox &box = other->GetColModel()->boundingBox;
		float cc = Abs(DotProduct2D(other->GetForward(), cab.dir)), ss = Abs(DotProduct2D(other->GetForward(), r));
		float length = own.max.y + box.max.y * cc + box.max.x * ss, width = own.max.x + box.max.x * cc + box.max.y * ss;
		CVector d = other->GetPosition() - cab.stop;
		float x = DotProduct2D(d, r), y = DotProduct2D(d, cab.dir);
		if (Abs(x) < width + 0.2f && y > -length - 3.0f - shift && y < length + 0.7f)
			return true;
		// overtaking on the right
		d = other->GetPosition() - pos;
		x = DotProduct2D(d, r);
		y = DotProduct2D(d, cab.dir);
		if (shift > 1.5f && x > 1.5f && x < shift + 2.0f && y > -20.0f && y < 4.0f && DotProduct2D(other->GetMoveSpeed(), cab.dir) > 0.05f)
			return true;
	}
	return false;
}

static bool
StartHail(uint32 now)
{
	CVector me = FindPlayerCoors();
	CVehiclePool *cars = CPools::GetVehiclePool();
	CPedPool *pool = CPools::GetPedPool();
	for (int i = cars->GetSize() - 1; i >= 0; i--) {
		CVehicle *taxi = cars->GetSlot(i);
		if (!taxi || !taxi->IsCar() || !taxi->IsTaxi() || taxi->VehicleCreatedBy != RANDOM_VEHICLE || !taxi->pDriver
			|| !Ours(taxi->pDriver) || taxi->m_nNumPassengers > 0 || taxi->m_nNumGettingIn || taxi == FindPlayerVehicle()
			|| taxi->AutoPilot.m_nCarMission != MISSION_CRUISE || (taxi->GetPosition() - me).MagnitudeSqr() > sq(70.0f)
			|| taxi->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS
			|| (taxi->GetStatus() != STATUS_SIMPLE && taxi->GetStatus() != STATUS_PHYSICS))
			continue;
		CVector h = Flat(taxi->GetForward());
		for (int j = pool->GetSize() - 1; j >= 0; j--) {
			CPed *ped = pool->GetSlot(j);
			if (!ped || !FreeBystander(ped) || InQueue(ped) || InBeach(ped) || (ped->GetPosition() - me).MagnitudeSqr() > sq(55.0f))
				continue;
			CVector who = ped->GetPosition(), d = who - taxi->GetPosition();
			float along = DotProduct(d, h);
			if (along < 24.0f || along > 48.0f || Abs(d.z) > 2.5f || !CabComesBy(taxi, who, cab.lane, cab.dir)
				|| JunctionBetween(taxi->GetPosition(), cab.lane) || !CabCurb(taxi, who, cab.lane, cab.dir, cab.stop)
				|| CurbTaken(taxi) || !Clear(who, cab.lane) || !Clear(taxi->GetPosition(), cab.stop))
				continue;
			Claim(taxi, true);
			((CAutomobile*)taxi)->SetTaxiLight(true);
			ped->SetObjective(OBJECTIVE_HAIL_TAXI);
			ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(taxi->GetPosition().x, taxi->GetPosition().y,
				ped->GetPosition().x, ped->GetPosition().y);
			cab.stage = CAB_HAIL;
			cab.taxi = cars->GetIndex(taxi);
			cab.ped = pool->GetIndex(ped);
			cab.who = who;
			cab.until = now + 20000;
			return true;
		}
	}
	return false;
}

static void
UpdateCab(uint32 now)
{
	if (cab.stage == CAB_NONE)
		return;
	CVehicle *taxi = RoadCar(cab.taxi);
	CPed *ped = RoadPed(cab.ped);
	CPlayerPed *player = FindPlayerPed();
	if (!taxi || !ped || !player || ped->DyingOrDead() || Fleeing(ped) || !taxi->pDriver || taxi->pDriver->DyingOrDead()
		|| taxi->pDriver->IsPlayer() || Fleeing(taxi->pDriver) || taxi->GetStatus() == STATUS_WRECKED
		|| (player->m_pMyVehicle == taxi && player->EnteringCar()) || CTheScripts::IsPlayerOnAMission() || now >= cab.until) {
		FinishCab(now, false);
		return;
	}
	switch (cab.stage) {
	case CAB_HAIL: {
		// still on his way here, or has he changed lanes or turned off?
		CVector lane, dir, pos = taxi->GetPosition();
		float along = DotProduct2D(cab.stop - pos, cab.dir), shift = DotProduct2D(cab.stop - cab.lane, RightOf(cab.dir));
		if (!CabComesBy(taxi, cab.who, lane, dir) || (lane - cab.lane).Magnitude2D() > 1.0f || along < 6.0f
			|| (ped->GetPosition() - cab.who).Magnitude2D() > 2.0f) {
			FinishCab(now, false);
			return;
		}
		float swing = 11.0f + shift * 1.6f; // starts to pull over that far ahead
		if (along > swing) {
			taxi->AutoPilot.m_nCruiseSpeed = (int)Max(6.0f, Min(12.0f, 7.0f + (along - swing) * 0.4f));
			return;
		}
		if (CurbTaken(taxi)) {
			FinishCab(now, false); // somebody was quicker, he drives on
			return;
		}
		ToRealPhysics(taxi);
		CVector at[2] = { pos, cab.stop }, face[2] = { Flat(taxi->GetForward()), cab.dir };
		StartGlide(cab.glide, 2, at, face, Max(4.0f, Min(9.0f, taxi->GetMoveSpeed().Magnitude() * 50.0f)), true, now, now);
		taxi->bCollisionProof = true;
		cab.stage = CAB_PULL;
		cab.until = now + 20000;
		return;
	}
	case CAB_PULL:
		if (RunGlide(taxi, nil, cab.glide, now) || !ped->IsPedInControl())
			break;
		taxi->bCollisionProof = false;
		Stop(taxi);
		ped->ClearObjective();
		ped->m_prevObjective = OBJECTIVE_NONE; // or he thinks the light has to be on
		Order(ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, taxi);
		cab.stage = CAB_BOARD;
		cab.until = now + 15000;
		break;
	case CAB_BOARD:
		Stop(taxi);
		if (ped->InVehicle() && ped->m_pMyVehicle == taxi && ped->m_nPedState == PED_DRIVING) {
			cab.stage = CAB_LEAVE;
			cab.until = now + 6000;
			cab.next = now + 700;
		}
		break;
	case CAB_LEAVE:
		// looks over his shoulder first
		Stop(taxi);
		if (now >= cab.next && (!TrafficComing(taxi, nil) || now + 500 >= cab.until))
			FinishCab(now, true);
		break;
	}
}

// ------------------------------------------------------------- together

static bool
InRoadside(CPed *ped)
{
	int32 handle = CPools::GetPedPool()->GetIndex(ped);
	return (road.stage != RD_IDLE && (road.driver == handle || road.cop == handle))
		|| (cab.stage != CAB_NONE && cab.ped == handle);
}

bool
BusyOnFoot(CPed *cop)
{
	// after a suspect on foot
	if (cop->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT && cop->m_pedInObjective
		&& !cop->m_pedInObjective->IsPlayer() && cop->m_pedInObjective->bBeingChasedByPolice)
		return true;
	// traffic stop, from getting out until the talk is over
	return road.stop && (road.stage == RD_OUT || road.stage == RD_WALK || road.stage == RD_TALK)
		&& road.cop == CPools::GetPedPool()->GetIndex(cop);
}

// A speeder left sitting when his event lost its way (the police car gone, a
// door he could not open) is ordinary traffic again after 30 s.
static void
UpdateSpeeders(uint32 now)
{
	for (int i = 0; i < SPEEDERS; i++) {
		Speeder &s = speeders[i];
		if (!s.since)
			continue;
		CVehicle *car = CPools::GetVehiclePool()->GetAt(s.car);
		CPed *driver = car ? car->pDriver : nil;
		if (!driver || driver->IsPlayer() || driver->DyingOrDead() || car->GetStatus() == STATUS_WRECKED
			|| (car->GetPosition() - FindPlayerCoors()).MagnitudeSqr() > sq(200.0f)) {
			s.since = 0;
			continue;
		}
		// moving, or somebody is still busy with him
		bool busy = (road.stage != RD_IDLE && road.car == s.car)
			|| (accident.stage != ACC_NONE && (accident.car[0] == s.car || accident.car[1] == s.car));
		if (busy || (car->GetPosition() - s.at).MagnitudeSqr() > sq(3.0f)) {
			// driven off and it's all over: from here on he is traffic like the rest
			if (!busy && !(crime.kind == CRIME_CHASE && crime.car == s.car)
				&& DotProduct(car->GetMoveSpeed(), car->GetForward()) > 0.0f)
				s.since = 0;
			else {
				s.since = now;
				s.at = car->GetPosition();
				if (busy)
					s.tries = 0;
			}
			continue;
		}
		// on the run he sorts himself out, see SmartDrive.inl
		if (now - s.since < (crime.kind == CRIME_CHASE && crime.car == s.car ? 10000u : s.tries ? 3000u : 800u) || driver->m_nPedState == PED_EXIT_CAR)
			continue;
		if (s.tries >= 4) {
			s.since = 0;
			continue;
		}
		if (crime.kind == CRIME_CHASE && crime.car == s.car)
			EndCrime(now);

		driver->ClearObjective();
		driver->m_prevObjective = OBJECTIVE_NONE;
		driver->bFleeAfterExitingCar = false;
		driver->bBeingChasedByPolice = false;
		if (driver->m_nPedState != PED_DRIVING)
			driver->SetPedState(PED_DRIVING);
		car->bInfiniteMass = false;
		car->bAffectedByGravity = true;
		car->bExtendedRange = false;
		car->bEngineOn = true;
		car->SetIsStatic(false);
		ReleaseCar(car, 12);
		car->AutoPilot.m_nTimeToStartMission = now;
		car->AutoPilot.m_nAntiReverseTimer = now;
		if (s.tries) {
			// still there: something is in front of him
			car->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
			car->AutoPilot.m_nTimeTempAction = now + 1500;
		}
		s.tries++;
		s.since = now;
	}
}

static bool InRank(int32 handle); // SmartNight.inl

// is one of the events using this car?
static bool
InEvent(CVehicle *car)
{
	int32 handle = CPools::GetVehiclePool()->GetIndex(car);
	if ((road.stage != RD_IDLE && (road.car == handle || road.police == handle)) || cab.taxi == handle || InRank(handle)
		|| (crime.kind != CRIME_IDLE && (crime.car == handle || crime.police == handle))
		|| (accident.stage != ACC_NONE && (accident.car[0] == handle || accident.car[1] == handle)))
		return true;
	for (int i = 0; i < SPEEDERS; i++)
		if (speeders[i].since && speeders[i].car == handle)
			return true;
	return false;
}

// A civilian who sits in traffic and nobody has any business with him
static bool
StandingAbout(CVehicle *car)
{
	CPed *driver = car->pDriver;
	if (!(car->IsCar() || car->IsBike()) || car->VehicleCreatedBy != RANDOM_VEHICLE || car == FindPlayerVehicle()
		|| !driver || !Ours(driver) || driver->m_nPedState != PED_DRIVING
		|| (car->bIsLawEnforcer && (FindPlayerPed()->m_pWanted->GetWantedLevel() > 0 || BusyOnFoot(driver)))
		|| car->bIsAmbulanceOnDuty || car->bIsFireTruckOnDuty || IsTowTruck(car)
		|| (car->GetStatus() != STATUS_SIMPLE && car->GetStatus() != STATUS_PHYSICS && car->GetStatus() != STATUS_ABANDONED)
		|| car->m_nNumGettingIn || car->m_nGettingOutFlags || IsCrewCar(car) || IsHeldUp(car)
		|| car->GetMoveSpeed().MagnitudeSqr() > sq(0.02f))
		return false;
	return !InEvent(car);
}

static CVehicle *CarInFront(CVehicle *car, float reach, float *gap);

// taken over by an event that is long gone?
static bool
Forgotten(CVehicle *car, int32 handle)
{
	return car->VehicleCreatedBy == MISSION_VEHICLE && claims[(handle >> 8) % NUMVEHICLES] == handle
		&& !InEvent(car) && !TowOn(car) && !TowPart(car);
}

// Whatever left him there, he is sent on his way: right away if he has no orders at
// all, or else 30 (only when smart driving is off, that has its own way with jams)
static void
UpdateIdleDrivers(uint32 now)
{
	static struct { int32 car; uint32 since; CVector at; } idle[NUMVEHICLES];
	static uint32 next;
	if (now < next && next - now <= 1000)
		return;
	next = now + 200;
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = pool->GetSlot(i);
		if (!car)
			continue;
		int32 handle = pool->GetIndex(car);
		int slot = i % NUMVEHICLES;
		static uint32 forgotten[NUMVEHICLES];
		if (!Forgotten(car, handle))
			forgotten[slot] = now;
		else if (now - forgotten[slot] > 2500)
			Claim(car, false);
		if (!StandingAbout(car) || idle[slot].car != handle
			|| (car->GetPosition() - idle[slot].at).MagnitudeSqr() > sq(3.0f)) {
			idle[slot].car = handle;
			idle[slot].since = now;
			idle[slot].at = car->GetPosition();
			continue;
		}
		bool lost = car->AutoPilot.m_nCarMission == MISSION_NONE || car->AutoPilot.m_nCruiseSpeed == 0
			|| car->GetStatus() == STATUS_ABANDONED;
		uint32 patience = lost ? 700 : 30000; // jams are cleared in PassBlockage
		if (now - idle[slot].since < patience || (!lost && SmartDriving) || CTrafficLights::ShouldCarStopForLight(car, false)
			|| CTrafficLights::ShouldCarStopForBridge(car))
			continue;
		idle[slot].since = now;
		car->pDriver->ClearObjective();
		car->pDriver->m_prevObjective = OBJECTIVE_NONE;
		car->SetIsStatic(false);
		car->bEngineOn = true;
		ReleaseCar(car, 12);
		car->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	}
}

// the next car in front of this one in its own lane, nose to tail no more than that far
static CVehicle*
CarInFront(CVehicle *car, float reach, float *gap)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	CVector fwd = car->GetForward(), right = car->GetRight();
	CBox &own = car->GetColModel()->boundingBox;
	CVehicle *found = nil;
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *other = pool->GetSlot(i);
		if (!other || other == car)
			continue;
		CVector d = other->GetPosition() - car->GetPosition();
		if (Abs(d.z) > 3.0f || d.MagnitudeSqr2D() > sq(30.0f))
			continue;
		CBox &box = other->GetColModel()->boundingBox;
		float cc = Abs(DotProduct2D(other->GetForward(), fwd)), ss = Abs(DotProduct2D(other->GetForward(), right));
		float length = box.max.y * cc + box.max.x * ss, width = box.max.x * cc + box.max.y * ss;
		float ahead = DotProduct2D(d, fwd) - own.max.y - length;
		if (DotProduct2D(d, fwd) > 0.0f && ahead < reach && Abs(DotProduct2D(d, right)) < own.max.x + width) {
			found = other;
			reach = ahead;
		}
	}
	if (gap)
		*gap = reach;
	return found;
}

// How long has he been on the same spot? Pushing against something doesn't count as moving.
static uint32
StandsFor(CVehicle *car, uint32 now)
{
	Pilot &pilot = *PilotOf(car);
	return pilot.stoodSince ? now - pilot.stoodSince : 0;
}

// the same for a few centimetres: standing right now
static uint32
StillFor(CVehicle *car, uint32 now)
{
	Pilot &pilot = *PilotOf(car);
	return pilot.stillSince ? now - pilot.stillSince : 0;
}

// Is the other one straight in front of him, no more than that far off?
static bool
InHisWay(CVehicle *car, CVehicle *other, float reach)
{
	CVector d = other->GetPosition() - car->GetPosition(), fwd = car->GetForward(), right = car->GetRight();
	CBox &own = car->GetColModel()->boundingBox, &box = other->GetColModel()->boundingBox;
	float cc = Abs(DotProduct2D(other->GetForward(), fwd)), ss = Abs(DotProduct2D(other->GetForward(), right));
	float ahead = DotProduct2D(d, fwd);
	return ahead > 0.0f && ahead - own.max.y - box.max.y * cc - box.max.x * ss < reach
		&& Abs(DotProduct2D(d, right)) < own.max.x + box.max.x * cc + box.max.y * ss + 0.2f;
}

// Why does a car stand? Those who wait for something can wait as long as it takes. Only the
// stuck ones have to do something, and because that is known for sure they do it at once.
enum {
	STAND_NOT,     // he drives, or has only just stopped
	STAND_RED,     // first at a red light
	STAND_TURN,    // lets others cross first
	STAND_PERSON,  // somebody walks in front of him
	STAND_TRAFFIC, // the one he stopped for moves
	STAND_LINE,    // behind somebody who waits himself
	STAND_DEAD,    // nobody in it, or nobody who would drive on
	STAND_BLOCKED, // behind one of those
	STAND_STUCK    // no reason at all, or they wait for each other
};

static bool Holding(CVehicle *car, uint32 now);

// How long has he been stuck? Waiting in a line or at a red light doesn't count.
static uint32
StuckFor(CVehicle *car, uint32 now)
{
	Pilot &pilot = *PilotOf(car);
	return pilot.stands >= STAND_BLOCKED && pilot.stuckSince ? now - pilot.stuckSince : 0;
}

// a red light not far ahead, for those whose place in the road network isn't known: you, or a mission car
static bool
RedAhead(CVehicle *car)
{
	if (IgnoreTrafficLights())
		return false;
	CVector pos = car->GetPosition(), fwd = car->GetForward();
	for (int i = 0; i < ThePaths.m_numCarPathLinks; i++) {
		CCarPathLink &link = ThePaths.m_carPathLinks[i];
		if (!link.trafficLightType || (link.trafficLightType == 1 ? CTrafficLights::LightForCars1() : CTrafficLights::LightForCars2()) == CAR_LIGHTS_GREEN)
			continue;
		float dx = link.GetX() - pos.x, dy = link.GetY() - pos.y, ahead = dx * fwd.x + dy * fwd.y;
		if (ahead > -2.0f && ahead < 25.0f && Abs(dx * fwd.y - dy * fwd.x) < 8.0f
			&& Abs(link.GetDirX() * fwd.x + link.GetDirY() * fwd.y) > 0.8f)
			return true;
	}
	return false;
}

// 1: somebody walks in front of the car, 2: he only stands there
static int
PersonAhead(CVehicle *car)
{
	CPedPool *pool = CPools::GetPedPool();
	CVector pos = car->GetPosition(), fwd = car->GetForward(), right = car->GetRight();
	CBox &box = car->GetColModel()->boundingBox;
	int found = 0;
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *ped = pool->GetSlot(i);
		if (!ped || ped->bInVehicle)
			continue;
		CVector d = ped->GetPosition() - pos;
		float ahead = DotProduct2D(d, fwd) - box.max.y;
		if (Abs(d.z) > 3.0f || ahead < -0.5f || ahead > 4.0f || Abs(DotProduct2D(d, right)) > box.max.x + 1.5f)
			continue;
		if (ped->GetMoveSpeed().MagnitudeSqr2D() > sq(0.006f))
			return 1;
		found = 2;
	}
	return found;
}

// his own reason, whoever is in front of him
static int
OwnReason(CVehicle *car, uint32 now)
{
	if (!car->pDriver || car->pDriver->DyingOrDead() || car->GetStatus() == STATUS_WRECKED || car->GetStatus() == STATUS_ABANDONED)
		return STAND_DEAD;
	if (car == FindPlayerVehicle() || car->VehicleCreatedBy == MISSION_VEHICLE) {
		if (RedAhead(car))
			return STAND_RED;
		// in the line like everybody else, or parked in the middle of the road?
		return StillFor(car, now) > 700 && !CarInFront(car, 5.0f, nil) ? STAND_DEAD : STAND_NOT;
	}
	// longer than any red: he stands across the junction and never gets his turn
	if (CTrafficLights::ShouldCarStopForBridge(car) || (CTrafficLights::ShouldCarStopForLight(car, false) && StillFor(car, now) < 18000))
		return STAND_RED;
	if (car->AutoPilot.m_nCarMission == MISSION_NONE || car->AutoPilot.m_nCruiseSpeed == 0)
		return STAND_DEAD;
	if (Holding(car, now)) {
		CVehicle *other = CPools::GetVehiclePool()->GetAt(PilotOf(car)->holdFor);
		if (!other || StillFor(other, now) < 700)
			return STAND_TURN;
		// that one stands himself, maybe because of this one: WaitsFor finds out
	}
	int person = car->AutoPilot.m_bSlowedDownBecauseOfPeds || car->AutoPilot.m_nTempAction == TEMPACT_WAIT ? PersonAhead(car) : 0;
	if (person == 1 || (person == 2 && StillFor(car, now) < 1500))
		return STAND_PERSON;
	return STAND_NOT;
}

// the one he waits for: straight in front of him, or else the one he has braked for
static CVehicle*
WaitsFor(CVehicle *car, uint32 now)
{
	Pilot &pilot = *PilotOf(car);
	CVehicle *next = Holding(car, now) ? CPools::GetVehiclePool()->GetAt(pilot.holdFor) : nil;
	if (!next)
		next = CarInFront(car, 5.0f, nil);
	if (!next && now - pilot.heldAt < 300)
		next = CPools::GetVehiclePool()->GetAt(pilot.heldBy);
	return next;
}

static int
WhyStanding(CVehicle *car, uint32 now)
{
	int own = OwnReason(car, now);
	if (own != STAND_NOT)
		return own;
	// follows the line to the one at its head
	CVehicle *line[12], *next = car;
	int num = 0;
	for (;;) {
		line[num++] = next;
		CVehicle *front = WaitsFor(next, now);
		if (!front)
			return num == 1 ? STAND_STUCK : StuckFor(line[1], now) > 1500 ? STAND_BLOCKED : STAND_LINE;
		for (int i = 0; i < num; i++)
			if (line[i] == front) // in a circle: those in it have to do something, not the ones behind
				return i <= 1 ? STAND_STUCK : STAND_LINE;
		// not in front of him, he only lets that one by: not one after the other for ever
		if (num == 1 && StillFor(car, now) > 5000 && !Holding(car, now) && !InHisWay(car, front, 5.0f))
			return STAND_STUCK;
		int reason = OwnReason(front, now);
		if (reason == STAND_DEAD) {
			if (num == 1)
				return STAND_BLOCKED;
			// the one behind it goes first, unless he can't
			return StuckFor(line[1], now) > 1500 ? STAND_BLOCKED : STAND_LINE;
		}
		if (StillFor(front, now) < 200 || (PilotOf(front)->passUntil && StillFor(front, now) < 2000))
			return STAND_TRAFFIC;
		if (reason != STAND_NOT || num == ARRAY_SIZE(line))
			return STAND_LINE;
		next = front;
	}
}

static void
UpdateStanding(uint32 now)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = pool->GetSlot(i);
		if (!car)
			continue;
		Pilot &pilot = *PilotOf(car);
		CVector pos = car->GetPosition();
		if (!pilot.stoodSince || (pos - pilot.stoodAt).MagnitudeSqr2D() > sq(1.5f)) {
			pilot.stoodAt = pos;
			pilot.stoodSince = now;
		}
		float moved = (pos - pilot.stillAt).MagnitudeSqr2D();
		if (!pilot.stillSince || moved > sq(0.35f) || (moved > sq(0.1f) && car->GetMoveSpeed().MagnitudeSqr2D() > sq(0.008f))) {
			pilot.stillAt = pos;
			pilot.stillSince = now;
		}
	}
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = pool->GetSlot(i);
		if (!car || !(car->IsCar() || car->IsBike()) || !car->pDriver)
			continue;
		Pilot &pilot = *PilotOf(car);
		int why = StillFor(car, now) < 200 ? STAND_NOT : WhyStanding(car, now);
		if (why >= STAND_BLOCKED) {
			if (!pilot.stuckSince)
				pilot.stuckSince = now;
			pilot.stuckLast = now;
		} else if (why != STAND_TRAFFIC || now - pilot.stuckLast > 3000) // somebody drove by, that's no reason to start over
			pilot.stuckSince = 0;
		pilot.stands = why;
	}
}

// ---- junctions. In the original everybody drives in at once and hopes for the best.
// Here those who would cross each other's way take turns.

struct Junction { float x, y, z, radius; bool lights; };
static Junction junctions[1024];
static int numJunctions, junctionNodes;    // made for this many road nodes
static int16 junctionOf[NUM_PATHNODES];    // by road node, -1 none

// nodes with three or more roads; those close together are one junction
static void
FindJunctions(void)
{
	junctionNodes = ThePaths.m_numCarPathNodes;
	numJunctions = 0;
	for (int i = 0; i < junctionNodes; i++)
		junctionOf[i] = -1;
	for (int i = 0; i < junctionNodes && numJunctions < ARRAY_SIZE(junctions); i++) {
		CPathNode &first = ThePaths.m_pathNodes[i];
		if (junctionOf[i] != -1 || first.numLinks < 3 || first.bWaterPath)
			continue;
		int members[12], num = 1;
		members[0] = i;
		junctionOf[i] = numJunctions;
		CVector sum = first.GetPosition();
		for (int k = i + 1; k < junctionNodes && num < ARRAY_SIZE(members); k++) {
			CPathNode &node = ThePaths.m_pathNodes[k];
			if (junctionOf[k] != -1 || node.numLinks < 3 || node.bWaterPath)
				continue;
			for (int m = 0; m < num; m++)
				if ((node.GetPosition() - ThePaths.m_pathNodes[members[m]].GetPosition()).Magnitude() < 11.0f) {
					members[num++] = k;
					junctionOf[k] = numJunctions;
					sum += node.GetPosition();
					break;
				}
		}
		Junction &j = junctions[numJunctions++];
		j.x = sum.x / num;
		j.y = sum.y / num;
		j.z = sum.z / num;
		j.radius = 7.0f;
		j.lights = false;
		for (int m = 0; m < num; m++) {
			CPathNode &node = ThePaths.m_pathNodes[members[m]];
			CVector2D d(node.GetPosition().x - j.x, node.GetPosition().y - j.y);
			j.radius = Max(j.radius, d.Magnitude() + 6.0f);
			for (int k = 0; k < node.numLinks; k++)
				if (ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[node.firstLink + k]].trafficLightType)
					j.lights = true;
		}
	}
}

// Where a car after another one makes no trouble. Counted between junctions, in metres.
#define LONG_AHEAD 100.0f      // free road in front of the speeder
#define LONG_BEHIND 50.0f      // and behind him, the police car comes from there
#define LONG_BEND 0.866f       // cosine of the most it may turn on that way
#define LONG_PLAYER 45.0f      // no junction that close to the player

// Metres from the first node through the second one to the next junction or dead end,
// no farther than asked for. 0 if the road is too narrow or winds too much.
static float
RoadWithoutJunction(int from, int to, float enough)
{
	CVector2D first(0.0f, 0.0f);
	float length = 0.0f;
	for (int steps = 0; steps < 64; steps++) {
		CPathNode &a = ThePaths.m_pathNodes[from], &b = ThePaths.m_pathNodes[to];
		int k = 0;
		while (k < a.numLinks && ThePaths.ConnectedNode(a.firstLink + k) != to)
			k++;
		if (k == a.numLinks)
			return 0.0f;
		CCarPathLink &link = ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[a.firstLink + k]];
		if (link.numLeftLanes + link.numRightLanes < 2)
			return 0.0f;
		CVector2D way(b.GetX() - a.GetX(), b.GetY() - a.GetY());
		float size = way.Magnitude();
		if (size > 0.1f) {
			way = way / size;
			if (steps == 0)
				first = way;
			else if (first.x * way.x + first.y * way.y < LONG_BEND)
				return length;
		}
		length += size;
		if (length >= enough || b.numLinks != 2)
			return length;
		int next = ThePaths.ConnectedNode(b.firstLink);
		if (next == from)
			next = ThePaths.ConnectedNode(b.firstLink + 1);
		from = to;
		to = next;
	}
	return length;
}

// a long, fairly straight road with two lanes or more, and he is well away from both ends
static bool
OnLongRoad(CVehicle *car)
{
	int nodes[3] = { (int)car->AutoPilot.m_nPrevRouteNode, (int)car->AutoPilot.m_nCurrentRouteNode, (int)car->AutoPilot.m_nNextRouteNode };
	CVector2D pos(car->GetPosition().x, car->GetPosition().y), fwd(car->GetForward().x, car->GetForward().y);
	for (int i = 0; i < 2; i++) {
		int from = nodes[i], to = nodes[i + 1];
		if (from < 0 || to < 0 || from == to || from >= ThePaths.m_numCarPathNodes || to >= ThePaths.m_numCarPathNodes)
			continue;
		CPathNode &a = ThePaths.m_pathNodes[from], &b = ThePaths.m_pathNodes[to];
		CVector2D way(b.GetX() - a.GetX(), b.GetY() - a.GetY()), d(pos.x - a.GetX(), pos.y - a.GetY());
		float size = way.Magnitude();
		if (size < 0.1f)
			continue;
		way = way / size;
		// between these two?
		float along = d.x * way.x + d.y * way.y;
		if (along < 0.0f || along > size || Abs(d.x * way.y - d.y * way.x) > 15.0f || fwd.x * way.x + fwd.y * way.y < 0.8f)
			continue;
		return RoadWithoutJunction(from, to, LONG_AHEAD + along) >= LONG_AHEAD + along
			&& RoadWithoutJunction(to, from, LONG_BEHIND + size - along) >= LONG_BEHIND + size - along;
	}
	return false;
}

static bool
AtJunction(const CVector &pos)
{
	if (junctionNodes != ThePaths.m_numCarPathNodes)
		FindJunctions();
	for (int i = 0; i < numJunctions; i++) {
		Junction &j = junctions[i];
		if (Abs(j.z - pos.z) < 15.0f && sq(j.x - pos.x) + sq(j.y - pos.y) < sq(LONG_PLAYER))
			return true;
	}
	return false;
}

// Is there a junction on the way from here to there, or at either end?
static bool
JunctionBetween(const CVector &from, const CVector &to)
{
	if (junctionNodes != ThePaths.m_numCarPathNodes)
		FindJunctions();
	CVector2D way(to.x - from.x, to.y - from.y);
	float length = Max(0.1f, way.Magnitude());
	for (int i = 0; i < numJunctions; i++) {
		Junction &j = junctions[i];
		if (Abs(j.z - to.z) > 6.0f)
			continue;
		CVector2D d(j.x - from.x, j.y - from.y);
		float along = (d.x * way.x + d.y * way.y) / length, aside = Abs(d.x * way.y - d.y * way.x) / length;
		if (along > -j.radius && along < length + j.radius + 4.0f && aside < j.radius + 4.0f)
			return true;
	}
	return false;
}

// does his way go straight on at the next node?
static bool
GoesStraight(CVehicle *car)
{
	CAutoPilot &p = car->AutoPilot;
	CCarPathLink &a = ThePaths.m_carPathLinks[p.m_nCurrentPathNodeInfo], &b = ThePaths.m_carPathLinks[p.m_nNextPathNodeInfo];
	return (a.GetDirX() * b.GetDirX() + a.GetDirY() * b.GetDirY()) * p.m_nCurrentDirection * p.m_nNextDirection > 0.8f;
}

// Called with the speed traffic allows him. Returns less if he has to wait for his turn.
float
JunctionSpeed(CVehicle *car, float speed)
{
	if (!SmartDriving || !Enabled || car->VehicleCreatedBy != RANDOM_VEHICLE || car->AutoPilot.m_nCarMission != MISSION_CRUISE)
		return speed;
	uint32 now = CTimer::GetTimeInMilliseconds();
	Pilot &pilot = *PilotOf(car);
	if (now < pilot.holdFree && pilot.holdFree - now < 20000)
		return speed;
	if (junctionNodes != ThePaths.m_numCarPathNodes)
		FindJunctions();

	CVector pos = car->GetPosition(), fwd = car->GetForward();
	float length = car->GetColModel()->boundingBox.max.y;
	int nodes[3] = { (int)car->AutoPilot.m_nPrevRouteNode, (int)car->AutoPilot.m_nCurrentRouteNode, (int)car->AutoPilot.m_nNextRouteNode };
	int which = -1;
	float room = 0.0f; // to the line
	for (int k = 0; k < 3 && which == -1; k++) {
		if (nodes[k] <= 0 || nodes[k] >= junctionNodes || junctionOf[nodes[k]] == -1)
			continue;
		Junction &j = junctions[junctionOf[nodes[k]]];
		CVector2D d(j.x - pos.x, j.y - pos.y);
		float dist = d.Magnitude();
		room = dist - length - j.radius;
		if (room > -1.5f && room < 14.0f && d.x * fwd.x + d.y * fwd.y > dist * 0.6f && Abs(j.z - pos.z) < 5.0f)
			which = junctionOf[nodes[k]];
	}
	if (which == -1)
		return speed;

	Junction &j = junctions[which];
	bool straight = GoesStraight(car), wait = false;
	uint32 patience = now - pilot.holdLast < 500 ? now - pilot.holdSince : 0;
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0 && !wait; i--) {
		CVehicle *other = pool->GetSlot(i);
		if (!other || other == car || Abs(other->GetPosition().z - j.z) > 5.0f)
			continue;
		CVector2D d(other->GetPosition().x - j.x, other->GetPosition().y - j.y);
		float dist = d.Magnitude();
		if (dist > j.radius + 16.0f)
			continue;
		Pilot &his = *PilotOf(other);
		CVector way = other->GetForward();
		float same = DotProduct2D(way, fwd);
		bool holds = now - his.holdLast < 500 && his.holdJunction == which;
		if (holds) {
			// at another line: the one who came first goes first
			if (!j.lights && same < 0.7f && !(straight && same < -0.7f && GoesStraight(other))
				&& now - his.holdSince > patience + 4000 && dist < j.radius + 7.0f)
				wait = true;
			if (wait)
				pilot.holdFor = pool->GetIndex(other);
			continue;
		}
		bool entering = now < his.enterUntil && his.enterJunction == which;
		if (dist > j.radius + 1.0f && !entering)
			continue;
		uint32 stands = StandsFor(other, now);
		if (stands > 1500) {
			// stuck in there, unless he only waits for those in front of me to clear
			// (one who is stuck won't clear, whoever waits for him)
			wait = dist < j.radius && patience < (his.stands >= STAND_DEAD ? 1500u : 9000u);
			if (wait)
				pilot.holdFor = pool->GetIndex(other);
			continue;
		}
		if (j.lights || !other->pDriver)
			continue; // who may go is up to the lights
		if (same > 0.7f || (straight && same < -0.7f && GoesStraight(other)))
			continue; // not in each other's way
		if (d.x * way.x + d.y * way.y > 2.0f && !entering && same > -0.3f && other->GetMoveSpeed().MagnitudeSqr() > sq(0.04f))
			continue; // on his way out, and not into my street
		wait = patience < 14000;
		if (wait)
			pilot.holdFor = pool->GetIndex(other);
	}
	if (!wait) {
		if (room < 5.0f) {
			pilot.enterJunction = which;
			pilot.enterUntil = now + 2500;
		}
		return speed;
	}
	if (now - pilot.holdLast > 500)
		pilot.holdSince = now;
	pilot.holdLast = now;
	pilot.holdJunction = which;
	if (now - pilot.holdSince > 16000) {
		pilot.holdFree = now + 5000; // it doesn't clear, no use waiting for ever
		return speed;
	}
	return room < 0.5f ? 0.0f : Min(speed, Sqrt(6.0f * (room - 0.3f)) * 1.2f);
}

static bool
Holding(CVehicle *car, uint32 now)
{
	return now - PilotOf(car)->holdLast < 400 && StandsFor(car, now) < 18000;
}

// Called for every car somebody would stop for. In the original two cars whose ways
// cross at a junction can wait for each other for ever, and the street behind fills up.
bool
GoesFirst(CVehicle *car, CVehicle *other)
{
	if (!SmartDriving || !Enabled || car->VehicleCreatedBy != RANDOM_VEHICLE || other == FindPlayerVehicle())
		return false;
	uint32 now = CTimer::GetTimeInMilliseconds();
	Pilot &pilot = *PilotOf(car);
	int32 handle = CPools::GetVehiclePool()->GetIndex(other);
	// that one waits at the line for his turn, turning past him is fine
	if (Holding(other, now) && !Holding(car, now) && DotProduct2D(car->GetForward(), other->GetForward()) < 0.5f)
		return !InHisWay(car, other, 0.7f);
	if (pilot.ignores == handle && now < pilot.ignoresUntil)
		return !InHisWay(car, other, 1.5f);
	pilot.heldBy = handle;
	pilot.heldAt = now;
	if (StillFor(car, now) < 400 || StillFor(other, now) < 400
		|| other->GetMoveSpeed().MagnitudeSqr() > sq(0.01f) || InHisWay(car, other, 3.0f))
		return false;
	// he stands clear of my way. Do I block his, or is it just my turn?
	if (!InHisWay(other, car, 3.0f) && car->m_randomSeed < other->m_randomSeed
		&& PilotOf(other)->stands >= STAND_BLOCKED && StillFor(car, now) < 900)
		return false;
	pilot.ignores = handle;
	pilot.ignoresUntil = now + 5000;
	return true;
}

// Is this what holds everybody up? Not if it only waits itself, unless "queue" more
// cars may be passed along with the first. "car" is the first one then.
static bool
IsBlockage(CVehicle *&car, uint32 now, int queue)
{
	if (StillFor(car, now) < 300)
		return false;
	int reason = OwnReason(car, now);
	if (reason == STAND_DEAD)
		return true;
	if (reason != STAND_NOT || (PilotOf(car)->passUntil && StillFor(car, now) < 2000))
		return false;
	CVehicle *next = CarInFront(car, 8.0f, nil);
	if (next) {
		if (queue <= 0 || !IsBlockage(next, now, queue - 1))
			return false;
		car = next;
		return true;
	}
	return StuckFor(car, now) > 1500; // he can't help himself
}

// nobody coming the other way, or up from behind, who would be there within so many seconds
static bool
RoomToPass(CVehicle *car, float seconds)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	CVector fwd = car->GetForward(), right = car->GetRight();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *other = pool->GetSlot(i);
		if (!other || other == car || other->GetMoveSpeed().MagnitudeSqr() < sq(0.03f))
			continue;
		CVector d = other->GetPosition() - car->GetPosition();
		float ahead = DotProduct2D(d, fwd), aside = Abs(DotProduct2D(d, right));
		float speed = DotProduct2D(other->GetMoveSpeed(), fwd);
		if (Abs(d.z) > 4.0f || aside > 9.0f)
			continue;
		float reach = 8.0f + Abs(speed) * 50.0f * seconds;
		if ((speed < 0.0f && ahead > -3.0f && ahead < reach)
			|| (speed > 0.0f && ahead < 4.0f && ahead > -Min(25.0f, reach * 0.7f) && aside > 1.5f))
			return false;
	}
	return true;
}

// the direction he would steer now, along the road
static float
RoadAhead(CVehicle *car)
{
	CAutoPilot &p = car->AutoPilot;
	CVector pos = car->GetPosition(), fwd = car->GetForward();
	for (int i = 0; i < 2; i++) {
		CCarPathLink &link = ThePaths.m_carPathLinks[i ? p.m_nNextPathNodeInfo : p.m_nCurrentPathNodeInfo];
		float side = ((i ? p.m_nNextLane : p.m_nCurrentLane) + link.OneWayLaneOffset()) * LANE_WIDTH * (i ? p.m_nNextDirection : p.m_nCurrentDirection);
		float dx = link.GetX() + side * link.GetDirY() - pos.x, dy = link.GetY() - side * link.GetDirX() - pos.y;
		if (sq(dx) + sq(dy) > sq(4.0f)) // may well be behind him
			return Atan2(dy, dx);
	}
	return Atan2(fwd.y, fwd.x);
}

static void
BeginPass(CVehicle *car, Pilot &pilot, CVehicle *other, uint32 now)
{
	if (car->GetStatus() == STATUS_SIMPLE)
		ToRealPhysics(car);
	pilot.passing = CPools::GetVehiclePool()->GetIndex(other);
	pilot.passUntil = now + (other == car ? 10000 : 20000);
	pilot.blocked = 0;
	pilot.rolled = pilot.next = now;
	pilot.was = car->GetPosition();
	if (other == car) {
		if ((pilot.was - pilot.triedAt).MagnitudeSqr2D() > sq(15.0f))
			pilot.tries = 0;
		if (pilot.tries++ == 0)
			pilot.triedAt = pilot.was;
	}
	pilot.oldSpeed = car->AutoPilot.m_nCruiseSpeed;
	car->AutoPilot.m_nCruiseSpeed = Clamp(car->AutoPilot.m_nCruiseSpeed, 6, 10);
	car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	if (car->AutoPilot.m_nTempAction == TEMPACT_WAIT)
		car->AutoPilot.m_nTempAction = TEMPACT_NONE;
}

// Everybody waits for somebody else, in a circle or for one who doesn't dare cross?
// Then one of them has to go first: true if that can be this one.
static bool
Gridlocked(CVehicle *car, uint32 now)
{
	CVehicle *line[10], *next = car;
	int num = 0;
	while (next) {
		if (!next->pDriver || (PilotOf(next)->passUntil && StillFor(next, now) < 2000)
			|| OwnReason(next, now) != STAND_NOT || StillFor(next, now) < 400)
			return false; // that one will move, or has a reason not to
		for (int i = 0; i < num; i++)
			if (line[i] == next)
				return i <= 2; // a circle, with him in it or close to it?
		if (num == ARRAY_SIZE(line))
			return false;
		line[num++] = next;
		next = CarInFront(next, 6.0f, nil);
	}
	return num <= 3;
}

// nobody else near is sorting himself out right now
static bool
FirstToGo(CVehicle *car)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *other = pool->GetSlot(i);
		if (other && other != car && other->pDriver && PilotOf(other)->passUntil
			&& StillFor(other, CTimer::GetTimeInMilliseconds()) < 1500
			&& (other->GetPosition() - car->GetPosition()).MagnitudeSqr() < sq(11.0f))
			return false;
	}
	return true;
}

static void
EndPass(CVehicle *car, Pilot &pilot, uint32 now)
{
	pilot.passUntil = 0;
	pilot.passNext = now + 500;
	pilot.backing = pilot.inLine = false;
	// unless something has scared him in the meantime
	if (car->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS && car->AutoPilot.m_nCruiseSpeed <= 10) {
		car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		car->AutoPilot.m_nCruiseSpeed = pilot.oldSpeed;
	}
}

// Ordinary drivers stand behind a stopped car for ever. Now the first one behind it
// goes round when the way is free. Nobody jumps a queue at the lights.
// He has missed the point he was steering for, or was let go somewhere beside the road.
// The original keeps turning after it at full lock until it hits a wall. Looks for a
// stretch of road that lies ahead and can be seen from here; or else one behind him.
static bool
FindRoadAgain(CVehicle *car)
{
	CVector pos = car->GetPosition(), fwd = car->GetForward();
	float best[2] = { 1.0e6f, 1.0e6f };
	int from[2], to[2], conn[2];
	CVector eye = pos + CVector(0.0f, 0.0f, 0.4f);
	for (int a = 0; a < ThePaths.m_numCarPathNodes; a++) {
		CPathNode &node = ThePaths.m_pathNodes[a];
		if (node.bWaterPath || node.bDisabled || (node.GetPosition() - pos).MagnitudeSqr() > sq(55.0f))
			continue;
		for (int k = 0; k < node.numLinks; k++) {
			int b = ThePaths.ConnectedNode(node.firstLink + k), dir = a >= b ? 1 : -1;
			CCarPathLink &link = ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[node.firstLink + k]];
			if (ThePaths.m_pathNodes[b].bDisabled)
				continue;
			// the wrong way up a one-way street if need be, better than not at all
			bool wrong = (dir == 1 ? link.numLeftLanes : link.numRightLanes) <= 0;
			float side = link.OneWayLaneOffset() * LANE_WIDTH * dir;
			CVector at(link.GetX() + side * link.GetDirY(), link.GetY() - side * link.GetDirX(),
				(node.GetZ() + ThePaths.m_pathNodes[b].GetZ()) * 0.5f);
			CVector d = at - pos;
			float dist = d.Magnitude2D();
			if (dist < 5.0f || dist > 45.0f || Abs(d.z) > 4.0f)
				continue;
			float ahead = DotProduct2D(d, fwd) / dist, along = (link.GetDirX() * fwd.x + link.GetDirY() * fwd.y) * dir;
			int group = ahead > 0.35f ? 0 : 1;
			if (wrong && (group || along < 0.6f))
				continue;
			float cost = dist + 14.0f * (1.0f - ahead) + 9.0f * (1.0f - along) + (wrong ? 30.0f : 0.0f);
			at.z += 1.3f;
			if (cost < best[group] && CWorld::GetIsLineOfSightClear(eye, at, true, false, false, false, false, false, false)
				&& (!car->bIsLawEnforcer || OpenWay(car, at))) { // those get to terraces and behind low walls
				best[group] = cost;
				from[group] = a;
				to[group] = b;
				conn[group] = node.firstLink + k;
			}
		}
	}
	int g = best[0] < 1.0e6f ? 0 : 1;
	if (best[g] >= 1.0e6f)
		return false;
	CAutoPilot &p = car->AutoPilot;
	p.m_nCurrentRouteNode = from[g];
	p.m_nNextRouteNode = to[g];
	p.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[conn[g]];
	p.m_nNextDirection = from[g] >= to[g] ? 1 : -1;
	p.m_nCurrentLane = p.m_nNextLane = 0;
	int mission = p.m_nCarMission, temp = p.m_nTempAction;
	CCarCtrl::PickNextNodeRandomly(car); // makes that one the current stretch and adds the next
	p.m_nCarMission = mission;
	p.m_nTempAction = temp;
	return true;
}

static void
WatchForMissedPoints(CVehicle *car, Pilot &pilot, uint32 now)
{
	CAutoPilot &p = car->AutoPilot;
	if (pilot.home || IsChasing(car) || car->GetStatus() != STATUS_PHYSICS || p.m_nCarMission != MISSION_CRUISE || car->VehicleCreatedBy != RANDOM_VEHICLE
		|| p.m_nCruiseSpeed == 0 || p.m_nTempAction != TEMPACT_NONE) {
		pilot.missedSince = 0;
		return;
	}
	CCarPathLink &link = ThePaths.m_carPathLinks[p.m_nCurrentPathNodeInfo];
	float side = (p.m_nCurrentLane + link.OneWayLaneOffset()) * LANE_WIDTH * p.m_nCurrentDirection;
	CVector2D d(link.GetX() + side * link.GetDirY() - car->GetPosition().x, link.GetY() - side * link.GetDirX() - car->GetPosition().y);
	float dist = d.Magnitude(), ahead = d.x * car->GetForward().x + d.y * car->GetForward().y;
	// or it is right there, but on the other side of a wall
	bool pushing = pilot.stands == STAND_STUCK && StuckFor(car, now) > 1200
		&& !CarInFront(car, 6.0f, nil);
	if (!pushing && (dist < 4.0f || (ahead > 0.0f && dist < 70.0f))) {
		pilot.missedSince = 0;
		return;
	}
	if (!pilot.missedSince)
		pilot.missedSince = now;
	if ((int32)(now - pilot.missedSince) < 400)
		return;
	pilot.missedSince = now + 4000; // give him time to get there
	// he sees none? Police cars know the way they came
	if (!FindRoadAgain(car) && car->bIsLawEnforcer && car->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS)
		GoHome(car);
}

enum { WHY_NOTHING, WHY_NOT_READY, WHY_FULL_JUNCTION, WHY_LIGHT, WHY_QUEUE, WHY_OTHERS_FIRST, WHY_NO_WAY, WHY_TRAFFIC, WHY_GOES };

static void
PassBlockage(uint32 now)
{
	static uint32 last;
	if (now - last < 100)
		return;
	last = now;
	UpdateStanding(now);
	int plans = 0;
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = pool->GetSlot(i);
		if (!car || !(car->IsCar() || car->IsBike()) || !car->pDriver)
			continue;
		Pilot &pilot = *PilotOf(car);
		if (SmartDriving)
			WatchForMissedPoints(car, pilot, now);
		if (pilot.passUntil) {
			CVehicle *other = pool->GetAt(pilot.passing);
			CVector d = other ? other->GetPosition() - car->GetPosition() : CVector(0.0f, 0.0f, 0.0f);
			bool behind = !other || DotProduct2D(d, car->GetForward())
				< -(car->GetColModel()->boundingBox.max.y + other->GetColModel()->boundingBox.max.y + 1.0f);
			if (behind || now >= pilot.passUntil || d.MagnitudeSqr2D() > sq(35.0f) || !SmartDriving
				|| car->AutoPilot.m_nCarMission != MISSION_CRUISE || car->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_AVOID_CARS)
				EndPass(car, pilot, now);
			continue;
		}
		uint32 stuck = StuckFor(car, now);
		// with nothing in front he may just be starting up
		bool ready = stuck >= (pilot.stands == STAND_STUCK ? 500u : 200u);
		if (!ready)
			pilot.why = WHY_NOTHING;
		else if (now >= pilot.passNext)
			pilot.why = Holding(car, now) ? WHY_FULL_JUNCTION : WHY_NOT_READY;
		if (!SmartDriving || now < pilot.passNext || !ready || car->VehicleCreatedBy != RANDOM_VEHICLE
			|| car->AutoPilot.m_nCarMission != MISSION_CRUISE
			|| (car->AutoPilot.m_nTempAction != TEMPACT_NONE && car->AutoPilot.m_nTempAction != TEMPACT_WAIT)
			|| (car->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_STOP_FOR_CARS
				&& car->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_SLOW_DOWN_FOR_CARS)
			|| (car->GetStatus() != STATUS_SIMPLE && car->GetStatus() != STATUS_PHYSICS)
			|| !Ours(car->pDriver) || car->pDriver->m_nPedState != PED_DRIVING || car->m_nNumGettingIn
			|| car->m_nGettingOutFlags || IsCrewCar(car) || IsHeldUp(car) || InEvent(car))
			continue;
		if (Holding(car, now)) {
			// he waits for one who waits for him
			pilot.holdFree = now + 4000;
			pilot.passNext = now + 500;
			continue;
		}
		if (++plans > 2)
			continue; // a lot of work, the others a moment later
		pilot.passNext = now + 250;
		pilot.why = WHY_QUEUE;
		bool person = car->AutoPilot.m_nTempAction == TEMPACT_WAIT; // stands in front of him and won't move
		if (pilot.stands == STAND_STUCK && (person || Gridlocked(car, now))) {
			pilot.why = WHY_OTHERS_FIRST;
			if (stuck < 1500 && !FirstToGo(car))
				continue;
			pilot.why = WHY_GOES;
			CVector pos = car->GetPosition(), fwd = car->GetForward();
			Pose here = { pos.x, pos.y, Atan2(fwd.y, fwd.x) };
			float goal = RoadAhead(car);
			FindBlocks(car, nil, false);
			Body body = PrepareCar(car);
			pilot.shift = pilot.steer = 0.0f;
			pilot.backs = pilot.numDead = 0;
			bool round = Abs(CGeneral::LimitRadianAngle(here.h - goal)) > 1.9f;
			Arc best = BestCurve(car, here, body, goal, 0.0f, round ? 9 : 16, pilot, true);
			if (best.free >= (round ? 5.0f : 9.0f) || PlanBack(car, here, body, false, goal, best.free, pilot, now)) {
				BeginPass(car, pilot, car, now);
				continue;
			}
			if (MakeRoom(car, now))
				continue;
			pilot.why = WHY_NO_WAY;
		}
		CVehicle *other = CarInFront(car, 9.0f, nil);
		if (!other)
			other = WaitsFor(car, now); // sticks out into his lane
		// those behind somebody who doesn't dare wait a bit longer, then pass him too
		int queue = stuck > 1000 ? 3 : 0;
		if (!other || !IsBlockage(other, now, queue))
			continue;
		// less and less picky
		if (!RoomToPass(car, stuck > 5000 ? 1.0f : stuck > 2500 ? 2.0f : 3.5f)) {
			pilot.why = WHY_TRAFFIC;
			continue;
		}

		CVector pos = car->GetPosition(), fwd = car->GetForward();
		Pose here = { pos.x, pos.y, Atan2(fwd.y, fwd.x) };
		FindBlocks(car, nil, false);
		Body body = PrepareCar(car);
		pilot.shift = 0.0f;
		pilot.steer = 0.0f;
		pilot.backs = pilot.numDead = 0;
		Arc best = BestCurve(car, here, body, here.h, 0.0f, PILOT_PATH, pilot, true);
		// has to reach past the front of it
		float past = DotProduct2D(other->GetPosition() - pos, fwd) + other->GetColModel()->boundingBox.max.y + 3.0f;
		if (past > PILOT_PATH - 2.0f)
			continue;
		pilot.why = WHY_GOES;
		if (best.free < past
			&& !PlanBack(car, here, body, false, here.h, best.free, pilot, now)) {
			if (MakeRoom(car, now)) {
				pilot.passing = pool->GetIndex(other);
				pilot.passUntil = now + 25000;
			} else
				pilot.why = WHY_NO_WAY;
			continue;
		}
		BeginPass(car, pilot, other, now);
	}
}

// Wedged in between walls, nothing helped. The original only clears away cars that stand
// quite still, these keep pushing.
bool
Hopeless(CVehicle *car)
{
	if (!SmartDriving || !Enabled || car->VehicleCreatedBy != RANDOM_VEHICLE)
		return false;
	Pilot &pilot = *PilotOf(car);
	// a truck too long for the corner gets nowhere either, back and forth all the time
	return pilot.why == WHY_NO_WAY && StandsFor(car, CTimer::GetTimeInMilliseconds()) > 12000
		|| pilot.tries >= 3 && (car->GetPosition() - pilot.triedAt).MagnitudeSqr2D() < sq(15.0f);
}

// debug menu: writes what is drawn around the camera into picturecheck.txt, for surfaces that
// should not be there. "BOTH" is a far model that is drawn although its near one is there too.
void
PictureCheck(void)
{
	FILE *f = fopen("picturecheck.txt", "a");
	if (!f)
		return;
	CVector cam = TheCamera.GetPosition(), fwd = TheCamera.GetForward(), me = FindPlayerCoors();
	fprintf(f, "---- %02d:%02d player %.1f %.1f %.1f camera %.1f %.1f %.1f looks %.3f %.3f %.3f fov %.1f, streaming %d of %d MB\n",
		CClock::GetHours(), CClock::GetMinutes(), me.x, me.y, me.z, cam.x, cam.y, cam.z, fwd.x, fwd.y, fwd.z, CDraw::GetFOV(),
		(int)(CStreaming::ms_memoryUsed >> 20), (int)(CStreaming::ms_memoryAvailable >> 20));
	int count = 0;
	for (int level = 0; level < NUM_LEVELS; level++)
		for (CPtrNode *node = CWorld::GetBigBuildingList((eLevelName)level).first; node; node = node->next) {
			CEntity *e = (CEntity*)node->item;
			CBaseModelInfo *base = CModelInfo::GetModelInfo(e->GetModelIndex());
			if (!base || !base->IsSimple())
				continue;
			CSimpleModelInfo *mi = (CSimpleModelInfo*)base, *twin = mi->GetRelatedModel();
			float dist = (e->GetPosition() - cam).Magnitude();
			if (dist > 300.0f)
				continue;
			bool drawn = !e->bOffscreen && e->m_rwObject;
			count++;
			fprintf(f, "far %s %d at %.1f %.1f %.1f, %.0f m, drawn %d alpha %d, hidden below %.0f m, near one %s loaded %d alpha %d%s\n",
				mi->GetModelName(), e->GetModelIndex(), e->GetPosition().x, e->GetPosition().y, e->GetPosition().z, dist, (int)drawn,
				(int)mi->m_alpha, twin ? mi->GetNearDistance() : 0.0f, twin ? twin->GetModelName() : "-",
				twin ? (int)(twin->GetRwObject() != nil) : 0, twin ? (int)twin->m_alpha : 0,
				drawn && twin && twin->GetRwObject() && dist < mi->GetNearDistance() ? " BOTH" : drawn && twin && !twin->GetRwObject() ? " NEAR ONE MISSING" : "");
		}
	for (int i = 0; i < CRenderer::GetNumVisibleEntities(); i++) {
		CEntity *e = CRenderer::GetVisibleEntity(i);
		if (!e || (e->GetPosition() - cam).MagnitudeSqr() > sq(120.0f))
			continue;
		count++;
		fprintf(f, "%s %s %d at %.1f %.1f %.1f, %.0f m\n", e->IsVehicle() ? "vehicle" : e->IsPed() ? "ped" : e->IsObject() ? "object" : "map",
			CModelInfo::GetModelInfo(e->GetModelIndex())->GetModelName(), e->GetModelIndex(), e->GetPosition().x, e->GetPosition().y,
			e->GetPosition().z, (e->GetPosition() - cam).Magnitude());
	}
	fclose(f);
	static char text[64];
	sprintf(text, "Wrote %d things to picturecheck.txt", count);
	TowSays(text, true);
}

// debug menu: writes what the cars around you are up to into carcheck.txt
void
CarCheck(void)
{
	static const char *missions[] = { "none", "cruise", "ramplayer far", "ramplayer close", "blockplayer far", "blockplayer close" };
	FILE *f = fopen("carcheck.txt", "a");
	if (!f)
		return;
	uint32 now = CTimer::GetTimeInMilliseconds();
	CVector me = FindPlayerCoors();
	fprintf(f, "---- %02d:%02d at %.1f %.1f %.1f, road event %d cab %d crime %d accident %d\n", CClock::GetHours(), CClock::GetMinutes(),
		me.x, me.y, me.z, road.stage, cab.stage, crime.kind, accident.stage);
	CVehiclePool *pool = CPools::GetVehiclePool();
	int count = 0;
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = pool->GetSlot(i);
		if (!car || (car->GetPosition() - me).MagnitudeSqr() > sq(60.0f))
			continue;
		CAutoPilot &p = car->AutoPilot;
		CVector pos = car->GetPosition(), fwd = car->GetForward();
		int32 handle = pool->GetIndex(car);
		CVehicle *front = CarInFront(car, 9.0f, nil);
		Pilot &pilot = *PilotOf(car);
		count++;
		fprintf(f, "car %d model %d at %.1f %.1f %.1f heading %.0f, %.0f m away, speed %.1f m/s, health %.0f\n", handle, car->GetModelIndex(),
			pos.x, pos.y, pos.z, RADTODEG(Atan2(-fwd.x, fwd.y)), (pos - me).Magnitude(), car->GetMoveSpeed().Magnitude() * 50.0f, car->m_fHealth);
		fprintf(f, "  status %d createdby %d mission %d %s style %d speed %d temp %d for %d ms, stands %d s, static %d engine %d claimed %d\n",
			car->GetStatus(), car->VehicleCreatedBy, p.m_nCarMission, p.m_nCarMission < ARRAY_SIZE(missions) ? missions[p.m_nCarMission] : "",
			p.m_nDrivingStyle, p.m_nCruiseSpeed, p.m_nTempAction, (int)(p.m_nTimeTempAction - now), (int)(now - p.m_nTimeToStartMission) / 1000,
			(int)car->GetIsStatic(), (int)car->bEngineOn, (int)(claims[(handle >> 8) % NUMVEHICLES] == handle));
		fprintf(f, "  gas %.2f brake %.2f steer %.2f handbrake %d, light %d red %d bridge %d, in front %d, event %d tow %d held up %d\n",
			car->m_fGasPedal, car->m_fBrakePedal, car->m_fSteerAngle, (int)car->bIsHandbrakeOn,
			(int)CTrafficLights::ShouldCarStopForLight(car, true), (int)CTrafficLights::ShouldCarStopForLight(car, false),
			(int)CTrafficLights::ShouldCarStopForBridge(car), front ? pool->GetIndex(front) : -1, (int)InEvent(car),
			(int)(TowOn(car) != nil), (int)IsHeldUp(car));
		fprintf(f, "  nodes %d>%d>%d links %d>%d lane %d>%d dir %d>%d", p.m_nPrevRouteNode, p.m_nCurrentRouteNode, p.m_nNextRouteNode,
			(int)p.m_nCurrentPathNodeInfo, (int)p.m_nNextPathNodeInfo, p.m_nCurrentLane, p.m_nNextLane, p.m_nCurrentDirection, p.m_nNextDirection);
		if (pilot.steered == now || pilot.passUntil)
			fprintf(f, ", pilot limit %.1f shift %.1f backing %d backs %d blocked %d ms passing %d", pilot.limit, pilot.shift, (int)pilot.backing,
				pilot.backs, pilot.blocked ? (int)(now - pilot.blocked) : 0, pilot.passUntil ? pilot.passing : -1);
		static const char *whys[] = { "", "not ready", "waits for a full junction", "light", "in a queue", "lets others sort it out",
			"finds no way out", "traffic coming", "goes" };
		fprintf(f, ", on this spot %d s %s", (int)StandsFor(car, now) / 1000, whys[pilot.why]);
		CPed *d = car->pDriver;
		if (d)
			fprintf(f, "\n  driver type %d state %d objective %d ours %d", d->m_nPedType, d->m_nPedState, d->m_objective, (int)Ours(d));
		fprintf(f, "%s\n", d ? "" : ", no driver");
	}
	fclose(f);
	static char text[64];
	sprintf(text, "Wrote %d cars to carcheck.txt", count);
	TowSays(text, true);
}

// debug menu
void
ToggleDriving(void)
{
	SmartDriving = !SmartDriving;
	TowSays(SmartDriving ? "Smart driving on." : "Smart driving off, everybody drives like in the original.", true);
}

static void ResetChases(void);

static void
ResetRoadside(void)
{
	memset(speeders, 0, sizeof(speeders));
	ResetChases();
	ResetRoadEvent();
	ResetCab();
}

static void UpdateTracks(void);

// every frame
static void
UpdateRoadside(uint32 now)
{
	if (!Enabled || !FindPlayerPed()) {
		if (road.stage != RD_IDLE)
			AbortRoadEvent(now);
		if (cab.stage != CAB_NONE)
			FinishCab(now, false);
		return;
	}
	UpdateTracks();
	UpdateSpeeders(now);
	UpdateIdleDrivers(now);
	PassBlockage(now);
	UpdateRoadEvent(now);
	UpdateCab(now);
	bool quiet = !CTheScripts::IsPlayerOnAMission() && !CGame::IsInInterior() && HurricaneStrength() < 0.2f;

	if (road.stage == RD_IDLE) {
		if (road.asked) {
			if (now >= road.retry) {
				road.retry = now + 500;
				bool made = road.askedStop ? StartStop(8.0f, 70.0f, now) : StartBreakdown(8.0f, 60.0f, now);
				if (made)
					TowSays(road.askedStop ? "Police after a speeder nearby." : "A car near you is breaking down.", true);
				else if (now >= road.asked)
					TowSays(road.askedStop ? "No speeder here. They need a long road without junctions, stand by one and try again."
						: "No suitable car in traffic. Stand by a straight road and try again.", true);
				if (made || now >= road.asked)
					road.asked = 0;
			}
		} else if (!road.next)
			road.next = now + 90000;
		else if (now >= road.next && quiet) {
			road.next = now + 3000;
			bool stop = (CGeneral::GetRandomNumber() & 1) != 0;
			if (!TrafficStops)
				stop = false;
			else if (!Breakdowns)
				stop = true;
			if (stop && TrafficStops && FindPlayerPed()->m_pWanted->GetWantedLevel() == 0)
				StartStop(15.0f, 65.0f, now);
			else if (!stop && Breakdowns)
				StartBreakdown(14.0f, 55.0f, now);
		}
	}

	if (cab.stage == CAB_NONE && now >= cab.next) {
		cab.next = now + 1000;
		if (cab.asked) {
			bool made = StartHail(now);
			if (made)
				TowSays("Somebody is hailing a taxi nearby.", true);
			else if (now >= cab.asked)
				TowSays("No empty taxi in the lane next to somebody. Try where taxis pass.", true);
			if (made || now >= cab.asked)
				cab.asked = 0;
		} else if (TaxiPickups && quiet)
			StartHail(now);
	}
}

static void
AskRoadEvent(bool stop)
{
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (!Enabled || !FindPlayerPed())
		return;
	if (road.stage != RD_IDLE)
		AbortRoadEvent(now);
	road.asked = now + 15000;
	road.askedStop = stop;
	road.retry = 0;
}

// debug menu
void
TrafficStopNow(void)
{
	AskRoadEvent(true);
}

void
BreakdownNow(void)
{
	AskRoadEvent(false);
}

void
TaxiNow(void)
{
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (!Enabled || !FindPlayerPed())
		return;
	if (cab.stage != CAB_NONE)
		FinishCab(now, false);
	cab.asked = now + 20000;
	cab.next = 0;
}
