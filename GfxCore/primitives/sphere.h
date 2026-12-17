#pragma once

#include "../math/vector.h"
#include "../math/matrix.h"
#include "../core/common.h"
#include "aabb.h"

// Claude-generated, extrapolated from AABB (human-written)
// See: Real-time collision detection, Christer Ericson, 2005, Chapter 5.1

class Sphere
{
private:
	static constexpr float Epsilon = 1e-8f;

public:
	vec3f	center;
	float	radius;

	Sphere()
	{
		center = vec3f( 0.0f );
		radius = 0.0f;
	}


	Sphere( const vec3f& _center, const float _radius )
	{
		center = _center;
		radius = _radius;
	}


	// Builds a world-space bounding sphere by circumscribing a local-space AABB (radius =
	// half-diagonal) and carrying it through worldMatrix. Scaled by the largest per-axis
	// scale in the matrix so non-uniform scale can't make the sphere too small.
	Sphere( const AABB& localBounds, const mat4x4f& worldMatrix )
	{
		const float localRadius = ( 0.5f * localBounds.GetSize() ).Length();

		center = ( worldMatrix * vec4f( localBounds.GetCenter(), 1.0f ) ).xyz;

		// Row-major storage + column-vector multiply means each local basis vector maps to
		// column j of the matrix's 3x3 linear part (same convention as OBB).
		const vec3f axisX( worldMatrix[ 0 ][ 0 ], worldMatrix[ 1 ][ 0 ], worldMatrix[ 2 ][ 0 ] );
		const vec3f axisY( worldMatrix[ 0 ][ 1 ], worldMatrix[ 1 ][ 1 ], worldMatrix[ 2 ][ 1 ] );
		const vec3f axisZ( worldMatrix[ 0 ][ 2 ], worldMatrix[ 1 ][ 2 ], worldMatrix[ 2 ][ 2 ] );
		const float maxScale = Max( axisX.Length(), Max( axisY.Length(), axisZ.Length() ) );

		radius = localRadius * maxScale;
	}


	bool Inside( const vec3f& pt ) const
	{
		const vec3f diff = ( pt - center );
		return Dot( diff, diff ) <= ( radius * radius );
	}


	// Negative inside, zero on the surface, positive outside
	float SignedDistance( const vec3f& pt ) const
	{
		return ( ( pt - center ).Length() - radius );
	}


	vec3f ClosestPoint( const vec3f& pt ) const
	{
		const vec3f diff = ( pt - center );
		const float dist = diff.Length();

		if ( dist < Epsilon ) {
			return ( center + vec3f( radius, 0.0f, 0.0f ) ); // Degenerate
		}
		return ( center + ( diff * ( radius / dist ) ) );
	}


	AABB ToAABB() const
	{
		const vec3f r( radius, radius, radius );

		AABB result;
		result.Expand( center - r );
		result.Expand( center + r );
		return result;
	}
};
