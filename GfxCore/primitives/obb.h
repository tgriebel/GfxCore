#pragma once

#include "../math/vector.h"
#include "../math/matrix.h"
#include "aabb.h"

// Claude-generated, extrapolated from AABB (human-written)

// Oriented bounding box: a center plus 3 orthogonal extent vectors (local axis direction,
// scaled by that axis's half-length). Stays tight under rotation, unlike an AABB rebuilt
// to world-axis extents after a rotated transform.
class OBB
{
public:
	vec3f	center;
	vec3f	axisX;
	vec3f	axisY;
	vec3f	axisZ;

	OBB()
	{
		center = vec3f( 0.0f );
		axisX = vec3f( 0.0f );
		axisY = vec3f( 0.0f );
		axisZ = vec3f( 0.0f );
	}


	// Builds a world-space OBB by rigidly carrying a local-space AABB through worldMatrix -
	// the box keeps the object's own local axes instead of being re-fit to world axes.
	OBB( const AABB& localBounds, const mat4x4f& worldMatrix )
	{
		const vec3f halfExtent = 0.5f * localBounds.GetSize();

		center = ( worldMatrix * vec4f( localBounds.GetCenter(), 1.0f ) ).xyz;

		// Row-major storage + column-vector multiply means each local basis vector maps to
		// column j of the matrix's 3x3 linear part.
		axisX = halfExtent[ 0 ] * vec3f( worldMatrix[ 0 ][ 0 ], worldMatrix[ 1 ][ 0 ], worldMatrix[ 2 ][ 0 ] );
		axisY = halfExtent[ 1 ] * vec3f( worldMatrix[ 0 ][ 1 ], worldMatrix[ 1 ][ 1 ], worldMatrix[ 2 ][ 1 ] );
		axisZ = halfExtent[ 2 ] * vec3f( worldMatrix[ 0 ][ 2 ], worldMatrix[ 1 ][ 2 ], worldMatrix[ 2 ][ 2 ] );
	}


	// Since axisX/Y/Z are already scaled by their half-length, a point's projection onto an
	// axis stays within the box iff it doesn't exceed that axis's own squared length - this
	// avoids normalizing/computing each axis's length separately.
	bool Inside( const vec3f& point ) const
	{
		const vec3f d = point - center;

		if ( abs( Dot( d, axisX ) ) > Dot( axisX, axisX ) ) {
			return false;
		}
		if ( abs( Dot( d, axisY ) ) > Dot( axisY, axisY ) ) {
			return false;
		}
		if ( abs( Dot( d, axisZ ) ) > Dot( axisZ, axisZ ) ) {
			return false;
		}
		return true;
	}
};
