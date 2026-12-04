#pragma once

#include "../math/vector.h"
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
