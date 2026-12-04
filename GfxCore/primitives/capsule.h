#pragma once

#include "../math/vector.h"
#include "../core/common.h"
#include "aabb.h"

// Claude-generated, but extrapolated from AABB (human-written)

class Capsule
{
private:
	static constexpr float Epsilon = 1e-8f;

public:
	vec3f	p0; // Spine start
	vec3f	p1; // Spine end
	float	radius;

	Capsule()
	{
		p0 = vec3f( 0.0f );
		p1 = vec3f( 0.0f, 0.0f, 1.0f );
		radius = 0.0f;
	}


	Capsule( const vec3f& _p0, const vec3f& _p1, const float _radius )
	{
		p0 = _p0;
		p1 = _p1;
		radius = _radius;
	}


	vec3f ClosestPointOnSegment( const vec3f& pt ) const
	{
		const vec3f segment = ( p1 - p0 );
		const float segLenSq = Dot( segment, segment );

		if ( segLenSq < Epsilon ) {
			return p0; // Degenerate
		}
		const float t = Clamp( Dot( pt - p0, segment ) / segLenSq, 0.0f, 1.0f );
		return p0 + ( t * segment );
	}


	bool Inside( const vec3f& pt ) const
	{
		const vec3f closest = ClosestPointOnSegment( pt );
		const vec3f diff = ( pt - closest );
		return Dot( diff, diff ) <= ( radius * radius );
	}


	AABB ToAABB() const
	{
		const vec3f r( radius, radius, radius );

		AABB result;
		result.Expand( p0 - r );
		result.Expand( p0 + r );
		result.Expand( p1 - r );
		result.Expand( p1 + r );
		return result;
	}


	vec3f GetCenter() const	{ return 0.5f * ( p0 + p1 ); }
	float GetLength() const	{ return ( p1 - p0 ).Length(); }
};
