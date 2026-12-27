// Where people work: offices, warehouses, workshops, shops and cafes. The same way of putting
// things in as in a home, with other things. Included by SmartHomes.inl.

static bool
OnEdge(const RoomDef &room, const GapDef &gap)
{
	return gap.x > room.x0 - 0.1f && gap.x < room.x1 + 0.1f && gap.y > room.y0 - 0.1f && gap.y < room.y1 + 0.1f;
}

// a shop shows what it has, a warehouse only wants light
static void
WorkWindow(int kind, GapDef &gap)
{
	float height = home.style->height;
	if (kind == K_SHOP || kind == K_TABLES) {
		gap.low = 0.55f;
		gap.high = 2.7f;
	} else if (kind == K_DEPOT || kind == K_WORKS || kind == K_STOCK) {
		gap.low = home.style->windowLow;
		gap.high = height - 0.5f;
	} else {
		gap.low = home.style->trade <= TRADE_SCREENS ? 0.8f : 1.0f;
		gap.high = 2.4f;
	}
}

// ------------------------------------------------------------- odds and ends

static void
Strips(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	float w = room.x1 - room.x0, d = room.y1 - room.y0;
	int nx = Max(1, (int)(w / 5.0f + 0.4f)), ny = Max(1, (int)(d / 5.0f + 0.4f));
	for (int i = 0; i < nx * ny; i++) {
		float x = room.x0 + w * (i % nx + 0.5f) / nx, y = room.y0 + d * (i / nx + 0.5f) / ny;
		if (s.light == LIGHT_STRIP)
			AddThingAt(P_STRIP, x, y, s.height - 0.28f, w > d ? 90.0f : 0.0f, 1.0f, 0);
		else if (s.light == LIGHT_FAN && nx * ny > 1)
			AddThingAt(P_FAN, x, y, s.height - 0.5f, 30.0f * i, 0.8f, 0);
		else if (s.light == LIGHT_CHANDELIER && nx * ny > 1)
			AddThingAt(P_CHANDELIER, x, y, s.height - pieces[P_CHANDELIER].tall * 0.45f, 0.0f, 0.45f, 0);
		else
			AddThingAt(P_SHADE, x, y, s.height - 0.56f, 0.0f, 1.0f, 0);
		AddLampAt(x, y, s.height - 0.6f, nx * ny == 1 ? 1.0f : 0.72f, Clamp(s.height + 3.2f, 5.0f, 8.0f));
	}
}

// Keep this ground, if it is free and leaves room to walk.
static bool
Claim(const RoomDef &room, const FloorRect &r, float gap, float tall)
{
	if (!FreeGround(room, r, gap) || !Walkable(&r))
		return false;
	Take(r, tall);
	Solid(r, 0.0f, tall);
	return true;
}

static FloorRect
Lying(float x, float y, float across, float deep, bool alongX)
{
	return alongX ? Around(x, y, across, deep) : Around(x, y, deep, across);
}

// Somewhere to hang a thing so wide on the wall, with nothing tall in front.
static bool
HangSpot(const RoomDef &room, float w, float low, int &side, float &u)
{
	static const float places[] = { 0.5f, 0.28f, 0.72f, 0.12f, 0.88f };
	int from = (int)(HomeRandom() * 4.0f);
	for (int k = 0; k < 20; k++) {
		side = (from + k) & 3;
		float length = SideLength(room, side);
		if (length < w + 0.3f)
			continue;
		u = Clamp(length * places[k / 4], w * 0.5f + 0.15f, length - w * 0.5f - 0.15f);
		if (GapInWall(room, side, u - w * 0.5f, u + w * 0.5f, true) || GapInWall(room, side, u - w * 0.5f, u + w * 0.5f, false))
			continue;
		FloorRect r = AtWall(room, side, u - w * 0.5f, u + w * 0.5f, 0.0f, 0.03f);
		bool free = true;
		for (int i = 0; i < home.numTaken && free; i++)
			free = home.takenTall[i] <= low - 0.05f || !Overlap(r, home.taken[i], 0.0f);
		for (int i = 0; i < home.numHung && free; i++)
			free = !Overlap(r, home.hung[i], 0.15f);
		if (!free)
			continue;
		if (home.numHung < HOME_HUNG)
			home.hung[home.numHung++] = r;
		return true;
	}
	return false;
}

static bool
HangPiece(const RoomDef &room, int piece, float low, float size)
{
	int side;
	float u;
	if (!HangSpot(room, pieces[piece].across * size, low, side, u))
		return false;
	FloorRect r = AtWall(room, side, u, u, 0.0f, pieces[piece].deep * size + 0.01f);
	AddThingAt(piece, (r.x0 + r.x1) * 0.5f, (r.y0 + r.y1) * 0.5f, low, sideFaces[side], size, 0);
	return true;
}

static bool
Poster(const RoomDef &room, int tex, float w, float h, float low, int frame)
{
	int side;
	float u;
	if (!HangSpot(room, w, low, side, u))
		return false;
	if (frame >= 0)
		AddBlockAt(AtWall(room, side, u - w * 0.5f - 0.04f, u + w * 0.5f + 0.04f, 0.0f, 0.02f), low - 0.04f, low + h + 0.04f, frame, frame, 0);
	AddBlockAt(AtWall(room, side, u - w * 0.5f, u + w * 0.5f, 0.0f, 0.03f), low, low + h, tex, tex, 0);
	return true;
}

// a table of our own: top and four legs
static bool
Bench(const RoomDef &room, float x, float y, float across, float deep, float tall, bool alongX, int top, int legs)
{
	FloorRect r = Lying(x, y, across, deep, alongX);
	if (!Claim(room, r, 0.0f, tall))
		return false;
	AddBlockAt(r, tall - 0.06f, tall, top, top, 0);
	for (int k = 0; k < 4; k++) {
		float lx = k & 1 ? r.x1 - 0.09f : r.x0 + 0.09f, ly = k & 2 ? r.y1 - 0.09f : r.y0 + 0.09f;
		AddBlockAt(Around(lx, ly, 0.07f, 0.07f), 0.0f, tall - 0.06f, legs, legs, 0);
	}
	return true;
}

// several next to each other along one wall
static int
Row(const RoomDef &room, int piece, int many, float size, float ahead, int want)
{
	int put = 0, side = -1;
	CVector at;
	for (int i = 0; i < many; i++) {
		WallSpot w = PutAtWall(room, piece, size, ahead, want, side, side >= 0 ? &at : nil, 0);
		if (!w.found)
			break;
		side = w.side;
		at = CVector((w.rect.x0 + w.rect.x1) * 0.5f, (w.rect.y0 + w.rect.y1) * 0.5f, 0.0f);
		put++;
	}
	return put;
}

static void
WaterCooler(const RoomDef &room)
{
	WallSpot w = FindWall(room, 0.34f, 0.34f, 1.4f, 0.4f, NO_WINDOW, -1, nil);
	if (!w.found)
		return;
	AddBlockAt(w.rect, 0.0f, 0.96f, T_WHITE, T_WHITE, 0xE8E8E0);
	AddBlockAt(AtWall(room, w.side, w.u - 0.12f, w.u + 0.12f, 0.07f, 0.31f), 0.96f, 1.36f, T_WHITE, T_WHITE, 0x90C8F0);
	AddBlockAt(AtWall(room, w.side, w.u - 0.10f, w.u + 0.10f, 0.35f, 0.40f), 0.62f, 0.72f, T_CHROME, T_CHROME, 0);
	Take(w.rect, 1.4f);
	Solid(w.rect, 0.0f, 1.36f);
}

// where you pay or say who you are, near the door, room for somebody behind it
static bool
PayHere(const RoomDef &room, float across, bool door)
{
	const HomeStyle &s = *home.style;
	WallSpot w = FindWall(room, across, 1.65f, 1.06f, 0.8f, 0, -1, door ? &home.in : nil);
	if (!w.found)
		return false;
	float a = w.u - across * 0.5f, b = w.u + across * 0.5f;
	FloorRect body = AtWall(room, w.side, a, b, 1.05f, 1.6f);
	AddBlockAt(body, 0.0f, 1.0f, s.cupboard, s.top, 0);
	AddBlockAt(AtWall(room, w.side, a - 0.04f, b + 0.04f, 1.0f, 1.67f), 1.0f, 1.06f, s.top, s.top, 0);
	Take(w.rect, 1.06f);
	Solid(body, 0.0f, 1.06f);
	FloorRect t = AtWall(room, w.side, w.u + across * 0.22f, w.u + across * 0.22f, 1.32f, 1.32f);
	if (s.trade > TRADE_SCREENS)
		AddThingAt(P_TILL, t.x0, t.y0, 1.06f, sideFaces[w.side] + 180.0f, 0.85f, 0);
	if (s.trade == TRADE_CAFE || s.trade == TRADE_DINER) {
		FloorRect m = AtWall(room, w.side, w.u - across * 0.2f, w.u - across * 0.2f, 1.30f, 1.30f);
		AddThingAt(P_COFFEE_MAKER, m.x0, m.y0, 1.06f, sideFaces[w.side] + 180.0f, 0.7f, 0);
		// stools in front
		for (float u = a + 0.45f; u < b - 0.3f; u += 0.8f) {
			FloorRect q = AtWall(room, w.side, u, u, 1.95f, 1.95f);
			PutAt(room, P_STOOL, q.x0, q.y0, 0.0f, 0.9f, 0.0f, 0);
		}
		// the shelf behind
		if (!GapInWall(room, w.side, a, b, true)) {
			AddBlockAt(AtWall(room, w.side, a, b, 0.0f, 0.42f), 0.0f, 0.95f, s.cupboard, s.top, 0);
			for (int i = 0; i < 3; i++) {
				static const int menu[] = { T_POSTER_MENU, T_POSTER_BURGER, T_POSTER_PIZZA };
				float u = w.u + (i - 1) * 0.85f;
				AddBlockAt(AtWall(room, w.side, u - 0.33f, u + 0.33f, 0.0f, 0.03f), 1.75f, 2.41f, menu[i], T_WHITE, 0);
			}
		}
	} else {
		FloorRect q = AtWall(room, w.side, w.u - across * 0.25f, w.u - across * 0.25f, 1.32f, 1.32f);
		AddThingAt(P_PHONE, q.x0, q.y0, 1.065f, sideFaces[w.side] + 180.0f, 0.8f, 0);
		FloorRect c = AtWall(room, w.side, w.u, w.u, 0.62f, 0.62f);
		AddThingAt(s.trade > TRADE_SCREENS ? P_STOOL : P_CHAIR_OFFICE, c.x0, c.y0, 0.0f, sideFaces[w.side], s.trade > TRADE_SCREENS ? 0.8f : 0.95f, 0);
	}
	return true;
}

// ------------------------------------------------------------- offices

// a desk with somebody's work on it, and the chair behind; faces: the way the one in the chair looks
static bool
DeskAt(const RoomDef &room, float x, float y, float faces, float size)
{
	const HomeStyle &s = *home.style;
	const Piece &p = pieces[s.bedPiece];
	if (!PutAt(room, s.bedPiece, x, y, faces, size, 0.0f, 0))
		return false;
	float a = DEGTORAD(faces), fx = Cos(a), fy = Sin(a), top = p.tall * size + 0.005f, back = p.deep * size * 0.5f + 0.32f;
	PutAt(room, P_CHAIR_OFFICE, x - fx * back, y - fy * back, faces, 1.0f, -0.15f, 0);
	float half = p.across * size * 0.5f;
	#define ON_DESK(side, ahead) x - fy * (side) * half + fx * (ahead), y + fx * (side) * half + fy * (ahead)
	if (s.trade == TRADE_SCREENS) {
		// two of the machines everybody wants now
		for (int k = -1; k <= 1; k += 2) {
			float cx = x - fy * k * 0.3f + fx * 0.12f, cy = y + fx * k * 0.3f + fy * 0.12f;
			AddBlockAt(Lying(cx, cy, 0.42f, 0.36f, Abs(fx) < 0.5f), top, top + 0.36f, T_WHITE, T_WHITE, 0xE0D8C0);
			AddBlockAt(Lying(cx - fx * 0.181f, cy - fy * 0.181f, 0.34f, 0.01f, Abs(fx) < 0.5f), top + 0.05f, top + 0.31f, T_COMPUTER, T_WHITE, 0);
		}
	} else if (HomeRandom() < 0.75f)
		AddThingAt(P_TYPEWRITER, ON_DESK(0.0f, -0.05f), top, faces + 180.0f, 0.75f, 0);
	AddThingAt(P_PHONE, ON_DESK(0.62f, -0.05f), top, faces + 180.0f, 0.7f, 0);
	if (HomeRandom() < 0.7f)
		AddThingAt(P_MAGAZINES, ON_DESK(-0.6f, 0.05f), top, HomeRandom() * 360.0f, 0.7f, 0);
	#undef ON_DESK
	return true;
}

static float
DeskSize(void)
{
	return home.style->bedPiece == P_DESK_PAPERS ? 0.68f : home.style->bedPiece == P_DESK_WHITE ? 0.78f : 0.82f;
}

static void
OfficeFloor(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	const Piece &p = pieces[s.bedPiece];
	FloorRect in = Inner(room);
	float size = DeskSize(), w = in.x1 - in.x0, d = in.y1 - in.y0;
	float cellX = p.across * size + 1.0f, cellY = p.deep * size + 1.75f;
	int nx = (int)((w - 0.6f) / cellX), ny = (int)((d - 0.8f) / cellY);
	bool screens = s.wealth <= 4 && s.wealth != 2;
	for (int j = 0; j < ny; j++)
		for (int i = 0; i < nx; i++) {
			float x = (in.x0 + in.x1) * 0.5f + (i - (nx - 1) * 0.5f) * cellX, y = (in.y0 + in.y1) * 0.5f + (j - (ny - 1) * 0.5f) * cellY;
			// not every place is taken
			bool put = HomeRandom() < 0.9f && (DeskAt(room, x, y, 270.0f, size) || DeskAt(room, x, y - 0.4f, 270.0f, size) || DeskAt(room, x, y + 0.4f, 270.0f, size));
			if (put && screens) {
				// a screen in front, to be left alone
				FloorRect r = Around(x, y - p.deep * size * 0.5f - 0.1f, p.across * size + 0.1f, 0.05f);
				if (FreeGround(room, r, 0.0f) && Walkable(&r)) {
					AddBlockAt(r, 0.05f, 1.35f, s.floorBed, T_CHROME, 0);
					Take(r, 1.35f);
					Solid(r, 0.0f, 1.35f);
				}
			}
		}
	Row(room, P_FILES, w * d > 60.0f ? 6 : 4, 0.85f, 0.6f, NO_WINDOW);
	if (w * d > 60.0f)
		Row(room, P_FILES, 4, 0.85f, 0.6f, NO_WINDOW | WANT_CORNER);
	WaterCooler(room);
	if (s.trade == TRADE_SCREENS) {
		// what the world is doing
		Poster(room, T_SCREENS, 2.7f, 0.9f, 1.75f, T_MARBLE_BLACK);
		Poster(room, T_SCREENS, 2.7f, 0.9f, 1.75f, T_MARBLE_BLACK);
	}
	Plant(room, s.wealth);
	Plant(room, s.wealth);
	HangPiece(room, P_WALL_CLOCK, 2.2f, 0.7f);
	if (s.wealth <= 3)
		HangPiece(room, P_AIRCON, s.height - 0.95f, 1.0f);
	Poster(room, T_PINBOARD, 1.3f, 1.0f, 1.2f, T_WOOD);
	Pictures(room, w * d > 60.0f ? 3 : 1);
}

static void
Reception(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	FloorRect in = Inner(room);
	bool counter = false;
	// the counter looks at the door
	for (int k = 0; k < 10; k++) {
		static const float aside[5] = { 0.0f, 0.9f, -0.9f, 1.7f, -1.7f };
		float x = (in.x0 + in.x1) * 0.5f + aside[k % 5], y = in.y1 - (k < 5 ? 1.5f : 1.9f), across = k < 5 ? 2.4f : 1.8f;
		FloorRect r = Around(x, y, across, 0.7f), all = Around(x, y + 0.45f, across, 1.6f);
		if (!FreeGround(room, all, 0.0f) || !Walkable(&all))
			continue;
		AddBlockAt(Around(x, y - 0.05f, across, 0.5f), 0.0f, 1.02f, s.cupboard, s.top, 0);
		AddBlockAt(Around(x, y, across + 0.1f, 0.74f), 1.02f, 1.08f, s.top, s.top, 0);
		Take(r, 1.1f);
		Solid(r, 0.0f, 1.08f);
		PutAt(room, P_CHAIR_OFFICE, x, y + 0.8f, 270.0f, 1.0f, -0.1f, 0);
		AddThingAt(P_PHONE, x + across * 0.3f, y, 1.085f, 90.0f, 0.7f, 0);
		AddThingAt(P_MAGAZINES, x - across * 0.3f, y, 1.085f, 20.0f, 0.8f, 0);
		if (s.wealth >= 4) {
			AddThingAt(P_LAMP, x - across * 0.42f, y, 1.08f, 0.0f, 0.55f, 0);
			AddLampAt(x - across * 0.42f, y, 1.6f, 0.35f, 3.0f);
		}
		counter = true;
		break;
	}
	if (!counter && !PayHere(room, 2.2f, true))
		PayHere(room, 1.6f, true);
	WallSpot sofa = PutAtWall(room, s.sofa, 1.0f, 1.3f, WANT_MIDDLE, -1, nil, 0);
	if (sofa.found) {
		float a = DEGTORAD(sideFaces[sofa.side]), o = pieces[s.sofa].deep * 0.5f + 0.45f + pieces[s.coffee].deep * 0.4f;
		float x = (sofa.rect.x0 + sofa.rect.x1) * 0.5f + Cos(a) * o, y = (sofa.rect.y0 + sofa.rect.y1) * 0.5f + Sin(a) * o;
		if (PutAt(room, s.coffee, x, y, sideFaces[sofa.side], 0.8f, 0.0f, 0))
			AddThingAt(P_MAGAZINES, x + 0.1f, y, pieces[s.coffee].tall * 0.8f + 0.02f, 50.0f, 0.8f, 0);
	}
	PutAtWall(room, s.chair, 1.0f, 0.5f, 0, -1, nil, 0);
	PutAtWall(room, s.chair, 1.0f, 0.5f, 0, -1, nil, 0);
	if (s.wealth <= 3)
		PutAtWall(room, P_VENDING, 1.0f, 0.6f, NO_WINDOW | WANT_CORNER, -1, nil, 0);
	PutAtWall(room, P_COATS, 0.8f, 0.0f, WANT_CORNER | NO_WINDOW, -1, nil, 0);
	Plant(room, s.wealth);
	Plant(room, s.wealth);
	HangPiece(room, P_WALL_CLOCK, 2.1f, 0.7f);
	Pictures(room, 3);
}

static void
PrivateOffice(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	bool office = s.trade <= TRADE_SCREENS;
	float x = (room.x0 + room.x1) * 0.5f, y = (room.y0 + room.y1) * 0.5f, size = DeskSize() * 0.95f;
	float a = home.random >> 19 & 1 ? 0.0f : 270.0f;
	for (int k = 0; k < 18; k++) {
		float dx = ((k % 3) - 1) * 0.45f, dy = ((k / 3 % 3) - 1) * 0.45f, faces = k < 9 ? a : a == 0.0f ? 270.0f : 0.0f;
		if (!DeskAt(room, x + (k % 9 ? dx : 0.0f), y + (k % 9 ? dy : 0.0f), faces, size))
			continue;
		// who comes to see you
		float b = DEGTORAD(faces), o = pieces[s.bedPiece].deep * size * 0.5f + pieces[s.chair].deep * 0.5f + 0.12f;
		PutAt(room, s.chair, x + (k % 9 ? dx : 0.0f) + Cos(b) * o, y + (k % 9 ? dy : 0.0f) + Sin(b) * o, faces + 180.0f, 1.0f, -0.02f, 0);
		break;
	}
	Row(room, P_FILES, office ? 2 : 3, 0.85f, 0.5f, NO_WINDOW | WANT_CORNER);
	if (s.wealth >= 4)
		PutAtWall(room, P_BOOKS_LOW, 0.8f, 0.5f, WANT_MIDDLE, -1, nil, 0);
	if (office) {
		Plant(room, s.wealth);
		Pictures(room, 2);
	} else {
		Poster(room, T_PINBOARD, 1.3f, 1.0f, 1.2f, T_WOOD);
		Poster(room, home.random >> 20 & 1 ? T_POSTER_GIRLS : T_POSTER_SHIP, 0.7f, 0.95f, 1.2f, -1);
		PutAtWall(room, P_CARTON, 0.8f, 0.0f, WANT_CORNER, -1, nil, 0);
		PutAtWall(room, P_CARTON, 0.7f, 0.0f, WANT_CORNER, -1, nil, 0);
		PutAtWall(room, P_BIN, 0.6f, 0.0f, WANT_CORNER, -1, nil, 0);
		HangPiece(room, P_AIRCON, 2.2f, 0.9f);
	}
}

static void
BossOffice(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	FloorRect in = Inner(room);
	float x = (in.x0 + in.x1) * 0.5f, y = (in.y0 + in.y1) * 0.5f;
	for (int k = 0; k < 18; k++) {
		static const float shift[3] = { 0.0f, 0.6f, -0.6f };
		float cx = x + shift[k % 3], cy = y + shift[k / 3 % 3], faces = k < 9 ? 270.0f : 0.0f, a = DEGTORAD(faces);
		if (!DeskAt(room, cx, cy, faces, DeskSize() * 1.1f))
			continue;
		if (s.rug >= 0)
			Rug(cx, cy, 4.2f, 3.2f, s.rug, 0);
		float o = pieces[s.bedPiece].deep * DeskSize() * 0.55f + pieces[s.chair].deep * 0.5f + 0.3f;
		for (int side = -1; side <= 1; side += 2)
			PutAt(room, s.chair, cx + Cos(a) * o - Sin(a) * side * 0.65f, cy + Sin(a) * o + Cos(a) * side * 0.65f, faces + 180.0f, 1.0f, -0.02f, 0);
		break;
	}
	PutAtWall(room, P_BOOKCASE, 1.0f, 0.6f, WANT_MIDDLE | NO_WINDOW, -1, nil, 0);
	WallSpot sofa = PutAtWall(room, s.sofa == P_BENCH ? P_SOFA_BLACK : s.sofa, 0.95f, 0.5f, WANT_MIDDLE, -1, nil, 0);
	if (sofa.found)
		Picture(room, sofa.side, sofa.u, 1.35f, home.random >> 20);
	PutAtWall(room, P_SAFE, 0.8f, 0.4f, WANT_CORNER, -1, nil, 0);
	WallSpot c = PutAtWall(room, s.wealth >= 4 ? P_CHEST_WIDE : P_CHEST, 1.0f, 0.4f, WANT_MIDDLE, -1, nil, 0);
	if (c.found) {
		OnTop(P_LAMP, c.rect, s.wealth >= 4 ? 0.87f : 1.04f, 0.0f, 0.7f);
		AddLampAt((c.rect.x0 + c.rect.x1) * 0.5f, (c.rect.y0 + c.rect.y1) * 0.5f, 1.7f, 0.4f, 3.5f);
	}
	Plant(room, 4);
	Plant(room, 4);
	Pictures(room, 3);
}

static void
Meeting(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	FloorRect in = Inner(room);
	float w = in.x1 - in.x0, d = in.y1 - in.y0, x = (in.x0 + in.x1) * 0.5f, y = (in.y0 + in.y1) * 0.5f;
	bool alongX = w > d;
	int top = s.wealth >= 4 ? s.top : T_ROSEWOOD, chair = s.chair == P_CHAIR_TUBE ? P_CHAIR_TUBE : P_CHAIR_OFFICE;
	for (float across = Clamp(Max(w, d) - 2.8f, 1.8f, 5.0f); across > 1.7f; across -= 0.3f) {
		FloorRect r = Lying(x, y, across, 1.25f, alongX);
		FloorRect room_ = Lying(x, y, across + 0.4f, 2.6f, alongX);
		if (!Walkable(&room_) || !Claim(room, r, 0.0f, 0.76f))
			continue;
		AddBlockAt(r, 0.70f, 0.76f, top, top, 0);
		AddBlockAt(Lying(x, y, across - 0.9f, 0.5f, alongX), 0.0f, 0.70f, s.cupboard, s.cupboard, 0);
		int seats = (int)(across / 0.85f);
		float out = 0.625f + pieces[chair].deep * 0.5f - 0.12f;
		for (int i = 0; i < seats * 2; i++) {
			float t = (i / 2 - (seats - 1) * 0.5f) * 0.85f, o = i & 1 ? out : -out;
			PutAt(room, chair, alongX ? x + t : x + o, alongX ? y + o : y + t, alongX ? (i & 1 ? 270.0f : 90.0f) : (i & 1 ? 180.0f : 0.0f), 1.0f, -0.16f, 0);
		}
		AddThingAt(P_PHONE, x, y, 0.765f, 90.0f, 0.7f, 0);
		for (int i = 0; i < 3; i++)
			AddThingAt(P_MAGAZINES, alongX ? x + (i - 1) * across * 0.3f + 0.3f : x + 0.25f, alongX ? y + 0.25f : y + (i - 1) * across * 0.3f + 0.3f, 0.762f, i * 40.0f, 0.7f, 0);
		break;
	}
	PutAtWall(room, P_TV_STAND, 0.9f, 0.4f, WANT_CORNER, -1, nil, 0);
	Poster(room, T_PINBOARD, 1.7f, 1.1f, 1.1f, T_CHROME);
	Plant(room, s.wealth);
	Plant(room, s.wealth);
	Pictures(room, 2);
}

// shelves with cartons, along a wall
static bool
WallShelf(const RoomDef &room, float across)
{
	WallSpot w = FindWall(room, across, 0.52f, 2.1f, 0.6f, NO_WINDOW, -1, nil);
	if (!w.found)
		return false;
	float a = w.u - across * 0.5f, b = w.u + across * 0.5f;
	AddBlockAt(AtWall(room, w.side, a, a + 0.04f, 0.0f, 0.5f), 0.0f, 2.1f, T_METAL, T_METAL, 0);
	AddBlockAt(AtWall(room, w.side, b - 0.04f, b, 0.0f, 0.5f), 0.0f, 2.1f, T_METAL, T_METAL, 0);
	for (int i = 0; i < 4; i++) {
		float z = 0.12f + i * 0.63f;
		AddBlockAt(AtWall(room, w.side, a + 0.04f, b - 0.04f, 0.0f, 0.5f), z - 0.03f, z, T_METAL, T_METAL, 0);
		for (float u = a + 0.32f; i < 3 && u < b - 0.25f; u += 0.52f)
			if (HomeRandom() < 0.7f) {
				FloorRect r = AtWall(room, w.side, u, u, 0.25f, 0.25f);
				bool wood = HomeRandom() < 0.3f;
				AddThingAt(wood ? P_WOODEN_BOX : P_CARTON, r.x0, r.y0, z, sideFaces[w.side], wood ? 0.33f : 0.55f + 0.1f * HomeRandom(), 0);
			}
	}
	Take(w.rect, 2.1f);
	Solid(w.rect, 0.0f, 2.1f);
	return true;
}

static void
Archive(const RoomDef &room)
{
	for (int i = 0; i < 4; i++)
		Row(room, P_FILES, 4, 0.85f, 0.7f, NO_WINDOW);
	WallShelf(room, 1.6f);
	for (int i = 0; i < 3; i++)
		PutAtWall(room, P_CARTON, 0.7f, 0.0f, WANT_CORNER, -1, nil, 0);
}

static void
Toilets(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	uint32 china = s.wealth <= 2 ? 0xE0DCC8 : 0, stall = s.wealth <= 2 ? 0x90A898 : s.wealth == 3 ? 0xB0B8C8 : 0x705040;
	WallSpot w;
	w.found = false;
	int many = 3;
	for (; many > 0 && !w.found; many--)
		w = FindWall(room, many * 0.95f + 0.04f, 1.3f, 2.0f, 0.7f, NO_WINDOW | WANT_CLEAR, -1, nil);
	if (w.found) {
		many++;
		float a = w.u - (many * 0.95f + 0.04f) * 0.5f;
		for (int i = 0; i <= many; i++) {
			float u = a + i * 0.95f;
			FloorRect r = AtWall(room, w.side, u, u + 0.04f, 0.0f, 1.3f);
			AddBlockAt(r, 0.15f, 2.0f, T_WHITE, T_WHITE, stall);
			Solid(r, 0.0f, 2.0f);
			if (i == many)
				break;
			float m = u + 0.495f;
			AddBlockAt(AtWall(room, w.side, u + 0.04f, u + 0.22f, 1.26f, 1.3f), 0.15f, 2.0f, T_WHITE, T_WHITE, stall);
			AddBlockAt(AtWall(room, w.side, m - 0.20f, m + 0.20f, 0.0f, 0.18f), 0.38f, 0.80f, T_WHITE, T_WHITE, china);
			AddBlockAt(AtWall(room, w.side, m - 0.13f, m + 0.13f, 0.18f, 0.55f), 0.0f, 0.36f, T_WHITE, T_WHITE, china);
			AddBlockAt(AtWall(room, w.side, m - 0.19f, m + 0.19f, 0.18f, 0.62f), 0.36f, 0.42f, T_WHITE, T_WHITE, china);
			Solid(AtWall(room, w.side, m - 0.20f, m + 0.20f, 0.0f, 0.62f), 0.0f, 0.42f);
		}
		Take(w.rect, 2.0f);
	}
	float wide = 1.5f;
	WallSpot k = FindWall(room, wide, 0.5f, 0.9f, 0.5f, NO_WINDOW, -1, nil);
	if (!k.found)
		k = FindWall(room, wide = 0.6f, 0.45f, 0.9f, 0.3f, NO_WINDOW, -1, nil);
	if (k.found) {
		AddBlockAt(AtWall(room, k.side, k.u - wide * 0.5f, k.u + wide * 0.5f, 0.0f, 0.46f), 0.74f, 0.86f, T_WHITE, T_WHITE, china);
		for (int i = 0; i < (wide > 1.0f ? 2 : 1); i++) {
			float u = wide > 1.0f ? k.u + (i ? 0.37f : -0.37f) : k.u;
			AddBlockAt(AtWall(room, k.side, u - 0.2f, u + 0.2f, 0.10f, 0.40f), 0.86f, 0.866f, T_CHROME, T_CHROME, 0);
			AddBlockAt(AtWall(room, k.side, u - 0.02f, u + 0.02f, 0.03f, 0.18f), 0.86f, 0.98f, T_CHROME, T_CHROME, 0);
			AddBlockAt(AtWall(room, k.side, u - 0.05f, u + 0.05f, 0.0f, 0.10f), 0.0f, 0.74f, T_WHITE, T_WHITE, china);
		}
		AddBlockAt(AtWall(room, k.side, k.u - wide * 0.45f, k.u + wide * 0.45f, 0.0f, 0.02f), 1.15f, 1.85f, T_CHROME, T_CHROME, 0);
		Take(k.rect, 1.9f);
		Solid(k.rect, 0.0f, 0.86f);
	}
	PutAtWall(room, P_BIN, 0.55f, 0.0f, WANT_CORNER, -1, nil, 0);
}

// ------------------------------------------------------------- warehouses and workshops

static int
SomeBox(float &size, float most)
{
	// what fits under the next shelf
	float r = HomeRandom();
	int piece = r < 0.45f ? P_CARTON : r < 0.75f ? P_WOODEN_BOX : r < 0.88f ? P_CRATE : P_BOX_BIG;
	size = Min((0.8f + 0.35f * HomeRandom()) * (piece == P_WOODEN_BOX ? 0.68f : 1.0f), Min(most / pieces[piece].tall, 0.88f / pieces[piece].across));
	return piece;
}

// a rack as high as you can see, three things on every shelf
static bool
RackAt(const RoomDef &room, float x, float y, bool alongX, int)
{
	const float across = 2.8f, deep = 1.0f;
	FloorRect r = Lying(x, y, across, deep, alongX);
	if (!Claim(room, r, 0.0f, 3.3f))
		return false;
	for (int k = 0; k < 4; k++)
		AddBlockAt(Around(k & 1 ? r.x1 - 0.04f : r.x0 + 0.04f, k & 2 ? r.y1 - 0.04f : r.y0 + 0.04f, 0.08f, 0.08f), 0.0f, 3.4f, T_METAL, T_METAL, 0x90A8E0);
	for (int i = 0; i < 3; i++) {
		float z = 0.14f + i * 1.15f;
		AddBlockAt(r, z - 0.06f, z, T_FLOORBOARDS, T_FLOORBOARDS, 0);
		for (int k = -1; k <= 1; k++)
			if (HomeRandom() < 0.78f) {
				float size, t = k * 0.88f;
				int piece = SomeBox(size, 0.95f);
				AddThingAt(piece, alongX ? x + t : x, alongX ? y : y + t, z, HomeRandom() < 0.5f ? 0.0f : 90.0f, size, 0);
			}
	}
	return true;
}

// a pallet with something heavy on it
static bool
PalletAt(const RoomDef &room, float x, float y, bool alongX, int n)
{
	FloorRect r = Lying(x, y, 1.52f, 1.42f, alongX);
	int load = n < 0 ? 2 : (n + (home.random >> 20)) % 4;
	float tall = load == 3 ? 1.1f : load == 2 ? 1.5f : 1.5f + (HomeRandom() < 0.5f ? 1.0f : 0.0f);
	if (!Claim(room, r, 0.0f, tall))
		return false;
	AddThingAt(P_PALLET, x, y, 0.0f, alongX ? 90.0f : 0.0f, 0.55f, 0);
	const float top = 0.29f;
	if (load <= 1) {
		AddThingAt(P_WOODEN_BOX, x, y, top, 0.0f, 1.0f, 0);
		if (tall > 2.0f)
			AddThingAt(P_WOODEN_BOX, x + 0.05f, y - 0.04f, top + 1.22f, 90.0f, 0.82f, 0);
	} else if (load == 2) {
		for (int k = 0; k < 7; k++) // the eighth is gone already
			AddThingAt(P_CARTON, x + (k & 1 ? 0.37f : -0.37f), y + (k & 2 ? 0.36f : -0.36f), top + (k >> 2) * 0.62f, 0.0f, 0.92f, 0);
	} else {
		for (int k = 0; k < 4; k++)
			AddThingAt(k & 1 ? P_BARREL : P_BARREL_OLD, x + (k & 1 ? 0.37f : -0.37f), y + (k & 2 ? 0.34f : -0.34f), top, 0.0f, 0.78f, 0);
	}
	return true;
}

static bool
PressAt(const RoomDef &room, float x, float y, bool alongX, int)
{
	return PutAt(room, P_PRESS, x, y, alongX ? 270.0f : 0.0f, 1.0f, 0.0f, 0);
}

static bool
WorkbenchAt(const RoomDef &room, float x, float y, bool alongX, int n)
{
	const HomeStyle &s = *home.style;
	bool cigars = s.trade == TRADE_CIGARS;
	float across = cigars ? 3.0f : 2.2f, deep = 0.95f;
	if (!Bench(room, x, y, across, deep, 0.86f, alongX, T_WOOD, cigars ? T_WOOD : T_METAL))
		return false;
	for (int i = 0; i < (cigars ? 6 : 2); i++) {
		float t = cigars ? (i / 2 - 1) * 0.95f : i ? 0.5f : -0.5f, o = (deep * 0.5f + 0.18f) * (i & 1 ? 1.0f : -1.0f);
		if (cigars)
			PutAt(room, P_STOOL, alongX ? x + t : x + o, alongX ? y + o : y + t, 0.0f, 0.72f, -0.06f, 0);
		float side = cigars ? (i & 1 ? 0.24f : -0.24f) : 0.0f;
		float px = alongX ? x + t + 0.1f : x + side, py = alongX ? y + side : y + t + 0.1f;
		if (cigars) // leaves, and the boxes they go in
			if (HomeRandom() < 0.6f)
				AddBlockAt(Lying(px, py, 0.34f, 0.24f, alongX), 0.86f, 0.95f, T_ROSEWOOD, T_PALE_WOOD, 0);
			else
				AddBlockAt(Lying(px, py, 0.42f, 0.26f, alongX), 0.86f, 0.89f, T_CORK, T_CORK, 0x907050);
		else
			AddThingAt(HomeRandom() < 0.5f ? P_CARTON : P_TYPEWRITER, px, py, 0.86f, HomeRandom() * 360.0f, 0.5f, 0);
	}
	return true;
}

// the same thing in rows down a room, with ways between them
static int
Fill(const RoomDef &room, float across, float deep, float aisle, float between, float edge, int most, bool (*put)(const RoomDef &room, float x, float y, bool alongX, int n))
{
	FloorRect in = Inner(room);
	bool alongX = in.x1 - in.x0 > in.y1 - in.y0;
	float w = (alongX ? across : deep), d = (alongX ? deep : across), gx = alongX ? between : aisle, gy = alongX ? aisle : between;
	int nx = (int)((in.x1 - in.x0 - 2.0f * edge + gx) / (w + gx) + 0.01f), ny = (int)((in.y1 - in.y0 - 2.0f * edge + gy) / (d + gy) + 0.01f), n = 0;
	for (int j = ny - 1; j >= 0; j--)
		for (int i = 0; i < nx && n < most; i++) {
			float x = (in.x0 + in.x1) * 0.5f + (i - (nx - 1) * 0.5f) * (w + gx), y = (in.y0 + in.y1) * 0.5f + (j - (ny - 1) * 0.5f) * (d + gy);
			if (put(room, x, y, alongX, n))
				n++;
		}
	return n;
}

static void
Depot(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	FloorRect in = Inner(room);
	float area = (in.x1 - in.x0) * (in.y1 - in.y0);
	int more = area > 150.0f ? 5 : 3;
	if (s.trade == TRADE_STORAGE)
		Fill(room, 2.8f, 1.0f, 2.3f, 0.15f, 1.6f, 9, RackAt);
	else
		Fill(room, 1.52f, 1.42f, 2.0f, 1.0f, 1.7f, 10, PalletAt);
	for (int i = 0; i < more; i++) {
		// against the walls, big things first
		WallSpot w = FindWall(room, 1.55f, 1.5f, 2.5f, 1.0f, 0, -1, nil);
		if (w.found)
			PalletAt(room, (w.rect.x0 + w.rect.x1) * 0.5f, (w.rect.y0 + w.rect.y1) * 0.5f, w.side < 2, i);
	}
	Row(room, s.trade == TRADE_FREIGHT ? P_BARREL_OLD : P_BARREL, 4, 1.0f, 0.4f, WANT_CORNER);
	Row(room, P_BARREL, 2, 1.0f, 0.4f, WANT_CORNER);
	PutAtWall(room, P_WOODEN_BOX, 0.9f, 0.4f, WANT_CORNER, -1, nil, 0);
	PutAtWall(room, P_BOX_BIG, 1.0f, 0.3f, WANT_CORNER, -1, nil, 0);
	if (s.trade == TRADE_FREIGHT)
		PutAtWall(room, P_AMMO_CRATES, 1.0f, 0.4f, WANT_CORNER, -1, nil, 0);
	for (int i = 0; i < 3; i++)
		PutAtWall(room, P_CONE, 0.8f, 0.0f, WANT_CORNER, -1, nil, 0);
	Poster(room, T_PINBOARD, 1.3f, 1.0f, 1.2f, T_WOOD);
	HangPiece(room, P_WALL_CLOCK, 2.6f, 0.9f);
}

static void
TyreStack(const RoomDef &room)
{
	WallSpot w = FindWall(room, 0.72f, 0.72f, 1.1f, 0.2f, 0, -1, nil);
	if (!w.found)
		return;
	int high = 3 + (int)(HomeRandom() * 3.0f);
	for (int i = 0; i < high; i++)
		AddThingAt(P_TYRE, (w.rect.x0 + w.rect.x1) * 0.5f + 0.03f * (i & 1), (w.rect.y0 + w.rect.y1) * 0.5f, i * 0.21f, i * 50.0f, 1.05f, 0);
	Take(w.rect, high * 0.21f);
	Solid(w.rect, 0.0f, high * 0.21f);
}

static void
Works(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	if (s.trade == TRADE_PRINTING) {
		Fill(room, 2.75f, 2.09f, 1.7f, 1.3f, 1.7f, 6, PressAt);
		// paper, white and by the ton
		for (int i = 0; i < 4; i++) {
			WallSpot w = FindWall(room, 1.5f, 1.4f, 1.3f, 0.8f, 0, -1, nil);
			if (!w.found)
				break;
			float x = (w.rect.x0 + w.rect.x1) * 0.5f, y = (w.rect.y0 + w.rect.y1) * 0.5f, high = 0.7f + 0.5f * HomeRandom();
			Take(w.rect, high);
			Solid(w.rect, 0.0f, high);
			AddThingAt(P_PALLET, x, y, 0.0f, w.side < 2 ? 90.0f : 0.0f, 0.53f, 0);
			AddBlockAt(Lying(x, y, 1.2f, 1.1f, w.side < 2), 0.28f, high, T_WHITE, T_WHITE, i & 1 ? 0xFFF8E0 : 0);
		}
		Row(room, P_BARREL, 3, 0.8f, 0.4f, WANT_CORNER);
	} else if (s.trade == TRADE_CIGARS) {
		Fill(room, 3.0f, 0.95f, 1.75f, 0.9f, 1.5f, 8, WorkbenchAt);
		WallShelf(room, 2.4f);
		WallShelf(room, 2.4f);
		Row(room, P_BARREL_OLD, 4, 1.0f, 0.4f, WANT_CORNER);
		for (int i = 0; i < 3; i++)
			PutAtWall(room, P_SACK, 0.9f, 0.0f, WANT_CORNER, -1, nil, 0xC8A878);
		PutAtWall(room, P_CHAIR_WING, 1.0f, 0.4f, WANT_CORNER, -1, nil, 0); // somebody reads to them
	} else {
		PutAtWall(room, P_TOOL_CABINET, 0.95f, 0.8f, WANT_MIDDLE | NO_WINDOW, -1, nil, 0);
		PutAtWall(room, P_RED_CABINET, 0.95f, 0.8f, WANT_MIDDLE | NO_WINDOW, -1, nil, 0);
		Fill(room, 2.2f, 0.95f, 2.4f, 1.6f, 2.0f, 6, WorkbenchAt);
		PutAtWall(room, P_RED_BOXES, 0.9f, 0.5f, 0, -1, nil, 0);
		for (int i = 0; i < 3; i++)
			TyreStack(room);
		Row(room, P_BARREL_OLD, 3, 1.0f, 0.4f, WANT_CORNER);
		PutAtWall(room, P_PLANKS_UP, 0.8f, 0.3f, NO_WINDOW, -1, nil, 0);
		HangPiece(room, P_TOOL_BOARD, 1.0f, 0.8f);
	}
	for (int i = 0; i < 2; i++)
		PutAtWall(room, P_CARTON, 0.9f, 0.0f, WANT_CORNER, -1, nil, 0);
	Poster(room, T_POSTER_GIRLS, 0.8f, 1.1f, 1.2f, -1);
	Poster(room, T_PINBOARD, 1.3f, 1.0f, 1.2f, T_WOOD);
	HangPiece(room, P_WALL_CLOCK, 2.4f, 0.8f);
}

static void
Stock(const RoomDef &room)
{
	WallShelf(room, 2.4f);
	WallShelf(room, 2.4f);
	WallShelf(room, 1.7f);
	WallSpot w = FindWall(room, 1.55f, 1.5f, 1.6f, 0.6f, WANT_CORNER, -1, nil);
	if (w.found)
		PalletAt(room, (w.rect.x0 + w.rect.x1) * 0.5f, (w.rect.y0 + w.rect.y1) * 0.5f, w.side < 2, home.style->trade >= TRADE_CLOTHES ? -1 : 2);
	for (int i = 0; i < 4; i++)
		PutAtWall(room, i & 1 ? P_CARTON : P_BOX_BIG, 0.8f + 0.2f * HomeRandom(), 0.2f, WANT_CORNER, -1, nil, 0);
}

// ------------------------------------------------------------- shops

// Shelves full of whatever the picture shows: low dark foot, boards that stick out.
static void
Shelved(const FloorRect &r, float high, int goods, int boards, int wood)
{
	const float out = 0.05f;
	FloorRect in = { r.x0 + out, r.y0 + out, r.x1 - out, r.y1 - out };
	AddBlockAt(r, 0.0f, 0.14f, wood, wood, 0);
	AddBlockAt(in, 0.14f, high, goods, wood, 0);
	for (int i = 1; i <= boards; i++) {
		float z = 0.14f + (high - 0.14f) * i / boards;
		AddBlockAt(r, z - 0.025f, z, wood, wood, 0);
	}
}

static bool
GoodsWall(const RoomDef &room, float across, float high, int goods, int boards, int wood)
{
	WallSpot w = FindWall(room, across, 0.5f, high, 0.8f, NO_WINDOW, -1, nil);
	if (!w.found)
		return false;
	Shelved(w.rect, high, goods, boards, wood);
	Take(w.rect, high);
	Solid(w.rect, 0.0f, high);
	return true;
}

static int
SomeGoods(int n)
{
	static const int drugs[] = { T_GOODS_DRUGS, T_GOODS_CREAMS, T_GOODS_BOTTLES }, books[] = { T_GOODS_BOOKS, T_GOODS_TRAVEL, T_GOODS_OLD_BOOKS },
		food[] = { T_GOODS_FRUIT, T_GOODS_STUFF, T_GOODS_CREAMS }, records[] = { T_GOODS_RECORDS, T_GOODS_SLEEVES };
	switch (home.style->trade) {
	case TRADE_DRUGS: return drugs[n % 3];
	case TRADE_BOOKS: return books[n % 3];
	case TRADE_FOOD: return food[n % 3];
	case TRADE_RECORDS: return records[n & 1];
	case TRADE_SHOES: return T_GOODS_SHOES;
	case TRADE_TVS: return T_SCREENS;
	default: return T_GOODS_STUFF;
	}
}

static bool
GondolaAt(const RoomDef &room, float x, float y, bool alongX, int n)
{
	const HomeStyle &s = *home.style;
	float across = 2.6f, high = s.trade == TRADE_BOOKS ? 1.5f : 1.45f;
	FloorRect r = Lying(x, y, across, 0.8f, alongX);
	if (!Claim(room, r, 0.0f, high))
		return false;
	Shelved(r, high, SomeGoods(n + 1), 3, s.trade == TRADE_BOOKS ? T_SAPELE : s.trade == TRADE_FOOD ? T_CHROME : T_WHITE);
	return true;
}

static bool
BinAt(const RoomDef &room, float x, float y, bool alongX, int)
{
	return PutAt(room, P_RECORD_BIN, x, y, alongX ? 90.0f : 0.0f, 0.8f, 0.0f, 0);
}

static bool
CaseAt(const RoomDef &room, float x, float y, bool alongX, int n)
{
	return PutAt(room, n & 1 ? P_GLASS_CASE : P_JEWELS, x, y, 0.0f, n & 1 ? 1.1f : 0.95f, 0.0f, 0);
}

static bool
ClothesAt(const RoomDef &room, float x, float y, bool alongX, int n)
{
	return PutAt(room, n % 3 == 2 ? P_GLASS_CASE : P_CLOTHES_TABLE, x, y, n * 90.0f, 1.0f, 0.0f, 0);
}

// sets that all show the same picture
static bool
SetsAt(const RoomDef &room, float x, float y, bool alongX, int)
{
	const HomeStyle &s = *home.style;
	FloorRect r = Lying(x, y, 2.4f, 0.75f, alongX);
	if (!Claim(room, r, 0.0f, 1.15f))
		return false;
	AddBlockAt(r, 0.0f, 0.5f, s.cupboard, s.top, 0);
	for (int i = -1; i <= 1; i += 2)
		AddThingAt(P_TVS, alongX ? x + i * 0.58f : x, alongX ? y : y + i * 0.58f, 0.5f, alongX ? 270.0f : 0.0f, 1.0f, 0);
	return true;
}

static bool
PileAt(const RoomDef &room, float x, float y, bool alongX, int n)
{
	return n % 3 == 0 ? PutAt(room, P_BARREL, x, y, 0.0f, 0.9f, 0.0f, 0) : n % 3 == 1 ? WorkbenchAt(room, x, y, alongX, n) : PalletAt(room, x, y, alongX, -1);
}

static void
Shop(const RoomDef &room, bool first)
{
	const HomeStyle &s = *home.style;
	FloorRect in = Inner(room);
	float area = (in.x1 - in.x0) * (in.y1 - in.y0);
	int walls = area > 80.0f ? 5 : 3;
	if (first && !PayHere(room, area > 60.0f ? 2.6f : 2.0f, true))
		PayHere(room, 1.6f, false);
	switch (s.trade) {
	case TRADE_CLOTHES:
		Fill(room, 1.2f, 1.2f, 1.3f, 1.3f, 1.7f, 9, ClothesAt);
		for (int i = 0; i < walls; i++)
			Row(room, i & 1 ? P_RAIL_LOW : P_RAIL, 5, 1.0f, 0.8f, NO_WINDOW);
		// a mirror, and what is new
		Poster(room, T_CHROME, 0.9f, 1.8f, 0.2f, T_WHITE);
		Poster(room, T_GOODS_TOPS, 1.3f, 1.3f, 1.2f, T_WHITE);
		Poster(room, T_GOODS_SHIRTS, 1.3f, 1.3f, 1.2f, T_WHITE);
		PutAtWall(room, s.sofa, 0.9f, 0.6f, 0, -1, nil, 0);
		break;
	case TRADE_SHOES:
		for (int i = 0; i < walls; i++)
			GoodsWall(room, 2.4f, 2.1f, T_GOODS_SHOES, 5, T_WALNUT);
		// back to back, somewhere to try them on
		Fill(room, 1.93f, 0.8f, 1.8f, 1.4f, 2.2f, 4, [](const RoomDef &r, float x, float y, bool alongX, int n) {
			return PutAt(r, P_SOFA_ORANGE, x, y, alongX ? (n & 1 ? 90.0f : 270.0f) : (n & 1 ? 180.0f : 0.0f), 0.95f, 0.0f, 0); });
		Poster(room, T_CHROME, 0.7f, 1.2f, 0.1f, T_WHITE);
		break;
	case TRADE_TOOLS:
		PutAtWall(room, P_TOOL_CABINET, 1.0f, 0.8f, WANT_MIDDLE | NO_WINDOW, -1, nil, 0);
		PutAtWall(room, P_RED_CABINET, 1.0f, 0.8f, WANT_MIDDLE | NO_WINDOW, -1, nil, 0);
		PutAtWall(room, P_RED_BOXES, 1.0f, 0.7f, 0, -1, nil, 0);
		GoodsWall(room, 2.4f, 2.2f, T_TOOL_WALL, 1, T_WOOD);
		Fill(room, 2.2f, 0.95f, 1.5f, 1.2f, 1.8f, 6, PileAt);
		PutAtWall(room, P_PLANKS_UP, 0.75f, 0.3f, NO_WINDOW, -1, nil, 0);
		Row(room, P_BARREL, 3, 0.8f, 0.4f, WANT_CORNER);
		HangPiece(room, P_TOOL_BOARD, 0.9f, 0.9f);
		break;
	case TRADE_BIKES:
		PutAtWall(room, P_RED_CABINET, 1.0f, 0.8f, WANT_MIDDLE | NO_WINDOW, -1, nil, 0);
		for (int i = 0; i < 5; i++)
			TyreStack(room);
		Row(room, P_RAIL, 6, 1.0f, 0.8f, NO_WINDOW);
		PutAtWall(room, P_RED_BOXES, 0.9f, 0.7f, 0, -1, nil, 0);
		Fill(room, 1.2f, 1.2f, 1.4f, 1.4f, 1.8f, 4, ClothesAt);
		Poster(room, T_POSTER_GIRLS, 0.9f, 1.2f, 1.1f, T_MARBLE_BLACK);
		Poster(room, T_POSTER_BAND, 0.8f, 0.8f, 1.4f, T_MARBLE_BLACK);
		HangPiece(room, P_TOOL_BOARD, 0.9f, 0.8f);
		break;
	case TRADE_RECORDS:
		Fill(room, 3.06f, 1.2f, 1.3f, 1.1f, 1.7f, 6, BinAt);
		for (int i = 0; i < walls; i++)
			GoodsWall(room, 2.4f, 2.1f, SomeGoods(i), 4, T_WHITE);
		for (int i = 0; i < 2; i++)
			PutAtWall(room, P_POSTER_STAND, 1.1f, 0.4f, 0, -1, nil, 0);
		for (int i = 0; i < 4; i++)
			HangPiece(room, P_GOLD_DISC, 1.5f, 0.9f);
		Poster(room, T_POSTER_BAND, 0.8f, 0.8f, 1.4f, T_MARBLE_BLACK);
		break;
	case TRADE_BOOKS:
		Fill(room, 2.6f, 0.8f, 1.5f, 1.2f, 1.7f, 5, GondolaAt);
		for (int i = 0; i < walls; i++)
			GoodsWall(room, 2.4f, 2.2f, SomeGoods(i), 4, T_SAPELE);
		PutAtWall(room, P_BOOKCASE, 1.0f, 0.7f, NO_WINDOW, -1, nil, 0);
		for (int i = 0; i < 2; i++)
			PutAtWall(room, P_BOOK_STAND, 1.0f, 0.4f, 0, -1, nil, 0);
		PutAtWall(room, s.chair, 1.0f, 0.5f, WANT_CORNER, -1, nil, 0);
		PutAtWall(room, s.sofa, 0.9f, 0.5f, 0, -1, nil, 0);
		Plant(room, 3);
		break;
	case TRADE_DRUGS:
	case TRADE_FOOD:
		Fill(room, 2.6f, 0.8f, 1.5f, 0.2f, 1.7f, 8, GondolaAt);
		if (s.trade == TRADE_FOOD) {
			GoodsWall(room, 2.4f, 1.9f, T_GOODS_FREEZER, 1, T_CHROME);
			PutAtWall(room, P_COLD, 1.0f, 0.7f, NO_WINDOW, -1, nil, 0);
			PutAtWall(room, P_VENDING, 1.0f, 0.6f, NO_WINDOW, -1, nil, 0);
		}
		for (int i = 0; i < walls; i++)
			GoodsWall(room, 2.4f, 2.1f, SomeGoods(i), 5, s.trade == TRADE_FOOD ? T_WOOD : T_WHITE);
		PutAtWall(room, P_POSTER_STAND, 1.0f, 0.4f, 0, -1, nil, 0);
		break;
	case TRADE_TVS:
		Fill(room, 2.4f, 0.75f, 1.6f, 1.0f, 1.8f, 6, SetsAt);
		for (int i = 0; i < walls; i++)
			GoodsWall(room, 2.8f, 1.9f, T_SCREENS, 1, T_MARBLE_BLACK);
		Row(room, P_TV_STAND, 3, 1.0f, 0.8f, 0);
		Poster(room, T_POSTER_FILM, 0.8f, 1.1f, 1.2f, T_MARBLE_BLACK);
		break;
	default: // jewels
		Fill(room, 1.2f, 1.2f, 1.5f, 1.4f, 1.9f, 8, CaseAt);
		Row(room, P_JEWELS, 2, 0.95f, 0.8f, 0);
		Row(room, P_GLASS_CASE, 3, 1.0f, 0.8f, 0);
		PutAtWall(room, s.sofa, 0.8f, 0.6f, 0, -1, nil, 0);
		Plant(room, 5);
		Plant(room, 5);
		Pictures(room, 3);
		break;
	}
	HangPiece(room, P_AIRCON, s.height - 0.95f, 1.0f);
}

static bool
TableAt(const RoomDef &room, float x, float y, bool alongX, int n)
{
	if (!PutAt(room, P_CAFE_TABLE, x, y, alongX ? 90.0f : 0.0f, 0.88f, 0.0f, 0))
		return false;
	if (n % 3 == 0)
		AddThingAt(P_MAGAZINES, x + 0.1f, y, 0.72f, n * 70.0f, 0.6f, 0);
	return true;
}

static void
Tables(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	// one counter, also with a second room
	if (&room == home.rooms && !PayHere(room, 4.2f, false) && !PayHere(room, 3.2f, false))
		PayHere(room, 2.2f, false);
	if (s.trade == TRADE_DINER) {
		// benches along the wall, a table to each
		for (int i = 0; i < 2; i++) {
			WallSpot w = PutAtWall(room, P_SOFA_BLACK, 0.95f, 1.4f, 0, -1, nil, 0xE06050);
			if (!w.found)
				break;
			float a = DEGTORAD(sideFaces[w.side]), x = (w.rect.x0 + w.rect.x1) * 0.5f + Cos(a) * 0.85f, y = (w.rect.y0 + w.rect.y1) * 0.5f + Sin(a) * 0.85f;
			Bench(room, x, y, 1.3f, 0.7f, 0.74f, w.side < 2, s.top, T_CHROME);
		}
	}
	Fill(room, 2.23f, 0.97f, 0.95f, 0.5f, 0.9f, 10, TableAt);
	PutAtWall(room, P_VENDING, 1.0f, 0.6f, NO_WINDOW | WANT_CORNER, -1, nil, 0);
	PutAtWall(room, P_COATS, 0.85f, 0.0f, WANT_CORNER | NO_WINDOW, -1, nil, 0);
	Plant(room, 4);
	Plant(room, 4);
	HangPiece(room, P_WALL_CLOCK, 2.1f, 0.9f);
	Poster(room, s.trade == TRADE_DINER ? T_POSTER_FILM : T_POSTER_SHIP, 0.9f, 1.2f, 1.2f, T_ROSEWOOD);
	Pictures(room, 3);
}

static void
Galley(const RoomDef &room)
{
	PutAtWall(room, P_GRILL, 0.9f, 0.8f, WANT_MIDDLE | NO_WINDOW, -1, nil, 0);
	PutAtWall(room, P_COLD, 1.0f, 0.7f, NO_WINDOW, -1, nil, 0);
	// where it is cut, and where it is washed
	Bench(room, (room.x0 + room.x1) * 0.5f, (room.y0 + room.y1) * 0.5f, 1.8f, 0.7f, 0.9f, room.x1 - room.x0 > room.y1 - room.y0, T_CHROME, T_CHROME);
	WallSpot w = FindWall(room, 1.8f, 0.6f, 0.9f, 0.7f, 0, -1, nil);
	if (w.found) {
		AddBlockAt(w.rect, 0.0f, 0.86f, T_CHROME, T_CHROME, 0xD8D8D8);
		AddBlockAt(AtWall(room, w.side, w.u - 0.92f, w.u + 0.92f, 0.0f, 0.64f), 0.86f, 0.90f, T_CHROME, T_CHROME, 0);
		for (int i = -1; i <= 1; i += 2) {
			AddBlockAt(AtWall(room, w.side, w.u + i * 0.42f - 0.28f, w.u + i * 0.42f + 0.28f, 0.14f, 0.52f), 0.90f, 0.905f, T_MARBLE_BLACK, T_MARBLE_BLACK, 0x909090);
			AddBlockAt(AtWall(room, w.side, w.u + i * 0.42f - 0.02f, w.u + i * 0.42f + 0.02f, 0.04f, 0.24f), 1.12f, 1.15f, T_CHROME, T_CHROME, 0);
		}
		Take(w.rect, 0.95f);
		Solid(w.rect, 0.0f, 0.90f);
	}
	PutAtWall(room, P_CRATE, 0.8f, 0.0f, WANT_CORNER, -1, nil, 0);
	PutAtWall(room, P_BIN, 0.8f, 0.0f, WANT_CORNER, -1, nil, 0);
}

static void
Staff(const RoomDef &room)
{
	Kitchen(room, false);
	PutAtWall(room, P_VENDING, 1.0f, 0.6f, NO_WINDOW, -1, nil, 0);
	Poster(room, T_PINBOARD, 1.1f, 0.9f, 1.2f, T_WOOD);
}

static void
WorkRoom(const RoomDef &room, int kind)
{
	bool first = &room == home.rooms;
	switch (kind) {
	case K_OFFICE: OfficeFloor(room); break;
	case K_RECEPTION: Reception(room); break;
	case K_PRIVATE: PrivateOffice(room); break;
	case K_BOSS: BossOffice(room); break;
	case K_MEETING: Meeting(room); break;
	case K_ARCHIVE: Archive(room); break;
	case K_STAFF: Staff(room); break;
	case K_TOILETS: Toilets(room); break;
	case K_DEPOT: Depot(room); break;
	case K_WORKS: Works(room); break;
	case K_STOCK: Stock(room); break;
	case K_SHOP: Shop(room, first); break;
	case K_TABLES: Tables(room); break;
	case K_GALLEY: Galley(room); break;
	}
	Strips(room);
}
