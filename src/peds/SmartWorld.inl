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
	float density = 1.0f - 0.6f * StormEffect();
	return DailyRhythm && Enabled && !CTheScripts::IsPlayerOnAMission() ? density * RushHour(true) : density;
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

#define ROUTE_NODES 24
#define ROUTE_LENGTH 230.0f
#define ROADBLOCK_PLACE_DIST 150.0f
#define ROADBLOCK_NEAREST_DIST 100.0f
#define ROADBLOCK_COP_DIST 160.0f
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

float
RoadblockDistance(void)
{
	return Enabled && SmartRoadblocks ? ROADBLOCK_PLACE_DIST : 0.0f;
}

float
RoadblockNearest(void)
{
	return Enabled && SmartRoadblocks ? ROADBLOCK_NEAREST_DIST : 0.0f;
}

// mission scripts put theirs close to you, leave those as they were
float
RoadblockCopDistance(void)
{
	return Enabled && SmartRoadblocks && !CTheScripts::IsPlayerOnAMission() ? ROADBLOCK_COP_DIST : 0.0f;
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
static uint32 crewStep[CREW_SIZE];     // steps out of your way until
static uint32 crewTouch[CREW_SIZE];    // you push against him since
static uint32 crewThin[CREW_SIZE];     // you can walk through him until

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

// He did not get out of your way in time: there is a wall behind him or a mate.
static bool
LetsYouThrough(CPed *a, CPed *b)
{
	CPed *other = a->IsPlayer() ? b : b->IsPlayer() ? a : nil;
	if (!other)
		return false;
	for (int i = 0; i < CREW_SIZE; i++)
		if (crewThin[i] > CTimer::GetTimeInMilliseconds() && crewThin[i] - CTimer::GetTimeInMilliseconds() < 1000 && CrewPed(i) == other)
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
	// and to a helicopter it may be a long way round the houses
	if (now - crewGoalAt[i] < (dist < 8.0f ? 2 : car->IsRealHeli() ? 3 : 1) * CREW_STUCK_MS)
		return true;
	CrewNote(i, "cannot reach it, gives up", car);
	crewAvoid[i] = handle;
	crewAvoidUntil[i] = now + 20000;
	crewGoal[i] = -1;
	return false;
}

static void LeaveSea(CPed *ped);

static void
LeaveCrew(int i)
{
	CPed *ped = CrewPed(i);
	crew[i] = -1;
	crewLostAt[i] = 0;
	if (ped && !ped->DyingOrDead()) {
		ped->SetObjectiveTimer(0);
		CVehicle *car = ped->InVehicle() ? ped->m_pMyVehicle : nil;
		if (ped->m_attachedTo || (car && car->pDriver == ped && (car->IsBoat() || car->IsRealHeli()))) {
			ped->m_leader = nil;
			LeaveSea(ped);
		} else if (car && car->pDriver == ped) {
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
			if (!ped->InVehicle() && ped->IsPedInControl() && !ped->bIsSwimming && !ped->m_attachedTo)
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

static bool IsHeli(CVehicle *car);
static bool IsAirborne(CVehicle *heli);
static CVehicle *PlayerBoat(void);
static bool IsDeep(const CVector2D &at, float depth, float &level, float top);

#define AIR_LOOK_DIST 145.0f

// you sit in something that flies
static bool
YouFly(void)
{
	CVehicle *car = FindPlayerVehicle();
	return car && (IsHeli(car) || car->GetModelIndex() == MI_SKIMMER || (car->IsCar() && car->IsRealPlane()));
}

// A helicopter for him: a seat with a mate, or an empty one. There is no pilot AI for planes.
static CVehicle*
FindAircraft(int i, CPed *ped, uint32 now, bool &asDriver)
{
	if (!CrewPilots)
		return nil;
	static int32 noWay[CREW_SIZE]; // handle + 1 of the one he could not get to
	CVehiclePool *pool = CPools::GetVehiclePool();
	CVehicle *best = nil;
	float bestCost = ped->InVehicle() ? AIR_LOOK_DIST - 30.0f : AIR_LOOK_DIST; // or he gets out and in again
	for (int n = pool->GetSize() - 1; n >= 0; n--) {
		CVehicle *heli = pool->GetSlot(n);
		if (!heli || !IsHeli(heli) || heli == FindPlayerVehicle() || heli->GetStatus() == STATUS_WRECKED || heli->VehicleCreatedBy == MISSION_VEHICLE
			|| heli->m_fHealth < 400.0f || IsAirborne(heli))
			continue;
		if (Avoids(i, heli, now)) {
			noWay[i] = pool->GetIndex(heli) + 1;
			continue;
		}
		CVector pos = heli->GetPosition(), way = pos - ped->GetPosition();
		float cost = way.Magnitude(), level;
		// he sits in a car because there was no way to it: not again and again
		if (ped->InVehicle() && noWay[i] == pool->GetIndex(heli) + 1 && cost > 20.0f)
			continue;
		// not up on a roof, and nobody gets in from the water
		if (cost >= bestCost || Abs(way.z) > 8.0f || IsDeep(pos, 1.2f, level, pos.z + 1.0f))
			continue;
		bool claimed = CrewClaims(heli, OBJECTIVE_ENTER_CAR_AS_DRIVER, ped) != 0, driver = !claimed && !IsCrewCar(heli);
		if (driver) {
			if (heli->pDriver || heli->m_nNumGettingIn || !heli->CanPedOpenLocks(ped) || heli->GetMoveSpeed().MagnitudeSqr() > sq(0.02f))
				continue;
		} else {
			int going = Max(CrewClaims(heli, OBJECTIVE_ENTER_CAR_AS_PASSENGER, ped), (int)heli->m_nNumGettingIn - (claimed ? 1 : 0));
			if (heli->m_nNumPassengers + going >= heli->m_nNumMaxPassengers)
				continue;
		}
		CVector up(0.0f, 0.0f, 0.8f);
		if (!CWorld::GetIsLineOfSightClear(ped->GetPosition() + up, pos + up, true, false, false, false, false, false))
			cost += 25.0f;
		if (cost < bestCost) {
			best = heli;
			bestCost = cost;
			asDriver = driver;
		}
	}
	return best;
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
	if (YouFly()) {
		// a car is no good for that, only if there is nothing else
		CVehicle *heli = FindAircraft(i, ped, now, asDriver);
		if (heli)
			return heli;
		asDriver = true;
	}
	for (int n = pool->GetSize() - 1; n >= 0; n--) {
		CVehicle *car = pool->GetSlot(n);
		if (!car || !(car->IsCar() || car->IsBike()) || car == FindPlayerVehicle() || car->GetStatus() == STATUS_WRECKED
			|| car->VehicleCreatedBy == MISSION_VEHICLE || car->bIsLawEnforcer || car->m_fHealth < 400.0f)
			continue;
		// a helicopter needs a pilot, one that has gone up is gone. Planes and toys are no use.
		if (car->IsRealPlane() || (car->IsRealHeli() && (!IsHeli(car) || !CrewPilots || (car->pDriver && IsAirborne(car)))))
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
		if (IsHeli(car))
			cost += 15.0f;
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
			&& (ped->GetPosition() - car->GetPosition()).MagnitudeSqr() < sq(IsHeli(car) ? 60.0f : CREW_LOOK_DIST))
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
		if (!ped || ped->DyingOrDead() || ped->InVehicle() || !ped->IsPedInControl() || !crewNoRide[i] || ped->bIsSwimming || ped->m_attachedTo
			|| ((ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) && IsHeli((CVehicle*)ped->m_carInObjective)) || ped->GetIsOnScreen() || (ped->GetPosition() - where).Magnitude() < 40.0f)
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

// ------------------------------------------------------------- shooting out of the window

#define DRIVEBY_RANGE 30.0f

static void
StopDriveBy(CPed *ped)
{
	static const AnimationId anims[] = { ANIM_STD_CAR_DRIVEBY_LEFT, ANIM_STD_CAR_DRIVEBY_RIGHT,
		ANIM_STD_CAR_DRIVEBY_LEFT_LO, ANIM_STD_CAR_DRIVEBY_RIGHT_LO, ANIM_BIKE_DRIVEBY_LHS, ANIM_BIKE_DRIVEBY_RHS };
	for (int i = 0; i < ARRAY_SIZE(anims); i++) {
		CAnimBlendAssociation *assoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), anims[i]);
		if (assoc && assoc->blendDelta >= 0.0f) {
			assoc->blendDelta = -8.0f;
			if (ped->InVehicle())
				ped->RemoveWeaponModel(-1);
		}
	}
}

// A passenger shoots at whoever attacks, each from his own side of the car.
static void
DriveBy(int i, uint32 now)
{
	static uint32 nextShot[CREW_SIZE];
	static int shotsLeft[CREW_SIZE];
	static int32 lentTo[CREW_SIZE];
	static eWeaponType own[CREW_SIZE];
	CPed *ped = CrewPed(i);
	if (!ped || ped->DyingOrDead())
		return;
	// out of the car he goes back to what he had before
	if (!ped->InVehicle() && lentTo[i] == CPools::GetPedPool()->GetIndex(ped) + 1) {
		ped->SetCurrentWeapon(own[i]);
		lentTo[i] = 0;
	}
	if (!ped->InVehicle() || ped->m_nPedState != PED_DRIVING)
		return;
	CVehicle *car = ped->m_pMyVehicle;
	if (!car || car->pDriver == ped || !(car->IsCar() || car->IsBike()))
		return;
	int seat = -1;
	for (int n = 0; n < car->m_nNumMaxPassengers && n < 8; n++)
		if (car->pPassengers[n] == ped)
			seat = n;
	if (seat < 0 || (car->IsCar() && seat > 2))
		return;

	CPed *enemy = nil;
	float side = 0.0f, best = sq(car->IsCar() && car->IsRealHeli() ? 60.0f : DRIVEBY_RANGE);
	for (int n = 0; n < CREW_ENEMIES; n++) {
		if (crewEnemies[n].until <= now)
			continue;
		CPed *other = CPools::GetPedPool()->GetAt(crewEnemies[n].ped);
		if (!other || other->DyingOrDead() || IsCrew(other) || IsOffLimits(ped, other)
			|| (other->InVehicle() && other->m_pMyVehicle == car))
			continue;
		CVector to = other->GetPosition() - car->GetPosition();
		float s = DotProduct(to, car->GetRight()) > 0.0f ? 1.0f : -1.0f;
		// front right and rear right look right, rear left looks left, a pillion both ways
		if (car->IsCar() && s != (seat == 1 ? -1.0f : 1.0f))
			continue;
		if (to.MagnitudeSqr() < best) {
			best = to.MagnitudeSqr();
			enemy = other;
			side = s;
		}
	}
	if (!enemy) {
		StopDriveBy(ped);
		return;
	}

	// a pistol is no use here, he has something automatic under the seat
	if (!ped->HasWeaponSlot(WEAPONSLOT_SUBMACHINEGUN)) {
		int model = CWeaponInfo::GetWeaponInfo(WEAPONTYPE_UZI)->m_nModelId;
		if (!CStreaming::HasModelLoaded(model)) {
			CStreaming::RequestModel(model, STREAMFLAGS_DEPENDENCY);
			return;
		}
		ped->GiveWeapon(WEAPONTYPE_UZI, 1000);
	}
	eWeaponType type = ped->GetWeapon(WEAPONSLOT_SUBMACHINEGUN).m_eWeaponType;
	if (ped->GetWeapon()->m_eWeaponType != type) {
		own[i] = ped->GetWeapon()->m_eWeaponType;
		lentTo[i] = CPools::GetPedPool()->GetIndex(ped) + 1;
		ped->SetCurrentWeapon(type);
	}
	if (!ped->m_pWeaponModel)
		ped->AddWeaponModel(CWeaponInfo::GetWeaponInfo(type)->m_nModelId);

	AnimationId anim;
	if (car->IsBike())
		anim = side > 0.0f ? ANIM_BIKE_DRIVEBY_RHS : ANIM_BIKE_DRIVEBY_LHS;
	else if (car->bLowVehicle)
		anim = side > 0.0f ? ANIM_STD_CAR_DRIVEBY_RIGHT_LO : ANIM_STD_CAR_DRIVEBY_LEFT_LO;
	else
		anim = side > 0.0f ? ANIM_STD_CAR_DRIVEBY_RIGHT : ANIM_STD_CAR_DRIVEBY_LEFT;
	CAnimBlendAssociation *assoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), anim);
	if (!assoc || assoc->blendDelta < 0.0f) {
		StopDriveBy(ped);
		CAnimManager::AddAnimation(ped->GetClump(), car->IsBike() ? ((CBike*)car)->m_bikeAnimType : ASSOCGRP_STD, anim);
		nextShot[i] = now + 300; // leans out first
		shotsLeft[i] = 0;
		return;
	}
	if (now < nextShot[i] && nextShot[i] - now < 2000)
		return;
	if (shotsLeft[i] <= 0)
		shotsLeft[i] = 5;
	nextShot[i] = now + (--shotsLeft[i] > 0 ? 130 : 700);

	CColModel *col = car->GetColModel();
	CVector seatPos = ((CVehicleModelInfo*)CModelInfo::GetModelInfo(car->GetModelIndex()))->GetFrontSeatPosn();
	CVector source = car->GetMatrix() * CVector(side * (col->boundingBox.max.x + 0.25f),
		seatPos.y - (seat == 0 && car->IsCar() ? 0.1f : 0.9f), seatPos.z + 0.55f);
	source += CTimer::GetTimeStep() * car->m_vecMoveSpeed;

	CVector target = enemy->InVehicle() ? enemy->m_pMyVehicle->GetPosition() : enemy->GetPosition();
	target.x += CGeneral::GetRandomNumberInRange(-0.8f, 0.8f);
	target.y += CGeneral::GetRandomNumberInRange(-0.8f, 0.8f);
	target.z += CGeneral::GetRandomNumberInRange(-0.1f, 0.6f);
	target = source + (target - source) * 1.2f;

	CColPoint point;
	CEntity *victim = nil;
	CWorld::bIncludeBikers = true;
	CWorld::pIgnoreEntity = car;
	CWeapon::ProcessLineOfSight(source, target, point, victim, type, ped, true, true, true, true, false, true, false);
	CWorld::pIgnoreEntity = nil;
	CWorld::bIncludeBikers = false;
	// hold fire while a friend is in the way
	if (victim && (victim == FindPlayerPed() || victim == FindPlayerVehicle()
		|| (victim->IsPed() && IsCrew((CPed*)victim)) || (victim->IsVehicle() && IsCrewCar((CVehicle*)victim))))
		return;

	if (victim) {
		CVector2D ahead(target.x - source.x, target.y - source.y);
		ahead.Normalise();
		ped->GetWeapon()->DoBulletImpact(ped, victim, &source, &target, &point, ahead);
	} else
		CBulletTraces::AddTrace(&source, &target, type, ped);
	CParticle::AddParticle(PARTICLE_GUNFLASH, source, CVector(0.0f, 0.0f, 0.0f));
	DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
	CEventList::RegisterEvent(EVENT_GUNSHOT, EVENT_ENTITY_PED, ped, ped, 1000);
}

}
#include "SmartSea.inl"

namespace SmartAI
{
static void
UpdateCrew(uint32 now)
{
	CPlayerPed *player = FindPlayerPed();
	UpdateSwimmers(now);
	TidyFlights();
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
		bool wide = YouFly() || PlayerBoat() || CameOutOfWater(i, now) || DeckOf(ped) || (ped->InVehicle() && ped->m_pMyVehicle && (ped->m_pMyVehicle->IsBoat() || IsHeli(ped->m_pMyVehicle)));
		if (dist > (wide ? 350.0f : crewHolding ? 200.0f : 120.0f)) {
			if (!crewLostAt[i])
				crewLostAt[i] = now;
			else if (now - crewLostAt[i] > 30000) {
				LeaveCrew(i);
				continue;
			}
		} else
			crewLostAt[i] = 0;

		if (CrewAtSea(i, ped, dist, now)) {
			crewNoRide[i] = 0;
			continue;
		}

		if (crewStep[i] > now && crewStep[i] - now < 2000)
			continue; // he is on his way to the side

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
			if (car && ChangesRide(i, ped, dist, now))
				continue;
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

		// you took off: he leaves the car he was going for if there is a helicopter
		bool boating = CrewSwim && PlayerBoat(), anyDriver;
		bool toHeli = driving && YouFly() && ((ride && ride != target && IsHeli(ride)) || FindAircraft(i, ped, now, anyDriver));
		if (toHeli && ride && ride != target && !IsHeli(ride)) {
			DropOrder(ped);
			toDrive = toRide = false;
			ride = nil;
		}

		// far behind you and still on foot: no use running to a car here any more
		if (driving && dist > 70.0f && !ped->GetIsOnScreen() && !toHeli && !boating) {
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
		ride = driving && !boating ? FindRide(i, ped, now, asDriver, mate) : nil;
		if (driving && !boating)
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
		else if (now - crewNoRide[i] > 3000 && dist > 40.0f && !boating)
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

static void ReleaseCar(CVehicle *car, int speed);
static bool FindRoadAgain(CVehicle *car);
static bool ChaseIsOver(CVehicle *police, CVehicle *car, uint32 now);
static bool OnLongRoad(CVehicle *car); // SmartRoad.inl: speeders only show up there
static bool AtJunction(const CVector &pos);

static void
EndCrime(uint32 now)
{
	if (crime.kind == CRIME_CHASE) {
		CVehicle *police = CPools::GetVehiclePool()->GetAt(crime.police);
		if (police && police->pDriver && police->pDriver->m_nPedType == PEDTYPE_COP
			&& police->AutoPilot.m_nCarMission != MISSION_NONE) {
			if (SmartDriving)
				ReleaseCar(police, 12); // back on patrol
			else {
				police->m_bSirenOrAlarm = false;
				police->AutoPilot.m_nCarMission = MISSION_NONE; // the cop code goes on from here
			}
		}
		CVehicle *car = CPools::GetVehiclePool()->GetAt(crime.car);
		if (car && car->pDriver && !car->pDriver->IsPlayer() && car->AutoPilot.m_nCarMission == MISSION_CRUISE) {
			car->AutoPilot.m_nCruiseSpeed = 15;
			car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
			if (SmartDriving) {
				CCarCtrl::JoinCarWithRoadSystem(car);
				FindRoadAgain(car);
			}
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

// tow trucks are left alone by cops, thieves and crashes, on a job or driving home
static bool
IsTowTruck(CVehicle *car)
{
	return !strcmp(CModelInfo::GetModelInfo(car->GetModelIndex())->GetModelName(), "towtruck");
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
				|| car->bIsAmbulanceOnDuty || car->bIsFireTruckOnDuty || car->IsTaxi() || car->bIsBus || IsTowTruck(car)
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

static void BeginChase(CVehicle *police, CVehicle *car, uint32 now);

// speeders an event has had its hands on: UpdateSpeeders sees that none stays frozen
#define SPEEDERS 4
static struct Speeder { int32 car; uint32 since; CVector at; int tries; } speeders[SPEEDERS];
static int nextSpeeder;

static void
TrackSpeeder(CVehicle *car)
{
	int32 handle = CPools::GetVehiclePool()->GetIndex(car);
	int slot = 0;
	while (slot < SPEEDERS && speeders[slot].car != handle)
		slot++;
	if (slot == SPEEDERS)
		slot = nextSpeeder = (nextSpeeder + 1) % SPEEDERS;
	speeders[slot].car = handle;
	speeders[slot].since = CTimer::GetTimeInMilliseconds();
	speeders[slot].at = car->GetPosition();
	speeders[slot].tries = 0;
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
	BeginChase(police, car, now);
	return true;
}

static void
BeginChase(CVehicle *police, CVehicle *car, uint32 now)
{
	TrackSpeeder(car);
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
}

static CVehicle*
FindFugitive(void)
{
	CVector centre = FindPlayerCoors();
	if (AtJunction(centre))
		return nil;
	CVehiclePool *cars = CPools::GetVehiclePool();
	for (int i = cars->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = cars->GetSlot(i);
		if (!car || !car->IsCar() || car->VehicleCreatedBy != RANDOM_VEHICLE || car->bIsLawEnforcer
			|| car->bIsAmbulanceOnDuty || car->bIsFireTruckOnDuty || car->IsTaxi() || car->bIsBus || IsCrewCar(car) || IsTowTruck(car)
			|| car == FindPlayerVehicle() || car->AutoPilot.m_nCarMission != MISSION_CRUISE
			|| car->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS
			|| !car->pDriver || !Ours(car->pDriver) || !IsBystander(car->pDriver))
			continue;
		float dist = (car->GetPosition() - centre).Magnitude();
		if (dist > 30.0f && dist < 90.0f && OnLongRoad(car))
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
			|| Fighting(cop) || InRoadside(cop) || (cop->GetPosition() - thief->GetPosition()).MagnitudeSqr() > sq(30.0f)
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
			if ((CGeneral::GetRandomNumber() & 1) == 0 || AtJunction(FindPlayerCoors()) || !OnLongRoad(car) || !StartChase(car, now))
				EndCrime(now);
		} else if (thief->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER && !thief->EnteringCar())
			EndCrime(now);
		break;
	}
	case CRIME_CHASE:
	{
		CVehicle *car = CPools::GetVehiclePool()->GetAt(crime.car);
		CVehicle *police = CPools::GetVehiclePool()->GetAt(crime.police);
		// he left the car by himself and is running
		bool bailed = car && car->pDriver != thief && !thief->InVehicle() && police
			&& (police->GetPosition() - thief->GetPosition()).MagnitudeSqr() < sq(40.0f);
		if (!car || !police || !police->pDriver || police->pDriver->m_nPedType != PEDTYPE_COP
			|| (!bailed && (car->pDriver != thief || car->GetStatus() == STATUS_WRECKED))) {
			EndCrime(now);
			return;
		}
		if (!bailed && ChaseIsOver(police, car, now)) {
			EndCrime(now); // got away
			return;
		}
		if (bailed || (car->GetMoveSpeed().Magnitude() < 0.03f
			&& (police->GetPosition() - car->GetPosition()).MagnitudeSqr() < sq(15.0f))) {
			if (!crime.stoppedAt)
				crime.stoppedAt = now;
			if (bailed || now - crime.stoppedAt > 2500) {
				// caught: on foot from here
				bool helped = crime.rammedAt && now - crime.rammedAt < 10000;
				CPed *cop = police->pDriver;
				car->AutoPilot.m_nCarMission = MISSION_NONE;
				car->AutoPilot.m_nCruiseSpeed = 0;
				police->AutoPilot.m_nCarMission = MISSION_NONE;
				police->AutoPilot.m_nCruiseSpeed = 0;
				police->m_bSirenOrAlarm = false;
				thief->bBeingChasedByPolice = true;
				if (bailed)
					thief->SetFindPathAndFlee(cop, 20000);
				else {
					thief->bFleeAfterExitingCar = true;
					Order(thief, OBJECTIVE_LEAVE_CAR, car);
				}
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

#include "SmartTow.inl"

// ------------------------------------------------------------- crashes

enum { ACC_NONE, ACC_SHOCK, ACC_MEET, ACC_TALK, ACC_FIGHT, ACC_WAIT, ACC_LEAVE, ACC_CHECK };

#define ACC_KNEEL 5500       // ms he kneels at the body
#define ACC_REACH 2.3f       // that close to it

static struct {
	int stage;
	int32 car[2], ped[2];
	int hurt;             // which driver stays down, -1 none
	uint32 until, next, staged;
	int32 victim;         // somebody for the ambulance
	uint32 victimUntil;
	uint32 ordered;       // when he was last told to get in
} accident = { ACC_NONE, { -1, -1 }, { -1, -1 }, -1, 0, 0, 0, -1, 0, 0 };

static void StandFacing(CPed *ped, const CVector &spot); // SmartRoad.inl

static CPed*
AccidentPed(int i)
{
	return accident.ped[i] == -1 ? nil : CPools::GetPedPool()->GetAt(accident.ped[i]);
}

static CVehicle*
AccidentCar(int i)
{
	return accident.car[i] == -1 ? nil : CPools::GetVehiclePool()->GetAt(accident.car[i]);
}

static bool
InAccident(CPed *ped)
{
	return accident.stage != ACC_NONE && (AccidentPed(0) == ped || AccidentPed(1) == ped);
}

// somebody died in it, and the other one has not driven off yet
static bool
DeadlyAccident(void)
{
	return accident.hurt >= 0 && accident.stage >= ACC_WAIT;
}

// his car waits for him, no tow truck for it
static bool
ComesBackFor(CVehicle *car)
{
	return DeadlyAccident() && AccidentCar(1 - accident.hurt) == car;
}

// the game sends an ambulance for two or more, a crash gets one for one
bool
AmbulanceForOne(void)
{
	if (accident.victim == -1 || CTimer::GetTimeInMilliseconds() > accident.victimUntil)
		return false;
	CPed *ped = CPools::GetPedPool()->GetAt(accident.victim);
	return ped && ped->DyingOrDead();
}

static bool
CanCrash(CVehicle *car)
{
	if (!car || !car->IsCar() || car == FindPlayerVehicle() || car->VehicleCreatedBy != RANDOM_VEHICLE
		|| car->bIsLawEnforcer || car->bIsAmbulanceOnDuty || car->bIsFireTruckOnDuty || car->bIsBus || IsCrewCar(car)
		|| IsTowTruck(car) || (car->GetStatus() != STATUS_SIMPLE && car->GetStatus() != STATUS_PHYSICS)
		|| car->AutoPilot.m_nCarMission != MISSION_CRUISE)
		return false;
	CPed *driver = car->pDriver;
	return driver && Ours(driver) && !Fighting(driver) && !Fleeing(driver)
		&& (driver->m_nPedType == PEDTYPE_CIVMALE || driver->m_nPedType == PEDTYPE_CIVFEMALE);
}

static bool
AccidentAllowed(void)
{
	return Accidents && !CTheScripts::IsPlayerOnAMission() && !CGame::IsInInterior() && HurricaneStrength() < 0.2f;
}

static void
StartAccident(CVehicle *a, CVehicle *b, uint32 now)
{
	CVehicle *cars[2] = { a, b };
	for (int i = 0; i < 2; i++) {
		CVehicle *car = cars[i];
		if (car->GetStatus() == STATUS_SIMPLE)
			ToRealPhysics(car);
		car->AutoPilot.m_nCarMission = MISSION_NONE;
		car->AutoPilot.m_nCruiseSpeed = 0;
		car->AutoPilot.m_nTempAction = TEMPACT_WAIT;
		car->AutoPilot.m_nTimeTempAction = now + 3000;
		// or the game removes it as traffic that got stuck out of sight
		car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		car->bExtendedRange = true;
		car->m_nSetPieceExtendedRangeTime = now + 120000;
		accident.car[i] = CPools::GetVehiclePool()->GetIndex(car);
		accident.ped[i] = CPools::GetPedPool()->GetIndex(car->pDriver);
	}
	accident.stage = ACC_SHOCK;
	accident.until = now + 1500;
	accident.hurt = -1;
	if (CGeneral::GetRandomNumber() % 3 == 0) {
		// the one behind: the other has nothing in front of him when he drives off
		CVector way = b->GetPosition() - a->GetPosition();
		accident.hurt = DotProduct(way, a->GetForward()) > 1.0f && DotProduct(way, b->GetForward()) > 0.0f ? 0 : 1;
	}
	accident.next = now + 90000;
}

// can he still get into his car and drive it?
static bool
CanDriveOff(CPed *ped, CVehicle *car)
{
	return car && !car->pDriver && car->GetStatus() != STATUS_WRECKED && car->m_fHealth > 250.0f && !car->bIsInWater
		&& !car->IsUpsideDown() && !car->IsOnItsSide() && !TowOn(car) && !IsHeldUp(car)
		&& (car->GetPosition() - ped->GetPosition()).MagnitudeSqr() < sq(60.0f);
}

static bool
OutOfSight(CEntity *entity)
{
	CVector pos = entity->GetPosition();
	return (pos - FindPlayerCoors()).MagnitudeSqr() > sq(90.0f) || !TheCamera.IsSphereVisible(pos, 3.0f);
}

// straight into the seat, only where nobody sees it
static void
PutInCar(CPed *ped, CVehicle *car)
{
	ped->bIsDucking = false;
	ped->SetIdle();
	Order(ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, car);
	ped->WarpPedIntoCar(car);
}

static void
EndAccident(void)
{
	bool deadly = DeadlyAccident();
	for (int i = 0; i < 2; i++) {
		CPed *ped = AccidentPed(i);
		CVehicle *car = AccidentCar(i);
		if (ped && !ped->DyingOrDead() && !ped->InVehicle() && !Fighting(ped) && !Fleeing(ped) && ped->IsPedInControl()) {
			ped->bIsDucking = false;
			ped->ClearObjective();
			ped->m_prevObjective = OBJECTIVE_NONE;
			// Called off before he got back to his car: it must not stay behind as well
			if (deadly && i != accident.hurt && CanDriveOff(ped, car)) {
				if (OutOfSight(ped) && OutOfSight(car))
					PutInCar(ped, car);
				else
					Order(ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, car); // UpdateIdleDrivers sends him off
			} else
				ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
		}
		// called off half way: whoever still sits in his car was told to stand there
		if (car && car->pDriver && !car->pDriver->IsPlayer()
			&& (car->AutoPilot.m_nCarMission == MISSION_NONE || car->AutoPilot.m_nCruiseSpeed == 0)
			&& car->GetStatus() != STATUS_WRECKED) {
			car->SetStatus(STATUS_PHYSICS);
			CCarCtrl::JoinCarWithRoadSystem(car);
			car->AutoPilot.m_nCarMission = MISSION_CRUISE;
			car->AutoPilot.m_nTempAction = TEMPACT_NONE;
			car->AutoPilot.m_nCruiseSpeed = 12;
		}
		accident.ped[i] = accident.car[i] = -1;
	}
	accident.stage = ACC_NONE;
	accident.hurt = -1;
}

static void
StartDriving(CVehicle *car)
{
	// getting in may already have set him cruising, but at speed 0
	if (car->AutoPilot.m_nCarMission != MISSION_NONE && car->AutoPilot.m_nCruiseSpeed != 0)
		return;
	car->SetStatus(STATUS_PHYSICS);
	CCarCtrl::JoinCarWithRoadSystem(car);
	car->AutoPilot.m_nCarMission = MISSION_CRUISE;
	car->AutoPilot.m_nTempAction = TEMPACT_NONE;
	car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	car->AutoPilot.m_nCruiseSpeed = 12;
}

// One of them died. The other looks at the body, then he gets back into his car and
// drives off. The body and the wreck may be gone by then, that doesn't stop him.
static void
UpdateSurvivor(uint32 now)
{
	CPed *ped = AccidentPed(1 - accident.hurt), *victim = AccidentPed(accident.hurt);
	CVehicle *car = AccidentCar(1 - accident.hurt);
	if (!ped || ped->DyingOrDead() || !car || car->GetStatus() == STATUS_WRECKED || (car->pDriver && car->pDriver != ped)
		|| !AccidentAllowed() || (car->GetPosition() - FindPlayerCoors()).MagnitudeSqr() > sq(200.0f)) {
		EndAccident();
		return;
	}
	// something else keeps him busy, he goes to his car after that
	if (Fleeing(ped) || Fighting(ped)) {
		ped->bIsDucking = false;
		if (accident.stage != ACC_LEAVE) {
			accident.stage = ACC_LEAVE;
			accident.until = now + 90000;
		}
		accident.ordered = 0;
		if (now >= accident.until)
			EndAccident();
		return;
	}
	bool late = now >= accident.until;
	float dist = victim ? (ped->GetPosition() - victim->GetPosition()).Magnitude2D() : 100.0f;

	switch (accident.stage) {
	case ACC_WAIT: // on his way to the body
		if (!ped->IsPedInControl() && !late)
			break;
		if (victim && (dist < ACC_REACH || (late && dist < 6.0f))) {
			StandFacing(ped, victim->GetPosition());
			ped->SetLookFlag(victim, true);
			ped->SetLookTimer(ACC_KNEEL);
			ped->bIsDucking = true; // kneels down, see CPed::SetMoveAnim
			ped->Say(SOUND_PED_ACCIDENTREACTION1);
			accident.stage = ACC_CHECK;
			accident.until = now + ACC_KNEEL;
		} else if (!victim || late) {
			accident.stage = ACC_LEAVE;
			accident.until = now + 90000;
			accident.ordered = 0;
		} else if (ped->m_objective != OBJECTIVE_GOTO_CHAR_ON_FOOT)
			Order(ped, OBJECTIVE_GOTO_CHAR_ON_FOOT, victim);
		break;

	case ACC_CHECK:
		if (!late)
			break;
		ped->bIsDucking = false;
		ped->ClearLookFlag();
		accident.stage = ACC_LEAVE;
		accident.until = now + 90000;
		accident.ordered = 0;
		break;

	case ACC_LEAVE:
		if (ped->InVehicle() && ped->m_nPedState == PED_DRIVING && car->pDriver == ped) {
			StartDriving(car);
			EndAccident();
			break;
		}
		if (late) {
			EndAccident();
			break;
		}
		if (!ped->IsPedInControl())
			break;
		if (ped->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER || !accident.ordered || now - accident.ordered > 12000) {
			// a new try now and then, in case he got caught on something
			ped->ClearObjective();
			ped->m_prevObjective = OBJECTIVE_NONE;
			Order(ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, car);
			accident.ordered = now;
		}
		if (accident.until - now < 65000 && CanDriveOff(ped, car) && OutOfSight(ped) && OutOfSight(car))
			PutInCar(ped, car);
		break;
	}
}

// two drivers who have nowhere to go any more
static void
UpdateAccident(uint32 now)
{
	if (accident.stage == ACC_NONE)
		return;
	if (DeadlyAccident()) {
		UpdateSurvivor(now);
		return;
	}
	CPed *ped[2] = { AccidentPed(0), AccidentPed(1) };
	CVehicle *car[2] = { AccidentCar(0), AccidentCar(1) };
	for (int i = 0; i < 2; i++)
		if (!ped[i] || !car[i] || ped[i]->DyingOrDead() || Fleeing(ped[i])) {
			EndAccident();
			return;
		}
	if (!AccidentAllowed() || (car[0]->GetPosition() - FindPlayerCoors()).MagnitudeSqr() > sq(200.0f)) {
		EndAccident();
		return;
	}
	bool late = now >= accident.until;

	switch (accident.stage) {
	case ACC_SHOCK:
		if (!late)
			break;
		for (int i = 0; i < 2; i++)
			if (ped[i]->InVehicle() && car[i]->GetMoveSpeed().Magnitude() < 0.05f)
				Order(ped[i], OBJECTIVE_LEAVE_CAR, car[i]);
		accident.stage = ACC_MEET;
		accident.until = now + 20000;
		break;

	case ACC_MEET:
		if (late) {
			accident.hurt = -1; // nobody died, both of them drive on
			accident.stage = ACC_LEAVE;
			accident.until = now + 25000;
			break;
		}
		for (int i = 0; i < 2; i++)
			if (ped[i]->InVehicle()) {
				if (car[i]->GetMoveSpeed().Magnitude() < 0.05f && ped[i]->m_objective != OBJECTIVE_LEAVE_CAR)
					Order(ped[i], OBJECTIVE_LEAVE_CAR, car[i]);
				return;
			}
		if (!ped[0]->IsPedInControl() || !ped[1]->IsPedInControl())
			break;
		if (accident.hurt >= 0) {
			CPed *victim = ped[accident.hurt];
			accident.stage = ACC_WAIT;
			accident.until = now + 12000;
			victim->m_fHealth = 0.0f; // medics only come for those
			victim->SetDie();
			gAccidentManager.ReportAccident(victim);
			// his car stays behind, somebody has to fetch it
			TowRequest(car[accident.hurt], victim, false);
			accident.victim = accident.ped[accident.hurt];
			accident.victimUntil = now + 90000;
			CPed *other = ped[1 - accident.hurt];
			Order(other, OBJECTIVE_GOTO_CHAR_ON_FOOT, victim);
		} else if ((ped[0]->GetPosition() - ped[1]->GetPosition()).MagnitudeSqr() < sq(3.0f)) {
			for (int i = 0; i < 2; i++) {
				ped[i]->ClearObjective();
				ped[i]->m_prevObjective = OBJECTIVE_NONE;
				ped[i]->SetChat(ped[1 - i], 9000);
				ped[i]->Say(SOUND_PED_ANNOYED_DRIVER);
			}
			accident.stage = ACC_TALK;
			accident.until = now + 9000;
		} else
			for (int i = 0; i < 2; i++)
				if (ped[i]->m_objective != OBJECTIVE_GOTO_CHAR_ON_FOOT)
					Order(ped[i], OBJECTIVE_GOTO_CHAR_ON_FOOT, ped[1 - i]);
		break;

	case ACC_TALK:
		if (!late)
			break;
		for (int i = 0; i < 2; i++)
			if (ped[i]->m_nPedState == PED_CHAT)
				ped[i]->ClearChat();
		if (CGeneral::GetRandomNumber() % 3 == 0) {
			Order(ped[0], OBJECTIVE_KILL_CHAR_ON_FOOT, ped[1]);
			Order(ped[1], OBJECTIVE_KILL_CHAR_ON_FOOT, ped[0]);
			accident.stage = ACC_FIGHT;
			accident.until = now + 10000;
		} else {
			accident.stage = ACC_LEAVE;
			accident.until = now + 25000;
		}
		break;

	case ACC_FIGHT:
		if (!late)
			break;
		for (int i = 0; i < 2; i++)
			if (!ped[i]->DyingOrDead() && ped[i]->IsPedInControl()) {
				ped[i]->ClearObjective();
				ped[i]->m_prevObjective = OBJECTIVE_NONE;
			}
		accident.stage = ACC_LEAVE;
		accident.until = now + 25000;
		break;

	case ACC_LEAVE: {
		int left = 0;
		for (int i = 0; i < 2; i++) {
			if (ped[i]->InVehicle() && ped[i]->m_nPedState == PED_DRIVING && car[i]->pDriver == ped[i]) {
				StartDriving(car[i]);
				continue;
			}
			left++;
			if (ped[i]->IsPedInControl() && ped[i]->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER)
				Order(ped[i], OBJECTIVE_ENTER_CAR_AS_DRIVER, car[i]);
		}
		if (left == 0 || late)
			EndAccident();
		break;
	}
	}
}

// one that really happened in traffic, checked every frame
static void
WatchForCrash(uint32 now)
{
	if (accident.stage != ACC_NONE || (now < accident.next && accident.next - now <= 90000) || !AccidentAllowed()
		|| FindPlayerPed()->m_pWanted->GetWantedLevel() > 0)
		return;
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = pool->GetSlot(i);
		if (!car || !car->m_pDamageEntity || !car->m_pDamageEntity->IsVehicle()
			|| car->m_fDamageImpulse < 0.06f * car->m_fMass
			|| (car->GetPosition() - FindPlayerCoors()).MagnitudeSqr() > sq(80.0f))
			continue;
		CVehicle *other = (CVehicle*)car->m_pDamageEntity;
		if (CanCrash(car) && CanCrash(other)) {
			StartAccident(car, other, now);
			return;
		}
	}
}

// one car has just run into the back of another, somewhere you are not looking
static bool
StageCrash(uint32 now, float nearest, float farthest)
{
	if (accident.stage != ACC_NONE || !AccidentAllowed() || FreePedSlots() < 10
		|| CPools::GetVehiclePool()->GetNoOfFreeSpaces() < 8)
		return false;

	CVector where = FindPlayerCoors();
	CZoneInfo zone;
	CTheZones::GetZoneInfoForTimeOfDay(&where, &zone);
	CVehiclePool *pool = CPools::GetVehiclePool();
	int size = pool->GetSize(), first = CGeneral::GetRandomNumber() % size;
	for (int n = 0; n < size; n++) {
		CVehicle *a = pool->GetSlot((first + n) % size);
		if (!CanCrash(a))
			continue;
		float dist = (a->GetPosition() - where).Magnitude2D();
		if (dist < nearest || dist > farthest || TheCamera.IsSphereVisible(a->GetPosition(), 4.0f))
			continue;

		int carClass;
		int mi = CCarCtrl::ChooseModel(&zone, &carClass);
		if (mi == -1 || carClass == CCarCtrl::COPS || !CStreaming::HasModelLoaded(mi) || CModelInfo::IsBikeModel(mi)
			|| CModelInfo::IsBoatModel(mi) || mi == MI_BUS || mi == MI_COACH)
			continue;
		CVector fwd = a->GetForward();
		fwd.z = 0.0f;
		fwd.Normalise();
		float back = -a->GetColModel()->boundingBox.min.y + CModelInfo::GetColModel(mi)->boundingBox.max.y - 0.1f;
		CVector pos = a->GetPosition() - fwd * back;
		if (TheCamera.IsSphereVisible(pos, 4.0f))
			continue;
		CEntity *found[4];
		int16 num = 0;
		CWorld::FindObjectsKindaColliding(pos, 2.0f, true, &num, 4, found, false, true, false, true, false);
		bool blocked = false;
		for (int k = 0; k < num; k++)
			if (found[k] != a)
				blocked = true;
		CColPoint colPoint;
		CEntity *ground;
		CVector probe = pos;
		probe.z += 3.0f;
		if (blocked || !CWorld::ProcessVerticalLine(probe, pos.z - 10.0f, colPoint, ground, true, false, false, false, false, false, nil))
			continue;

		float angle = CGeneral::GetRandomNumberInRange(-0.25f, 0.25f);
		CVector dir(fwd.x * Cos(angle) - fwd.y * Sin(angle), fwd.x * Sin(angle) + fwd.y * Cos(angle), 0.0f);
		CAutomobile *b = new CAutomobile(mi, RANDOM_VEHICLE);
		b->GetForward() = dir;
		b->GetRight() = CVector(dir.y, -dir.x, 0.0f);
		b->GetUp() = CVector(0.0f, 0.0f, 1.0f);
		pos.z = colPoint.point.z + b->GetDistanceFromCentreOfMassToBaseOfModel();
		b->SetPosition(pos);
		b->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
		b->SetStatus(STATUS_PHYSICS);
		b->bEngineOn = true;
		CWorld::Add(b);
		if (!b->SetUpDriver()) {
			CWorld::Remove(b);
			delete b;
			return false;
		}
		b->AutoPilot.m_nCarMission = MISSION_CRUISE;
		CCarCtrl::JoinCarWithRoadSystem(b);

		if (a->IsCar()) {
			((CAutomobile*)a)->Damage.SetPanelStatus(VEHBUMPER_REAR, 2);
			((CAutomobile*)a)->Damage.ProgressDoorDamage(DOOR_BOOT);
			((CAutomobile*)a)->SetupDamageAfterLoad();
		}
		b->Damage.SetPanelStatus(VEHBUMPER_FRONT, 2);
		b->Damage.ProgressDoorDamage(DOOR_BONNET);
		b->SetupDamageAfterLoad();
		a->m_fHealth = Max(400.0f, a->m_fHealth - 150.0f);
		b->m_fHealth -= 200.0f;
		StartAccident(a, b, now);
		return true;
	}
	return false;
}

// debug menu
void
StageAccident(void)
{
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (!Enabled || !FindPlayerPed())
		return;
	EndAccident();
	static wchar text[96];
	bool made = StageCrash(now, 25.0f, 100.0f);
	if (made)
		accident.hurt = 1;
	AsciiToUnicode(made ? "Crash made out of your view, look around." : "No car out of view to crash. Try again.", text);
	CHud::SetHelpMessage(text, true);
}

// ---- club queue: people lined up at night between two spots
// The first one goes in every so often, the line moves up, and somebody new
// walks up to the back of it.
struct Queue {
	CVector front, back;   // ped positions, from spots saved in game
	float facing;          // which way the door is from the first place, degrees
	int from, until;       // open hours
};

static const Queue queues[] = {
	{ CVector(493.0f, -79.7f, 11.5f), CVector(493.9f, -90.1f, 10.0f), 46.0f, 20, 3 },
};

#define QUEUE_PEDS 9
#define QUEUE_ENTRY_MS 15000
#define QUEUE_STEPS 2.2f   // three steps from the first place to the door

// pool handles, place 0 is at the door
static int32 queuePed[ARRAY_SIZE(queues)][QUEUE_PEDS] = { { -1, -1, -1, -1, -1, -1, -1, -1, -1 } };

#define QUEUE_JOINERS 3   // passers-by on their way over at the same time

struct Joiner {
	int32 ped;
	uint32 until, gotCloser;         // gives up then, or when he makes no headway
	float closest;
	bool roundSide;                  // walks to "via" first
	CVector via;
};

static struct QueueState {
	int32 goingIn;                   // stepping through the door
	uint32 goingInUntil;
	Joiner joiner[QUEUE_JOINERS];    // walking up to the back
	uint32 nextIn, nextJoin;
	uint32 movedUp;                  // when the line last moved
	uint32 quietUntil;               // nobody lines up right after trouble
	bool stood;                      // the first line has been put there
	int32 gaveUp;                    // this one did not get there, ask somebody else
} queueState[ARRAY_SIZE(queues)] = { { -1, 0, { { -1 }, { -1 }, { -1 } } } };

static bool
InQueue(CPed *ped)
{
	int32 handle = CPools::GetPedPool()->GetIndex(ped);
	for (int q = 0; q < ARRAY_SIZE(queues); q++) {
		if (queueState[q].goingIn == handle)
			return true;
		for (int i = 0; i < QUEUE_JOINERS; i++)
			if (queueState[q].joiner[i].ped == handle)
				return true;
		for (int i = 0; i < QUEUE_PEDS; i++)
			if (queuePed[q][i] == handle)
				return true;
	}
	return false;
}

static void
ResetQueues(void)
{
	memset(queuePed, -1, sizeof(queuePed));
	memset(queueState, 0, sizeof(queueState));
	for (int q = 0; q < ARRAY_SIZE(queues); q++) {
		queueState[q].goingIn = queueState[q].gaveUp = -1;
		for (int i = 0; i < QUEUE_JOINERS; i++)
			queueState[q].joiner[i].ped = -1;
	}
}

static CPed*
QueuePed(int32 handle)
{
	return handle == -1 ? nil : CPools::GetPedPool()->GetAt(handle);
}

static bool
QueueTrouble(CPed *ped)
{
	return ped->DyingOrDead() || ped->InVehicle() || Fleeing(ped) || ped->m_objective != OBJECTIVE_NONE;
}

// back to an ordinary person walking about
static void
LeaveQueue(CPed *ped)
{
	if (ped && !ped->DyingOrDead() && ped->m_objective == OBJECTIVE_NONE && ped->IsPedInControl() && !Fleeing(ped)) {
		if (ped->m_nPedState == PED_CHAT)
			ped->ClearChat();
		ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
	}
}

static bool
QueueOpen(const Queue &queue)
{
	int hour = CClock::GetHours();
	return Enabled && CityRoutines && (hour >= queue.from || hour < queue.until)
		&& !CTheScripts::IsPlayerOnAMission() && HurricaneStrength() < 0.2f;
}

static CVector
QueueSlot(const Queue &queue, int i)
{
	CVector spot = queue.front + (queue.back - queue.front) * ((float)i / (QUEUE_PEDS - 1));
	// nobody stands dead straight behind the other
	spot.x += i & 1 ? 0.15f : -0.1f;
	bool found = false;
	float ground = CWorld::FindGroundZFor3DCoord(spot.x, spot.y, spot.z + 0.5f, &found);
	if (found && Abs(ground + 1.0f - spot.z) < 1.2f)
		spot.z = ground + 1.0f;
	return spot;
}

static CVector
QueueDoor(const Queue &queue)
{
	float facing = DEGTORAD(queue.facing);
	return QueueSlot(queue, 0) + CVector(-Sin(facing), Cos(facing), 0.0f) * QUEUE_STEPS;
}

// which way the one in this place looks: up the line, the first one at the door
static float
QueueFacing(const Queue &queue, int i)
{
	if (i == 0)
		return DEGTORAD(queue.facing);
	CVector here = QueueSlot(queue, i), ahead = QueueSlot(queue, i - 1);
	return CGeneral::GetRadianAngleBetweenPoints(ahead.x, ahead.y, here.x, here.y);
}

// nobody and no car standing there. The usual test for peds is too wide for a queue
static bool
RoomToStand(const CVector &spot)
{
	CPedPool *pool = CPools::GetPedPool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *ped = pool->GetSlot(i);
		if (ped && (ped->GetPosition() - spot).MagnitudeSqr() < sq(0.7f))
			return false;
	}
	int16 num = 0;
	CWorld::FindObjectsKindaColliding(spot, 0.3f, true, &num, 2, nil, false, true, false, false, false);
	return num == 0;
}

static bool
QueueHidden(const CVector &pos)
{
	float dist = (pos - FindPlayerCoors()).Magnitude();
	return dist >= 8.0f && (dist >= 60.0f || !TheCamera.IsSphereVisible(pos, 1.0f));
}

static CPed*
NewQueuePed(const CVector &pos, float heading)
{
	if (FreePedSlots() < 15)
		return nil;
	CZoneInfo zone;
	CVector where = pos;
	CTheZones::GetZoneInfoForTimeOfDay(&where, &zone);
	int model = CPopulation::ChooseCivilianOccupation(zone.pedGroup);
	if (model < 0 || CPopulation::IsSunbather(model))
		return nil;
	if (!CStreaming::HasModelLoaded(model)) {
		CStreaming::RequestModel(model, 0);
		return nil;
	}
	ePedType type = (ePedType)((CPedModelInfo*)CModelInfo::GetModelInfo(model))->m_pedType;
	if (type != PEDTYPE_CIVMALE && type != PEDTYPE_CIVFEMALE)
		return nil;
	CPed *ped = CPopulation::AddPed(type, model, pos);
	if (!ped)
		return nil;
	ped->m_fRotationCur = ped->m_fRotationDest = heading;
	ped->SetHeading(heading);
	return ped;
}

static void
QueueWalk(CPed *ped, const CVector &spot)
{
	if (!ped->IsPedInControl())
		return;
	if (ped->m_nPedState == PED_WANDER_PATH)
		ped->SetIdle();
	if (ped->m_nPedState == PED_IDLE || ped->m_nPedState == PED_SEEK_POS) {
		ped->SetSeek(spot, 0.3f);
		ped->SetMoveState(PEDMOVE_WALK);
	}
}

// A passer-by for the back of the line, nobody is made up for this.
// One who is level with the line or further front goes round to the back of it,
// by way of "via", instead of pushing in at the door.
static CPed*
FindJoiner(int q, int place, Joiner &joiner)
{
	const Queue &queue = queues[q];
	QueueState &state = queueState[q];
	CVector tail = QueueSlot(queue, place);
	CVector behind = queue.back - queue.front;
	behind.z = 0.0f;
	behind.Normalise();
	CVector side(behind.y, -behind.x, 0.0f);

	CPed *best = nil;
	float bestWalk = 50.0f;
	CPedPool *pool = CPools::GetPedPool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *ped = pool->GetSlot(i);
		if (!ped || !FreeBystander(ped) || ped->bFadeOut || InQueue(ped) || pool->GetIndex(ped) == state.gaveUp)
			continue;
		CVector from = ped->GetPosition();
		CVector d = from - tail;
		if (Abs(d.z) > 2.5f || d.MagnitudeSqr2D() >= sq(45.0f))
			continue;
		bool round = DotProduct(d, behind) < 0.0f;
		CVector via = tail + behind * 1.5f + side * (DotProduct(d, side) < 0.0f ? -2.5f : 2.5f);
		float walk = round ? (via - from).Magnitude2D() + (tail - via).Magnitude2D() : d.Magnitude2D();
		if (walk >= bestWalk || (round ? !Clear(from, via) || !Clear(via, tail) : !Clear(from, tail)))
			continue;
		best = ped;
		bestWalk = walk;
		joiner.roundSide = round;
		joiner.via = via;
	}
	return best;
}

// close the gaps, everybody moves towards the door
static int
QueueMoveUp(int q, uint32 now)
{
	int count = 0;
	for (int i = 0; i < QUEUE_PEDS; i++) {
		if (queuePed[q][i] == -1)
			continue;
		if (i != count) {
			queuePed[q][count] = queuePed[q][i];
			queuePed[q][i] = -1;
			queueState[q].movedUp = now;
			CPed *ped = QueuePed(queuePed[q][count]);
			if (ped && ped->m_nPedState == PED_CHAT)
				ped->ClearChat();
		}
		count++;
	}
	return count;
}

static void
UpdateQueue(int q, uint32 now)
{
	const Queue &queue = queues[q];
	QueueState &state = queueState[q];
	bool open = QueueOpen(queue);
	bool nearby = (queue.front - FindPlayerCoors()).MagnitudeSqr2D() < sq(90.0f);

	// whoever is gone, in trouble, or sent home
	for (int i = 0; i < QUEUE_PEDS; i++) {
		if (queuePed[q][i] == -1)
			continue;
		CPed *ped = QueuePed(queuePed[q][i]);
		bool trouble = ped && (QueueTrouble(ped)
			|| (ped->GetPosition() - QueueSlot(queue, i)).MagnitudeSqr2D() > sq(8.0f));
		if (ped && !trouble && open)
			continue;
		if (trouble)
			state.quietUntil = now + 60000;
		LeaveQueue(ped);
		queuePed[q][i] = -1;
	}
	int count = QueueMoveUp(q, now);

	// the one going in: three steps to the door and he is gone
	if (state.goingIn != -1) {
		CPed *ped = QueuePed(state.goingIn);
		if (!ped || QueueTrouble(ped) || !open) {
			LeaveQueue(ped);
			state.goingIn = -1;
		} else {
			CVector door = QueueDoor(queue);
			if ((door - ped->GetPosition()).MagnitudeSqr2D() < sq(0.4f) || now >= state.goingInUntil) {
				ped->bFadeOut = true; // the game removes him once he is invisible
				state.goingIn = -1;
			} else
				QueueWalk(ped, door);
		}
	}

	if (!count)
		state.nextIn = 0;
	else if (!state.nextIn)
		state.nextIn = now + QUEUE_ENTRY_MS;
	else if (open && now >= state.nextIn && state.goingIn == -1) {
		CPed *first = QueuePed(queuePed[q][0]);
		if (first && first->IsPedInControl() && (first->GetPosition() - QueueSlot(queue, 0)).MagnitudeSqr2D() < sq(0.8f)) {
			if (first->m_nPedState == PED_CHAT)
				first->ClearChat();
			state.goingIn = queuePed[q][0];
			state.goingInUntil = now + 5000;
			state.nextIn = now + QUEUE_ENTRY_MS;
			queuePed[q][0] = -1;
			count = QueueMoveUp(q, now);
		}
	}

	// the ones walking up to the back, the first to get there takes the place
	int coming = 0;
	for (int i = 0; i < QUEUE_JOINERS; i++) {
		Joiner &joiner = state.joiner[i];
		if (joiner.ped == -1)
			continue;
		CPed *ped = QueuePed(joiner.ped);
		if (!ped || QueueTrouble(ped) || !open || count >= QUEUE_PEDS || now >= joiner.until
			|| now - joiner.gotCloser > 6000) {
			if (ped && count < QUEUE_PEDS)
				state.gaveUp = joiner.ped;
			LeaveQueue(ped);
			joiner.ped = -1;
			continue;
		}
		CVector spot = QueueSlot(queue, count);
		if (joiner.roundSide && (joiner.via - ped->GetPosition()).MagnitudeSqr2D() < sq(1.0f)) {
			joiner.roundSide = false;
			joiner.closest = 1000.0f;
		}
		CVector target = joiner.roundSide ? joiner.via : spot;
		float dist = (target - ped->GetPosition()).Magnitude2D();
		if (!joiner.roundSide && dist < 0.75f && ped->IsPedInControl()) {
			queuePed[q][count++] = joiner.ped;
			joiner.ped = -1;
			continue;
		}
		if (dist < joiner.closest - 0.5f) {
			joiner.closest = dist;
			joiner.gotCloser = now;
		}
		QueueWalk(ped, target);
		coming++;
	}

	if (!open || !nearby)
		state.stood = false;
	else if (now >= state.quietUntil) {
		// the line is already standing when you come along
		if (!state.stood && !count) {
			for (int i = 0; i < QUEUE_PEDS; i++) {
				CVector spot = QueueSlot(queue, i);
				if (!QueueHidden(spot) || !RoomToStand(spot))
					continue;
				CPed *ped = NewQueuePed(spot, QueueFacing(queue, i));
				if (ped) {
					queuePed[q][i] = CPools::GetPedPool()->GetIndex(ped);
					state.stood = true;
				}
			}
			count = QueueMoveUp(q, now);
		}
		// after that only people passing by add to it
		if (coming < QUEUE_JOINERS && count + coming < QUEUE_PEDS && now >= state.nextJoin) {
			state.nextJoin = now + 2000;
			for (int i = 0; i < QUEUE_JOINERS; i++) {
				Joiner &joiner = state.joiner[i];
				if (joiner.ped != -1)
					continue;
				CPed *ped = FindJoiner(q, count, joiner);
				if (ped) {
					joiner.ped = CPools::GetPedPool()->GetIndex(ped);
					joiner.until = now + 45000;
					joiner.gotCloser = now;
					joiner.closest = 1000.0f;
				}
				break;
			}
		}
	}

	// keep the places
	for (int i = 0; i < count; i++) {
		CPed *ped = QueuePed(queuePed[q][i]);
		if (!ped || !ped->IsPedInControl())
			continue;
		if (ped->m_nPedState == PED_WANDER_PATH)
			ped->SetIdle();
		if (ped->m_nPedState != PED_IDLE && ped->m_nPedState != PED_SEEK_POS)
			continue;
		CVector spot = QueueSlot(queue, i);
		if ((spot - ped->GetPosition()).MagnitudeSqr2D() > sq(0.6f)) {
			// one after the other, like people do
			if (now - state.movedUp >= (uint32)i * 350)
				QueueWalk(ped, spot);
			continue;
		}
		if (ped->m_nPedState != PED_IDLE)
			continue;
		ped->m_fRotationDest = QueueFacing(queue, i);
		// now and then two of them talk
		if (i + 1 < count && (CGeneral::GetRandomNumber() & 255) == 0) {
			CPed *next = QueuePed(queuePed[q][i + 1]);
			if (next && next->m_nPedState == PED_IDLE && next->IsPedInControl()
				&& (next->GetPosition() - QueueSlot(queue, i + 1)).MagnitudeSqr2D() < sq(0.6f)) {
				uint32 time = 4000 + (CGeneral::GetRandomNumber() & 4095);
				ped->SetChat(next, time);
				next->SetChat(ped, time);
			}
		}
	}
}

static void
UpdateQueues(uint32 now)
{
	if (CGame::IsInInterior())
		return;
	for (int q = 0; q < ARRAY_SIZE(queues); q++)
		UpdateQueue(q, now);
}

// ---- beach day: groups on towels on the sand, gone when it rains
#define BEACH_PEOPLE 14
#define BEACH_SPOTS 16

static struct Bather {
	bool used, lies;
	int32 ped, towel;
	uint32 leaveAt;    // packs up then
	uint32 lookAt;     // leaving: looks for a way again then
	bool leaving;
} bathers[BEACH_PEOPLE];
static uint32 beachNext, beachReadSpots;
static CVector beachSpot[BEACH_SPOTS];     // saved in game with "Spot type: beach"
static float beachSpotHeading[BEACH_SPOTS];
static int numBeachSpots;

static bool
InBeach(CPed *ped)
{
	int32 handle = CPools::GetPedPool()->GetIndex(ped);
	for (int i = 0; i < BEACH_PEOPLE; i++)
		if (bathers[i].used && bathers[i].ped == handle)
			return true;
	return false;
}

static void
ResetBeach(void)
{
	memset(bathers, 0, sizeof(bathers));
	beachNext = beachReadSpots = 0;
	numBeachSpots = 0;
}

static bool
BeachOpen(void)
{
	int hour = CClock::GetHours();
	return Enabled && CityRoutines && hour >= 10 && hour < 18 && CWeather::Rain <= 0.05f
		&& HurricaneStrength() < 0.05f && !CTheScripts::IsPlayerOnAMission();
}

static void
ReadBeachSpots(void)
{
	numBeachSpots = 0;
	FILE *f = fopen("spots.txt", "r");
	if (!f)
		return;
	char line[128];
	while (numBeachSpots < BEACH_SPOTS && fgets(line, sizeof(line), f)) {
		float x, y, z, heading;
		if (sscanf(line, "beach, %f %f %f, heading %f", &x, &y, &z, &heading) == 4) {
			beachSpot[numBeachSpots] = CVector(x, y, z);
			beachSpotHeading[numBeachSpots++] = DEGTORAD(heading);
		}
	}
	fclose(f);
}

// Where somebody can be put, at ped height. needSand: the ground has to be beach.
static bool
BeachGround(const CVector &from, bool needSand, CVector &pos)
{
	CColPoint point;
	CEntity *entity = nil;
	CVector top = from;
	top.z += 3.0f;
	if (!CWorld::ProcessVerticalLine(top, from.z - 20.0f, point, entity, true, false, false, false, false, false, nil))
		return false;
	if (needSand && point.surfaceB != SURFACE_SAND && point.surfaceB != SURFACE_SAND_BEACH
		&& point.surfaceB != SURFACE_CONCRETE_BEACH)
		return false;
	float water;
	if (CWaterLevel::GetWaterLevelNoWaves(from.x, from.y, point.point.z, &water) && water > point.point.z)
		return false;
	pos = CVector(from.x, from.y, point.point.z + 1.0f);
	return true;
}

static void
RemoveTowel(Bather &b)
{
	if (b.towel == -1)
		return;
	CObject *towel = CPools::GetObjectPool()->GetAt(b.towel);
	if (towel && towel->ObjectCreatedBy == TEMP_OBJECT) {
		CWorld::Remove(towel);
		delete towel;
	}
	b.towel = -1;
}

// somebody in swimwear, nil while he is still being loaded
static CPed*
NewBather(const CVector &pos, float heading)
{
	static const int16 models[] = { MI_HFYBE, MI_HFOBE, MI_HMYBE, MI_HMOBE, MI_BFYBE, MI_BMYBE,
		MI_BFOBE, MI_BMOBE, MI_WFYBE, MI_WMYBE, MI_WFOBE, MI_WMOBE };
	int block = CAnimManager::GetAnimationBlockIndex("sunbathe");
	if (block < 0)
		return nil;
	if (!CStreaming::HasAnimLoaded(block)) {
		CStreaming::RequestAnim(block, STREAMFLAGS_DONT_REMOVE);
		return nil;
	}
	// a random one, or meanwhile any that is loaded already
	int first = CGeneral::GetRandomNumber() % ARRAY_SIZE(models), model = models[first];
	if (!CStreaming::HasModelLoaded(model)) {
		CStreaming::RequestModel(model, 0);
		int k = 1;
		while (k < ARRAY_SIZE(models) && !CStreaming::HasModelLoaded(models[(first + k) % ARRAY_SIZE(models)]))
			k++;
		if (k == ARRAY_SIZE(models))
			return nil;
		model = models[(first + k) % ARRAY_SIZE(models)];
	}
	ePedType type = (ePedType)((CPedModelInfo*)CModelInfo::GetModelInfo(model))->m_pedType;
	if (type != PEDTYPE_CIVMALE && type != PEDTYPE_CIVFEMALE)
		return nil;
	CPed *ped = CPopulation::AddPed(type, model, pos);
	if (!ped)
		return nil;
	ped->m_fRotationCur = ped->m_fRotationDest = heading;
	ped->SetHeading(heading);
	return ped;
}

// two to four together: most on towels, sometimes two standing and talking
static bool
StartBeachGroup(const CVector &centre, float heading, bool needSand)
{
	int size = 2 + CGeneral::GetRandomNumber() % 3;
	int standing = size == 4 ? 2 : 0;
	CVector fwd(-Sin(heading), Cos(heading), 0.0f), side(Cos(heading), Sin(heading), 0.0f);
	int made = 0;
	for (int k = 0; k < size; k++) {
		int slot = 0;
		while (slot < BEACH_PEOPLE && bathers[slot].used)
			slot++;
		if (slot == BEACH_PEOPLE || FreePedSlots() < 25)
			break;
		bool lies = k < size - standing;
		CVector at = lies ? centre + side * ((k - (size - standing - 1) * 0.5f) * 1.7f)
			: centre - fwd * 2.6f + side * (k == size - 1 ? 0.6f : -0.6f);
		CVector pos;
		if (!BeachGround(at, needSand, pos) || !QueueHidden(pos) || !RoomToStand(pos))
			continue;
		float facing = lies ? heading + CGeneral::GetRandomNumberInRange(-0.15f, 0.15f)
			: CGeneral::GetRadianAngleBetweenPoints(centre.x - fwd.x * 2.6f, centre.y - fwd.y * 2.6f, pos.x, pos.y);
		CPed *ped = NewBather(pos, facing);
		if (!ped)
			continue;
		Bather &b = bathers[slot];
		b.used = true;
		b.lies = lies;
		b.leaving = false;
		b.leaveAt = b.lookAt = 0;
		b.ped = CPools::GetPedPool()->GetIndex(ped);
		b.towel = -1;
		made++;
		if (lies) {
			ped->SetWaitState(WAITSTATE_SUN_BATHE_IDLE, nil);
			CVector toy(pos.x, pos.y, pos.z - 0.96f);
			CEntity *towel = CWaterLevel::CreateBeachToy(toy, BEACHTOY_ANY_TOWEL);
			if (towel) {
				towel->SetHeading(facing);
				b.towel = CPools::GetObjectPool()->GetIndex((CObject*)towel);
			}
			if (!(CGeneral::GetRandomNumber() & 3))
				CWaterLevel::CreateBeachToy(toy + side * 0.7f, BEACHTOY_LOTION);
		}
	}
	if (made && !(CGeneral::GetRandomNumber() & 3)) {
		CVector at = centre + fwd * 2.0f, ball;
		if (BeachGround(at, needSand, ball))
			CWaterLevel::CreateBeachToy(CVector(ball.x, ball.y, ball.z - 0.7f), BEACHTOY_BALL);
	}
	return made > 0;
}

static bool
BeachFree(const CVector &pos, float room)
{
	for (int i = 0; i < BEACH_PEOPLE; i++) {
		CPed *ped = bathers[i].used ? CPools::GetPedPool()->GetAt(bathers[i].ped) : nil;
		if (ped && (ped->GetPosition() - pos).MagnitudeSqr2D() < sq(room))
			return false;
	}
	return true;
}

// nothing as high as a knee between two places somebody would stand
static bool
KneeClear(const CVector &from, const CVector &to)
{
	CVector low(0.0f, 0.0f, -0.5f);
	return CWorld::GetIsLineOfSightClear(from + low, to + low, true, false, false, true, false, false, false);
}

// Up off the towel. The nearest path is often behind the sea wall, which nobody can climb,
// so only take one that can be walked straight to; till then along the sand, away from you.
// True once he is off our hands.
static bool
LeaveBeach(CPed *ped, Bather &b, uint32 now)
{
	CVector pos = ped->GetPosition(), me = FindPlayerCoors();
	if (QueueHidden(pos) && (pos - me).MagnitudeSqr() > sq(25.0f)) {
		ped->bFadeOut = true;
		return true;
	}
	bool stuck = ped->m_nWaitState == WAITSTATE_STUCK;
	if (!stuck && ped->m_nPedState == PED_SEEK_POS && (ped->m_vecSeekPos - pos).MagnitudeSqr2D() > sq(1.0f))
		return false;   // on the way
	if (now < b.lookAt)
		return false;
	b.lookAt = now + 1000;
	if (stuck)
		ped->ClearWaitState();
	ped->SetIdle();
	ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
	if (ped->m_nPedState == PED_WANDER_PATH && ped->m_pNextPathNode) {
		CVector node = ped->m_pNextPathNode->GetPosition();
		node.z += 1.0f;
		if ((node - pos).MagnitudeSqr2D() < sq(30.0f) && KneeClear(pos, node))
			return true;
		ped->SetIdle();
	}
	float away = Atan2(pos.y - me.y, pos.x - me.x);
	if (stuck)   // something thin in the way, try another line
		away += CGeneral::GetRandomNumberInRange(-1.5f, 1.5f);
	for (int n = 0; n < 8; n++) {
		// straight away from you first, then ever wider to both sides
		float angle = away + (n + 1) / 2 * (n & 1 ? 0.8f : -0.8f);
		CVector at = pos + CVector(Cos(angle), Sin(angle), 0.0f) * 12.0f, spot;
		if (BeachGround(at, true, spot) && Abs(spot.z - pos.z) < 0.7f && KneeClear(pos, spot)) {
			QueueWalk(ped, spot);
			break;
		}
	}
	return false;
}

static void
UpdateBeach(uint32 now)
{
	if (CGame::IsInInterior())
		return;
	bool open = BeachOpen();
	int people = 0;
	for (int i = 0; i < BEACH_PEOPLE; i++) {
		Bather &b = bathers[i];
		if (!b.used)
			continue;
		CPed *ped = CPools::GetPedPool()->GetAt(b.ped);
		if (!ped || ped->DyingOrDead() || ped->InVehicle() || ped->m_objective != OBJECTIVE_NONE) {
			if (!ped)
				RemoveTowel(b);
			b.used = false;
			continue;
		}
		people++;
		if (Fleeing(ped) || ped->bFleeWhenStanding) {
			// the game's own flight first, then still to be seen off the beach
			b.leaving = true;
			b.towel = -1;   // stays behind
			continue;
		}
		bool lying = ped->m_nWaitState == WAITSTATE_SUN_BATHE_IDLE;
		if (!open && !b.leaving) {
			// not all on the same second
			if (!b.leaveAt)
				b.leaveAt = now + 1 + (CGeneral::GetRandomNumber() & 4095);
			else if (now >= b.leaveAt) {
				b.leaving = true;
				if (lying) {
					ped->m_pNextPathNode = nil;
					ped->bGotUpOfMyOwnAccord = true;
					ped->SetGetUp();
					ped->ClearWaitState();
					lying = false;
				}
			}
		} else if (b.lies && !lying)
			b.leaving = true;   // got up by himself
		if (b.leaving) {
			if (!lying && ped->IsPedInControl() && ped->m_nPedState != PED_GETUP) {
				RemoveTowel(b);
				if (ped->m_nPedState == PED_CHAT)
					ped->ClearChat();
				if (LeaveBeach(ped, b, now))
					b.used = false;
			}
			continue;
		}
		// done talking: stay with the group, no strolling off
		if (!b.lies && ped->m_nPedState == PED_WANDER_PATH) {
			ped->SetIdle();
			ped->SetMoveState(PEDMOVE_STILL);
		}
		if (!b.lies && ped->m_nPedState == PED_IDLE && (CGeneral::GetRandomNumber() & 15) == 0)
			for (int j = 0; j < BEACH_PEOPLE; j++) {
				if (j == i || !bathers[j].used || bathers[j].lies || bathers[j].leaving)
					continue;
				CPed *mate = CPools::GetPedPool()->GetAt(bathers[j].ped);
				if (mate && mate->m_nPedState == PED_IDLE && (mate->GetPosition() - ped->GetPosition()).MagnitudeSqr() < sq(2.5f)) {
					uint32 time = 5000 + (CGeneral::GetRandomNumber() & 4095);
					ped->SetChat(mate, time);
					mate->SetChat(ped, time);
					break;
				}
			}
	}

	if (!open || now < beachNext || people > BEACH_PEOPLE - 2)
		return;
	beachNext = now + 2000;
	if (now >= beachReadSpots) {
		beachReadSpots = now + 30000;
		ReadBeachSpots();
	}
	CVector me = FindPlayerCoors();
	// your own spots first
	for (int i = 0; i < numBeachSpots; i++) {
		float dist = (beachSpot[i] - me).Magnitude2D();
		if (dist < 90.0f && BeachFree(beachSpot[i], 6.0f) && StartBeachGroup(beachSpot[i], beachSpotHeading[i], false))
			return;
	}
	// otherwise any sand around you
	for (int n = 0; n < 12; n++) {
		float angle = CGeneral::GetRandomNumberInRange(0.0f, TWOPI);
		float dist = CGeneral::GetRandomNumberInRange(20.0f, 70.0f);
		CVector at = me + CVector(Cos(angle), Sin(angle), 0.0f) * dist, pos;
		if (!BeachGround(at, true, pos) || !QueueHidden(pos) || !BeachFree(pos, 9.0f))
			continue;
		if (StartBeachGroup(pos, CGeneral::GetRandomNumberInRange(0.0f, TWOPI), true))
			return;
	}
}

#include "SmartRoad.inl"
#include "SmartChase.inl"

// Lamp posts and traffic lights stay up when ordinary traffic runs into them, and when
// both cars of an event with cops do: a police chase or a traffic stop. You, tow trucks
// and the other events still knock them down.
bool
PostStands(CEntity *car, CEntity *thing)
{
	if (!Enabled || !SmartDriving || !car->IsVehicle() || !thing->IsObject())
		return false;
	int mi = thing->GetModelIndex();
	if (mi != MI_TRAFFICLIGHTS && mi != MI_TRAFFICLIGHTS_VERTICAL && mi != MI_TRAFFICLIGHTS_MIAMI
		&& mi != MI_TRAFFICLIGHTS_TWOVERTICAL && mi != MI_SINGLESTREETLIGHTS1 && mi != MI_SINGLESTREETLIGHTS2
		&& mi != MI_SINGLESTREETLIGHTS3 && mi != MI_DOUBLESTREETLIGHTS && mi != MI_STREETLAMP1 && mi != MI_STREETLAMP2)
		return false;
	// one that is down or broken already is just something lying there
	if (((CObject*)thing)->bHasBeenDamaged || thing->GetUp().z < 0.9f)
		return false;
	CVehicle *v = (CVehicle*)car;
	if (!v->pDriver || v->pDriver->IsPlayer() || IsTowTruck(v)
		|| (v->GetStatus() != STATUS_SIMPLE && v->GetStatus() != STATUS_PHYSICS))
		return false;
	int32 handle = CPools::GetVehiclePool()->GetIndex(v);
	if ((crime.kind == CRIME_CHASE && (handle == crime.car || handle == crime.police))
		|| (road.stage != RD_IDLE && road.stop && (handle == road.car || handle == road.police)))
		return true;
	return v->VehicleCreatedBy == RANDOM_VEHICLE && v->AutoPilot.m_nCarMission == MISSION_CRUISE
		&& !IsChasing(v) && !InEvent(v) && !IsCrewCar(v);
}
#include "SmartWalk.inl"
#include "SmartSearch.inl"
#include "SmartNight.inl"
#include "SmartRooms.inl"

bool
KeepPed(CPed *ped)
{
	// still waiting for the ambulance
	if (accident.victim != -1 && CTimer::GetTimeInMilliseconds() <= accident.victimUntil
		&& CPools::GetPedPool()->GetAt(accident.victim) == ped)
		return true;
	if (ped->DyingOrDead())
		return false;
	// cops at a block that is still ahead of you
	if (ped->m_nPedType == PEDTYPE_COP && RoadblockDistance() > 0.0f && ((CCopPed*)ped)->m_nRoadblockVeh
		&& (ped->GetPosition() - FindPlayerCoors()).MagnitudeSqr() < sq(220.0f))
		return true;
	if (InQueue(ped) && (ped->GetPosition() - FindPlayerCoors()).MagnitudeSqr() < sq(100.0f))
		return true;
	if (InNight(ped) && (ped->GetPosition() - FindPlayerCoors()).MagnitudeSqr() < sq(110.0f))
		return true;
	if (InBeach(ped) && (ped->GetPosition() - FindPlayerCoors()).MagnitudeSqr() < sq(90.0f))
		return true;
	if (InRoadside(ped) && (ped->GetPosition() - FindPlayerCoors()).MagnitudeSqr() < sq(170.0f))
		return true;
	return IsCrew(ped) || InAccident(ped);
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
	ResetSea();
	roadblockReady = 0;
	testHours = 0;
	memset(windUntil, 0, sizeof(windUntil));
	crime.kind = CRIME_IDLE;
	crime.thief = crime.car = crime.police = -1;
	crime.next = crime.stoppedAt = crime.rammedAt = 0;
	crime.copSent = false;
	accident.stage = ACC_NONE;
	accident.victim = -1;
	accident.next = accident.staged = 0;
	ResetTow();
	ResetQueues();
	ResetBeach();
	ResetRoadside();
	ResetWalking();
	ResetNight();
}

static void
UpdateWorld(uint32 now, bool tick)
{
	UpdateStorm(now, tick);
	if (Crew)
		CrewKeys(now);
	if (Crew)
		for (int i = 0; i < CREW_SIZE; i++)
			DriveBy(i, now);
	WatchForCrash(now);
	UpdateTow(now);
	UpdateRoadside(now);
	UpdateWalking();
	CrewMakesWay(now);
	UpdateNight(now, tick);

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
	UpdateAccident(now);
	UpdateQueues(now);
	UpdateBeach(now);
	// now and then one is staged, the first after a few minutes
	if (!accident.staged)
		accident.staged = now + 180000;
	else if (now >= accident.staged)
		accident.staged = now + (FindPlayerPed()->m_pWanted->GetWantedLevel() == 0 && StageCrash(now, 45.0f, 110.0f) ? 360000 + (CGeneral::GetRandomNumber() & 0x3FFFF) : 15000);
}
}
