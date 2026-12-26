// The city through the day. More cars and people at rush hour, few at night. Clubs fill up
// in the evening and empty at closing time: people come out in twos and threes, stand about,
// take one of the taxis that wait outside or walk home, not always in a straight line.
// Only the club near you is worked out, the others are where the clock says when you get there.
// Included after SmartSearch.inl, inside namespace SmartAI.

#define CLUB_NEAR 95.0f
#define CLUB_FULL 26.0f      // people inside on a good night
#define CLUB_GUESTS 14       // on their way in or out at the same time
#define RANK_TAXIS 3
#define RANK_STEP 7.0f       // m from one taxi to the next

struct Club {
	CVector door;            // outside, where they come out
	float out;               // facing there, degrees
	CVector meet;            // where they stand about afterwards
	CVector rank;            // the first taxi, on the ground
	CVector2D way;           // that's how it faces
	float lane;              // from there to the middle of the lane next to it
	float from, until;       // hours, after midnight 24 and more
	bool line;               // has a line outside, those let people in
};

static const Club clubs[] = {
	// Malibu Club
	{ CVector(491.4f, -78.2f, 11.5f), 226.0f, CVector(500.3f, -81.5f, 10.0f), CVector(507.3f, -78.8f, 9.4f), CVector2D(0.0f, -1.0f), 7.7f, 20.0f, 27.0f, true },
	// Pole Position Club
	{ CVector(97.3f, -1470.2f, 10.4f), 180.0f, CVector(90.0f, -1475.3f, 10.4f), CVector(64.7f, -1474.8f, 9.3f), CVector2D(-0.9908f, 0.1351f), 2.2f, 20.0f, 28.0f, false },
	// The Greasy Chopper
	{ CVector(-597.6f, 652.3f, 11.2f), 0.0f, CVector(-601.0f, 655.3f, 11.0f), CVector(-596.4f, 658.5f, 9.9f), CVector2D(0.9923f, 0.1240f), 2.0f, 19.0f, 26.0f, false },
};

enum { GUEST_NONE, GUEST_IN, GUEST_OUT, GUEST_STANDS, GUEST_TAXI };
enum { RANK_EMPTY, RANK_COMES, RANK_PARKS, RANK_OUT, RANK_WAITS, RANK_LOADS, RANK_LEAVES };

struct Guest {
	int32 ped, taxi;
	int stage, party;
	uint32 until;
	CVector spot;
};

struct RankTaxi {
	int32 car;
	int stage;
	uint32 until;
	Glide glide;
};

static struct {
	int club;                // + 1, 0: none near
	float inside;
	uint32 nextOut, nextIn, nextTaxi, called;
	int party, partyLeft;    // the ones just coming out
	CVector partySpot;
	Guest guest[CLUB_GUESTS];
	RankTaxi taxi[RANK_TAXIS];
	RankTaxi coming;
	CVector past;            // the road beyond the rank, that is where the one sent for goes
} night;

// ------------------------------------------------------------- the clock

static float
ClockHour(void)
{
	return CClock::GetHours() + CClock::GetMinutes() / 60.0f;
}

// one value for every hour, and in between
static float
ByHour(const float *values)
{
	float hour = ClockHour();
	int h = (int)hour % 24;
	float part = hour - (int)hour;
	return values[h] * (1.0f - part) + values[(h + 1) % 24] * part;
}

static float
RushHour(bool cars)
{
	//                               0     1     2     3     4     5     6     7     8     9    10    11
	static const float drive[] = { 0.90f, 0.80f, 0.70f, 0.65f, 0.65f, 0.70f, 0.90f, 1.25f, 1.45f, 1.20f, 1.00f, 1.00f,
	//                               12    13    14    15    16    17    18    19    20    21    22    23
	                               1.10f, 1.10f, 1.00f, 1.05f, 1.25f, 1.45f, 1.35f, 1.10f, 1.00f, 1.00f, 1.00f, 0.95f };
	static const float walk[] = { 0.90f, 0.60f, 0.60f, 0.60f, 0.60f, 0.65f, 0.80f, 1.10f, 1.25f, 1.10f, 1.00f, 1.05f,
	                              1.20f, 1.15f, 1.00f, 1.00f, 1.10f, 1.25f, 1.20f, 1.10f, 1.00f, 1.00f, 1.00f, 1.00f };
	return ByHour(cars ? drive : walk);
}

// how many should be inside by now
static float
ClubCrowd(const Club &club)
{
	float hour = ClockHour();
	if (hour < 12.0f)
		hour += 24.0f;
	float up = (hour - club.from) / 4.0f, down = (club.until - hour) / 1.2f;
	return CLUB_FULL * Clamp(Min(up, down), 0.0f, 1.0f);
}

static bool
NightQuiet(void)
{
	return Enabled && DailyRhythm && !CTheScripts::IsPlayerOnAMission() && !CGame::IsInInterior() && HurricaneStrength() < 0.2f;
}

// ------------------------------------------------------------- drunks

static void
MakeDrunk(CPed *ped)
{
	Brain &b = GetBrain(ped);
	b.drunk = 2;
	b.stumble = CTimer::GetTimeInMilliseconds() + 6000 + (CGeneral::GetRandomNumber() & 8191);
}

// called for everybody on foot four times a second
static void
UpdateDrunk(CPed *ped, Brain &b, uint32 now)
{
	if (!DailyRhythm || !IsBystander(ped) || ped->InVehicle())
		return;
	float hour = ClockHour();
	if (!b.drunk) {
		if (hour < 22.0f && hour >= 5.0f)
			return;
		// more of them round the clubs
		int share = night.club ? 40 : 16;
		b.drunk = 1;
		if ((CGeneral::GetRandomNumber() & 255) < share)
			MakeDrunk(ped);
	}
	if (b.drunk != 2 || now < b.stumble)
		return;
	b.stumble = now + 14000 + (CGeneral::GetRandomNumber() & 16383);
	if (ped->m_nPedState != PED_WANDER_PATH || ped->m_nWaitState != WAITSTATE_FALSE || !ped->IsPedInControl()
		|| ped->m_nMoveState != PEDMOVE_WALK || (ped->GetPosition() - FindPlayerCoors()).MagnitudeSqr() > sq(45.0f))
		return;
	// not on the road
	float z;
	uint8 surface;
	if (!Ground(ped->GetPosition(), z, surface) || !OffRoadSurface(surface))
		return;
	int what = CGeneral::GetRandomNumber() & 7;
	ped->Say(SOUND_PED_CHAT);
	if (what == 0) {
		ped->SetFall(2500, ANIM_STD_KO_FRONT, false);
		b.stumble += 30000;
	} else if (what < 5) {
		uint32 time = 1800 + (CGeneral::GetRandomNumber() & 2047);
		ped->SetWaitState(WAITSTATE_LOOK_ABOUT, &time);
	}
}

// from one side to the other, but never far off his way
static float
DrunkSway(CPed *ped)
{
	if (!DailyRhythm || ped->m_nPedState != PED_WANDER_PATH || GetBrain(ped).drunk != 2)
		return 0.0f;
	float t = CTimer::GetTimeInMilliseconds() * 0.001f + (ped->m_randomSeed & 63);
	return 0.38f * Sin(t * 1.5f) + 0.17f * Sin(t * 3.7f);
}

// ------------------------------------------------------------- the taxis outside

// so much before the place he leaves the lane
static float
PullLength(const Club &club)
{
	return Max(8.5f, club.lane * 1.9f);
}

static CVector
RankSlot(const Club &club, int i)
{
	return CVector(club.rank.x - club.way.x * RANK_STEP * i, club.rank.y - club.way.y * RANK_STEP * i, club.rank.z);
}

static CVehicle*
RankCar(const RankTaxi &t)
{
	return t.stage == RANK_EMPTY ? nil : CPools::GetVehiclePool()->GetAt(t.car);
}

static bool
InRank(int32 handle)
{
	for (int i = 0; i < RANK_TAXIS; i++)
		if (night.taxi[i].stage != RANK_EMPTY && night.taxi[i].car == handle)
			return true;
	return false;
}

int
StandingTaxis(void)
{
	int count = 0;
	for (int i = 0; i < RANK_TAXIS; i++)
		if (night.taxi[i].stage != RANK_EMPTY)
			count++;
	return count;
}

// back into the traffic, or whatever is left of it
static void
FreeTaxi(RankTaxi &t, int speed)
{
	CVehicle *car = RankCar(t);
	t.stage = RANK_EMPTY;
	if (!car)
		return;
	((CAutomobile*)car)->SetTaxiLight(false);
	if (car->pDriver && !car->pDriver->IsPlayer() && !car->pDriver->DyingOrDead() && car->pDriver->m_nPedState == PED_DRIVING)
		ReleaseCar(car, speed);
	else {
		car->bCollisionProof = false;
		if (car->VehicleCreatedBy == MISSION_VEHICLE)
			Claim(car, false);
	}
}

static int
TaxiModel(void)
{
	static const int models[] = { MI_TAXI, MI_CABBIE, MI_ZEBRA, MI_KAUFMAN };
	int first = CGeneral::GetRandomNumber() & 3;
	for (int i = 0; i < 4; i++)
		if (CStreaming::HasModelLoaded(models[(first + i) & 3]))
			return models[(first + i) & 3];
	CStreaming::RequestModel(models[first & 1], 0);
	return -1;
}

// Would a taxi standing like that touch a lamp post, a palm, a wall? "at" is on the ground
// or a little above it.
static bool
RoomFor(const CVector &at, const CVector &heading)
{
	CVector way = Flat(heading), right = RightOf(way), c = at;
	float z;
	uint8 surface;
	if (Ground(at, z, surface))
		c.z = z;
	c.z += 0.9f; // over the kerb
	for (int i = -1; i <= 1; i++)
		for (int side = -1; side <= 1; side += 2)
			if (CWorld::TestSphereAgainstWorld(c + way * (i * 2.1f) + right * (side * 0.55f), 0.6f, nil, true, false, false, true, true, false))
				return false;
	return true;
}

// the same all the way along
static bool
PathClear(const Glide &g)
{
	for (int leg = 0; leg < g.legs; leg++) {
		int steps = (int)g.len[leg] + 1;
		for (int i = 1; i <= steps; i++) {
			CVector pos, heading;
			Curve(g.at[leg], g.dir[leg], g.at[leg + 1], g.dir[leg + 1], g.len[leg], i / (float)steps, pos, heading);
			if (!RoomFor(pos, heading))
				return false;
		}
	}
	return true;
}

static bool
RankFree(const Club &club, const CVector &slot, CVehicle *own = nil)
{
	CVector way(club.way.x, club.way.y, 0.0f), right = RightOf(way);
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *other = pool->GetSlot(i);
		if (!other || other == own)
			continue;
		CVector d = other->GetPosition() - slot;
		if (Abs(d.z) > 3.0f || d.MagnitudeSqr2D() > sq(12.0f))
			continue;
		CBox &box = other->GetColModel()->boundingBox;
		float c = Abs(DotProduct2D(other->GetForward(), way)), s = Abs(DotProduct2D(other->GetForward(), right));
		if (Abs(DotProduct2D(d, way)) < 2.7f + box.max.y * c + box.max.x * s
			&& Abs(DotProduct2D(d, right)) < 1.1f + box.max.x * c + box.max.y * s)
			return false;
	}
	return RoomFor(slot, way);
}

// stood there before you came round the corner
static void
PutTaxi(const Club &club, int i, uint32 now)
{
	CVector slot = RankSlot(club, i);
	float dist = (slot - FindPlayerCoors()).Magnitude();
	if (dist < 22.0f || (dist < 75.0f && TheCamera.IsSphereVisible(slot, 4.0f)) || !RankFree(club, slot)
		|| CPools::GetVehiclePool()->GetNoOfFreeSpaces() < 8 || FreePedSlots() < 12)
		return;
	float z;
	uint8 surface;
	if (!Ground(slot + CVector(0.0f, 0.0f, 1.0f), z, surface))
		return; // that part of the map isn't there yet
	int model = TaxiModel();
	if (model == -1)
		return;
	CAutomobile *car = new CAutomobile(model, RANDOM_VEHICLE);
	slot.z = z + car->m_fHeightAboveRoad;
	car->SetPosition(slot);
	PlaceTruck(car, slot, CVector(club.way.x, club.way.y, 0.0f), 0.0f);
	car->SetStatus(STATUS_PHYSICS);
	car->bEngineOn = true;
	CVisibilityPlugins::SetClumpAlpha(car->GetClump(), 0); // fades in
	CWorld::Add(car);
	car->SetUpDriver();
	Claim(car, true);
	Stop(car);
	car->SetTaxiLight(true);
	night.taxi[i].car = CPools::GetVehiclePool()->GetIndex(car);
	night.taxi[i].stage = RANK_WAITS;
}

// a free taxi in the lane next to the rank, about to pass it
static bool
PullsIn(const Club &club, CVehicle *car, const CVector &slot, bool called)
{
	CVector way(club.way.x, club.way.y, 0.0f), d = slot - car->GetPosition();
	float along = DotProduct2D(d, way), aside = DotProduct2D(d, RightOf(way));
	if (called) // comes round the corner for it, no need to be straight in the lane
		return along > Max(9.0f, club.lane * 1.5f) && along < PullLength(club) + 21.0f && aside > 0.0f && aside < club.lane + 5.5f && Abs(d.z) < 3.0f
			&& DotProduct(Flat(car->GetForward()), way) > 0.4f && car->GetMoveSpeed().MagnitudeSqr() < sq(0.25f);
	return along > PullLength(club) + 1.5f && along < PullLength(club) + 12.5f && Abs(aside - club.lane) < 1.7f && Abs(d.z) < 3.0f
		&& DotProduct(Flat(car->GetForward()), way) > 0.93f && car->GetMoveSpeed().MagnitudeSqr() < sq(0.34f);
}

static bool
FreeCab(CVehicle *car)
{
	return car->IsCar() && car->IsTaxi() && car->VehicleCreatedBy == RANDOM_VEHICLE && car->pDriver && Ours(car->pDriver)
		&& car->pDriver->m_nPedState == PED_DRIVING && !car->m_nNumPassengers && !car->m_nNumGettingIn && car != FindPlayerVehicle()
		&& (car->GetStatus() == STATUS_SIMPLE || car->GetStatus() == STATUS_PHYSICS) && !InEvent(car);
}

// false: something solid is in the way from here
static bool
MoveTaxi(const Club &club, int i, CVehicle *car, uint32 now)
{
	RankTaxi &t = night.taxi[i];
	CVector way(club.way.x, club.way.y, 0.0f), slot = RankSlot(club, i);
	slot.z = car->GetPosition().z;
	CVector at[3] = { car->GetPosition(), slot, slot }, dir[3] = { Flat(car->GetForward()), way, way };
	int points = 2;
	if (DotProduct2D(slot - at[0], way) > PullLength(club) + 5.5f) {
		// stays in the lane at first, so he doesn't mow down what stands at the kerb before the rank
		at[1] = slot - way * PullLength(club) - RightOf(way) * club.lane;
		points = 3;
	}
	StartGlide(t.glide, points, at, dir, Clamp(car->GetMoveSpeed().Magnitude() * 50.0f, 3.5f, 9.0f), true, now, now);
	if (!PathClear(t.glide))
		return false;
	car->bCollisionProof = true;
	t.car = CPools::GetVehiclePool()->GetIndex(car);
	t.stage = RANK_PARKS;
	t.until = now + 20000;
	return true;
}

// Back into the lane where the rank is well off the road. false: he finds his own way.
static bool
PullOut(const Club &club, int i, CVehicle *car, uint32 now)
{
	if (club.lane < 4.0f)
		return false;
	RankTaxi &t = night.taxi[i];
	CVector way(club.way.x, club.way.y, 0.0f);
	CVector at[2] = { car->GetPosition(), car->GetPosition() + way * (club.lane * 1.8f) - RightOf(way) * club.lane };
	CVector dir[2] = { Flat(car->GetForward()), way };
	StartGlide(t.glide, 2, at, dir, 7.0f, false, now, now);
	if (!PathClear(t.glide))
		return false;
	((CAutomobile*)car)->SetTaxiLight(false);
	car->bCollisionProof = true;
	t.stage = RANK_OUT;
	t.until = now + 20000;
	return true;
}

// Out of your sight, on a road that leads past the rank the right way round: the road
// network is followed backwards from there.
static CVehicle*
CabUpstream(const Club &club, const CVector &slot)
{
	const int most = 60;
	static int node[most], next[most];
	static float dist[most];
	CVector way(club.way.x, club.way.y, 0.0f), lane = slot - RightOf(way) * club.lane;
	int count = 0;
	float best = 12.0f;
	for (int i = 0; i < ThePaths.m_numCarPathNodes; i++) {
		CPathNode &from = ThePaths.m_pathNodes[i];
		CVector d = lane - from.GetPosition();
		if (from.bWaterPath || d.MagnitudeSqr2D() > sq(80.0f) || Abs(d.z) > 5.0f)
			continue;
		for (int k = 0; k < from.numLinks; k++) {
			int to = ThePaths.ConnectedNode(from.firstLink + k);
			CVector along = Flat(ThePaths.m_pathNodes[to].GetPosition() - from.GetPosition());
			float length = (ThePaths.m_pathNodes[to].GetPosition() - from.GetPosition()).Magnitude2D(), at = DotProduct2D(d, along);
			if (DotProduct2D(along, way) < 0.8f || at < -2.0f || at > length + 2.0f || Abs(DotProduct2D(d, RightOf(along))) > best)
				continue;
			best = Abs(DotProduct2D(d, RightOf(along)));
			node[0] = i;
			next[0] = to;
			dist[0] = Max(0.0f, at);
			count = 1;
		}
	}
	int model = TaxiModel();
	if (count) {
		// he is sent past the rank, so that he follows the road until he pulls in
		int at = next[0], from = node[0];
		for (int n = 0; n < 6; n++) {
			night.past = ThePaths.m_pathNodes[at].GetPosition();
			if (DotProduct2D(night.past - slot, way) > 22.0f)
				break;
			int on = -1;
			float straight = 0.3f;
			for (int k = 0; k < ThePaths.m_pathNodes[at].numLinks; k++) {
				int to = ThePaths.ConnectedNode(ThePaths.m_pathNodes[at].firstLink + k);
				float dot = DotProduct2D(Flat(ThePaths.m_pathNodes[to].GetPosition() - night.past), way);
				if (to != from && !ThePaths.m_pathNodes[to].bDisabled && dot > straight) {
					straight = dot;
					on = to;
				}
			}
			if (on == -1)
				break;
			from = at;
			at = on;
		}
	}
	if (!count || model == -1 || CPools::GetVehiclePool()->GetNoOfFreeSpaces() < 8 || FreePedSlots() < 10)
		return nil;
	for (int n = 0; n < count; n++) {
		CPathNode &here = ThePaths.m_pathNodes[node[n]];
		CVector pos;
		int16 num = 0;
		if (dist[n] > 45.0f && (here.GetPosition() - FindPlayerCoors()).MagnitudeSqr2D() > sq(50.0f)
			&& LanePoint(node[n], next[n], pos) && !TheCamera.IsSphereVisible(pos, 6.0f)) {
			CWorld::FindObjectsKindaColliding(pos, 9.0f, true, &num, 2, nil, false, true, false, false, false);
			float z;
			uint8 surface;
			if (!num && Ground(pos + CVector(0.0f, 0.0f, 1.0f), z, surface)) {
				CAutomobile *car = new CAutomobile(model, RANDOM_VEHICLE);
				pos.z = z + car->m_fHeightAboveRoad;
				car->SetPosition(pos);
				PlaceTruck(car, pos, ThePaths.m_pathNodes[next[n]].GetPosition() - here.GetPosition(), 7.0f);
				car->SetStatus(STATUS_PHYSICS);
				car->bEngineOn = true;
				car->bExtendedRange = true; // keep it while it is out of sight
				car->m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 60000;
				CVisibilityPlugins::SetClumpAlpha(car->GetClump(), 0);
				CWorld::Add(car);
				car->SetUpDriver();
				car->SetTaxiLight(true);
				car->AutoPilot.m_nTempAction = TEMPACT_NONE;
				car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
				car->AutoPilot.m_nCruiseSpeed = 15;
				car->AutoPilot.m_fMaxTrafficSpeed = 15;
				car->AutoPilot.m_nCarMission = MISSION_NONE; // told where to in a moment
				return car;
			}
		}
		for (int k = 0; k < here.numLinks && count < most && dist[n] < 170.0f; k++) {
			int before = ThePaths.ConnectedNode(here.firstLink + k);
			CPathNode &there = ThePaths.m_pathNodes[before];
			CCarPathLink &link = ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[here.firstLink + k]];
			if (before == next[n] || there.bDisabled || there.bWaterPath || (before >= node[n] ? link.numLeftLanes : link.numRightLanes) <= 0)
				continue;
			bool known = false;
			for (int i = 0; i < count && !known; i++)
				known = node[i] == before;
			if (known)
				continue;
			node[count] = before;
			next[count] = node[n];
			dist[count++] = dist[n] + (there.GetPosition() - here.GetPosition()).Magnitude2D();
		}
	}
	return nil;
}

static void
UpdateRank(const Club &club, bool open, uint32 now, bool tick)
{
	CPlayerPed *player = FindPlayerPed();
	bool shots = player->m_nPedState == PED_ATTACK && !player->GetWeapon()->IsTypeMelee();
	int most = CCarCtrl::MaxNumberOfCarsInUse >= 18 ? RANK_TAXIS : 2;
	for (int i = 0; i < RANK_TAXIS; i++) {
		RankTaxi &t = night.taxi[i];
		if (t.stage == RANK_EMPTY)
			continue;
		CVehicle *car = RankCar(t);
		CVector slot = RankSlot(club, i);
		if (!car || !car->pDriver || car->pDriver->IsPlayer() || car->pDriver->DyingOrDead() || car->pDriver->m_nPedState != PED_DRIVING
			|| car->GetStatus() == STATUS_WRECKED || (player->m_pMyVehicle == car && player->EnteringCar())
			|| (t.stage >= RANK_WAITS && (car->GetPosition() - slot).MagnitudeSqr2D() > sq(3.0f))) {
			FreeTaxi(t, 12);
			continue;
		}
		if (shots && (car->GetPosition() - player->GetPosition()).MagnitudeSqr() < sq(30.0f)) {
			FreeTaxi(t, 28);
			continue;
		}
		switch (t.stage) {
		case RANK_PARKS:
			if (RunGlide(car, nil, t.glide, now) && now < t.until)
				break;
			car->bCollisionProof = false;
			Stop(car);
			((CAutomobile*)car)->SetTaxiLight(true);
			t.stage = RANK_WAITS;
			break;
		case RANK_OUT:
			if (!RunGlide(car, nil, t.glide, now) || now >= t.until)
				FreeTaxi(t, 12);
			break;
		case RANK_WAITS:
			if (!tick)
				break;
			Stop(car);
			// the next one moves up
			if (i > 0 && night.taxi[i - 1].stage == RANK_EMPTY && RankFree(club, RankSlot(club, i - 1), car)) {
				if (MoveTaxi(club, i - 1, car, now))
					t.stage = RANK_EMPTY;
			} else if (!open && !night.inside && i == 0) {
				t.stage = RANK_LEAVES;
				t.until = now + 8000;
			}
			break;
		case RANK_LOADS: {
			if (!tick)
				break;
			Stop(car);
			bool more = false;
			for (int k = 0; k < CLUB_GUESTS; k++)
				if (night.guest[k].stage == GUEST_TAXI && night.guest[k].taxi == t.car)
					more = true;
			if (more && now < t.until)
				break;
			t.stage = car->m_nNumPassengers ? RANK_LEAVES : RANK_WAITS;
			t.until = now + 8000;
			break;
		}
		case RANK_LEAVES:
			Stop(car);
			if (!car->m_nNumGettingIn && (!TrafficComing(car, nil) || now >= t.until) && !PullOut(club, i, car, now))
				FreeTaxi(t, 12);
			break;
		}
	}

	// the one sent for
	if (night.coming.stage == RANK_COMES) {
		CVehicle *car = CPools::GetVehiclePool()->GetAt(night.coming.car);
		if (!car || !FreeCab(car))
			night.coming.stage = RANK_EMPTY;
		else if (now >= night.coming.until || !open) {
			night.coming.stage = RANK_EMPTY;
			ReleaseCar(car, 12);
		} else if (tick) {
			// he pulls in on the way, at the first empty place
			int place = 0;
			while (place < RANK_TAXIS - 1 && night.taxi[place].stage != RANK_EMPTY)
				place++;
			CVector way(club.way.x, club.way.y, 0.0f), d = RankSlot(club, place) - car->GetPosition();
			float along = DotProduct2D(d, way);
			if (along < 7.0f && along > -25.0f && Abs(DotProduct2D(d, RightOf(way))) < 14.0f) {
				night.coming.stage = RANK_EMPTY; // missed it, drives on
				ReleaseCar(car, 12);
			} else {
				if (car->AutoPilot.m_nCarMission == MISSION_NONE)
					DriveTo(car, night.past);
				car->AutoPilot.m_nSwitchDistance = 6;
				car->AutoPilot.m_nCruiseSpeed = d.MagnitudeSqr2D() < sq(40.0f) ? 8 : 15;
			}
		}
	}
	if (!tick || !open)
		return;

	int place = 0;
	while (place < RANK_TAXIS && night.taxi[place].stage != RANK_EMPTY)
		place++;
	for (int i = place; i < RANK_TAXIS; i++)
		if (night.taxi[i].stage != RANK_EMPTY)
			return; // still moving up
	if (place >= most)
		return;
	CVector slot = RankSlot(club, place);
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = pool->GetSlot(i);
		if (!car || !FreeCab(car))
			continue;
		bool called = night.coming.stage == RANK_COMES && night.coming.car == pool->GetIndex(car);
		if (!PullsIn(club, car, slot, called) || !RankFree(club, slot, car))
			continue;
		// not past here if a palm or a lamp post is in the way, a bit farther on it may work
		if ((!called && car->AutoPilot.m_nCarMission != MISSION_CRUISE) || !MoveTaxi(club, place, car, now))
			continue;
		if (called)
			night.coming.stage = RANK_EMPTY;
		ToRealPhysics(car);
		Claim(car, true);
		return;
	}
	if (now < night.nextTaxi)
		return;
	night.nextTaxi = now + 1000;
	PutTaxi(club, place, now);
	if (night.taxi[place].stage != RANK_EMPTY || night.coming.stage != RANK_EMPTY || now < night.called)
		return;
	// you are looking: one comes driving
	night.called = now + 20000;
	CVehicle *car = CabUpstream(club, slot);
	if (!car)
		return;
	night.coming.car = pool->GetIndex(car);
	night.coming.stage = RANK_COMES;
	night.coming.until = now + 60000;
}

// ------------------------------------------------------------- the people

static bool
InNight(CPed *ped)
{
	if (!night.club)
		return false;
	int32 handle = CPools::GetPedPool()->GetIndex(ped);
	for (int i = 0; i < CLUB_GUESTS; i++)
		if (night.guest[i].stage != GUEST_NONE && night.guest[i].ped == handle)
			return true;
	return false;
}

// is a club open round here? The streets there stay busy all night
static bool
NightSpot(void)
{
	return night.club != 0 && night.inside > 3.0f;
}

static Guest*
FreeGuest(void)
{
	for (int i = 0; i < CLUB_GUESTS; i++)
		if (night.guest[i].stage == GUEST_NONE)
			return &night.guest[i];
	return nil;
}

static CVector
OnGround(CVector at)
{
	bool found = false;
	float z = CWorld::FindGroundZFor3DCoord(at.x, at.y, at.z + 0.7f, &found);
	if (found && Abs(z + 1.0f - at.z) < 1.6f)
		at.z = z + 1.0f;
	return at;
}

static void
SendHome(Guest &g, CPed *ped)
{
	g.stage = GUEST_NONE;
	LeaveQueue(ped);
}

// the first taxi, if it still takes somebody
static CVehicle*
TaxiFor(Guest &g, uint32 now)
{
	RankTaxi &t = night.taxi[0];
	CVehicle *car = RankCar(t);
	if (!car)
		return nil;
	if (t.stage == RANK_WAITS) {
		t.stage = RANK_LOADS;
		t.until = now + 46000;
		return car;
	}
	if (t.stage != RANK_LOADS)
		return nil;
	// his friends are getting in, is there a seat left?
	int going = 0;
	bool friends = false;
	for (int i = 0; i < CLUB_GUESTS; i++)
		if (night.guest[i].stage == GUEST_TAXI && night.guest[i].taxi == t.car) {
			going++;
			friends = friends || night.guest[i].party == g.party;
		}
	return friends && going + car->m_nNumPassengers < Min(3, (int)car->m_nNumMaxPassengers) ? car : nil;
}

static void
UpdateGuests(const Club &club, bool open, uint32 now)
{
	for (int i = 0; i < CLUB_GUESTS; i++) {
		Guest &g = night.guest[i];
		if (g.stage == GUEST_NONE)
			continue;
		CPed *ped = QueuePed(g.ped);
		if (!ped || ped->DyingOrDead()) {
			g.stage = GUEST_NONE;
			continue;
		}
		if (g.stage == GUEST_TAXI) {
			CVehicle *car = CPools::GetVehiclePool()->GetAt(g.taxi);
			if (ped->InVehicle())
				g.stage = GUEST_NONE;
			else if (!car || !InRank(g.taxi) || now >= g.until || Fleeing(ped)
				|| (ped->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER && ped->m_nPedState != PED_ENTER_CAR)) {
				g.stage = GUEST_NONE;
				WanderOff(ped);
			}
			continue;
		}
		if (QueueTrouble(ped)) {
			g.stage = GUEST_NONE;
			continue;
		}
		float dist = (g.spot - ped->GetPosition()).Magnitude2D();
		switch (g.stage) {
		case GUEST_IN:
			if (dist < 0.9f) {
				ped->bFadeOut = true; // the game removes him once he is invisible
				night.inside += 1.0f;
				g.stage = GUEST_NONE;
			} else if (!open || now >= g.until)
				SendHome(g, ped);
			else
				QueueWalk(ped, g.spot);
			break;
		case GUEST_OUT:
			if (dist < 0.7f || now >= g.until) {
				g.stage = GUEST_STANDS;
				g.until = now + 5000 + (CGeneral::GetRandomNumber() & 8191);
			} else
				QueueWalk(ped, g.spot);
			break;
		case GUEST_STANDS: {
			if (now >= g.until) {
				for (int k = 0; k < CLUB_GUESTS; k++) // they go together
					if (night.guest[k].stage == GUEST_STANDS && night.guest[k].party == g.party)
						night.guest[k].until = Min(night.guest[k].until, now + 300);
				if (ped->m_nPedState == PED_CHAT)
					ped->ClearChat();
				// one party takes the same way home
				CVehicle *taxi = g.party % 5 < 3 ? TaxiFor(g, now) : nil;
				if (taxi) {
					ped->ClearObjective();
					ped->m_prevObjective = OBJECTIVE_NONE;
					Order(ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, taxi);
					g.stage = GUEST_TAXI;
					g.taxi = night.taxi[0].car;
					g.until = now + 45000;
				} else
					SendHome(g, ped);
				break;
			}
			if (ped->m_nPedState == PED_SEEK_POS || ped->m_nPedState == PED_WANDER_PATH)
				ped->SetIdle();
			if (ped->m_nPedState != PED_IDLE)
				break;
			for (int k = 0; k < CLUB_GUESTS; k++) {
				Guest &o = night.guest[k];
				CPed *other = k != i && o.stage == GUEST_STANDS && o.party == g.party ? QueuePed(o.ped) : nil;
				if (!other)
					continue;
				ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(other->GetPosition().x, other->GetPosition().y,
					ped->GetPosition().x, ped->GetPosition().y);
				if (other->m_nPedState == PED_IDLE && other->IsPedInControl() && now + 2000 < g.until && now + 2000 < o.until) {
					uint32 time = Min(g.until, o.until) - now;
					g.until = o.until = Max(g.until, o.until);
					ped->SetChat(other, time);
					other->SetChat(ped, time);
				}
				break;
			}
			break;
		}
		}
	}

	bool crowded = FreePedSlots() < 28;
	float want = ClubCrowd(club);

	// out they come
	if (night.partyLeft > 0) {
		Guest *g = FreeGuest();
		if (crowded || !g || night.inside < 1.0f)
			night.partyLeft = 0;
		else if (now >= night.nextOut && RoomToStand(club.door)) {
			CPed *ped = NewQueuePed(OnGround(club.door), DEGTORAD(club.out));
			if (ped) {
				if (ped->GetClump())
					CVisibilityPlugins::SetClumpAlpha(ped->GetClump(), 0); // fades in
				float a = night.partyLeft * 2.1f + night.party;
				g->ped = CPools::GetPedPool()->GetIndex(ped);
				g->stage = GUEST_OUT;
				g->party = night.party;
				g->spot = OnGround(night.partySpot + CVector(Cos(a) * 0.75f, Sin(a) * 0.75f, 0.0f));
				g->until = now + 25000;
				if ((CGeneral::GetRandomNumber() & 7) < 5)
					MakeDrunk(ped);
				else
					GetBrain(ped).drunk = 1;
				night.inside -= 1.0f;
				night.partyLeft--;
			}
			night.nextOut = now + 1100;
		}
	} else if (now >= night.nextOut) {
		bool leave = night.inside > want + (open ? 1.0f : 0.0f);
		night.nextOut = now + (leave ? 2500 : 24000) + (CGeneral::GetRandomNumber() & (leave ? 2047 : 8191));
		// now and then somebody goes home early
		if (!crowded && night.inside >= 1.0f && (leave || (CGeneral::GetRandomNumber() & 1))) {
			night.party++;
			night.partyLeft = (leave ? 2 : 1) + CGeneral::GetRandomNumber() % (leave ? 2 : 3);
			float a = CGeneral::GetRandomNumberInRange(0.0f, TWOPI), r = CGeneral::GetRandomNumberInRange(0.0f, 2.4f);
			night.partySpot = club.meet + CVector(Cos(a) * r, Sin(a) * r, 0.0f);
		} else if (crowded && leave)
			night.inside -= 2.0f; // they left without you noticing
	}

	// and in
	if (night.inside >= want || !open || now < night.nextIn)
		return;
	night.nextIn = now + 4000 + (CGeneral::GetRandomNumber() & 4095);
	if (club.line) {
		night.inside = want; // the line outside sees to that
		return;
	}
	Guest *g = FreeGuest();
	CPed *best = nil;
	float bestDist = sq(38.0f);
	CPedPool *pool = CPools::GetPedPool();
	for (int i = pool->GetSize() - 1; i >= 0 && g; i--) {
		CPed *ped = pool->GetSlot(i);
		if (!ped || !FreeBystander(ped) || ped->bFadeOut || GetBrain(ped).drunk == 2 || InQueue(ped))
			continue;
		CVector d = ped->GetPosition() - club.door;
		if (Abs(d.z) < 3.0f && d.MagnitudeSqr2D() < bestDist) {
			bestDist = d.MagnitudeSqr2D();
			best = ped;
		}
	}
	if (best) {
		g->ped = pool->GetIndex(best);
		g->stage = GUEST_IN;
		g->spot = OnGround(club.door);
		g->until = now + 40000;
	} else
		night.inside += 1.0f;
}

// ------------------------------------------------------------- together

static void
CloseNight(void)
{
	for (int i = 0; i < CLUB_GUESTS; i++)
		if (night.guest[i].stage != GUEST_NONE) {
			CPed *ped = QueuePed(night.guest[i].ped);
			if (ped && night.guest[i].stage != GUEST_TAXI)
				LeaveQueue(ped);
		}
	for (int i = 0; i < RANK_TAXIS; i++)
		if (night.taxi[i].stage != RANK_EMPTY)
			FreeTaxi(night.taxi[i], 12);
	int party = night.party;
	memset(&night, 0, sizeof(night));
	night.party = party;
}

static void
ResetNight(void)
{
	memset(&night, 0, sizeof(night));
}

// every frame
static void
UpdateNight(uint32 now, bool tick)
{
	if (tick || !night.club) {
		int here = 0;
		if (NightQuiet())
			for (int i = 0; i < ARRAY_SIZE(clubs); i++)
				// a little farther to leave than to come
				if ((clubs[i].door - FindPlayerCoors()).MagnitudeSqr2D() < sq(CLUB_NEAR + (night.club == i + 1 ? 15.0f : 0.0f)))
					here = i + 1;
		if (here && here != night.club && ClubCrowd(clubs[here - 1]) <= 0.0f)
			here = 0;
		if (here != night.club) {
			if (night.club)
				CloseNight();
			if (here) {
				night.club = here;
				night.inside = (int)ClubCrowd(clubs[here - 1]);
				night.nextOut = now + 3000;
			}
		}
	}
	if (!night.club)
		return;
	const Club &club = clubs[night.club - 1];
	bool open = ClubCrowd(club) > 0.0f;
	UpdateRank(club, open, now, tick);
	if (!tick)
		return;
	if (!open && night.inside < 1.0f)
		night.inside = 0.0f;
	UpdateGuests(club, open, now);
	if (open || night.inside > 0.0f)
		return;
	// the last ones are gone
	for (int i = 0; i < CLUB_GUESTS; i++)
		if (night.guest[i].stage != GUEST_NONE)
			return;
	if (!StandingTaxis())
		CloseNight();
}
