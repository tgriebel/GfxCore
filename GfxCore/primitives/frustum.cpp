#include "frustum.h"
#include "aabb.h"
#include "obb.h"
#include "sphere.h"
#include <cfloat>

Plane Frustum::PlaneToCameraOrigin( const vec3f& origin, const vec3f& cornerA, const vec3f& cornerB, const vec3f& insidePoint )
{
	vec3f normal = Normalize( Cross( cornerA - origin, cornerB - origin ) );
	if ( Dot( normal, insidePoint - origin ) < 0.0f ) {
		normal = -1.0f * normal;
	}
	return Plane::FromPointNormal( origin, normal );
}


Frustum Frustum::FromCamera( const camera_t& cam, const float infiniteFarClip )
{	
	const vec3f& origin = cam.origin;
	const vec3f& forward = cam.forward;
	const vec3f& right = cam.right;
	const vec3f& up = cam.up;

	const bool isInfiniteFar = ( cam.farDist >= FLT_MAX );
	const float farDist = isInfiniteFar ? ( cam.nearDist + infiniteFarClip ) : cam.farDist;

	const float halfHeightFar = farDist * tanf( cam.fovYRadians * 0.5f );
	const float halfWidthFar = halfHeightFar * cam.aspect;

	const vec3f farCenter = origin + ( forward * farDist );
	const vec3f farTopLeft = farCenter + ( up * halfHeightFar ) - ( right * halfWidthFar );
	const vec3f farTopRight = farCenter + ( up * halfHeightFar ) + ( right * halfWidthFar );
	const vec3f farBottomLeft = farCenter - ( up * halfHeightFar ) - ( right * halfWidthFar );
	const vec3f farBottomRight = farCenter - ( up * halfHeightFar ) + ( right * halfWidthFar );

	Frustum frustum;
	frustum.planes[ PLANE_NEAR ]	= Plane::FromPointNormal( origin + ( forward * cam.nearDist ), forward );
	frustum.planes[ PLANE_FAR ]		= isInfiniteFar ? Plane( vec3f( 0.0f, 0.0f, 0.0f ), 0.0f ) : Plane::FromPointNormal( farCenter, -1.0f * forward );

	frustum.planes[ PLANE_LEFT ]	= PlaneToCameraOrigin( origin, farBottomLeft, farTopLeft, farCenter );
	frustum.planes[ PLANE_RIGHT ]	= PlaneToCameraOrigin( origin, farTopRight, farBottomRight, farCenter );
	frustum.planes[ PLANE_TOP ]		= PlaneToCameraOrigin( origin, farTopLeft, farTopRight, farCenter );
	frustum.planes[ PLANE_BOTTOM ]	= PlaneToCameraOrigin( origin, farBottomRight, farBottomLeft, farCenter );
	return frustum;
}


bool Frustum::Inside( const vec3f& point ) const
{
	for ( uint32_t i = 0; i < PLANE_COUNT; ++i )
	{
		if ( planes[ i ].SignedDistance( point ) < 0.0f ) {
			return false;
		}
	}
	return true;
}


bool Frustum::Intersects( const AABB& aabb ) const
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


bool Frustum::Intersects( const OBB& obb ) const
{
	for ( uint32_t i = 0; i < PLANE_COUNT; ++i )
	{
		const vec3f& n = planes[ i ].normal;

		const float r = abs( Dot( obb.axisX, n ) ) + abs( Dot( obb.axisY, n ) ) + abs( Dot( obb.axisZ, n ) );

		if ( planes[ i ].SignedDistance( obb.center ) < -r ) {
			return false;
		}
	}
	return true;
}


bool Frustum::Intersects( const Sphere& sphere ) const
{
	for ( uint32_t i = 0; i < PLANE_COUNT; ++i )
	{
		if ( planes[ i ].SignedDistance( sphere.center ) < -sphere.radius ) {
			return false;
		}
	}
	return true;
}
