// Second half of SmartAI: ambient crime, hired crew, smart roadblocks, hurricane.
// Included after SmartAI.inl, uses its helpers.

namespace SmartAI
{
// ---------------------------------------------------------- help messages

static void
Help(const char *key)
{
	// never cut off a mission's text, only our own
	static uint32 ownUntil;
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (CHud::m_HelpMessageState != 0 && (now >= ownUntil || ownUntil - now > 6000))
		return;
	ownUntil = now + 6000;
	wchar *text = TheText.Get(key);
	static wchar buf[256];
	int i;
	for (i = 0; i < ARRAY_SIZE(buf) - 1 && text[i]; i++)
		buf[i] = text[i] == '#' ? (wchar)CrewKey : text[i];
	buf[i] = 0;
	CHud::SetHelpMessage(buf, true);
}

void
HelpDisguised(void)
{
	static uint32 last;
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (last == 0 || now < last || now - last > 120000) {
		last = now;
		Help("DSCLOST");
	}
}

// -------------------------------------------------------------- hurricane

#define HURRICANE_EVERY_DAYS 3
#define HURRICANE_HOURS 7        // about 8 with the last one, in which it dies down

static int testHours;

// Strength 0..1, follows the weather, so picking it in the debug menu works too.
float
HurricaneStrength(void)
{
	if (!Enabled || !Hurricane)
		return 0.0f;
	float strength = 0.0f;
	if (CWeather::OldWeatherType == WEATHER_HURRICANE)
		strength += 1.0f - CWeather::InterpolationValue;
	if (CWeather::NewWeatherType == WEATHER_HURRICANE)
		strength += CWeather::InterpolationValue;
	return Clamp(strength, 0.0f, 1.0f);
}

// effects on the world stay out of missions, those are balanced without them
static float
StormEffect(void)
{
	return CTheScripts::IsPlayerOnAMission() ? 0.0f : HurricaneStrength();
}

// Where the wind blows to. Slow changes, the rain falls towards -x -y.
CVector
StormWind(void)
{
	float angle = -2.35f + 0.35f * Sin(CTimer::GetTimeInMilliseconds() * 0.00013f);
	return CVector(Cos(angle), Sin(angle), 0.0f);
}

// The day and hour come from the day counter in the save, so nothing extra has
// to be stored and loading a save cannot bring a second storm.
// One every 3 days, starting between 9:00 and 18:00: always over 60 hours apart.
int16
PickWeather(int16 picked)
{
	if (!Enabled || !Hurricane)
		return picked;
	if (testHours > 0) {
		testHours--;
		return WEATHER_HURRICANE;
	}

	int hour = CClock::GetHours();
	int day = CStats::DaysPassed;
	uint32 block = day / HURRICANE_EVERY_DAYS;
	uint32 hash = (block + 1) * 2654435761u;
	hash ^= hash >> 15;
	hash *= 2246822519u;
	hash ^= hash >> 13;
	// block 0 is the start of a new game, leave that in peace
	if (block > 0) {
		int start = 9 + (hash >> 12) % 10;
		int since = day % HURRICANE_EVERY_DAYS * 24 + hour - start; // it may go on after midnight
		if (since == -1)
			return WEATHER_CLOUDY;
		if (since >= 0 && since < HURRICANE_HOURS) {
			bool running = CWeather::OldWeatherType == WEATHER_HURRICANE;
			if (running || !CTheScripts::IsPlayerOnAMission())
				return WEATHER_HURRICANE;
		}
	}
	// the original list has a storm almost every day in the first part of the game
	return picked == WEATHER_HURRICANE ? (int16)WEATHER_RAINY : picked;
}

void
StartHurricane(void)
{
	Enabled = true;
	Hurricane = true;
	testHours = 5;
	CWeather::ReleaseWeather();
	CWeather::OldWeatherType = WEATHER_HURRICANE;
	CWeather::NewWeatherType = WEATHER_HURRICANE;
	CWeather::StreamAfterRainTimer = 0;
}

void
StopHurricane(void)
{
	testHours = 0;
	CWeather::ReleaseWeather();
	CWeather::OldWeatherType = WEATHER_CLOUDY;
	CWeather::NewWeatherType = WEATHER_CLOUDY;
}

// Blocks of the city go dark for a while, with a flicker before and after.
bool
PowerCut(const CVector &pos)
{
	float storm = StormEffect();
	if (storm < 0.6f)
		return false;
	uint32 time = CTimer::GetTimeInMilliseconds();
	uint32 x = (uint32)(int)((pos.x + 3000.0f) / 150.0f);
	uint32 y = (uint32)(int)((pos.y + 3000.0f) / 150.0f);
	uint32 hash = (x * 73856093u) ^ (y * 19349663u) ^ ((time / 25000) * 83492791u);
	hash ^= hash >> 13;
	if ((hash & 0xFF) >= 140)
		return false;
	uint32 phase = time % 25000;
	if (phase < 1200 || phase > 23800)
		return ((time / 90) * 2654435761u >> 28) < 8;
	return true;
}

static bool
InTheOpen(CEntity *ent)
{
	CVector from = ent->GetPosition() + CVector(0.0f, 0.0f, 1.0f);
	return CWorld::GetIsLineOfSightClear(from, from + CVector(0.0f, 0.0f, 20.0f), true, false, false, false, false, false, false);
}

static uint32 windUntil[NUMVEHICLES];   // these are out in the wind now

// parked cars sleep, the wind must keep them awake to rock them
bool
IsInWind(CVehicle *car)
{
	uint32 now = CTimer::GetTimeInMilliseconds();
	uint32 until = windUntil[CPools::GetVehiclePool()->GetJustIndex_NoFreeAssert(car)];
	return now < until && until - now <= 300;
}

static void
UpdateStorm(uint32 now, bool tick)
{
	float storm = StormEffect();
	if (storm < 0.1f || CGame::IsInInterior())
		return;

	float t = now * 0.001f;
	// Always some wind, and strong gusts every 3 to 7 seconds, not quite regular
	float wave = 0.5f + 0.5f * Sin(t * 0.9f);
	float wave2 = 0.5f + 0.5f * Sin(t * 1.47f + 2.0f);
	float gust = Max(0.3f + 0.8f * Max(wave * wave * wave, 0.8f * wave2 * wave2 * wave2) + 0.1f * Sin(t * 2.3f), 0.0f);
	// only the peaks, they move cars that stand still
	static float lastShove;
	float shove = Max(gust - 0.7f, 0.0f) * 2.0f;
	float shoveChange = shove - lastShove;
	lastShove = shove;
	CVector wind = StormWind();
	float power = storm * gust * CTimer::GetTimeStep();
	float accel = 0.0009f * power;
	CVector centre = FindPlayerCoors();

	CVehiclePool *cars = CPools::GetVehiclePool();
	for (int i = cars->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = cars->GetSlot(i);
		if (!car)
			continue;
		// the roof test is a world search, spread it over four frames
		if (((i + CTimer::GetFrameCounter()) & 3) == 0) {
			bool exposed = !car->GetIsStatic() && car->VehicleCreatedBy != MISSION_VEHICLE && !car->IsTrain() && !car->IsPlane()
				&& (car->GetPosition() - centre).MagnitudeSqr() < sq(60.0f) && InTheOpen(car);
			// cars on rails cannot be pushed, take one off now and then
			if (exposed && car->GetStatus() == STATUS_SIMPLE) {
				if (tick && car->IsCar() && (car->GetPosition() - centre).MagnitudeSqr() < sq(40.0f)) {
					uint8 mission = car->AutoPilot.m_nCarMission;
					ToRealPhysics(car);
					car->AutoPilot.m_nCarMission = mission;
				} else
					exposed = false;
			}
			windUntil[i] = exposed ? now + 300 : 0;
		}
		if (now >= windUntil[i] || windUntil[i] - now > 300)
			continue;

		bool grounded = car->IsCar() && !car->IsRealHeli() ? ((CAutomobile*)car)->m_nWheelsOnGround > 0
			: car->IsBike() ? ((CBike*)car)->m_nWheelsOnGround > 0 : false;
		if (!grounded) {
			float exposure = car->IsBoat() ? 2.2f : car->IsBike() ? 2.0f : 1.6f;
			car->ApplyMoveForce(wind * (accel * exposure * car->m_fMass));
			continue;
		}

		float speed = car->GetMoveSpeed().Magnitude2D();
		float driving = Min(speed / 0.25f, 1.0f);
		float light = car->IsBike() ? 1.4f : Clamp(1500.0f / car->m_fMass, 0.4f, 1.2f);

		// The body leans away from the gusts and rocks on its springs. Up to two thirds of
		// what it takes to lift the wheels, less at speed or it would roll over in bends.
		if (car->IsCar())
			car->ApplyTurnForce(wind * (0.0045f * (1.0f - 0.4f * driving) * power * car->m_fMass), CVector(0.0f, 0.0f, 0.8f));

		// The tyres cancel any force before it moves the car, so shift and turn it.
		// Never into something it touches.
		if (car->m_nCollisionRecords == 0) {
			float across = DotProduct(wind, car->GetRight());
			float seconds = CTimer::GetTimeStepInSeconds() * storm * light;
			// metres, and the front is pushed away more than the rear, degrees
			CVector move = car->GetRight() * (across * 2.4f * gust * driving * seconds);
			float turn = -across * 2.5f * gust * driving * seconds;
			float standing;
			if (car->pDriver)
				standing = 0.35f * shove * seconds;
			else // parked: gives way and comes back, or they would all end up at a wall
				standing = 0.15f * shoveChange * storm * light;
			standing *= 1.0f - driving;
			move += wind * standing;
			turn -= across * 6.0f * standing;

			CVector position = car->GetPosition() + move;
			car->GetMatrix().RotateZ(DEGTORAD(turn));
			car->SetPosition(position);
		}
	}

	// loose street furniture: tear off one now and then, keep pushing what moves
	CObjectPool *objects = CPools::GetObjectPool();
	bool torn = !tick || (CGeneral::GetRandomNumber() & 1) != 0;
	for (int i = objects->GetSize() - 1; i >= 0; i--) {
		CObject *obj = objects->GetSlot(i);
		if (!obj || (obj->ObjectCreatedBy != GAME_OBJECT && obj->ObjectCreatedBy != TEMP_OBJECT)
			|| obj->bIsPickup || obj->bIsWeapon || !obj->bUsesCollision || !obj->bAffectedByGravity
			|| obj->m_fMass > 200.0f || obj->bInfiniteMass
			|| (obj->GetPosition() - centre).MagnitudeSqr() > sq(35.0f))
			continue;
		if (!obj->GetIsStatic()) {
			obj->ApplyMoveForce(wind * (3.0f * accel * obj->m_fMass));
		} else if (!torn && !obj->bIsStaticWaitingForCollision && obj->m_movingListNode == nil
			&& CGeneral::GetRandomNumber() % 3 == 0 && InTheOpen(obj)) {
			torn = true;
			obj->SetIsStatic(false);
			obj->AddToMovingList();
			obj->ApplyMoveForce((wind * 0.10f + CVector(0.0f, 0.0f, 0.05f)) * (storm * obj->m_fMass));
		}
	}
}

float
TrafficDensity(void)
{
	// with stars the same limit also counts police cars, leave it alone then
	CPlayerPed *player = FindPlayerPed();
	if (!player || player->m_pWanted->GetWantedLevel() > 1)
		return 1.0f;
	return 1.0f - 0.6f * StormEffect();
}

bool
HelisGrounded(void)
{
	return StormEffect() > 0.5f;
}

// Everybody on foot looks for a roof. The shelters marked on the map are handled by
// the game itself, this finds all other places: porches, arcades, bridges.
#define SHELTER_TRIES 4          // spots looked at per ped and tick
#define SHELTER_ROOF 12.0f       // highest roof that still counts

enum { SHELTER_NONE, SHELTER_RUNNING, SHELTER_THERE };

// nobody waits at the kerb in this
bool
IgnoreTrafficLights(void)
{
	return CityRoutines && HurricaneStrength() > 0.25f;
}

bool
SeekShelter(void)
{
	return CityRoutines && StormEffect() > 0.25f && !CGame::IsInInterior();
}

static bool
HasRoof(const CVector &pos)
{
	return !CWorld::GetIsLineOfSightClear(pos, pos + CVector(0.0f, 0.0f, SHELTER_ROOF), true, false, false, false, false, false, false);
}

// true: this ped is taken care of
static bool
UpdateShelter(CPed *ped, Brain &b, uint32 now)
{
	if (!(IsBystander(ped) || ped->IsGangMember()) || ped->InVehicle())
		return false;

	if (!SeekShelter()) {
		if (b.shelter != SHELTER_NONE) {
			b.shelter = SHELTER_NONE;
			if (ped->IsPedInControl() && !Fleeing(ped) && !Fighting(ped)) {
				ped->ClearWaitState();
				ped->ClearObjective();
				ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
			}
		}
		return false;
	}

	// something more important, or already on the way to a marked shelter
	if (Fleeing(ped) || Fighting(ped) || ped->m_attractor || !ped->IsPedInControl()) {
		b.shelter = SHELTER_NONE;
		return false;
	}

	if (b.shelter == SHELTER_RUNNING) {
		bool arrived = (ped->GetPosition() - b.shelterPos).MagnitudeSqr2D() < sq(1.2f);
		if (arrived) {
			ped->ClearObjective();
			ped->SetIdle();
			ped->SetMoveState(PEDMOVE_STILL);
			b.shelter = SHELTER_THERE;
		} else if (now >= b.shelterUntil || ped->m_objective != OBJECTIVE_RUN_TO_AREA) {
			// stuck or called away, look for another one
			if (ped->m_objective == OBJECTIVE_RUN_TO_AREA) {
				ped->ClearObjective();
				ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
			}
			b.shelter = SHELTER_NONE;
		} else
			ped->SetMoveState(PEDMOVE_RUN);
		return true;
	}

	if (b.shelter == SHELTER_THERE) {
		if ((ped->GetPosition() - b.shelterPos).MagnitudeSqr2D() > sq(4.0f)) {
			b.shelter = SHELTER_NONE;
			return true;
		}
		if (ped->m_nWaitState == WAITSTATE_FALSE) {
			// one in three is scared, the others look at the storm
			uint32 time = 4000 + CGeneral::GetRandomNumber() % 4000;
			ped->SetIdle();
			ped->SetMoveState(PEDMOVE_STILL);
			ped->SetWaitState(ped->m_randomSeed % 3 == 0 ? WAITSTATE_PLAYANIM_COWER : WAITSTATE_LOOK_ABOUT, &time);
		}
		return true;
	}

	if (ped->m_objective != OBJECTIVE_NONE || (ped->GetPosition() - FindPlayerCoors()).MagnitudeSqr() > sq(70.0f))
		return false;

	CVector pos = ped->GetPosition();
	if (HasRoof(pos + CVector(0.0f, 0.0f, 0.9f))) {
		b.shelter = SHELTER_THERE;
		b.shelterPos = pos;
		return true;
	}

	bool found = false;
	float bestDist = 1000.0f;
	for (int i = 0; i < SHELTER_TRIES; i++) {
		float angle = CGeneral::GetRandomNumberInRange(0.0f, TWOPI);
		float dist = CGeneral::GetRandomNumberInRange(3.0f, 30.0f);
		if (dist >= bestDist)
			continue;
		CVector spot = pos + CVector(Cos(angle) * dist, Sin(angle) * dist, 0.0f);
		bool ground;
		spot.z = CWorld::FindGroundZFor3DCoord(spot.x, spot.y, pos.z + 0.8f, &ground) + 1.0f;
		if (!ground || Abs(spot.z - pos.z) > 1.5f
			|| !HasRoof(spot + CVector(0.0f, 0.0f, 0.9f))
			|| !Clear(pos, spot) // can walk there, and not inside a building
			|| CWorld::TestSphereAgainstWorld(spot, 0.4f, ped, true, true, false, true, false, false))
			continue;
		found = true;
		bestDist = dist;
		b.shelterPos = spot;
	}
	if (found) {
		ped->ClearWaitState();
		ped->m_prevObjective = OBJECTIVE_NONE;
		ped->SetObjective(OBJECTIVE_RUN_TO_AREA, b.shelterPos);
		ped->bUsePedNodeSeek = false; // straight there, the way is clear
		ped->SetMoveState(PEDMOVE_RUN);
		b.shelter = SHELTER_RUNNING;
		b.shelterUntil = now + 15000;
		return true;
	}
	return false; // keeps running along the street and looks again
}

// ------------------------------------------------------- smart roadblocks

#define ROUTE_NODES 16
#define ROUTE_LENGTH 170.0f
#define ROADBLOCK_PAUSE_MS 12000

static uint32 roadblockReady;

// 0..127, compared with a 7 bit random number
int
RoadblockChance(int node, int density)
{
	if (CopSight::IsLost())
		return 0; // they do not know where to put it
	if (!Enabled || !SmartRoadblocks || density == 0)
		return density;
	CVehicle *car = FindPlayerVehicle();
	if (!car)
		return density;

	static int route[ROUTE_NODES];
	static int count;
	static uint32 until;
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (now >= until || until - now > 500) {
		until = now + 500;
		count = 0;
		CVector dir = car->GetMoveSpeed();
		dir.z = 0.0f;
		if (dir.Magnitude() > 0.15f) {
			dir.Normalise();
			int cur = ThePaths.FindNodeClosestToCoors(car->GetPosition() + dir * 10.0f, PATH_CAR, 40.0f);
			int prev = -1;
			float length = 0.0f;
			// follow the road, straight on at junctions
			while (cur >= 0 && count < ROUTE_NODES && length < ROUTE_LENGTH) {
				route[count++] = cur;
				CPathNode &from = ThePaths.m_pathNodes[cur];
				int best = -1;
				float bestDot = -0.3f;
				CVector bestDir;
				for (int i = 0; i < from.numLinks; i++) {
					int next = ThePaths.ConnectedNode(from.firstLink + i);
					if (next == prev)
						continue;
					CVector step = ThePaths.m_pathNodes[next].GetPosition() - from.GetPosition();
					step.z = 0.0f;
					float len = step.Magnitude();
					if (len < 0.1f)
						continue;
					step *= 1.0f / len;
					float dot = DotProduct2D(step, dir);
					if (dot > bestDot) {
						bestDot = dot;
						best = next;
						bestDir = step;
					}
				}
				if (best < 0)
					break;
				length += (ThePaths.m_pathNodes[best].GetPosition() - from.GetPosition()).Magnitude2D();
				dir = bestDir;
				prev = cur;
				cur = best;
			}
		}
	}

	if (now < roadblockReady && roadblockReady - now <= ROADBLOCK_PAUSE_MS)
		return 0;
	for (int i = 0; i < count; i++)
		if (route[i] == node)
			return Min(density * 4, 100);
	return density / 4; // off the route: rare
}

void
RoadblockPlaced(void)
{
	roadblockReady = CTimer::GetTimeInMilliseconds() + ROADBLOCK_PAUSE_MS;
}

bool
RoadblockGap(void)
{
	return Enabled && SmartRoadblocks;
}

// ------------------------------------------------------------- hired crew

#define CREW_SIZE 8
#define CREW_PRICE 500
#define CREW_HOLD_KEY_MS 500
#define CREW_RIDE_DIST 20.0f     // further than this they do not run after your car
#define CREW_LOOK_DIST 45.0f     // how far they look for a vehicle
#define CREW_STUCK_MS 6000       // no closer to it for this long: try something else

static int32 crew[CREW_SIZE] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static uint32 crewLostAt[CREW_SIZE];   // since when he is too far away, 0 = near
static uint32 crewReplan[CREW_SIZE];
static bool crewHolding;
static int32 crewGoal[CREW_SIZE];      // vehicle he is running to
static float crewGoalDist[CREW_SIZE];  // closest he got to it
static uint32 crewGoalAt[CREW_SIZE];   // and when
static int32 crewAvoid[CREW_SIZE];     // vehicle he could not reach
static uint32 crewAvoidUntil[CREW_SIZE];
static uint32 crewNoRide[CREW_SIZE];   // since when he finds nothing, 0 = has something

// who the crew goes after
#define CREW_ENEMIES 8
#define CREW_ENEMY_MS 30000      // how long they remember him

static struct {
	int32 ped;
	uint32 until;
} crewEnemies[CREW_ENEMIES];

static CPed*
CrewPed(int i)
{
	return crew[i] == -1 ? nil : CPools::GetPedPool()->GetAt(crew[i]);
}

bool
IsCrew(CPed *ped)
{
	for (int i = 0; i < CREW_SIZE; i++)
		if (crew[i] != -1 && CrewPed(i) == ped)
			return true;
	return false;
}

// A crew man never fights you or his mates. A Vercetti man never fights the Vercettis,
// hired men of any other gang turn on their own.
// The Vercetti gang never fights you, story characters excepted.
bool
IsOffLimits(CPed *ped, CPed *enemy)
{
	if (!enemy)
		return false;
	if (enemy->IsPlayer())
		return IsCrew(ped) || (ped->m_nPedType == PEDTYPE_GANG7 && ped->CharCreatedBy != MISSION_CHAR);
	return IsCrew(ped) && (IsCrew(enemy) || (ped->m_nPedType == PEDTYPE_GANG7 && enemy->m_nPedType == PEDTYPE_GANG7));
}

// does the straight line from a to b cross the box?
static bool
CrossesBox(const CVector2D &a, const CVector2D &b, const CVector2D &min, const CVector2D &max)
{
	float from = 0.0f, to = 1.0f;
	for (int i = 0; i < 2; i++) {
		float start = i ? a.y : a.x, dir = (i ? b.y : b.x) - start;
		float lo = (i ? min.y : min.x) - start, hi = (i ? max.y : max.x) - start;
		if (Abs(dir) < 0.001f) {
			if (lo > 0.0f || hi < 0.0f)
				return false;
			continue;
		}
		lo /= dir;
		hi /= dir;
		from = Max(from, Min(lo, hi));
		to = Min(to, Max(lo, hi));
	}
	return from < to;
}

// The door is on the other side: go to the next corner of the car first.
bool
WalkAroundCar(CPed *ped, CVehicle *car, CVector &dest)
{
	if (Abs(car->GetUp().z) < 0.7f)
		return false;
	CVector off = ped->GetPosition() - car->GetPosition(), doorOff = dest - car->GetPosition();
	CVector2D from(DotProduct(off, car->GetRight()), DotProduct(off, car->GetForward()));
	CVector2D door(DotProduct(doorOff, car->GetRight()), DotProduct(doorOff, car->GetForward()));
	CColModel *col = car->GetColModel();
	CVector2D min(col->boundingBox.min.x - 0.2f, col->boundingBox.min.y - 0.2f);
	CVector2D max(col->boundingBox.max.x + 0.2f, col->boundingBox.max.y + 0.2f);
	if (!CrossesBox(from, door, min, max))
		return false;

	// corners in order around the car, with room for his shoulders
	const float room = 0.5f;
	CVector2D corner[4] = { CVector2D(min.x - room, min.y - room), CVector2D(min.x - room, max.y + room),
		CVector2D(max.x + room, max.y + room), CVector2D(max.x + room, min.y - room) };
	int best = -1;
	float bestDist = 0.0f;
	for (int first = 0; first < 4; first++) {
		if (CrossesBox(from, corner[first], min, max))
			continue;
		for (int step = 1; step <= 3; step += 2) { // one way round, the other way round
			int at = first;
			float dist = (corner[first] - from).Magnitude();
			for (int n = 0; n < 3 && CrossesBox(corner[at], door, min, max); n++) {
				int next = (at + step) & 3;
				dist += (corner[next] - corner[at]).Magnitude();
				at = next;
			}
			dist += (door - corner[at]).Magnitude();
			if (best == -1 || dist < bestDist) {
				best = first;
				bestDist = dist;
			}
		}
	}
	if (best == -1)
		return false;
	dest = car->GetPosition() + car->GetRight() * corner[best].x + car->GetForward() * corner[best].y;
	dest.z = ped->GetPosition().z;
	return true;
}

static int
CrewCount(void)
{
	int n = 0;
	for (int i = 0; i < CREW_SIZE; i++)
		if (CrewPed(i))
			n++;
	return n;
}

static bool
IsCrewCar(CVehicle *car)
{
	return car->pDriver && IsCrew(car->pDriver);
}

static void
CrewNote(int i, const char *what, CVehicle *car = nil)
{
	static const char *lastWhat[CREW_SIZE];
	static CVehicle *lastCar[CREW_SIZE];
	if (!CrewLog || (lastWhat[i] == what && lastCar[i] == car))
		return;
	lastWhat[i] = what;
	lastCar[i] = car;
	FILE *f = fopen("crew.log", "a");
	if (!f)
		return;
	CPed *ped = CrewPed(i);
	fprintf(f, "%8.2f man %d: %s", CTimer::GetTimeInMilliseconds() / 1000.0f, i + 1, what);
	if (car && ped)
		fprintf(f, " (model %d, %.0f m)", car->GetModelIndex(), (car->GetPosition() - ped->GetPosition()).Magnitude());
	if (ped)
		fprintf(f, " | %.0f m from you, state %d, objective %d\n", (ped->GetPosition() - FindPlayerCoors()).Magnitude(), (int)ped->m_nPedState, (int)ped->m_objective);
	else
		fprintf(f, "\n");
	fclose(f);
}

static bool
Avoids(int i, CVehicle *car, uint32 now)
{
	return crewAvoidUntil[i] > now && crewAvoid[i] == CPools::GetVehiclePool()->GetIndex(car);
}

// Peds do not find their way around walls. If he gets no closer he forgets about this one for a while.
static bool
GetsCloser(int i, CPed *ped, CVehicle *car, uint32 now)
{
	int32 handle = CPools::GetVehiclePool()->GetIndex(car);
	float dist = (car->GetPosition() - ped->GetPosition()).Magnitude();
	bool rolling = car->pDriver && car != FindPlayerVehicle() && car->GetMoveSpeed().Magnitude() > 0.04f; // has not stopped yet
	if (crewGoal[i] != handle || dist < crewGoalDist[i] - 0.5f || rolling) {
		crewGoal[i] = handle;
		crewGoalDist[i] = dist;
		crewGoalAt[i] = now;
	}
	// longer when he is there: the door may be on the other side, or somebody else is getting in
	if (now - crewGoalAt[i] < (dist < 8.0f ? 2 : 1) * CREW_STUCK_MS)
		return true;
	CrewNote(i, "cannot reach it, gives up", car);
	crewAvoid[i] = handle;
	crewAvoidUntil[i] = now + 20000;
	crewGoal[i] = -1;
	return false;
}

static void
LeaveCrew(int i)
{
	CPed *ped = CrewPed(i);
	crew[i] = -1;
	crewLostAt[i] = 0;
	if (ped && !ped->DyingOrDead()) {
		ped->SetObjectiveTimer(0);
		CVehicle *car = ped->InVehicle() ? ped->m_pMyVehicle : nil;
		if (car && car->pDriver == ped) {
			// his own car: drive off in it
			ped->m_leader = nil;
			CCarCtrl::JoinCarWithRoadSystem(car);
			car->AutoPilot.m_nCarMission = MISSION_CRUISE;
			car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
			car->AutoPilot.m_nCruiseSpeed = 15;
		} else if (ped->m_leader)
			ped->ClearLeader();
		else if (ped->IsPedInControl()) {
			ped->ClearObjective();
			ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
		}
	}
	if (CrewCount() == 0) {
		crewHolding = false;
		if (FindPlayerPed() && !CTheScripts::IsPlayerOnAMission())
			FindPlayerPed()->bIsLeader = false;
	}
}

static void
DismissCrew(void)
{
	for (int i = 0; i < CREW_SIZE; i++)
		if (crew[i] != -1)
			LeaveCrew(i);
}

static void
GuardHere(CPed *ped)
{
	ped->m_prevObjective = OBJECTIVE_NONE;
	ped->SetObjective(OBJECTIVE_GUARD_SPOT, ped->GetPosition());
}

static void
SetHolding(bool hold)
{
	CPlayerPed *player = FindPlayerPed();
	crewHolding = hold;
	for (int i = 0; i < CREW_SIZE; i++) {
		CPed *ped = CrewPed(i);
		if (!ped || ped->DyingOrDead())
			continue;
		ped->SetObjectiveTimer(0);
		if (hold) {
			ped->m_leader = nil;
			if (!ped->InVehicle() && ped->IsPedInControl())
				GuardHere(ped);
		} else {
			if (ped->IsPedInControl())
				ped->ClearObjective();
			ped->SetLeader(player);
		}
	}
}

// anybody of a gang group, not only the one the others follow
static bool
CanHire(CPed *ped)
{
	return ped->IsGangMember() && !ped->IsPlayer() && ped->CharCreatedBy == RANDOM_CHAR && !ped->DyingOrDead()
		&& !ped->bKindaStayInSamePlace && !IsCrew(ped) && (!ped->m_leader || ped->m_leader->IsGangMember());
}

static CPed*
FindRecruit(uint32 now)
{
	CPlayerPed *player = FindPlayerPed();
	CPedPool *pool = CPools::GetPedPool();
	CPed *best = nil;
	float bestDist = sq(3.0f);
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *ped = pool->GetSlot(i);
		if (!ped || !CanHire(ped) || ped->InVehicle() || Fighting(ped) || Fleeing(ped)
			|| !ped->IsPedInControl() || GetBrain(ped).hurt || turfUntil[GangNumber(ped)] > now)
			continue;
		float dist = (ped->GetPosition() - player->GetPosition()).MagnitudeSqr();
		if (dist < bestDist) {
			best = ped;
			bestDist = dist;
		}
	}
	return best;
}

// one man into a free place, false if there is none
static bool
Join(CPed *ped)
{
	for (int i = 0; i < CREW_SIZE; i++) {
		if (CrewPed(i))
			continue;
		crew[i] = CPools::GetPedPool()->GetIndex(ped);
		crewLostAt[i] = 0;
		crewGoal[i] = -1;
		crewAvoidUntil[i] = crewNoRide[i] = 0;
		Brain &b = GetBrain(ped);
		b.joinAt = 0;
		b.panicAt = 0;
		b.turf = false;
		b.move = MOVE_NONE;
		ped->m_fHealth = Max(ped->m_fHealth, 120.0f);
		ped->m_fearFlags &= ~(PED_FLAG_PLAYER1 | CPedType::GetFlag(ped->m_nPedType));
		if (ped->GetWeapon()->IsTypeMelee()) {
			ped->GiveWeapon(WEAPONTYPE_COLT45, 200);
			ped->SetCurrentWeapon(WEAPONTYPE_COLT45);
		}
		ped->bIsLeader = false;
		if (ped->IsPedInControl())
			ped->ClearObjective();
		ped->m_prevObjective = OBJECTIVE_NONE;
		ped->SetObjectiveTimer(0);
		ped->SetLeader(FindPlayerPed());
		return true;
	}
	return false;
}

// one price for him and everybody he walks around with
static void
Hire(CPed *ped)
{
	int32 &money = CWorld::Players[CWorld::PlayerInFocus].m_nMoney;
	if (money < CREW_PRICE) {
		Help("CRWMONY");
		return;
	}
	CPed *boss = ped->m_leader && ped->m_leader->IsGangMember() ? (CPed*)ped->m_leader : ped;
	// look them all up first, joining changes who follows whom
	CPed *group[CREW_SIZE];
	int count = 0;
	group[count++] = ped;
	if (boss != ped && CanHire(boss))
		group[count++] = boss;
	CPedPool *pool = CPools::GetPedPool();
	for (int n = pool->GetSize() - 1; n >= 0 && count < CREW_SIZE; n--) {
		CPed *other = pool->GetSlot(n);
		if (other && other != ped && other->m_leader == boss && CanHire(other))
			group[count++] = other;
	}
	int joined = 0;
	for (int n = 0; n < count; n++)
		if (Join(group[n]))
			joined++;
	if (joined == 0)
		return;
	money -= CREW_PRICE;
	if (crewHolding)
		SetHolding(false); // the new ones are standing next to you, call the rest
	Help("CRWHELP");
}

// debug menu: a Vercetti man next to you, hired for free
void
SpawnCrewMan(void)
{
	CPlayerPed *player = FindPlayerPed();
	if (!Enabled || !Crew || !player || player->DyingOrDead() || CTheScripts::IsPlayerOnAMission()
		|| CrewCount() >= CREW_SIZE || FreePedSlots() < 5)
		return;
	int model = CGangs::ChooseGangPedModel(PEDTYPE_GANG7 - PEDTYPE_GANG1);
	if (model < 0)
		return;
	CStreaming::RequestModel(model, 0);
	CStreaming::LoadAllRequestedModels(false);
	if (!CStreaming::HasModelLoaded(model))
		return;
	// a spot beside you that is free
	CVector me = FindPlayerCoors();
	for (int i = 0; i < 8; i++) {
		float angle = player->m_fRotationCur + i * TWOPI / 8.0f;
		float dist = player->InVehicle() ? 4.0f : 1.8f;
		CVector pos = me + CVector(Cos(angle), Sin(angle), 0.0f) * dist;
		bool ground;
		float z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, me.z + 1.0f, &ground);
		if (!ground || Abs(z + 1.0f - me.z) > 2.0f)
			continue;
		pos.z = z + 1.0f;
		if (!CPedPlacement::IsPositionClearForPed(pos))
			continue;
		CPed *ped = CPopulation::AddPed(PEDTYPE_GANG7, model, pos);
		if (!ped)
			return;
		CWorld::Players[CWorld::PlayerInFocus].m_nMoney += CREW_PRICE;
		Hire(ped);
		return;
	}
}

static void
CrewKeys(uint32 now)
{
	static uint32 downSince;
	static bool used;
	static uint32 lastPrompt;
	CPlayerPed *player = FindPlayerPed();
	CPad *pad = CPad::GetPad(0);

	if (pad->ArePlayerControlsDisabled() || player->DyingOrDead() || CTheScripts::IsPlayerOnAMission()
		|| CGame::IsInInterior()) {
		downSince = 0;
		return;
	}

	bool onFoot = !player->InVehicle();
	bool down = pad->GetChar(CrewKey) || (onFoot && pad->NewState.LeftShoulder1 && pad->NewState.DPadUp);
	bool haveCrew = CrewCount() > 0;
	bool room = CrewCount() < CREW_SIZE;

	// tell about it when standing next to somebody who could be hired
	if (!down && onFoot && room && (CTimer::GetFrameCounter() & 15) == 0
		&& (lastPrompt == 0 || now < lastPrompt || now - lastPrompt > 60000)
		&& player->m_pWanted->GetWantedLevel() == 0 && CHud::m_HelpMessageState == 0 && FindRecruit(now)) {
		lastPrompt = now;
		Help("CRWHIRE");
	}

	if (down) {
		if (!downSince) {
			downSince = now;
			used = false;
		} else if (!used && now - downSince >= CREW_HOLD_KEY_MS) {
			used = true; // long press: hire who stands here, or send everyone home
			CPed *recruit = onFoot && room ? FindRecruit(now) : nil;
			if (recruit)
				Hire(recruit);
			else if (haveCrew) {
				DismissCrew();
				Help("CRWBYE");
			}
		}
	} else if (downSince) {
		if (!used && haveCrew) {
			SetHolding(!crewHolding);
			Help(crewHolding ? "CRWSTAY" : "CRWCOME");
		}
		downSince = 0;
	}
}

static void
CrewAttack(CPed *enemy)
{
	if (IsCrew(enemy) || enemy->IsPlayer() || enemy->DyingOrDead())
		return;
	uint32 now = CTimer::GetTimeInMilliseconds();
	int32 handle = CPools::GetPedPool()->GetIndex(enemy);
	int slot = 0;
	for (int i = 0; i < CREW_ENEMIES; i++) {
		if (crewEnemies[i].ped == handle && crewEnemies[i].until > now) {
			crewEnemies[i].until = now + CREW_ENEMY_MS;
			return;
		}
		if (crewEnemies[i].until < crewEnemies[slot].until)
			slot = i;
	}
	crewEnemies[slot].ped = handle;
	crewEnemies[slot].until = now + CREW_ENEMY_MS;
}

// nearest enemy for this man
static CPed*
CrewEnemy(CPed *ped, uint32 now, float range)
{
	CPed *best = nil;
	float bestDist = sq(range);
	for (int i = 0; i < CREW_ENEMIES; i++) {
		if (crewEnemies[i].until <= now)
			continue;
		CPed *enemy = CPools::GetPedPool()->GetAt(crewEnemies[i].ped);
		if (!enemy || enemy->DyingOrDead() || IsCrew(enemy)) {
			crewEnemies[i].until = 0;
			continue;
		}
		if (IsOffLimits(ped, enemy))
			continue;
		float dist = (enemy->GetPosition() - ped->GetPosition()).MagnitudeSqr();
		if (dist < bestDist) {
			best = enemy;
			bestDist = dist;
		}
	}
	return best;
}

static bool
IsCrewEnemy(CPed *ped, uint32 now)
{
	int32 handle = CPools::GetPedPool()->GetIndex(ped);
	for (int i = 0; i < CREW_ENEMIES; i++)
		if (crewEnemies[i].ped == handle && crewEnemies[i].until > now)
			return true;
	return false;
}

// Whoever is coming for you counts too, also when he misses.
// Not a cop who only wants to arrest you, until he hits you.
static void
FindAttackers(void)
{
	CPlayerPed *player = FindPlayerPed();
	CPedPool *pool = CPools::GetPedPool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *ped = pool->GetSlot(i);
		if (ped && Fighting(ped) && ped->m_pedInObjective == player && !ped->DyingOrDead()
			&& (ped->m_nPedType != PEDTYPE_COP || player->m_pWanted->GetWantedLevel() >= 2)
			&& (ped->GetPosition() - FindPlayerCoors()).MagnitudeSqr() < sq(30.0f))
			CrewAttack(ped);
	}
}

static void
CrewOnDamage(CPed *victim, CPed *attacker)
{
	if (CrewCount() == 0)
		return;
	if (attacker->IsPlayer()) {
		if (IsCrew(victim)) {
			// shooting your own man: he quits
			for (int i = 0; i < CREW_SIZE; i++)
				if (CrewPed(i) == victim)
					LeaveCrew(i);
			return;
		}
		// bystanders are not their problem
		if (victim->IsGangMember() || victim->m_nPedType == PEDTYPE_COP || Fighting(victim))
			CrewAttack(victim);
	} else if (victim->IsPlayer() || IsCrew(victim)) {
		CrewAttack(attacker);
	}
}

// shots at the car you or they sit in
void
OnVehicleDamage(CVehicle *car, CEntity *attacker)
{
	if (!Enabled || !attacker || !attacker->IsPed() || CrewCount() == 0)
		return;
	if (car == FindPlayerVehicle() || IsCrewCar(car))
		CrewAttack((CPed*)attacker);
}

// crew on their way to a seat in this one
static int
CrewClaims(CVehicle *car, eObjective objective, CPed *except)
{
	int n = 0;
	for (int i = 0; i < CREW_SIZE; i++) {
		CPed *ped = CrewPed(i);
		if (ped && ped != except && !ped->DyingOrDead() && !ped->InVehicle()
			&& ped->m_objective == objective && ped->m_carInObjective == car)
			n++;
	}
	return n;
}

bool
IsHeldUp(CVehicle *car)
{
	return car->pDriver && CrewCount() != 0 && !IsCrew(car->pDriver) && CrewClaims(car, OBJECTIVE_ENTER_CAR_AS_DRIVER, nil) != 0;
}

// metres to a stop with the brakes full on, about 7 m/s2
static float
BrakingDistance(CVehicle *car)
{
	return sq(car->GetMoveSpeed().Magnitude2D() * 50.0f) / 14.0f;
}

// Can he throw somebody out of this one?
static bool
CanRob(CPed *ped, CVehicle *car, float maxSpeed)
{
	CPed *driver = car->pDriver;
	return driver && Ours(driver) && car->VehicleCreatedBy == RANDOM_VEHICLE
		&& driver->m_nPedType != ped->m_nPedType // his own gang, he would sit down next to him
		&& !car->bIsBus && !car->bIsAmbulanceOnDuty && !car->bIsFireTruckOnDuty && !car->m_nNumGettingIn
		&& car->CanPedOpenLocks(ped) && car->GetMoveSpeed().MagnitudeSqr() < sq(maxSpeed);
}

// the driver stops for the man running at him
static void
HoldUp(CPed *ped, CVehicle *car, uint32 now)
{
	CVector toPed = ped->GetPosition() - car->GetPosition();
	if (DotProduct2D(car->GetMoveSpeed(), toPed) > 0.0f && toPed.Magnitude2D() > BrakingDistance(car) + 6.0f)
		return; // coming this way, let it
	if (car->GetStatus() == STATUS_SIMPLE)
		ToRealPhysics(car);
	car->AutoPilot.m_nTempAction = TEMPACT_WAIT;
	car->AutoPilot.m_nTimeTempAction = now + 1000;
}

// crew.log: why can he not rob the cars around him?
static void
CrewNoteRob(int i, CPed *ped, uint32 now)
{
	static uint32 next[CREW_SIZE];
	if (!CrewLog || (now < next[i] && next[i] - now < 3000))
		return;
	next[i] = now + 2000;
	int ok = 0, script = 0, police = 0, fast = 0, driver = 0, gang = 0, other = 0, empty = 0;
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int n = pool->GetSize() - 1; n >= 0; n--) {
		CVehicle *car = pool->GetSlot(n);
		if (!car || !(car->IsCar() || car->IsBike()) || car == FindPlayerVehicle() || IsCrewCar(car)
			|| (car->GetPosition() - ped->GetPosition()).Magnitude() > CREW_LOOK_DIST)
			continue;
		if (!car->pDriver) empty++;
		else if (car->VehicleCreatedBy != RANDOM_VEHICLE) script++;
		else if (car->bIsLawEnforcer) police++;
		else if (!Ours(car->pDriver)) driver++;
		else if (car->pDriver->m_nPedType == ped->m_nPedType) gang++;
		else if (car->GetMoveSpeed().MagnitudeSqr() >= sq(0.5f)) fast++;
		else if (!CanRob(ped, car, 0.5f) || car->m_fHealth < 400.0f || Avoids(i, car, now)) other++;
		else ok++;
	}
	FILE *f = fopen("crew.log", "a");
	if (!f)
		return;
	fprintf(f, "%8.2f man %d cars near: %d empty, %d to rob; not robbable: %d script, %d police, %d driver, %d own gang, %d fast, %d other\n",
		now / 1000.0f, i + 1, empty, ok, script, police, driver, gang, fast, other);
	fclose(f);
}

// Nearest car or bike: one of the crew's with room left, or a free one.
// If there is none near, one with a stranger in it.
static CVehicle*
FindRide(int i, CPed *ped, uint32 now, bool &asDriver, CPed *&mate)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	CVehicle *empty = nil, *robbed = nil;
	float emptyCost = 1000.0f, robbedCost = 1000.0f;
	asDriver = true;
	mate = nil;
	for (int n = pool->GetSize() - 1; n >= 0; n--) {
		CVehicle *car = pool->GetSlot(n);
		if (!car || !(car->IsCar() || car->IsBike()) || car == FindPlayerVehicle() || car->GetStatus() == STATUS_WRECKED
			|| car->VehicleCreatedBy == MISSION_VEHICLE || car->bIsLawEnforcer || car->m_fHealth < 400.0f)
			continue;
		float dist = (car->GetPosition() - ped->GetPosition()).Magnitude();
		if (dist > CREW_LOOK_DIST || Avoids(i, car, now))
			continue;
		bool claimed = CrewClaims(car, OBJECTIVE_ENTER_CAR_AS_DRIVER, ped) != 0;
		if (claimed || IsCrewCar(car)) {
			int going = Max(CrewClaims(car, OBJECTIVE_ENTER_CAR_AS_PASSENGER, ped), (int)car->m_nNumGettingIn - (claimed ? 1 : 0));
			if (car->m_nNumPassengers + going >= car->m_nNumMaxPassengers)
				continue;
			// nobody can get on the back of a bike before the rider, or in while it is being robbed
			if (claimed && (car->IsBike() || car->pDriver)) {
				for (int j = 0; j < CREW_SIZE; j++) {
					CPed *other = CrewPed(j);
					if (other && other != ped && other->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && other->m_carInObjective == car)
						mate = other;
				}
				continue;
			}
			asDriver = false;
			mate = nil;
			return car;
		}

		bool rob = CanRob(ped, car, 0.5f);
		if (!rob && (car->pDriver || car->m_nNumGettingIn || !car->CanPedOpenLocks(ped)
			|| car->GetMoveSpeed().MagnitudeSqr() > sq(0.02f)))
			continue;
		// How far he has to run: to where it will stop. One that is coming this way stops next to him.
		// And nothing behind a wall if there is a choice.
		float cost = dist;
		float speed = car->GetMoveSpeed().Magnitude2D();
		if (rob && speed > 0.02f) {
			CVector toPed = ped->GetPosition() - car->GetPosition();
			CVector dir = car->GetMoveSpeed() / speed;
			CVector stop = car->GetPosition() + dir * Max(DotProduct2D(dir, toPed), BrakingDistance(car));
			cost = 5.0f + (stop - ped->GetPosition()).Magnitude2D() + 0.25f * dist;
		}
		CVector up(0.0f, 0.0f, 0.5f);
		if (!CWorld::GetIsLineOfSightClear(ped->GetPosition() + up, car->GetPosition() + up, true, false, false, false, false, false))
			cost += 20.0f;
		if (rob) {
			if (cost < robbedCost) {
				robbed = car;
				robbedCost = cost;
			}
		} else if (cost < emptyCost) {
			empty = car;
			emptyCost = cost;
		}
	}
	if (mate)
		return nil;
	return empty && (emptyCost < 25.0f || !robbed) ? empty : robbed;
}

// somebody is about to get in, his order runs out after a while
static bool
WaitForMate(CVehicle *car, uint32 now)
{
	for (int i = 0; i < CREW_SIZE; i++) {
		CPed *ped = CrewPed(i);
		if (ped && !ped->DyingOrDead() && !ped->InVehicle() && ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER
			&& ped->m_carInObjective == car && ped->m_objectiveTimer > now
			&& (ped->GetPosition() - car->GetPosition()).MagnitudeSqr() < sq(CREW_LOOK_DIST))
			return true;
	}
	return false;
}

static void
CrewDrive(int i, CPed *ped, uint32 now)
{
	CPlayerPed *player = FindPlayerPed();
	CVehicle *car = ped->m_pMyVehicle;
	float dist = (car->GetPosition() - FindPlayerCoors()).Magnitude();
	bool together = !player->InVehicle() && dist < 20.0f;
	if (together && !crewHolding)
		return; // the follow code gets them out here

	// keep that code from getting them out in the middle of nowhere
	ped->SetObjectiveTimer(0);
	ped->SetObjectiveTimer(1500);
	car->bExtendedRange = true;

	if (crewHolding || WaitForMate(car, now) || (dist < 14.0f && FindPlayerSpeed().Magnitude() < 0.1f)) {
		car->AutoPilot.m_nCarMission = MISSION_NONE;
		car->AutoPilot.m_nCruiseSpeed = 0;
		return;
	}
	if (now >= crewReplan[i] || crewReplan[i] - now > 2000) {
		crewReplan[i] = now + 1500;
		if (car->GetStatus() == STATUS_SIMPLE)
			ToRealPhysics(car);
		else
			car->SetStatus(STATUS_PHYSICS);
		DriveTo(car, FindPlayerCoors());
		car->AutoPilot.m_nTempAction = TEMPACT_NONE;
		car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	}
	car->AutoPilot.m_nCruiseSpeed = dist > 60.0f ? (car->IsBike() ? 34 : 45) : dist > 25.0f ? (car->IsBike() ? 27 : 32) : 18; // bikes fall over at speed
}

static void
DropOrder(CPed *ped)
{
	ped->SetObjectiveTimer(0);
	ped->ClearObjective();
	ped->SetIdle(); // or he keeps going for the old one
}

// no other orders from the follow code for this long
static void
KeepOrder(CPed *ped, int time)
{
	ped->SetObjectiveTimer(0);
	ped->SetObjectiveTimer(time);
	ped->m_leaveCarTimer = 0;
	ped->m_carJackTimer = 0;
}

static void
RunAfter(CPed *ped, CPed *target)
{
	if (ped->m_objective != OBJECTIVE_GOTO_CHAR_ON_FOOT || ped->m_pedInObjective != target) {
		DropOrder(ped);
		Order(ped, OBJECTIVE_GOTO_CHAR_ON_FOOT, target);
	}
	KeepOrder(ped, 1000);
}

// You are gone and there was nothing to take: he got one where you could not see it.
// Everybody else who is left behind comes with him.
static void
GetHiddenRide(uint32 now)
{
	static uint32 next;
	if (now < next && next - now < 5000)
		return;
	next = now + 1000;

	CVector where = FindPlayerCoors();
	CZoneInfo zone;
	CTheZones::GetZoneInfoForTimeOfDay(&where, &zone);
	int model = -1;
	for (int attempt = 0; attempt < 8 && model == -1; attempt++) {
		int carClass;
		int mi = CCarCtrl::ChooseModel(&zone, &carClass);
		if (mi == -1 || carClass == CCarCtrl::COPS || !CStreaming::HasModelLoaded(mi) || CModelInfo::IsBikeModel(mi)
			|| CModelInfo::IsBoatModel(mi) || mi == MI_BUS || mi == MI_COACH)
			continue;
		if (attempt < 6 && ((CVehicleModelInfo*)CModelInfo::GetModelInfo(mi))->m_numDoors != 4)
			continue; // rather one with room
		model = mi;
	}
	if (model == -1)
		return;
	CVehicle *car = nil;
	for (int i = 0; i < CREW_SIZE; i++) {
		CPed *ped = CrewPed(i);
		if (!ped || ped->DyingOrDead() || ped->InVehicle() || !ped->IsPedInControl() || !crewNoRide[i]
			|| ped->GetIsOnScreen() || (ped->GetPosition() - where).Magnitude() < 40.0f)
			continue;
		if (!car && !(car = SpawnHiddenCar(model, where)))
			return;
		bool driver = !car->pDriver;
		if (!driver && car->m_nNumPassengers >= car->m_nNumMaxPassengers)
			break;
		CrewNote(i, "got one out of your sight", car);
		DropOrder(ped);
		ped->m_objective = driver ? OBJECTIVE_ENTER_CAR_AS_DRIVER : OBJECTIVE_ENTER_CAR_AS_PASSENGER;
		ped->WarpPedIntoCar(car);
		if (!driver)
			car->m_nNumPassengers++; // the function above does not count him
		ped->m_objective = ped->m_prevObjective = OBJECTIVE_NONE;
		KeepOrder(ped, 1500);
		crewNoRide[i] = 0;
	}
}

// Could he take a seat next to you? Not if he is busy or has another ride.
static bool
WantsSeat(int i, CVehicle *car)
{
	CPed *ped = CrewPed(i);
	return ped && !Avoids(i, car, CTimer::GetTimeInMilliseconds()) && !ped->DyingOrDead() && !ped->InVehicle() && ped->IsPedInControl()
		&& ped->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER
		&& (ped->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER || ped->m_carInObjective == car)
		&& (ped->GetPosition() - car->GetPosition()).MagnitudeSqr() < sq(CREW_RIDE_DIST);
}

// Your seats go to the nearest men, everybody else knows at once that he needs his own ride.
static bool
GetsSeat(int i, CVehicle *car)
{
	if (!car->IsCar() && !car->IsBike())
		return false;
	int seats = car->m_nNumMaxPassengers - car->m_nNumPassengers;
	float dist[CREW_SIZE];
	for (int j = 0; j < CREW_SIZE; j++) {
		CPed *ped = CrewPed(j);
		dist[j] = -1.0f;
		if (ped && !ped->InVehicle() && ped->EnteringCar() && ped->m_pMyVehicle == car)
			seats--; // on his way through the door
		else if (WantsSeat(j, car)) {
			dist[j] = (ped->GetPosition() - car->GetPosition()).Magnitude() + 10.0f;
			if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER)
				dist[j] -= 5.0f; // no changing places halfway
		}
	}
	if (dist[i] < 0.0f)
		return false;
	for (int j = 0; j < CREW_SIZE; j++)
		if (j != i && dist[j] >= 0.0f && (dist[j] < dist[i] || (dist[j] == dist[i] && j < i)))
			seats--;
	return seats > 0;
}

static void
UpdateCrew(uint32 now)
{
	CPlayerPed *player = FindPlayerPed();
	if (CrewCount() == 0) {
		for (int i = 0; i < CREW_SIZE; i++)
			crew[i] = -1;
		return;
	}
	// missions need the seats, and their scripts count who follows you
	if (!Crew || player->DyingOrDead() || player->m_nPedState == PED_ARRESTED || CTheScripts::IsPlayerOnAMission()) {
		DismissCrew();
		return;
	}

	CVehicle *playerCar = FindPlayerVehicle();
	bool driving = playerCar && player->m_nPedState == PED_DRIVING;
	bool gettingIn = !driving && (player->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || player->EnteringCar());
	// the one they should get into: yours, or the one you are going for
	CVehicle *target = nil;
	if (driving)
		target = playerCar;
	else if (gettingIn) {
		target = player->EnteringCar() ? player->m_pMyVehicle : (CVehicle*)player->m_carInObjective;
		if (target && target->pDriver && target->pDriver != player && !player->EnteringCar())
			target = nil; // you have to throw him out first
	}
	bool leaving = driving && playerCar->GetMoveSpeed().Magnitude() > 0.1f;
	FindAttackers();

	for (int i = 0; i < CREW_SIZE; i++) {
		CPed *ped = CrewPed(i);
		if (!ped || ped->DyingOrDead()) {
			crew[i] = -1;
			continue;
		}
		int gang = GangNumber(ped);
		if (gang >= 0 && turfUntil[gang] > now) {
			LeaveCrew(i); // you are at war with his gang
			continue;
		}
		float dist = (ped->GetPosition() - FindPlayerCoors()).Magnitude();
		if (dist > (crewHolding ? 200.0f : 120.0f)) {
			if (!crewLostAt[i])
				crewLostAt[i] = now;
			else if (now - crewLostAt[i] > 30000) {
				LeaveCrew(i);
				continue;
			}
		} else
			crewLostAt[i] = 0;

		// a seat next to you goes before a fight: you got in to leave
		bool seat = target && !crewHolding && GetsSeat(i, target);

		if (Fighting(ped)) {
			CrewNote(i, "fights");
			CPed *enemy = ped->m_pedInObjective;
			// wrong target, finished, or he is running off after somebody
			if (!enemy || enemy->DyingOrDead() || enemy->IsPlayer() || IsOffLimits(ped, enemy)
				|| (enemy->GetPosition() - ped->GetPosition()).MagnitudeSqr() > sq(50.0f)
				|| (!crewHolding && (seat || leaving || dist > (driving ? 25.0f : 50.0f)))) {
				if (ped->IsPedInControl())
					DropOrder(ped);
				ped->SetObjectiveTimer(0);
			} else if (IsCrewEnemy(enemy, now)) {
				// or the follow code calls him back
				ped->SetObjectiveTimer(0);
				ped->SetObjectiveTimer(3000);
			}
			continue;
		}

		if (ped->InVehicle()) {
			CVehicle *car = ped->m_pMyVehicle;
			crewNoRide[i] = 0;
			CrewNote(i, car == playerCar ? "sits in your car" : car && car->pDriver == ped ? "drives" : "rides with a mate", car);
			if (car && car != playerCar && IsCrewCar(car) && !crewHolding && !driving && !gettingIn
				&& dist < 40.0f && CrewEnemy(ped, now, 25.0f)) {
				// you are fighting on foot: stop and get out
				if (car->pDriver == ped) {
					car->AutoPilot.m_nCarMission = MISSION_NONE;
					car->AutoPilot.m_nCruiseSpeed = 0;
				}
				if (car->GetMoveSpeed().Magnitude() < 0.05f && ped->m_objective != OBJECTIVE_LEAVE_CAR)
					Order(ped, OBJECTIVE_LEAVE_CAR, car);
				KeepOrder(ped, 1500);
				continue;
			}
			if (car && car != playerCar && !car->pDriver && !CrewClaims(car, OBJECTIVE_ENTER_CAR_AS_DRIVER, ped)
				&& ped->m_objective != OBJECTIVE_LEAVE_CAR) {
				Order(ped, OBJECTIVE_LEAVE_CAR, car); // nobody left to drive it
				continue;
			}
			if (ped->m_pMyVehicle && ped->m_pMyVehicle->pDriver == ped)
				CrewDrive(i, ped, now);
			else if (ped->m_pMyVehicle && ped->m_pMyVehicle != playerCar && IsCrewCar(ped->m_pMyVehicle)
				&& (player->InVehicle() || dist > 20.0f)) {
				ped->SetObjectiveTimer(0);
				ped->SetObjectiveTimer(1500);
			} else if (crewHolding && ped->m_objective != OBJECTIVE_LEAVE_CAR && ped->m_pMyVehicle
				&& ped->m_pMyVehicle == playerCar)
				Order(ped, OBJECTIVE_LEAVE_CAR, ped->m_pMyVehicle);
			continue;
		}

		if (ped->IsPedInControl()
			&& (crewHolding || (!seat && !gettingIn && !leaving && dist < (driving ? 20.0f : 40.0f)))) {
			CPed *enemy = CrewEnemy(ped, now, 40.0f);
			if (enemy) {
				DropOrder(ped); // an order to get in a car would hold this one back
				Order(ped, OBJECTIVE_KILL_CHAR_ON_FOOT, enemy);
				KeepOrder(ped, 3000);
				continue;
			}
		}

		if (crewHolding) {
			CrewNote(i, "stays here, you told him to");
			if (ped->m_objective != OBJECTIVE_GUARD_SPOT && ped->IsPedInControl())
				GuardHere(ped);
			continue;
		}
		if (!ped->m_leader)
			ped->SetLeader(player);

		if (!ped->IsPedInControl())
			continue; // at the door, or on the ground

		bool toDrive = ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER;
		bool toRide = ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER;
		CVehicle *ride = toDrive || toRide ? (CVehicle*)ped->m_carInObjective : nil;

		// far behind you and still on foot: no use running to a car here any more
		if (driving && dist > 70.0f && !ped->GetIsOnScreen()) {
			if (!crewNoRide[i])
				crewNoRide[i] = now;
			GetHiddenRide(now);
			if (ped->InVehicle())
				continue;
		}

		// on his way to another vehicle than yours
		if (ride && ride != target) {
			bool stillGood = now <= ped->m_objectiveTimer && (driving || dist > 35.0f)
				&& GetsCloser(i, ped, ride, now)
				&& (toDrive ? !ride->pDriver || CanRob(ped, ride, 10.0f)
					: IsCrewCar(ride) || CrewClaims(ride, OBJECTIVE_ENTER_CAR_AS_DRIVER, ped) != 0);
			if (stillGood) {
				if (toDrive && ride->pDriver)
					HoldUp(ped, ride, now);
				continue;
			}
			DropOrder(ped);
			toDrive = toRide = false;
			ride = nil;
		}

		if (!driving && !gettingIn) {
			if (toDrive || toRide)
				DropOrder(ped);
			crewNoRide[i] = 0;
			CrewNote(i, "follows on foot");
			if (dist > 35.0f && ped->m_leader == player)
				ped->WarpPedToNearLeaderOffScreen(); // stuck behind something
			continue;
		}

		// you are near and have a seat: he rides with you
		if (target && toDrive) {
			DropOrder(ped); // you took the one he wanted
			toDrive = false;
		}
		if (!driving)
			crewGoal[i] = -1; // he may have to wait for you to throw somebody out
		if ((seat || (target && GetsSeat(i, target))) && (!driving || GetsCloser(i, ped, target, now))) {
			CrewNote(i, "takes a seat in your car", target);
			if (ped->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER || ped->m_carInObjective != target) {
				DropOrder(ped);
				Order(ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, target);
			}
			KeepOrder(ped, 2000);
			continue;
		}

		// No seat, or you drove off: he takes a car or bike of his own.
		// Nothing around: he runs after you and keeps looking.
		bool asDriver;
		CPed *mate = nil;
		ride = driving ? FindRide(i, ped, now, asDriver, mate) : nil;
		if (driving)
			CrewNoteRob(i, ped, now);
		if (ride) {
			CrewNote(i, !asDriver ? "goes to a mate's car" : ride->pDriver ? "robs" : "takes an empty one", ride);
			DropOrder(ped);
			Order(ped, asDriver ? OBJECTIVE_ENTER_CAR_AS_DRIVER : OBJECTIVE_ENTER_CAR_AS_PASSENGER, ride);
			KeepOrder(ped, 20000);
			crewGoal[i] = -1;
			crewNoRide[i] = 0;
			if (asDriver && ride->pDriver)
				HoldUp(ped, ride, now);
			continue;
		}
		if (mate) {
			CrewNote(i, "runs with a mate who is getting a car");
			RunAfter(ped, mate);
			continue;
		}
		CrewNote(i, driving ? "no seat and no vehicle near, runs after you" : "runs after you");
		RunAfter(ped, player);
		if (!driving)
			crewNoRide[i] = 0;
		else if (!crewNoRide[i])
			crewNoRide[i] = now;
		else if (now - crewNoRide[i] > 3000 && dist > 40.0f)
			GetHiddenRide(now);
	}
}

// ---------------------------------------------------------- ambient crime

enum { CRIME_IDLE, CRIME_MUGGING, CRIME_CARTHEFT, CRIME_CHASE };

static struct {
	int kind;
	uint32 next;        // when to try another one
	uint32 until;       // give up
	int32 thief;        // ped handle
	int32 car;          // car he steals or flees in
	int32 police;       // car behind him
	uint32 stoppedAt;
	uint32 rammedAt;    // you hit the car
	bool copSent;
} crime = { CRIME_IDLE, 0, 0, -1, -1, -1, 0, 0, false };

static void
EndCrime(uint32 now)
{
	if (crime.kind == CRIME_CHASE) {
		CVehicle *police = CPools::GetVehiclePool()->GetAt(crime.police);
		if (police && police->pDriver && police->pDriver->m_nPedType == PEDTYPE_COP
			&& police->AutoPilot.m_nCarMission != MISSION_NONE) {
			police->m_bSirenOrAlarm = false;
			police->AutoPilot.m_nCarMission = MISSION_NONE; // the cop code goes on from here
		}
		CVehicle *car = CPools::GetVehiclePool()->GetAt(crime.car);
		if (car && car->pDriver && !car->pDriver->IsPlayer() && car->AutoPilot.m_nCarMission == MISSION_CRUISE) {
			car->AutoPilot.m_nCruiseSpeed = 15;
			car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		}
	}
	crime.kind = CRIME_IDLE;
	crime.thief = crime.car = crime.police = -1;
	crime.stoppedAt = crime.rammedAt = 0;
	crime.copSent = false;
	crime.next = now + 50000 + CGeneral::GetRandomNumber() % 60000;
}

static bool
FreeBystander(CPed *ped)
{
	return Ours(ped) && IsBystander(ped) && !ped->InVehicle() && ped->IsPedInControl() && !IsWitness(ped)
		&& ped->m_objective == OBJECTIVE_NONE && ped->m_nPedState == PED_WANDER_PATH
		&& ped->m_nMoveState <= PEDMOVE_WALK && !GetBrain(ped).hurt && !GetBrain(ped).panicAt;
}

static bool
StartMugging(uint32 now)
{
	CVector centre = FindPlayerCoors();
	CPedPool *pool = CPools::GetPedPool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *thief = pool->GetSlot(i);
		if (!thief || !FreeBystander(thief) || thief->m_nPedType != PEDTYPE_CIVMALE)
			continue;
		float dist = (thief->GetPosition() - centre).Magnitude();
		if (dist < 10.0f || dist > 40.0f)
			continue;
		for (int j = pool->GetSize() - 1; j >= 0; j--) {
			CPed *victim = pool->GetSlot(j);
			if (!victim || victim == thief || !FreeBystander(victim)
				|| (victim->GetPosition() - thief->GetPosition()).MagnitudeSqr() > sq(8.0f)
				|| !Clear(victim->GetPosition(), thief->GetPosition()))
				continue;
			Order(thief, OBJECTIVE_MUG_CHAR, victim);
			thief->bBeingChasedByPolice = true; // hitting him is a good deed, the game pays for it
			crime.kind = CRIME_MUGGING;
			crime.thief = pool->GetIndex(thief);
			crime.until = now + 30000;
			return true;
		}
	}
	return false;
}

static bool
StartCarTheft(uint32 now)
{
	CVector centre = FindPlayerCoors();
	CPedPool *pool = CPools::GetPedPool();
	CVehiclePool *cars = CPools::GetVehiclePool();
	CPlayerPed *player = FindPlayerPed();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *thief = pool->GetSlot(i);
		if (!thief || !FreeBystander(thief) || thief->m_nPedType != PEDTYPE_CIVMALE)
			continue;
		float dist = (thief->GetPosition() - centre).Magnitude();
		if (dist < 10.0f || dist > 45.0f)
			continue;
		for (int j = cars->GetSize() - 1; j >= 0; j--) {
			CVehicle *car = cars->GetSlot(j);
			if (!car || !car->IsCar() || car->VehicleCreatedBy != RANDOM_VEHICLE || car->bIsLawEnforcer
				|| car == player->m_pMyVehicle || car == FindPlayerVehicle() || IsCrewCar(car)
				|| car->bIsAmbulanceOnDuty || car->bIsFireTruckOnDuty || car->IsTaxi() || car->bIsBus
				|| !car->pDriver || !Ours(car->pDriver) || car->m_nNumGettingIn
				|| car->GetMoveSpeed().MagnitudeSqr() > sq(0.03f) || !car->CanPedOpenLocks(thief)
				|| (car->GetPosition() - thief->GetPosition()).MagnitudeSqr() > sq(10.0f))
				continue;
			Order(thief, OBJECTIVE_ENTER_CAR_AS_DRIVER, car);
			thief->bBeingChasedByPolice = true;
			crime.kind = CRIME_CARTHEFT;
			crime.thief = pool->GetIndex(thief);
			crime.car = cars->GetIndex(car);
			crime.until = now + 25000;
			return true;
		}
	}
	return false;
}

static bool
StartChase(CVehicle *car, uint32 now)
{
	if (!CStreaming::HasModelLoaded(MI_POLICE) || !CStreaming::HasModelLoaded(MI_COP))
		return false;
	CAutomobile *police = SpawnHiddenCar(MI_POLICE, car->GetPosition());
	if (!police)
		return false;
	CCarAI::AddPoliceCarOccupants(police);
	police->AutoPilot.m_pTargetCar = car;
	car->RegisterReference((CEntity**)&police->AutoPilot.m_pTargetCar);
	police->AutoPilot.m_nCarMission = MISSION_RAMCAR_FARAWAY;
	police->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	police->AutoPilot.m_nCruiseSpeed = 38;
	police->m_bSirenOrAlarm = true;

	if (car->GetStatus() == STATUS_SIMPLE)
		ToRealPhysics(car);
	car->AutoPilot.m_nCarMission = MISSION_CRUISE;
	car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS; // also keeps the driver reactions off it
	car->AutoPilot.m_nCruiseSpeed = 26;
	car->bExtendedRange = true;

	crime.kind = CRIME_CHASE;
	crime.thief = CPools::GetPedPool()->GetIndex(car->pDriver);
	crime.car = CPools::GetVehiclePool()->GetIndex(car);
	crime.police = CPools::GetVehiclePool()->GetIndex(police);
	crime.until = now + 80000;
	crime.stoppedAt = 0;
	crime.rammedAt = 0;
	return true;
}

static CVehicle*
FindFugitive(void)
{
	CVector centre = FindPlayerCoors();
	CVehiclePool *cars = CPools::GetVehiclePool();
	for (int i = cars->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = cars->GetSlot(i);
		if (!car || !car->IsCar() || car->VehicleCreatedBy != RANDOM_VEHICLE || car->bIsLawEnforcer
			|| car->bIsAmbulanceOnDuty || car->bIsFireTruckOnDuty || car->IsTaxi() || car->bIsBus || IsCrewCar(car)
			|| car == FindPlayerVehicle() || car->AutoPilot.m_nCarMission != MISSION_CRUISE
			|| car->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS
			|| !car->pDriver || !Ours(car->pDriver) || !IsBystander(car->pDriver))
			continue;
		float dist = (car->GetPosition() - centre).Magnitude();
		if (dist > 30.0f && dist < 90.0f)
			return car;
	}
	return nil;
}

static void
Reward(int money)
{
	CWorld::Players[CWorld::PlayerInFocus].m_nMoney += money;
	CMessages::AddBigMessage(TheText.Get("GOODBOY"), 5000, 0);
}

// a cop on foot who is close enough goes after him
static void
SendNearbyCop(CPed *thief)
{
	CPedPool *pool = CPools::GetPedPool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *cop = pool->GetSlot(i);
		if (!cop || cop->m_nPedType != PEDTYPE_COP || !Ours(cop) || cop->InVehicle() || !cop->IsPedInControl()
			|| Fighting(cop) || (cop->GetPosition() - thief->GetPosition()).MagnitudeSqr() > sq(30.0f)
			|| !Clear(cop->GetPosition(), thief->GetPosition()))
			continue;
		Order(cop, OBJECTIVE_KILL_CHAR_ON_FOOT, thief);
		crime.copSent = true;
		return;
	}
}

static void
UpdateCrime(uint32 now)
{
	CPlayerPed *player = FindPlayerPed();
	bool allowed = AmbientCrime && !CTheScripts::IsPlayerOnAMission() && !CGame::IsInInterior()
		&& player->m_pWanted->GetWantedLevel() == 0 && !CDarkel::FrenzyOnGoing() && HurricaneStrength() < 0.2f;

	if (crime.kind == CRIME_IDLE) {
		if (crime.next == 0)
			crime.next = now + 30000;
		if (!allowed || now < crime.next)
			return;
		// what the street offers decides, start with a random kind
		int first = CGeneral::GetRandomNumber() % 3;
		for (int i = 0; i < 3; i++) {
			int kind = (first + i) % 3;
			if (kind == 0 && CWeather::Rain < 0.1f && StartMugging(now))
				return;
			if (kind == 1 && StartCarTheft(now))
				return;
			if (kind == 2) {
				CVehicle *car = FindFugitive();
				if (car && StartChase(car, now))
					return;
			}
		}
		crime.next = now + 6000;
		return;
	}

	CPed *thief = CPools::GetPedPool()->GetAt(crime.thief);
	if (!allowed || now >= crime.until || !thief || thief->DyingOrDead()) {
		EndCrime(now);
		return;
	}

	switch (crime.kind) {
	case CRIME_MUGGING:
		if (!crime.copSent)
			SendNearbyCop(thief);
		if (thief->m_objective != OBJECTIVE_MUG_CHAR) {
			// done or given up. The game lets him stroll away, make him run.
			if (Fleeing(thief))
				thief->SetMoveState(PEDMOVE_RUN);
			crime.until = Min(crime.until, now + 12000);
		}
		break;
	case CRIME_CARTHEFT:
	{
		CVehicle *car = CPools::GetVehiclePool()->GetAt(crime.car);
		if (!car) {
			EndCrime(now);
			return;
		}
		if (car->pDriver == thief && thief->m_nPedState == PED_DRIVING) {
			car->SetStatus(STATUS_PHYSICS);
			CCarCtrl::JoinCarWithRoadSystem(car);
			car->AutoPilot.m_nCarMission = MISSION_CRUISE;
			car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			car->AutoPilot.m_nCruiseSpeed = 30;
			if ((CGeneral::GetRandomNumber() & 1) == 0 || !StartChase(car, now))
				EndCrime(now);
		} else if (thief->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER && !thief->EnteringCar())
			EndCrime(now);
		break;
	}
	case CRIME_CHASE:
	{
		CVehicle *car = CPools::GetVehiclePool()->GetAt(crime.car);
		CVehicle *police = CPools::GetVehiclePool()->GetAt(crime.police);
		if (!car || !police || !police->pDriver || police->pDriver->m_nPedType != PEDTYPE_COP
			|| car->pDriver != thief || car->GetStatus() == STATUS_WRECKED) {
			EndCrime(now);
			return;
		}
		if (car->GetMoveSpeed().Magnitude() < 0.03f
			&& (police->GetPosition() - car->GetPosition()).MagnitudeSqr() < sq(15.0f)) {
			if (!crime.stoppedAt)
				crime.stoppedAt = now;
			if (now - crime.stoppedAt > 2500) {
				// caught: on foot from here
				bool helped = crime.rammedAt && now - crime.rammedAt < 10000;
				CPed *cop = police->pDriver;
				car->AutoPilot.m_nCarMission = MISSION_NONE;
				car->AutoPilot.m_nCruiseSpeed = 0;
				police->AutoPilot.m_nCarMission = MISSION_NONE;
				police->AutoPilot.m_nCruiseSpeed = 0;
				thief->bFleeAfterExitingCar = true;
				thief->bBeingChasedByPolice = true;
				Order(thief, OBJECTIVE_LEAVE_CAR, car);
				Order(cop, OBJECTIVE_KILL_CHAR_ON_FOOT, thief); // gets out by himself first
				if (helped)
					Reward(200);
				crime.police = -1;
				EndCrime(now);
			}
		} else
			crime.stoppedAt = 0;
		break;
	}
	}
}

// ------------------------------------------------------------------ frame

bool
KeepPed(CPed *ped)
{
	return IsCrew(ped) && !ped->DyingOrDead();
}

static void
ResetWorld(void)
{
	for (int i = 0; i < CREW_SIZE; i++) {
		crew[i] = -1;
		crewLostAt[i] = 0;
		crewReplan[i] = 0;
		crewGoal[i] = crewAvoid[i] = -1;
		crewAvoidUntil[i] = crewNoRide[i] = 0;
	}
	crewHolding = false;
	memset(crewEnemies, 0, sizeof(crewEnemies));
	roadblockReady = 0;
	testHours = 0;
	memset(windUntil, 0, sizeof(windUntil));
	crime.kind = CRIME_IDLE;
	crime.thief = crime.car = crime.police = -1;
	crime.next = crime.stoppedAt = crime.rammedAt = 0;
	crime.copSent = false;
}

static void
UpdateWorld(uint32 now, bool tick)
{
	UpdateStorm(now, tick);
	if (Crew)
		CrewKeys(now);

	// collisions are only known for one frame
	if (crime.kind == CRIME_CHASE && FindPlayerVehicle()) {
		CVehicle *car = CPools::GetVehiclePool()->GetAt(crime.car);
		if (car && car->GetHasCollidedWith(FindPlayerVehicle()))
			crime.rammedAt = now;
	}
	if (!tick)
		return;
	UpdateCrew(now);
	UpdateCrime(now);
}
}
