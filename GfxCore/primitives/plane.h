#pragma once

#include "../math/vector.h"

// Claude-generated, extrapolated from AABB (human-written)
// See: Real-time collision detection, Christer Ericson, 2005, Chapter 5.1

class Plane
{
public:
	vec3f	normal;	// Unit length
	float	d;		// Dot( normal, p ) == d for any point p on the plane

	Plane()
	{
		normal = vec3f( 0.0f, 0.0f, 1.0f );
		d = 0.0f;
	}


	Plane( const vec3f& _normal, const float _d )
	{
		normal = _normal;
		d = _d;
	}


	// Builds a plane from a unit normal and a point known to lie on it
	static Plane FromPointNormal( const vec3f& point, const vec3f& normal )
	{
		return Plane( normal, Dot( normal, point ) );
	}


	// Positive on the side the normal points toward, negative on the other side, zero on the plane
	float SignedDistance( const vec3f& point ) const
	{
		return ( Dot( normal, point ) - d );
	}


	// Projects point along the normal
	vec3f ClosestPoint( const vec3f& point ) const
	{
		return ( point - ( SignedDistance( point ) * normal ) );
	}
};
