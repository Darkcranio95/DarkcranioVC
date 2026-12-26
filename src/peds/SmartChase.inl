// Car chases. The game's own chasers drive at a point of the road network, and once they are
// near enough straight at the other car, whatever is in between. A point missed at speed is
// circled for ever, and a hotel in between is driven into. Here a chaser
//   - drives straight at the other one only if the way there is really open
//   - or else follows the track he has left
//   - or else takes the streets, as far ahead as can be seen from the car
//   - and when he sees none of that, goes back the way he came
// The speeder he is after takes the streets the same way.
// Included after SmartRoad.inl, inside namespace SmartAI.

#define TRACK_POINTS 48
#define TRACK_STEP 3.0f        // m
#define CHASE_WAY 14
#define CHASERS 12
#define CHASE_SEES 45.0f       // m

// where a car has been
struct Track {
	int32 car;
	int num;                   // all in all, only the last ones are kept
	CVector point[TRACK_POINTS];
};
static Track tracks[NUMVEHICLES];

enum { CHASE_NOTHING, CHASE_DIRECT, CHASE_TRACK, CHASE_ROUTE, CHASE_BACK };

struct Chaser {
	int32 car;
	uint32 used, look, route, lost; // lost: sees no way at all since then
	int how;
	CVector spot;
	float fast;                // m/s he dares
	CVector way[CHASE_WAY];
	int points, at;
	int back;                  // point of his own track, + 1
	int from, to;              // the end of the way in the road network
	uint32 farSince, backUntil;
};
static Chaser chasers[CHASERS];

static Track*
TrackOf(CVehicle *car)
{
	int32 handle = CPools::GetVehiclePool()->GetIndex(car);
	Track &track = tracks[(handle >> 8) % NUMVEHICLES];
	if (track.car != handle) {
		track.car = handle;
		track.num = 0;
	}
	return &track;
}

static void
LeaveTrack(CVehicle *car)
{
	Track &track = *TrackOf(car);
	CVector pos = car->GetPosition();
	if (track.num) {
		float d = (pos - track.point[(track.num - 1) % TRACK_POINTS]).MagnitudeSqr();
		if (d < sq(TRACK_STEP))
			return;
		if (d > sq(30.0f))
			track.num = 0; // put somewhere else
	}
	if (track.num > 1000000)
		track.num -= TRACK_POINTS * 1000;
	track.point[track.num++ % TRACK_POINTS] = pos;
}

static Chaser*
ChaserOf(CVehicle *car, bool make)
{
	int32 handle = CPools::GetVehiclePool()->GetIndex(car);
	uint32 now = CTimer::GetTimeInMilliseconds();
	Chaser *oldest = chasers;
	for (int i = 0; i < CHASERS; i++) {
		if (chasers[i].car == handle && now - chasers[i].used < 3000)
			return &chasers[i];
		if (chasers[i].used < oldest->used)
			oldest = &chasers[i];
	}
	if (!make)
		return nil;
	memset(oldest, 0, sizeof(*oldest));
	oldest->car = handle;
	oldest->used = now;
	return oldest;
}

// Can a car drive straight from here to there? No wall, no drop, no terrace in between.
static bool
OpenWay(CVehicle *car, const CVector &to)
{
	CVector from = car->GetPosition(), d = to - from;
	float length = d.Magnitude2D(), wide = car->GetColModel()->boundingBox.max.x * 0.9f;
	if (length < 2.0f)
		return Abs(d.z) < 2.0f;
	if (Abs(d.z) > 2.0f + length * 0.4f)
		return false;
	CVector side(-d.y / length * wide, d.x / length * wide, 0.0f), low(0.0f, 0.0f, 0.1f), high(0.0f, 0.0f, 1.0f);
	CVector end = to - d * (Min(1.0f, length * 0.3f) / length);
	if (!CWorld::GetIsLineOfSightClear(from + high, end + high, true, false, false, false, false, false, false)
		|| !CWorld::GetIsLineOfSightClear(from + side + low, end + side + low, true, false, false, false, false, false, false)
		|| !CWorld::GetIsLineOfSightClear(from - side + low, end - side + low, true, false, false, false, false, false, false))
		return false;
	int steps = (int)(length / 1.5f) + 1;
	float last = 0.0f;
	for (int i = 0; i <= steps; i++) {
		CVector at = from + d * ((float)i / steps);
		CColPoint point;
		CEntity *ground = nil;
		if (!CWorld::ProcessVerticalLine(at + high, at.z - 4.0f, point, ground, true, false, false, false, false, false, nil))
			return false;
		if (i && Abs(point.point.z - last) > 0.65f)
			return false;
		last = point.point.z;
	}
	return true;
}

// the middle of the right lane between two neighbours in the road network
static bool
LanePoint(int from, int to, CVector &at)
{
	CPathNode &a = ThePaths.m_pathNodes[from];
	for (int k = 0; k < a.numLinks; k++)
		if (ThePaths.ConnectedNode(a.firstLink + k) == to) {
			CCarPathLink &link = ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[a.firstLink + k]];
			int dir = from >= to ? 1 : -1;
			float side = link.OneWayLaneOffset() * LANE_WIDTH * dir;
			at.x = link.GetX() + side * link.GetDirY();
			at.y = link.GetY() - side * link.GetDirX();
			at.z = (a.GetZ() + ThePaths.m_pathNodes[to].GetZ()) * 0.5f + 1.0f;
			return true;
		}
	return false;
}

static void
PlanRoute(CVehicle *car, Chaser &c, const CVector &target)
{
	CPathNode *nodes[CHASE_WAY];
	int16 count = 0;
	c.points = c.at = 0;
	ThePaths.DoPathSearch(PATH_CAR, car->GetPosition(), -1, target, nodes, &count, CHASE_WAY, car, nil, 999999.9f, -1);
	for (int i = 0; i + 1 < count; i++) {
		CVector at;
		if (LanePoint(nodes[i] - ThePaths.m_pathNodes, nodes[i + 1] - ThePaths.m_pathNodes, at))
			c.way[c.points++] = at;
	}
	if (count > 0 && c.points < CHASE_WAY) {
		c.way[c.points] = nodes[count - 1]->GetPosition();
		c.way[c.points++].z += 1.0f;
	}
}

// the one who flees: any street that doesn't lead back or to a dead end, rather away from the other car
static void
ExtendWay(CVehicle *car, Chaser &c, const CVector &hunter)
{
	if (c.at > 3) {
		for (int i = c.at - 1; i < c.points; i++)
			c.way[i - c.at + 1] = c.way[i];
		c.points -= c.at - 1;
		c.at = 1;
	}
	while (c.points < CHASE_WAY) {
		CPathNode &node = ThePaths.m_pathNodes[c.to], &before = ThePaths.m_pathNodes[c.from];
		int best = -1;
		float bestScore = -1000.0f;
		CVector2D along(node.GetX() - before.GetX(), node.GetY() - before.GetY());
		float a = Max(0.1f, along.Magnitude());
		for (int k = 0; k < node.numLinks; k++) {
			int next = ThePaths.ConnectedNode(node.firstLink + k);
			CPathNode &there = ThePaths.m_pathNodes[next];
			CCarPathLink &link = ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[node.firstLink + k]];
			CVector2D way(there.GetX() - node.GetX(), there.GetY() - node.GetY());
			float b = Max(0.1f, way.Magnitude()), score = (CGeneral::GetRandomNumber() & 127) / 64.0f;
			if (next == c.from)
				score -= 50.0f;
			if (there.bDisabled || there.bWaterPath || (c.to >= next ? link.numLeftLanes : link.numRightLanes) <= 0)
				score -= 20.0f;
			if (there.numLinks < 2)
				score -= 10.0f;
			score += (along.x * way.x + along.y * way.y) / (a * b) * 1.5f; // sharp turns cost him his lead
			if ((node.GetPosition() - hunter).MagnitudeSqr2D() < sq(80.0f)
				&& (hunter.x - node.GetX()) * way.x + (hunter.y - node.GetY()) * way.y > 0.0f)
				score -= 3.0f;
			if (score > bestScore) {
				bestScore = score;
				best = next;
			}
		}
		CVector at;
		if (best == -1 || !LanePoint(c.to, best, at))
			return;
		c.way[c.points++] = at;
		c.from = c.to;
		c.to = best;
	}
}

// How fast at the bends that come? "way" are the next spots, the first one is where he steers for.
static float
BendSpeed(CVehicle *car, const CVector *way, int count)
{
	CVector pos = car->GetPosition(), fwd = car->GetForward();
	CVector2D before(way[0].x - pos.x, way[0].y - pos.y);
	float dist = before.Magnitude(), fast = 100.0f;
	if (dist > 0.1f) {
		float turn = Abs(CGeneral::LimitRadianAngle(Atan2(before.y, before.x) - Atan2(fwd.y, fwd.x)));
		if (turn > 0.35f)
			fast = Max(7.0f, 20.0f - turn * 9.0f);
	}
	for (int i = 0; i + 1 < count && i < 4 && dist < 80.0f; i++) {
		CVector2D next(way[i + 1].x - way[i].x, way[i + 1].y - way[i].y);
		float l = next.Magnitude();
		if (l < 1.0f)
			continue;
		if (before.Magnitude() > 1.0f) {
			float turn = Abs(CGeneral::LimitRadianAngle(Atan2(next.y, next.x) - Atan2(before.y, before.x)));
			if (turn > 0.2f) {
				float corner = Sqrt(7.0f * 8.0f / Tan(Min(turn * 0.5f, 1.3f)));
				fast = Min(fast, Sqrt(sq(Max(7.0f, corner)) + 9.0f * Max(0.0f, dist - 4.0f)));
			}
		}
		before = next;
		dist += l;
	}
	return fast;
}

// Along the points of a way: to the farthest one he can see. False if he sees none.
static bool
FollowWay(CVehicle *car, Chaser &c)
{
	CVector pos = car->GetPosition(), fwd = car->GetForward();
	int best = -1;
	for (int i = Min(c.points, c.at + 5) - 1; i >= c.at; i--) {
		CVector d = c.way[i] - pos;
		float dist = d.Magnitude2D();
		if (dist > CHASE_SEES && i > c.at)
			continue;
		// passed it already
		if (dist < 7.0f && i + 1 < c.points)
			continue;
		if (dist < 25.0f && i + 1 < c.points && DotProduct2D(d, c.way[i + 1] - c.way[i]) < 0.0f && DotProduct2D(d, fwd) < 0.0f)
			continue;
		if (OpenWay(car, c.way[i])) {
			best = i;
			break;
		}
	}
	if (best == -1)
		return false;
	c.at = best;
	c.spot = c.way[best];
	c.fast = BendSpeed(car, &c.way[best], c.points - best);
	return true;
}

// The way he came, point by point. He has driven there, so it is a way even if he can't see
// that because he stands against a wall. Cuts corners where the way is open.
static bool
GoBack(CVehicle *car, Chaser &c)
{
	Track &track = *TrackOf(car);
	int first = Max(0, track.num - TRACK_POINTS);
	if (track.num < 3)
		return false;
	if (c.back <= first || c.back > track.num)
		c.back = track.num;
	#define TRACK_DIST(i) (track.point[(i) % TRACK_POINTS] - car->GetPosition()).Magnitude2D()
	while (c.back - 1 > first && TRACK_DIST(c.back - 1) < 5.0f)
		c.back--;
	if (c.back - 1 == first && TRACK_DIST(first) < 5.0f)
		return false; // that was all
	for (int i = Max(first, c.back - 6); i < c.back - 1; i++)
		if (TRACK_DIST(i) > 5.0f && TRACK_DIST(i) < 14.0f && OpenWay(car, track.point[i % TRACK_POINTS])) {
			c.back = i + 1;
			break;
		}
	#undef TRACK_DIST
	c.spot = track.point[(c.back - 1) % TRACK_POINTS];
	c.fast = 9.0f;
	return true;
}

static bool
FollowTrack(CVehicle *car, Chaser &c, CVehicle *target)
{
	Track &track = *TrackOf(target);
	int first = Max(0, track.num - TRACK_POINTS);
	for (int i = track.num - 1; i >= first; i -= 3) {
		CVector at = track.point[i % TRACK_POINTS];
		float dist = (at - car->GetPosition()).Magnitude2D();
		if (dist > CHASE_SEES)
			continue;
		if (dist < 5.0f)
			return false; // right on it, but doesn't see how it goes on
		if (!OpenWay(car, at))
			continue;
		CVector way[5];
		int count = 0;
		for (int k = i; k < track.num && count < 5; k += 4)
			way[count++] = track.point[k % TRACK_POINTS];
		c.spot = at;
		c.fast = BendSpeed(car, way, count);
		return true;
	}
	return false;
}

static bool
IsSpeeder(CVehicle *car)
{
	return crime.kind == CRIME_CHASE && crime.car == CPools::GetVehiclePool()->GetIndex(car)
		&& car->AutoPilot.m_nCarMission == MISSION_CRUISE && car->AutoPilot.m_nCruiseSpeed > 0;
}

// Called for every car before the game steers it. True: head for "spot", no faster than "fast".
bool
ChaseSpot(CVehicle *car, CVector &spot, float &fast)
{
	if (!SmartDriving || !FindPilot(car))
		return false;
	int mission = car->AutoPilot.m_nCarMission;
	Pilot &pilot = *PilotOf(car);
	CVehicle *target = nil;
	CVector goal;
	bool close = false, flees = false, seeks = false;
	switch (mission) {
	case MISSION_RAMPLAYER_CLOSE:
	case MISSION_BLOCKPLAYER_CLOSE:
		close = true;
	case MISSION_RAMPLAYER_FARAWAY:
	case MISSION_BLOCKPLAYER_FARAWAY:
		target = FindPlayerVehicle();
		goal = FindPlayerCoors();
		break;
	case MISSION_RAMCAR_CLOSE:
	case MISSION_BLOCKCAR_CLOSE:
		close = true;
	case MISSION_RAMCAR_FARAWAY:
	case MISSION_BLOCKCAR_FARAWAY:
		target = car->AutoPilot.m_pTargetCar;
		if (!target)
			return false;
		goal = target->GetPosition();
		break;
	case MISSION_GOTOCOORDS:
	case MISSION_GOTOCOORDS_STRAIGHT:
		// looking for you, see SmartSearch.inl
		if (!car->bIsLawEnforcer || car->VehicleCreatedBy != RANDOM_VEHICLE || !CopSight::IsLost())
			return false;
		goal = car->AutoPilot.m_vecDestinationCoors;
		seeks = true;
		break;
	case MISSION_CRUISE:
		if (pilot.home)
			break;
		if (!IsSpeeder(car))
			return false;
		flees = true;
		break;
	default:
		return false;
	}
	if (target && !(target->IsCar() || target->IsBike()))
		return false; // boats and helicopters

	uint32 now = CTimer::GetTimeInMilliseconds();
	Chaser &c = *ChaserOf(car, true);
	c.used = now;
	CVector pos = car->GetPosition();
	if (now >= c.look || c.look - now > 1000) {
		c.look = now + 150 + (car->m_randomSeed & 31);
		c.how = CHASE_NOTHING;
		// wedged in, whatever he sees from there: first out of it
		if (StillFor(car, now) > 2000 && now > c.backUntil + 3000 && (flees || (goal - pos).Magnitude2D() > 14.0f))
			c.backUntil = now + 4000;
		if (now < c.backUntil && !pilot.home)
			;
		else if (pilot.home) {
			if (FindRoadAgain(car)) {
				pilot.home = false;
				car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
				return false;
			}
		} else if (flees) {
			CVehicle *police = CPools::GetVehiclePool()->GetAt(crime.police);
			CVector hunter = police ? police->GetPosition() : pos - car->GetForward() * 50.0f;
			if (!c.points) {
				c.from = car->AutoPilot.m_nCurrentRouteNode;
				c.to = car->AutoPilot.m_nNextRouteNode;
				if (c.from == c.to || !LanePoint(c.from, c.to, c.way[0]))
					return false;
				c.points = 1;
			}
			ExtendWay(car, c, hunter);
			if (FollowWay(car, c)) {
				c.how = CHASE_ROUTE;
				// far ahead he takes it easier, or it would be over before it has begun
				float lead = (hunter - pos).Magnitude2D();
				c.fast = Min(c.fast, Max(12.0f, 26.0f - Max(0.0f, lead - 55.0f) * 0.25f));
			} else if (now >= c.route) {
				c.route = now + 1000;
				c.points = c.at = 0;
				if (FindRoadAgain(car))
					c.look = now + 50;
			}
		} else {
			float dist = (goal - pos).Magnitude2D();
			if (dist < CHASE_SEES && OpenWay(car, goal)) {
				c.how = CHASE_DIRECT;
				c.spot = goal;
				if (target)
					c.spot += target->GetMoveSpeed() * 50.0f * Min(0.6f, dist * 0.015f);
				c.fast = 100.0f;
			} else if (target && FollowTrack(car, c, target))
				c.how = CHASE_TRACK;
			else {
				if (now >= c.route || c.route - now > 3000 || c.points == 0) {
					c.route = now + 1500 + (car->m_randomSeed & 255);
					PlanRoute(car, c, goal);
				}
				if (FollowWay(car, c))
					c.how = CHASE_ROUTE;
			}
		}
		if (c.how != CHASE_NOTHING)
			c.back = 0;
		else if (GoBack(car, c))
			c.how = CHASE_BACK;
		if (c.how == CHASE_NOTHING || c.how == CHASE_BACK) {
			if (!c.lost)
				c.lost = now;
		} else
			c.lost = 0;
	}
	if (c.how == CHASE_NOTHING) {
		// sees nothing at all: feels his way towards it, the pilot gets him round things
		if (c.points == 0)
			return false;
		spot = c.way[c.at];
		fast = 6.0f;
		return true;
	}
	// near enough and nothing in between: the game rams or blocks
	if (c.how == CHASE_DIRECT && close)
		return false;
	// you are on foot and somewhere cars don't get to
	if (!target && !flees && !seeks && !pilot.home && c.how == CHASE_ROUTE && c.at == c.points - 1 && (c.spot - pos).Magnitude2D() < 9.0f
		&& (goal - pos).Magnitude2D() < 45.0f && car->bIsLawEnforcer) {
		CCarAI::TellOccupantsToLeaveCar(car);
		car->AutoPilot.m_nCruiseSpeed = 0;
		car->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER; // with none at all he would be sent on at once
		return false;
	}
	spot = c.spot;
	fast = c.fast;
	return true;
}

// he drives somewhere else than straight at the one he is after
static bool
ChaseDetour(CVehicle *car, float &left)
{
	Chaser *c = ChaserOf(car, false);
	if (!c || c->how == CHASE_NOTHING || c->how == CHASE_DIRECT)
		return false;
	left = (c->spot - car->GetPosition()).Magnitude2D() + 8.0f;
	return true;
}

// Goes back the way he came, and that is behind him?
static bool
WayBack(CVehicle *car, CVector &spot)
{
	Chaser *c = ChaserOf(car, false);
	if (!c || c->how != CHASE_BACK)
		return false;
	spot = c->spot;
	return DotProduct2D(spot - car->GetPosition(), car->GetForward()) < 0.0f;
}

// the police car has lost him, or can't get out of where it is
static bool
ChaseIsOver(CVehicle *police, CVehicle *car, uint32 now)
{
	Chaser *c = ChaserOf(police, false);
	if (!c)
		return false;
	if ((police->GetPosition() - car->GetPosition()).MagnitudeSqr() < sq(220.0f))
		c->farSince = now;
	return (c->farSince && now - c->farSince > 8000) || (c->lost && now - c->lost > 15000);
}

static bool
IsChasing(CVehicle *car)
{
	return ChaserOf(car, false) != nil;
}

// off the road for good, unless he finds back the way he came
static void
GoHome(CVehicle *car)
{
	if (TrackOf(car)->num < 3)
		return;
	PilotOf(car)->home = true;
	car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	car->AutoPilot.m_nCarMission = MISSION_CRUISE;
	car->AutoPilot.m_nCruiseSpeed = 12;
}

static void
ResetChases(void)
{
	memset(tracks, 0, sizeof(tracks));
	memset(chasers, 0, sizeof(chasers));
}

// what he drives then is no way out
static bool
GoingBack(CVehicle *car)
{
	Chaser *c = ChaserOf(car, false);
	return PilotOf(car)->home || (c && c->how == CHASE_BACK);
}

// every frame
static void
UpdateTracks(void)
{
	if (!SmartDriving)
		return;
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = pool->GetSlot(i);
		if (car && (car->bIsLawEnforcer || car == FindPlayerVehicle()
			|| (crime.kind == CRIME_CHASE && crime.car == pool->GetIndex(car))) && !GoingBack(car))
			LeaveTrack(car);
	}
}
