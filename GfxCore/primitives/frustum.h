#pragma once

#include "../math/vector.h"
#include "plane.h"

class AABB;
class OBB;
class Sphere;

// Claude-generated, extrapolated from AABB/Plane (human-written)

// 6-plane view frustum
class Frustum
{
private:

	static Plane PlaneToCameraOrigin( const vec3f& origin, const vec3f& cornerA, const vec3f& cornerB, const vec3f& insidePoint );

public:

	enum planeIndex_t
	{
		PLANE_NEAR		= 0,
		PLANE_FAR		= 1,
		PLANE_LEFT		= 2,
		PLANE_RIGHT		= 3,
		PLANE_TOP		= 4,
		PLANE_BOTTOM	= 5,
		PLANE_COUNT		= 6
	};


	struct camera_t
	{
		vec3f	origin;
		vec3f	forward;
		vec3f	right;
		vec3f	up;
		float	fovYRadians;
		float	aspect;
		float	nearDist;
		float	farDist;
	};

	Plane planes[ PLANE_COUNT ];

	Frustum()
	{
	}

	static Frustum FromCamera( const camera_t& cam, const float infiniteFarClip = 1.0f );

	bool Inside( const vec3f& point ) const;

	// Conservative test: AABB must be fully inside frustum to return true
	bool Intersects( const AABB& aabb ) const;

	// Conservative test: OBB must be fully inside frustum to return true
	bool Intersects( const OBB& obb ) const;

	// Conservative test: culls only if the sphere is fully on the outside of some plane
	bool Intersects( const Sphere& sphere ) const;
};
