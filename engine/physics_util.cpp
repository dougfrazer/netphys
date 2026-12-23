#include "physics_util.h"
#include "matrix.h"
#include <algorithm>

vector3 PhysUtil_GetPointFurthestInDirection(
	const std::vector<vector3>& points,
	const vector3& direction,
	const matrix4& world,
	int* optional_out_index)
{
	// get the position furthest in the direction of geo (modified by world)
	vector3 result;
	float best_dot_product = -std::numeric_limits<float>::infinity();

	for (int i = 0; i < points.size(); i++)
	{
		vector3 world_pos = world * points[i];
		float dot_product = direction.dot(world_pos);
		// what to do if two vertices are equally in the specified direction?
		// i.e. dot_product == best_dot_product?
		if (dot_product > best_dot_product)
		{
			best_dot_product = dot_product;
			result = world_pos;
			if (optional_out_index)
			{
				*optional_out_index = i;
			}
		}
	}

	assert(best_dot_product != -std::numeric_limits<float>::infinity());

	return result;
}

static int GetPointFurthestInNormal(
	const std::vector<vector3>& points,
	const vector3& center,
	const vector3& a, const vector3& b, const vector3& c)
{
	const vector3 ab = (b-a);
	const vector3 ac = (c-a);
	vector3 n = ab.cross(ac);
	const vector3 a_center = (center - a);
	if (a_center.dot(n) > 0.0f)
	{
		n = -n;
	}

	int bestIndex = -1;
	float bestDot = 0.0f;
	for (int i = 0; i < points.size(); i++)
	{
		const vector3 ap = points[i] - a;
		float dot_product = ap.dot(n);
		if (dot_product > bestDot)
		{
			bestIndex = i;
		}
	}

	return bestIndex;
}

void PhysUtil_GenerateMinkowskiDifference(
	const std::vector<vector3>& a_points, const matrix4& a_transform,
	const std::vector<vector3>& b_points, const matrix4& b_transform,
	MinkowskiDifference* outDiff)
{
	const int numPointsInDiff = (int)a_points.size() * (int)b_points.size();
	outDiff->allPoints.resize(numPointsInDiff);

	for (int i = 0; i < a_points.size(); i++)
	{
		for (int j = 0; j < b_points.size(); j++)
		{
			vector3 t = a_transform * a_points[i];
			vector3 b = b_transform * b_points[j];
			vector3 v = t - b;
			outDiff->allPoints[i * 4 + j] = v;
			outDiff->center = outDiff->center + v;
		}
	}
	outDiff->center = outDiff->center / (float)numPointsInDiff;
}

