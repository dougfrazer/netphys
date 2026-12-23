#include "test.h"
#include "util.h"

void TestUtil()
{
	{
		float x = LinePointDistance({ 0,0,0 }, { 4,11,0 }, { 6,15,0 });
		assert(x == (sqrt(5.f) * 3.f) / 5.f);
	}

	{
		vector3 a = { 0, 4, 0 };
		vector3 b = { 2, -4, 0 };
		vector3 d = { 0, 0,  0 };
		vector3 z = ClosestPoint_LinePoint(d, a, b);
		vector3 e = { 0.941176474f,  0.235294104f, 0.0f };
		assert(z == e);
	}

	{
		vector3 a = { 1, 0, 0 };
		vector3 b = { 3, 0, 0 };
		float u;
		assert(ClosestPoint_LinePointRatio({ 0, 5, 0 }, a, b, u) == LineRegion_A && u == 0.0f);
		assert(ClosestPoint_LinePointRatio(a, a, b, u) == LineRegion_A && u == 0.0f);
		assert(ClosestPoint_LinePointRatio({ 2.5f, 1, 0 }, a, b, u) == LineRegion_AB && u == 0.75f);
		assert(ClosestPoint_LinePointRatio(b, a, b, u) == LineRegion_B && u == 1.0f);
		assert(ClosestPoint_LinePointRatio({ 4, 1, 0 }, a, b, u) == LineRegion_B && u == 1.0f);
	}
	{
		vector3 a = { 1, 2, 2 };
		float u;
		assert(ClosestPoint_LinePointRatio({ 0,0,0 }, a, a, u) == LineRegion_A && u == 0.0f);
		assert(LinePointDistance({ 0,0,0 }, a, a) == 3.0f);
	}
	{
		assert(LinePointDistance({ 4,4,0 }, { 0,0,0 }, { 1,0,0 }) == 5.0f);
		assert(LinePointDistanceSq({ 4,4,0 }, { 0,0,0 }, { 1,0,0 }) == 25.0f);
	}

	// test ClosestPointTrianglePoint
	// todo: add a test for each region
	{

		vector3 p = ClosestPoint_TrianglePoint({ 0,0,0 }, { -20, -10, 2 }, { -20,10,2 }, { 20,0,2 });
		float pmag = p.magnitude();
		assert(pmag == 2.0f);
	}

	{
		vector3 a = { 0, 0, 0 };
		vector3 b = { 4, 0, 0 };
		vector3 c = { 0, 4, 0 };
		struct { vector3 p; TriangleRegion region; float u, v; } tests[] =
		{
			{ {  1,  1, 5 }, TriangleRegion_ABC, 0.25f, 0.25f },
			{ { -1, -1, 1 }, TriangleRegion_A, 0.0f, 0.0f },
			{ {  6, -1, 0 }, TriangleRegion_B, 1.0f, 0.0f },
			{ { -1,  6, 0 }, TriangleRegion_C, 0.0f, 1.0f },
			{ {  1, -2, 3 }, TriangleRegion_AB, 0.25f, 0.0f },
			{ { -2,  3, 0 }, TriangleRegion_AC, 0.0f, 0.75f },
			{ {  3,  3, 0 }, TriangleRegion_BC, 0.5f, 0.5f },
		};
		for (const auto& test : tests)
		{
			float u, v;
			TriangleRegion r = ClosestPoint_TrianglePointRatio(test.p, a, b, c, u, v);
			assert(r == test.region && FloatEquals(u, test.u) && FloatEquals(v, test.v));
		}
	}
	{
		vector3 a = { 0, 0, 0 };
		vector3 b = { 4, 0, 0 };
		vector3 c = { -4, 2, 0 };
		float u, v;
		TriangleRegion r = ClosestPoint_TrianglePointRatio({ 1, -1, 0 }, a, b, c, u, v);
		assert(r == TriangleRegion_AB && FloatEquals(u, 0.25f) && v == 0.0f);
	}
	{
		vector3 a = { 0, 0, 0 };
		vector3 b = { 1, 0, 0 };
		vector3 c = { 4, 0, 0 };
		vector3 d = { -2, 0, 0 };
		float u, v;
		assert(ClosestPoint_TrianglePointRatio({ 2, 1, 0 }, a, b, c, u, v) == TriangleRegion_AC && u == 0.0f && v == 0.5f);
		assert(ClosestPoint_TrianglePointRatio({ 2, 1, 0 }, a, c, b, u, v) == TriangleRegion_AB && u == 0.5f && v == 0.0f);
		assert(ClosestPoint_TrianglePointRatio({ 6, 1, 0 }, a, b, c, u, v) == TriangleRegion_C && u == 0.0f && v == 1.0f);
		assert(ClosestPoint_TrianglePointRatio({ -1, 1, 0 }, a, b, d, u, v) == TriangleRegion_AC && u == 0.0f && v == 0.5f);
		assert(ClosestPoint_TrianglePointRatio({ -1, 1, 0 }, a, b, c, u, v) == TriangleRegion_A && u == 0.0f && v == 0.0f);
	}
	{
		vector3 a = { 9, 10, 3 };
		vector3 b = { 1.2f, 2.2f, 0.4f };
		vector3 c = { -5.4f, -4.4f, -1.8f };
		vector3 p = ClosestPoint_TrianglePoint({ 0,0,0 }, a, b, c);
		assert(FloatEquals(p.magnitude(), sqrt(10.0f / 19.0f), 0.001f));
	}
	{
		vector3 a = { 1, 0, 0 };
		vector3 b = { 31, 0, 0 };
		vector3 c = { 1, 0.002f, 0 };
		vector3 p = ClosestPoint_TrianglePoint({ 0,0,0 }, a, b, c);
		assert(p.magnitude() == 1.0f);
	}

	// test ClosestPointTetrahedronOrigin
	// todo: add a test for each region
	{
		vector3 a = { 0,    0, 20 };
		vector3 b = { -20, -10,  2 };
		vector3 c = { -20,  10,  2 };
		vector3 d = { 20,   0,  2 };
		float u, v, w;
		TetrahedronRegion r = ClosestPoint_TetrahedronPointRatio(vector3(), a, b, c, d, u, v, w);
		vector3 p = a + (b - a) * u + (c - a) * v + (d - a) * w;
		assert(r == TetrahedronRegion_BCD && p.magnitude() == 2.0f);
	}
	{
		vector3 a = { 0,    0, -2 };
		vector3 b = { -20, -10, -4 };
		vector3 c = { -20,  10, -4 };
		vector3 d = { 20,   0, -4 };
		float u, v, w;
		TetrahedronRegion r = ClosestPoint_TetrahedronPointRatio(vector3(), a, b, c, d, u, v, w);
		vector3 p = a + (b - a) * u + (c - a) * v + (d - a) * w;
		assert(r == TetrahedronRegion_A && p.magnitude() == 2.0f);
	}
	{
		vector3 a = { 0,    0,  2 };
		vector3 b = { -20, -10, -4 };
		vector3 c = { -20,  10, -4 };
		vector3 d = { 20,   0, -4 };
		float u, v, w;
		TetrahedronRegion r = ClosestPoint_TetrahedronPointRatio(vector3(), a, b, c, d, u, v, w);
		vector3 p = a + (b - a) * u + (c - a) * v + (d - a) * w;
		assert(r == TetrahedronRegion_ABCD && p.magnitude() == 0.0f && u == v && w > u);
	}
	{
		vector3 a = { 0, 0, 0 };
		vector3 b = { 4, 0, 0 };
		vector3 c = { 0, 4, 0 };
		vector3 d = { 0, 0, 4 };
		const float third = 1.0f / 3.0f;
		struct { vector3 p; TetrahedronRegion region; float u, v, w; } tests[] =
		{
			{ { 0.5f, 0.5f, 0.5f }, TetrahedronRegion_ABCD, 0.125f, 0.125f, 0.125f },
			{ { -1, -1, -1 }, TetrahedronRegion_A, 0.0f, 0.0f, 0.0f },
			{ {  6, -1, -1 }, TetrahedronRegion_B, 1.0f, 0.0f, 0.0f },
			{ { -1,  6, -1 }, TetrahedronRegion_C, 0.0f, 1.0f, 0.0f },
			{ { -1, -1,  6 }, TetrahedronRegion_D, 0.0f, 0.0f, 1.0f },
			{ {  1, -1, -2 }, TetrahedronRegion_AB, 0.25f, 0.0f, 0.0f },
			{ { -1,  2, -2 }, TetrahedronRegion_AC, 0.0f, 0.5f, 0.0f },
			{ { -1, -2,  3 }, TetrahedronRegion_AD, 0.0f, 0.0f, 0.75f },
			{ {  3,  3, -1 }, TetrahedronRegion_BC, 0.5f, 0.5f, 0.0f },
			{ {  3, -1,  3 }, TetrahedronRegion_BD, 0.5f, 0.0f, 0.5f },
			{ { -1,  3,  3 }, TetrahedronRegion_CD, 0.0f, 0.5f, 0.5f },
			{ {  1,  1, -2 }, TetrahedronRegion_ABC, 0.25f, 0.25f, 0.0f },
			{ {  1, -2,  1 }, TetrahedronRegion_ABD, 0.25f, 0.0f, 0.25f },
			{ { -2,  1,  1 }, TetrahedronRegion_ACD, 0.0f, 0.25f, 0.25f },
			{ {  3,  3,  3 }, TetrahedronRegion_BCD, third, third, third },
		};
		for (const auto& test : tests)
		{
			float u, v, w;
			TetrahedronRegion r = ClosestPoint_TetrahedronPointRatio(test.p, a, b, c, d, u, v, w);
			assert(r == test.region && FloatEquals(u, test.u) && FloatEquals(v, test.v) && FloatEquals(w, test.w));
		}
	}
	{
		vector3 a = { -10, -10, 2 };
		vector3 b = { 0, 0, 0 };
		vector3 c = { 4, 0, 0 };
		vector3 d = { 0, 4, 0 };
		float u, v, w;
		TetrahedronRegion r = ClosestPoint_TetrahedronPointRatio({ 1, 1, -3 }, a, b, c, d, u, v, w);
		assert(r == TetrahedronRegion_BCD && FloatEquals(u, 0.5f) && FloatEquals(v, 0.25f) && FloatEquals(w, 0.25f));
	}
	{
		vector3 a = { 0, 0, 0 };
		vector3 b = { 4, 0, 0 };
		vector3 c = { 4, 4, 0 };
		vector3 d = { 0, 4, 0 };
		float u, v, w;
		TetrahedronRegion r = ClosestPoint_TetrahedronPointRatio({ 2, -3, 0 }, a, b, c, d, u, v, w);
		assert(r == TetrahedronRegion_AB && u == 0.5f && v == 0.0f && w == 0.0f);
		r = ClosestPoint_TetrahedronPointRatio({ 6, 2, 1 }, a, b, c, d, u, v, w);
		assert(r == TetrahedronRegion_BC && u == 0.5f && v == 0.5f && w == 0.0f);
		r = ClosestPoint_TetrahedronPointRatio({ 1, 2, 2 }, a, b, c, d, u, v, w);
		vector3 p = a + (b - a) * u + (c - a) * v + (d - a) * w;
		assert(r != TetrahedronRegion_None && r != TetrahedronRegion_ABCD);
		assert(p == vector3(1, 2, 0));
	}
	{
		vector3 a = { 0, 0, 0 };
		vector3 b = { 1, 0, 0 };
		vector3 c = { 2, 0, 0 };
		vector3 d = { 4, 0, 0 };
		float u, v, w;
		TetrahedronRegion r = ClosestPoint_TetrahedronPointRatio({ 3, 1, 0 }, a, b, c, d, u, v, w);
		vector3 p = a + (b - a) * u + (c - a) * v + (d - a) * w;
		assert(r != TetrahedronRegion_None && r != TetrahedronRegion_ABCD);
		assert(p == vector3(3, 0, 0));
	}
	{
		vector3 a = { 9, -3, -10 };
		vector3 b = { 0, -9, -6 };
		vector3 c = { 14, 5, -2 };
		vector3 d = { 6, 9, 22 };
		float u, v, w;
		TetrahedronRegion r = ClosestPoint_TetrahedronPointRatio({ 0,0,0 }, a, b, c, d, u, v, w);
		vector3 p = a + (b - a) * u + (c - a) * v + (d - a) * w;
		assert(r != TetrahedronRegion_None && r != TetrahedronRegion_ABCD);
		assert(FloatEquals(p.magnitude(), 4.466861f, 0.001f));
	}

	{
		assert(GetDirectionToOrigin({ 1, 2, 3 }) == vector3(-1, -2, -3));
	}
	{
		vector3 dir = GetDirectionToOrigin({ -1, 1, 0 }, { 1, 1, 0 });
		assert(dir.x == 0.0f && dir.y < 0.0f && dir.z == 0.0f);
	}
	{
		vector3 a = { -1, 0, 0 };
		vector3 b = { 1, 0, 0 };
		vector3 dir = GetDirectionToOrigin(a, b);
		assert(dir.magnitude_sq() > 0.0f && dir.dot(b - a) == 0.0f);
	}
	{
		vector3 a = { 0, 0, -1 };
		vector3 b = { 0, 0, 1 };
		vector3 dir = GetDirectionToOrigin(a, b);
		assert(dir.magnitude_sq() > 0.0f && dir.dot(b - a) == 0.0f);
	}
	{
		vector3 a = { -1, -1, 2 };
		vector3 b = { 2, -1, 2 };
		vector3 c = { -1, 2, 2 };
		vector3 dir = GetDirectionToOrigin(a, b, c);
		assert(dir.x == 0.0f && dir.y == 0.0f && dir.z < 0.0f);
		dir = GetDirectionToOrigin(a, c, b);
		assert(dir.x == 0.0f && dir.y == 0.0f && dir.z < 0.0f);
	}
	{
		vector3 a = { -1, -1, 0 };
		vector3 b = { 2, -1, 0 };
		vector3 c = { -1, 2, 0 };
		vector3 dir = GetDirectionToOrigin(a, b, c);
		assert(dir.magnitude_sq() > 0.0f && dir.dot(b - a) == 0.0f && dir.dot(c - a) == 0.0f);
	}
}