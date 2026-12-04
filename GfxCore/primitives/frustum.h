#pragma once

#include "../math/vector.h"
#include "../acceleration/plane.h"
#include "../acceleration/aabb.h"
#include "../acceleration/obb.h"
#include "../acceleration/sphere.h"

// Claude-generated, extrapolated from AABB/Plane (human-written)

// 6-plane view frustum
class Frustum
{
private:

	static Plane PlaneToCameraOrigin( const vec3f& origin, const vec3f& cornerA, const vec3f& cornerB, const vec3f& insidePoint )
	{
		vec3f normal = Normalize( Cross( cornerA - origin, cornerB - origin ) );
		if ( Dot( normal, insidePoint - origin ) < 0.0f ) {
			normal = -1.0f * normal;
		}
		return Plane::FromPointNormal( origin, normal );
	}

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


	static Frustum FromCamera( const camera_t& cam )
	{
		const vec3f& origin = cam.origin;
		const vec3f& forward = cam.forward;
		const vec3f& right = cam.right;
		const vec3f& up = cam.up;

		const float halfHeightFar = cam.farDist * tanf( cam.fovYRadians * 0.5f );
		const float halfWidthFar = halfHeightFar * cam.aspect;

		const vec3f farCenter = origin + ( forward * cam.farDist );
		const vec3f farTopLeft = farCenter + ( up * halfHeightFar ) - ( right * halfWidthFar );
		const vec3f farTopRight = farCenter + ( up * halfHeightFar ) + ( right * halfWidthFar );
		const vec3f farBottomLeft = farCenter - ( up * halfHeightFar ) - ( right * halfWidthFar );
		const vec3f farBottomRight = farCenter - ( up * halfHeightFar ) + ( right * halfWidthFar );

		Frustum frustum;
		frustum.planes[ PLANE_NEAR ]	= Plane::FromPointNormal( origin + ( forward * cam.nearDist ), forward );
		frustum.planes[ PLANE_FAR ]		= Plane::FromPointNormal( farCenter, -1.0f * forward );

		frustum.planes[ PLANE_LEFT ]	= PlaneToCameraOrigin( origin, farBottomLeft, farTopLeft, farCenter );
		frustum.planes[ PLANE_RIGHT ]	= PlaneToCameraOrigin( origin, farTopRight, farBottomRight, farCenter );
		frustum.planes[ PLANE_TOP ]		= PlaneToCameraOrigin( origin, farTopLeft, farTopRight, farCenter );
		frustum.planes[ PLANE_BOTTOM ]	= PlaneToCameraOrigin( origin, farBottomRight, farBottomLeft, farCenter );
		return frustum;
	}


	bool Inside( const vec3f& point ) const
	{
		for ( uint32_t i = 0; i < PLANE_COUNT; ++i )
		{
			if ( planes[ i ].SignedDistance( point ) < 0.0f ) {
				return false;
			}
		}
		return true;
	}


	// Conservative test: AABB must be fully inside frustum to return true
	bool Intersects( const AABB& aabb ) const
	{
		for ( uint32_t i = 0; i < PLANE_COUNT; ++i )
		{
			const vec3f& n = planes[ i ].normal;
			const vec3f positiveVertex(
				( n[ 0 ] >= 0.0f ) ? aabb.max[ 0 ] : aabb.min[ 0 ],
				( n[ 1 ] >= 0.0f ) ? aabb.max[ 1 ] : aabb.min[ 1 ],
				( n[ 2 ] >= 0.0f ) ? aabb.max[ 2 ] : aabb.min[ 2 ] );

			if ( planes[ i ].SignedDistance( positiveVertex ) < 0.0f ) {
				return false;
			}
		}
		return true;
	}


	// Conservative test: culls only if the sphere is fully on the outside of some plane
	bool Intersects( const Sphere& sphere ) const
	{
		for ( uint32_t i = 0; i < PLANE_COUNT; ++i )
		{
			if ( planes[ i ].SignedDistance( sphere.center ) < -sphere.radius ) {
				return false;
			}
		}
		return true;
	}
};
