// Puts rooms together from a floor plan: gaps, lights and furniture in, triangles and boxes out.
// Only sums, nothing of the game itself. Included by SmartRooms.inl.

#define WALL_HALF 0.08f       // m, half a wall
#define ROOM_STEP 0.45f       // m between the points of a wall, they carry the light
#define MESH_VERTS 60000
#define MESH_TRIS 60000
#define MESH_MATS 200
#define ROOM_BOXES 400

enum { GAP_OPEN, GAP_DOORWAY, GAP_FRONT, GAP_WINDOW, GAP_VIEW }; // VIEW: a window you can look out of
enum { THING_SOLID = 1, THING_CLEAR = 2, THING_GLOWS = 4, THING_BOTH = 8 }; // CLEAR: has see-through parts, drawn last, BOTH: made to stand at a wall, show it from behind too

// a texture and the dictionary it is in
struct RoomTex {
	const char *name, *txd;
	float across, up;         // m of one repeat, up 0: once from floor to ceiling. across 0: once, for rugs and pictures
};

struct RoomDef {
	float x0, y0, x1, y1;     // middle of the walls
	int wall, floor, ceiling, skirt; // textures, skirt -1 none
	uint32 wallTint, floorTint;      // 0xRRGGBB, 0 leaves the texture as it is
};

struct GapDef {
	int kind;
	float x, y;               // middle of it, on a wall
	bool alongX;
	float width, low, high;
};

struct LampDef {
	float x, y, z, r, g, b, reach;
};

// a piece of furniture: everything of that model inside the box lo..hi (all of it if lo.x == hi.x)
struct ThingDef {
	const char *model;
	CVector lo, hi;
	float x, y, z, turn, size; // where the middle of its underside goes, degrees
	int flags;
	uint32 tint;
};

// a plain box of our own, textured like a wall
struct BlockDef {
	CVector lo, hi;
	int tex, top;
	bool solid;
	uint32 tint;
};

struct BoxDef {
	CVector lo, hi;
};

struct RoomPlan {
	float height;
	const RoomTex *tex; int numTex;
	int frame, pane, front;   // textures of doorways, window panes and the front door
	int glass;                // a white one
	int outer;                // the outside of the walls, there is some to see from a window round a corner
	const RoomDef *rooms; int numRooms;
	const GapDef *gaps; int numGaps;
	const LampDef *lamps; int numLamps;
	const ThingDef *things; int numThings;
	const BlockDef *blocks; int numBlocks;
	const BoxDef *solid; int numSolid;
	CVector in;               // where you stand when you come in, facing along y. The front door is at y 0
};

struct SourceModel {
	int numVerts, numTris;
	const CVector *verts;
	const float *uvs;         // two each
	const uint8 *colours;     // four each
	const uint16 *tris;       // three corners and the material each
};

struct MeshVert {
	CVector pos;
	float u, v;
	uint8 r, g, b, a;
};

struct MeshMat {
	int tex;                  // of the plan, or
	const char *model;        // that model's
	int mat;
	bool clear;
};

struct RoomMesh {
	int numVerts, numTris, numMats, numBoxes;
	MeshVert *verts;
	uint16 (*tris)[4];
	MeshMat mats[MESH_MATS];
	CVector boxLo[ROOM_BOXES], boxHi[ROOM_BOXES];
	bool full;
};

static const RoomPlan *plan;
static RoomMesh *mesh;
static float paint[3] = { 1.0f, 1.0f, 1.0f };
static bool seeThrough = true; // GAP_VIEW is a view, and not a pane like the others
static float daylight = 0.8f;  // on the outside of the walls

static void
Paint(uint32 tint)
{
	if (tint == 0)
		tint = 0xFFFFFF;
	paint[0] = ((tint >> 16) & 0xFF) / 255.0f;
	paint[1] = ((tint >> 8) & 0xFF) / 255.0f;
	paint[2] = (tint & 0xFF) / 255.0f;
}

// How much gets through the walls from a to b? A gap has soft edges.
static float
SeesLamp(const CVector &a, const CVector &b)
{
	float through = 1.0f;
	for (int i = 0; i < plan->numRooms && through > 0.0f; i++) {
		const RoomDef &room = plan->rooms[i];
		for (int side = 0; side < 4; side++) {
			bool alongX = side < 2;
			float line = side == 0 ? room.y0 : side == 1 ? room.y1 : side == 2 ? room.x0 : room.x1;
			float from = alongX ? a.y - line : a.x - line, to = alongX ? b.y - line : b.x - line;
			if (from * to >= 0.0f)
				continue;
			float t = from / (from - to), z = a.z + (b.z - a.z) * t;
			float at = alongX ? a.x + (b.x - a.x) * t : a.y + (b.y - a.y) * t;
			if (at < (alongX ? room.x0 : room.y0) || at > (alongX ? room.x1 : room.y1))
				continue;
			float best = 0.0f;
			for (int k = 0; k < plan->numGaps; k++) {
				const GapDef &gap = plan->gaps[k];
				if (gap.alongX != alongX || gap.kind == GAP_FRONT || gap.kind >= GAP_WINDOW || Abs((alongX ? gap.y : gap.x) - line) > 0.1f)
					continue;
				float in = gap.width * 0.5f - Abs(at - (alongX ? gap.x : gap.y));
				in = Min(in, gap.high - z);
				best = Max(best, Clamp(in / 0.3f + 0.3f, 0.0f, 1.0f));
			}
			through = Min(through, best);
		}
	}
	return through;
}

static void
LightAt(const CVector &pos, const CVector &normal, float *rgb)
{
	rgb[0] = 0.13f; rgb[1] = 0.13f; rgb[2] = 0.15f;
	CVector from = pos + normal * 0.06f;
	for (int i = 0; i < plan->numLamps; i++) {
		const LampDef &lamp = plan->lamps[i];
		CVector d = CVector(lamp.x, lamp.y, lamp.z) - from;
		float dist = d.Magnitude();
		if (dist >= lamp.reach)
			continue;
		float fall = 1.0f - dist / lamp.reach;
		// light also comes back from the walls, so nothing is ever quite dark
		float faces = Max(0.0f, DotProduct(d, normal) / Max(dist, 0.05f));
		float power = fall * fall * (0.4f + 0.9f * faces);
		power *= SeesLamp(from, CVector(lamp.x, lamp.y, lamp.z));
		rgb[0] += lamp.r * power;
		rgb[1] += lamp.g * power;
		rgb[2] += lamp.b * power;
	}
}

static int
AddVert(const CVector &pos, float u, float v, const float *rgb, uint8 alpha)
{
	if (mesh->numVerts >= MESH_VERTS) {
		mesh->full = true;
		return 0;
	}
	MeshVert &w = mesh->verts[mesh->numVerts];
	w.pos = pos;
	w.u = u;
	w.v = v;
	w.r = (uint8)Clamp(rgb[0] * 255.0f, 0.0f, 255.0f);
	w.g = (uint8)Clamp(rgb[1] * 255.0f, 0.0f, 255.0f);
	w.b = (uint8)Clamp(rgb[2] * 255.0f, 0.0f, 255.0f);
	w.a = alpha;
	return mesh->numVerts++;
}

static void
AddTri(int a, int b, int c, int mat)
{
	if (mesh->numTris >= MESH_TRIS || mat < 0) {
		mesh->full = true;
		return;
	}
	uint16 *t = mesh->tris[mesh->numTris++];
	t[0] = a;
	t[1] = b;
	t[2] = c;
	t[3] = mat;
}

static int
MatOf(int tex, const char *model, int number, bool clear)
{
	for (int i = 0; i < mesh->numMats; i++) {
		MeshMat &m = mesh->mats[i];
		if (m.tex == tex && m.model == model && m.mat == number && m.clear == clear)
			return i;
	}
	if (mesh->numMats >= MESH_MATS) {
		mesh->full = true;
		return -1;
	}
	MeshMat &m = mesh->mats[mesh->numMats];
	m.tex = tex;
	m.model = model;
	m.mat = number;
	m.clear = clear;
	return mesh->numMats++;
}

static void
AddBox(const CVector &lo, const CVector &hi)
{
	if (mesh->numBoxes >= ROOM_BOXES) {
		mesh->full = true;
		return;
	}
	mesh->boxLo[mesh->numBoxes] = lo;
	mesh->boxHi[mesh->numBoxes++] = hi;
}

// A flat piece: corner, two edges, seen from the side where right x up points. Texture
// coordinates run with the edges, from u0/v0 to u1/v1. dark: shadow towards the edges of a room.
static void
AddFace(const CVector &corner, const CVector &right, const CVector &up, int tex, float u0, float v0, float u1, float v1, const RoomDef *dark)
{
	float w = right.Magnitude(), h = up.Magnitude();
	if (w < 0.005f || h < 0.005f)
		return;
	CVector normal = CrossProduct(right, up);
	normal.Normalise();
	int nx = Max(1, (int)(w / ROOM_STEP + 0.7f)), ny = Max(1, (int)(h / ROOM_STEP + 0.7f));
	int mat = MatOf(tex, nil, 0, false), first = mesh->numVerts;
	for (int j = 0; j <= ny; j++)
		for (int i = 0; i <= nx; i++) {
			float s = i / (float)nx, t = j / (float)ny;
			CVector pos = corner + right * s + up * t;
			float rgb[3], shade = 1.0f;
			LightAt(pos, normal, rgb);
			if (dark) {
				float gap = Min(Min(pos.x - dark->x0, dark->x1 - pos.x), Min(pos.y - dark->y0, dark->y1 - pos.y)) - WALL_HALF;
				if (Abs(normal.z) < 0.5f)
					gap = Min(pos.z, plan->height - pos.z);
				shade = 0.72f + 0.28f * Clamp(gap / 0.5f, 0.0f, 1.0f);
			}
			for (int k = 0; k < 3; k++)
				rgb[k] *= shade * paint[k];
			AddVert(pos, u0 + (u1 - u0) * s, v0 + (v1 - v0) * t, rgb, 255);
		}
	for (int j = 0; j < ny; j++)
		for (int i = 0; i < nx; i++) {
			int a = first + j * (nx + 1) + i, b = a + 1, c = a + nx + 1, d = c + 1;
			AddTri(a, b, d, mat);
			AddTri(a, d, c, mat);
		}
}

// upright, from a to b on the ground, seen from the side that is on the right going that way
static void
AddWall(float ax, float ay, float bx, float by, float low, float high, int tex, const RoomDef *dark)
{
	const RoomTex &t = plan->tex[tex];
	CVector along(bx - ax, by - ay, 0.0f);
	float length = along.Magnitude();
	// the pattern goes on past a gap, so it is counted from the same place
	float start = (Abs(along.x) > Abs(along.y) ? ax : ay) * (Abs(along.x) > Abs(along.y) ? (along.x > 0 ? 1 : -1) : (along.y > 0 ? 1 : -1));
	float up = t.up > 0.0f ? t.up : plan->height;
	AddFace(CVector(ax, ay, low), along, CVector(0.0f, 0.0f, high - low), tex,
		start / t.across, (plan->height - low) / up, (start + length) / t.across, (plan->height - high) / up, dark);
}

static void
AddBlock(const CVector &lo, const CVector &hi, int tex, int top, bool under)
{
	const RoomTex &t = plan->tex[tex], &c = plan->tex[top];
	float w = hi.x - lo.x, d = hi.y - lo.y, h = hi.z - lo.z, up = t.up > 0.0f ? t.up : h;
	CVector z(0.0f, 0.0f, h);
	float tw = t.across > 0.0f ? t.across : w, td = t.across > 0.0f ? t.across : d, cw = c.across > 0.0f ? c.across : w;
	AddFace(CVector(lo.x, lo.y, lo.z), CVector(w, 0.0f, 0.0f), z, tex, 0.0f, h / up, w / tw, 0.0f, nil);
	AddFace(CVector(hi.x, hi.y, lo.z), CVector(-w, 0.0f, 0.0f), z, tex, 0.0f, h / up, w / tw, 0.0f, nil);
	AddFace(CVector(hi.x, lo.y, lo.z), CVector(0.0f, d, 0.0f), z, tex, 0.0f, h / up, d / td, 0.0f, nil);
	AddFace(CVector(lo.x, hi.y, lo.z), CVector(0.0f, -d, 0.0f), z, tex, 0.0f, h / up, d / td, 0.0f, nil);
	float cu = c.up > 0.0f ? c.up : d;
	AddFace(CVector(lo.x, lo.y, hi.z), CVector(w, 0.0f, 0.0f), CVector(0.0f, d, 0.0f), top, 0.0f, d / cu, w / cw, 0.0f, nil);
	if (under)
		AddFace(CVector(lo.x, hi.y, lo.z), CVector(w, 0.0f, 0.0f), CVector(0.0f, -d, 0.0f), top, 0.0f, d / cu, w / cw, 0.0f, nil);
}

// A window to look out of: bars, and hardly anything between them. What is behind it is drawn
// before the room is.
static void
AddGlass(const CVector &corner, const CVector &right, const CVector &up, const CVector &inside, int frame)
{
	const float bar = 0.045f, thick = 0.03f;
	float w = right.Magnitude(), h = up.Magnitude();
	CVector r = right * (1.0f / w), u = up * (1.0f / h);
	int across = Max(2, (int)(w / 0.8f + 0.5f));
	for (int i = 0; i <= across + 1; i++) {
		// upright ones, those at the ends whole, then one across
		bool flat = i == across + 1;
		float a = flat ? 0.0f : Clamp(w * i / across - bar * 0.5f, 0.0f, w - bar);
		CVector p = flat ? corner + u * (h * 0.56f) : corner + r * a;
		// the one across lies a bit deeper, or they flicker where they meet
		CVector long_ = flat ? right : up, wide = (flat ? u : r) * bar, out = inside * (flat ? thick * 0.5f : thick);
		if (flat) {
			AddFace(p + out, long_, wide, frame, 0.0f, 0.05f, w, 0.0f, nil);
			AddFace(p + out + wide, long_, out * -1.0f, frame, 0.0f, 0.05f, w, 0.0f, nil);
			AddFace(p, long_, out, frame, 0.0f, 0.05f, w, 0.0f, nil);
		} else {
			AddFace(p + out, wide, long_, frame, 0.0f, h, 0.05f, 0.0f, nil);
			AddFace(p + out + wide, out * -1.0f, long_, frame, 0.0f, h, 0.05f, 0.0f, nil);
			AddFace(p, out, long_, frame, 0.0f, h, 0.05f, 0.0f, nil);
		}
	}
	// the light of the room on the glass
	int mat = MatOf(plan->glass, nil, 0, true), first = mesh->numVerts;
	for (int k = 0; k < 4; k++) {
		CVector p = corner + right * (float)(k & 1) + up * (float)(k >> 1);
		float rgb[3];
		LightAt(p, inside, rgb);
		AddVert(p, 0.0f, 0.0f, rgb, 20);
	}
	AddTri(first, first + 1, first + 3, mat);
	AddTri(first, first + 3, first + 2, mat);
}

// the board along the foot of a wall
static void
AddSkirt(const RoomDef &room, const CVector &p, const CVector &q, const CVector &inside)
{
	if (room.skirt < 0)
		return;
	CVector out = inside * 0.02f;
	AddWall(p.x + out.x, p.y + out.y, q.x + out.x, q.y + out.y, 0.0f, 0.1f, room.skirt, nil);
	AddFace(p + out + CVector(0.0f, 0.0f, 0.1f), q - p, inside * -0.02f, room.skirt, 0.0f, 0.0f, 1.0f, 0.05f, nil);
}

// One wall of a room with its gaps. s runs along it, seen from inside from left to right.
static void
AddSide(const RoomDef &room, int side, int frame, int pane, int door)
{
	bool alongX = side < 2;
	// inner corners, walked so that the room is on the right
	float ax, ay, bx, by;
	switch (side) {
	case 0: ax = room.x1 - WALL_HALF; bx = room.x0 + WALL_HALF; ay = by = room.y0 + WALL_HALF; break;
	case 1: ax = room.x0 + WALL_HALF; bx = room.x1 - WALL_HALF; ay = by = room.y1 - WALL_HALF; break;
	case 2: ay = room.y0 + WALL_HALF; by = room.y1 - WALL_HALF; ax = bx = room.x0 + WALL_HALF; break;
	default: ay = room.y1 - WALL_HALF; by = room.y0 + WALL_HALF; ax = bx = room.x1 - WALL_HALF; break;
	}
	float line = side == 0 ? room.y0 : side == 1 ? room.y1 : side == 2 ? room.x0 : room.x1;
	float length = alongX ? Abs(bx - ax) : Abs(by - ay);
	CVector along(alongX ? (bx > ax ? 1.0f : -1.0f) : 0.0f, alongX ? 0.0f : (by > ay ? 1.0f : -1.0f), 0.0f);
	CVector inside(along.y, -along.x, 0.0f), start(ax, ay, 0.0f);
	float at = 0.0f;
	for (;;) {
		// the next gap from here
		const GapDef *next = nil;
		float from = length, to = length;
		for (int i = 0; i < plan->numGaps; i++) {
			const GapDef &gap = plan->gaps[i];
			if (gap.alongX != alongX || Abs((alongX ? gap.y : gap.x) - line) > 0.1f)
				continue;
			float s = DotProduct(CVector(gap.x, gap.y, 0.0f) - start, along);
			if (s < 0.0f || s > length || s - gap.width * 0.5f < at - 0.01f || s - gap.width * 0.5f >= from)
				continue;
			next = &gap;
			from = s - gap.width * 0.5f;
			to = s + gap.width * 0.5f;
		}
		CVector p = start + along * at, q = start + along * from;
		CVector depth = inside * (-2.0f * WALL_HALF), high(0.0f, 0.0f, plan->height);
		if (from - at > 0.01f) {
			Paint(room.wallTint);
			AddWall(p.x, p.y, q.x, q.y, 0.0f, plan->height, room.wall, &room);
			Paint(0);
			CVector a = p + depth;
			AddBox(CVector(Min(a.x, q.x), Min(a.y, q.y), 0.0f), CVector(Max(a.x, q.x), Max(a.y, q.y), plan->height));
			AddSkirt(room, p, q, inside);
		}
		if (!next)
			break;
		CVector r = start + along * to, lo(0.0f, 0.0f, next->low), hi(0.0f, 0.0f, next->high);
		CVector a = q + depth;
		if (next->low > 0.01f) {
			Paint(room.wallTint);
			AddWall(q.x, q.y, r.x, r.y, 0.0f, next->low, room.wall, &room);
			Paint(0);
			AddBox(CVector(Min(a.x, r.x), Min(a.y, r.y), 0.0f), CVector(Max(a.x, r.x), Max(a.y, r.y), next->low));
			if (next->low > 0.2f)
				AddSkirt(room, q, r, inside);
		}
		if (next->high < plan->height) {
			Paint(room.wallTint);
			AddWall(q.x, q.y, r.x, r.y, next->high, plan->height, room.wall, &room);
			Paint(0);
			AddBox(CVector(Min(a.x, r.x), Min(a.y, r.y), next->high), CVector(Max(a.x, r.x), Max(a.y, r.y), plan->height));
		}
		// the frame: into the wall, and a strip round it
		CVector rise = hi - lo, in = inside * -WALL_HALF, width = r - q;
		bool shut = next->kind == GAP_FRONT || next->kind >= GAP_WINDOW;
		if (shut)
			in = inside * -0.1f;
		AddFace(q + lo, in, rise, frame, 0.0f, 1.0f, 0.1f, 0.0f, nil);
		AddFace(r + lo + in, in * -1.0f, rise, frame, 0.0f, 1.0f, 0.1f, 0.0f, nil);
		AddFace(q + hi, in, width, frame, 0.0f, 0.0f, 0.1f, 1.0f, nil);
		if (next->low > 0.01f)
			AddFace(q + lo, width, in, frame, 0.0f, 0.1f, 1.0f, 0.0f, nil);
		else if (shut) // the floor ends in the middle of the wall, the door stands further out
			AddFace(q + CVector(0.0f, 0.0f, 0.004f), width, in * 1.3f, frame, 0.0f, 0.1f, 1.0f, 0.0f, nil);
		const float strip = next->kind == GAP_OPEN ? 0.0f : 0.09f, thick = 0.025f;
		if (strip > 0.0f) {
			CVector out = inside * thick, side1 = along * strip, top(0.0f, 0.0f, strip);
			bool sill = next->low > 0.01f;
			CVector foot = lo - (sill ? top : CVector(0.0f, 0.0f, 0.0f)), tall = rise + top + (sill ? top : CVector(0.0f, 0.0f, 0.0f));
			AddFace(q + foot - side1 + out, side1, tall, frame, 0.0f, 1.0f, 0.1f, 0.0f, nil);
			AddFace(q + foot - side1, out, tall, frame, 0.0f, 1.0f, 0.05f, 0.0f, nil);
			AddFace(q + foot + out, out * -1.0f, tall, frame, 0.0f, 1.0f, 0.05f, 0.0f, nil);
			AddFace(r + foot + out, side1, tall, frame, 0.0f, 1.0f, 0.1f, 0.0f, nil);
			AddFace(r + foot + side1 + out, out * -1.0f, tall, frame, 0.0f, 1.0f, 0.05f, 0.0f, nil);
			AddFace(r + foot, out, tall, frame, 0.0f, 1.0f, 0.05f, 0.0f, nil);
			AddFace(q + hi + out, width, top, frame, 0.0f, 0.1f, 1.0f, 0.0f, nil);
			AddFace(q + hi + out + top, width, out * -1.0f, frame, 0.0f, 0.1f, 1.0f, 0.0f, nil);
			if (sill) {
				CVector far_ = inside * 0.12f;
				AddFace(q + lo - top + out, width, top, frame, 0.0f, 0.1f, 1.0f, 0.0f, nil);
				AddFace(q + lo + far_ - side1, width + side1 * 2.0f, far_ * -1.0f, frame, 0.0f, 0.2f, 1.0f, 0.0f, nil);
				AddFace(q + lo + far_ - side1 - CVector(0.0f, 0.0f, 0.03f), width + side1 * 2.0f, CVector(0.0f, 0.0f, 0.03f), frame, 0.0f, 0.05f, 1.0f, 0.0f, nil);
			}
		}
		if (shut) {
			if (next->kind == GAP_VIEW && seeThrough)
				AddGlass(q + lo + in, width, rise, inside, frame);
			else
				AddFace(q + lo + in, width, rise, next->kind == GAP_FRONT ? door : pane, 0.0f, 1.0f, 1.0f, 0.0f, nil);
			AddBox(CVector(Min(a.x, r.x), Min(a.y, r.y), next->low), CVector(Max(a.x, r.x), Max(a.y, r.y), next->high));
		}
		at = to;
	}
}

// The outside of a wall, where there is no room behind it. Seldom seen, so no lamps and few points.
static void
AddOutside(const RoomDef &room, int side)
{
	bool alongX = side < 2;
	float line = side == 0 ? room.y0 : side == 1 ? room.y1 : side == 2 ? room.x0 : room.x1, out = side & 1 ? 1.0f : -1.0f;
	float from = (alongX ? room.x0 : room.y0) - WALL_HALF, to = (alongX ? room.x1 : room.y1) + WALL_HALF;
	float face = line + out * WALL_HALF, light = daylight * (side == 0 ? 0.8f : side == 1 ? 1.0f : side == 2 ? 0.9f : 0.7f);
	float rgb[3] = { light * paint[0], light * paint[1], light * paint[2] };
	for (float at = from; at < to - 0.01f; ) {
		// as far as nothing changes: a room next door begins or ends, or a gap does
		float end = to, middle = at + 0.005f, low = 0.0f, high = 0.0f;
		bool taken = false;
		int tex = -1;
		#define UP_TO(v) if ((v) > at + 0.01f && (v) < end) end = (v);
		for (int i = 0; i < plan->numRooms; i++) {
			const RoomDef &r = plan->rooms[i];
			if (alongX ? face + out * 0.05f < r.y0 || face + out * 0.05f > r.y1 : face + out * 0.05f < r.x0 || face + out * 0.05f > r.x1)
				continue;
			float a = (alongX ? r.x0 : r.y0) - WALL_HALF, b = (alongX ? r.x1 : r.y1) + WALL_HALF;
			UP_TO(a);
			UP_TO(b);
			if (middle > a && middle < b)
				taken = true;
		}
		for (int i = 0; i < plan->numGaps; i++) {
			const GapDef &gap = plan->gaps[i];
			if (gap.alongX != alongX || Abs((alongX ? gap.y : gap.x) - line) > 0.1f)
				continue;
			float a = (alongX ? gap.x : gap.y) - gap.width * 0.5f, b = a + gap.width;
			UP_TO(a);
			UP_TO(b);
			if (middle > a && middle < b) {
				low = gap.low;
				high = gap.high;
				tex = gap.kind == GAP_FRONT ? plan->front : gap.kind == GAP_VIEW && seeThrough ? -1 : plan->pane;
			}
		}
		#undef UP_TO
		for (int part = 0; part < 3 && !taken; part++) {
			// under the gap, the gap itself, over it
			float z0 = part == 0 ? 0.0f : part == 1 ? low : high, z1 = part == 0 ? low : part == 1 ? high : plan->height;
			int t = part == 1 ? tex : plan->outer;
			if (z1 - z0 < 0.01f || t < 0)
				continue;
			const RoomTex &p = plan->tex[t];
			float across = part == 1 ? end - at : p.across, up = part == 1 ? z1 - z0 : p.up > 0.0f ? p.up : plan->height;
			int mat = MatOf(t, nil, 0, false), first = mesh->numVerts;
			bool turned = alongX ? out > 0.0f : out < 0.0f;
			for (int k = 0; k < 4; k++) {
				float s = (k & 1) != turned ? end : at, z = k >> 1 ? z1 : z0;
				AddVert(alongX ? CVector(s, face, z) : CVector(face, s, z), (part == 1 ? s - at : s) / across, part == 1 ? (z1 - z) / up : -z / up, rgb, 255);
			}
			AddTri(first, first + 1, first + 3, mat);
			AddTri(first, first + 3, first + 2, mat);
		}
		at = end;
	}
}

// the model is one piece of ours from now on, lit by our lamps
static void
AddThing(const ThingDef &thing, const SourceModel &src, int *map)
{
	bool all = thing.lo.x == thing.hi.x;
	CVector lo(1000.0f, 1000.0f, 1000.0f), hi(-1000.0f, -1000.0f, -1000.0f);
	for (int pass = 0; pass < 2; pass++) {
		float c = Cos(DEGTORAD(thing.turn)), s = Sin(DEGTORAD(thing.turn));
		CVector mid((lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f, lo.z), at(thing.x, thing.y, thing.z);
		for (int i = 0; i < src.numVerts; i++)
			map[i] = -1;
		for (int i = 0; i < src.numTris; i++) {
			const uint16 *t = &src.tris[i * 4];
			bool in = true;
			for (int k = 0; k < 3 && in && !all; k++) {
				const CVector &v = src.verts[t[k]];
				in = v.x > thing.lo.x - 0.02f && v.y > thing.lo.y - 0.02f && v.z > thing.lo.z - 0.02f
					&& v.x < thing.hi.x + 0.02f && v.y < thing.hi.y + 0.02f && v.z < thing.hi.z + 0.02f;
			}
			if (!in)
				continue;
			const CVector &v0 = src.verts[t[0]];
			// a bit of the floor it stood on
			float ground = pass == 0 && !all ? thing.lo.z : lo.z;
			bool flat = pass == 0 ? thing.hi.z - thing.lo.z < 0.3f : hi.z - lo.z < 0.05f; // a rug is meant to be there
			if ((pass == 1 || !all) && !flat && !(thing.flags & THING_GLOWS) && Max(Max(v0.z, src.verts[t[1]].z), src.verts[t[2]].z) < ground + 0.015f)
				continue;
			if (pass == 0) {
				for (int k = 0; k < 3; k++) {
					const CVector &v = src.verts[t[k]];
					lo = CVector(Min(lo.x, v.x), Min(lo.y, v.y), Min(lo.z, v.z));
					hi = CVector(Max(hi.x, v.x), Max(hi.y, v.y), Max(hi.z, v.z));
				}
				continue;
			}
			CVector n = CrossProduct(src.verts[t[1]] - v0, src.verts[t[2]] - v0);
			float area = n.Magnitude();
			n = area > 0.000001f ? n * (1.0f / area) : CVector(0.0f, 0.0f, 1.0f);
			n = CVector(n.x * c - n.y * s, n.x * s + n.y * c, n.z);
			int corner[3];
			for (int k = 0; k < 3; k++) {
				if (map[t[k]] < 0) {
					CVector v = (src.verts[t[k]] - mid) * thing.size;
					v = CVector(v.x * c - v.y * s, v.x * s + v.y * c, v.z) + at;
					float rgb[3];
					LightAt(v, n, rgb);
					const uint8 *own = &src.colours[t[k] * 4];
					for (int j = 0; j < 3; j++) {
						float had = own[j] / 255.0f;
						rgb[j] = (thing.flags & THING_GLOWS ? Max(rgb[j], had * 1.1f) : rgb[j] * (0.55f + 0.6f * had)) * paint[j];
					}
					map[t[k]] = AddVert(v, src.uvs[t[k] * 2], src.uvs[t[k] * 2 + 1], rgb, own[3]);
				}
				corner[k] = map[t[k]];
			}
			int mat = MatOf(-1, thing.model, t[3], (thing.flags & THING_CLEAR) != 0);
			AddTri(corner[0], corner[1], corner[2], mat);
			if (thing.flags & THING_BOTH)
				AddTri(corner[2], corner[1], corner[0], mat);
		}
		if (lo.x > hi.x)
			return; // nothing in the box
	}
	if (thing.flags & THING_SOLID) {
		float c = Abs(Cos(DEGTORAD(thing.turn))), s = Abs(Sin(DEGTORAD(thing.turn)));
		float w = (hi.x - lo.x) * 0.5f * thing.size, d = (hi.y - lo.y) * 0.5f * thing.size, h = (hi.z - lo.z) * thing.size;
		CVector half(w * c + d * s, w * s + d * c, 0.0f), at(thing.x, thing.y, thing.z);
		AddBox(at - half, at + half + CVector(0.0f, 0.0f, h));
	}
}

// source(name, model) finds the model, map must take as many entries as its points.
static void
BuildRooms(const RoomPlan &rooms, RoomMesh &out, bool (*source)(const char *name, SourceModel &model), int *map)
{
	plan = &rooms;
	mesh = &out;
	out.numVerts = out.numTris = out.numMats = out.numBoxes = 0;
	out.full = false;
	for (int i = 0; i < rooms.numRooms; i++) {
		const RoomDef &room = rooms.rooms[i];
		for (int side = 0; side < 4; side++)
			AddSide(room, side, rooms.frame, rooms.pane, rooms.front);
		Paint(room.wallTint);
		for (int side = 0; side < 4; side++)
			AddOutside(room, side);
		float w = room.x1 - room.x0, d = room.y1 - room.y0;
		const RoomTex &f = rooms.tex[room.floor], &c = rooms.tex[room.ceiling];
		Paint(room.floorTint);
		AddFace(CVector(room.x0, room.y0, 0.0f), CVector(w, 0.0f, 0.0f), CVector(0.0f, d, 0.0f), room.floor,
			room.x0 / f.across, room.y1 / f.across, room.x1 / f.across, room.y0 / f.across, &room);
		Paint(0);
		AddFace(CVector(room.x0, room.y1, rooms.height), CVector(w, 0.0f, 0.0f), CVector(0.0f, -d, 0.0f), room.ceiling,
			room.x0 / c.across, room.y1 / c.across, room.x1 / c.across, room.y0 / c.across, &room);
		AddBox(CVector(room.x0, room.y0, -0.3f), CVector(room.x1, room.y1, -0.004f));
		AddBox(CVector(room.x0, room.y0, rooms.height), CVector(room.x1, room.y1, rooms.height + 0.3f));
	}
	for (int i = 0; i < rooms.numBlocks; i++) {
		const BlockDef &b = rooms.blocks[i];
		Paint(b.tint);
		AddBlock(b.lo, b.hi, b.tex, b.top, b.lo.z > 0.05f);
		if (b.solid)
			AddBox(b.lo, b.hi);
	}
	for (int i = 0; i < rooms.numSolid; i++)
		AddBox(rooms.solid[i].lo, rooms.solid[i].hi);
	SourceModel model;
	for (int clear = 0; clear < 2; clear++)
		for (int i = 0; i < rooms.numThings; i++)
			if (((rooms.things[i].flags & THING_CLEAR) != 0) == (clear != 0) && source(rooms.things[i].model, model)) {
				Paint(rooms.things[i].tint);
				AddThing(rooms.things[i], model, map);
			}
	Paint(0);
}
