#pragma once

#include "../math/vector.h"
#include "../math/matrix.h"
#include "aabb.h"

// Claude-generated, but extrapolated from AABB (human-written)

// Oriented bounding box
class OBB
{
private:
	vec3f	center;
	vec3f	axes[ 3 ];
	vec3f	halfExtents;

public:
	OBB()
	{
		center = vec3f( 0.0f );
		axes[ 0 ] = vec3f( 1.0f, 0.0f, 0.0f );
		axes[ 1 ] = vec3f( 0.0f, 1.0f, 0.0f );
		axes[ 2 ] = vec3f( 0.0f, 0.0f, 1.0f );
		halfExtents = vec3f( 0.0f );
	}


	OBB( const vec3f& _center, const vec3f _axes[ 3 ], const vec3f& _halfExtents )
	{
		center = _center;
		axes[ 0 ] = _axes[ 0 ];
		axes[ 1 ] = _axes[ 1 ];
		axes[ 2 ] = _axes[ 2 ];
		halfExtents = _halfExtents;
	}


	static OBB FromAABB( const AABB& localAabb, const mat4x4f& transform )
	{
		const vec3f localCenter = localAabb.GetCenter();
		const vec3f localHalfExtents = 0.5f * localAabb.GetSize();

		OBB obb;
		obb.center = ( transform * vec4f( localCenter, 1.0f ) ).xyz;

		for ( uint32_t i = 0; i < 3; ++i )
		{
			vec3f localAxis = vec3f( 0.0f );
			localAxis[ i ] = localHalfExtents[ i ];

			const vec3f worldAxis = ( transform * vec4f( localAxis, 0.0f ) ).xyz;
			const float extent = worldAxis.Length();

			obb.halfExtents[ i ] = extent;
			obb.axes[ i ] = ( extent > 1e-8f ) ? ( worldAxis * ( 1.0f / extent ) ) : obb.axes[ i ];
		}
		return obb;
	}


	bool Inside( const vec3f& point ) const
	{
		const vec3f d = point - center;
		for ( uint32_t i = 0; i < 3; ++i )
		{
			const float dist = Dot( d, axes[ i ] );
			if ( ( dist < -halfExtents[ i ] ) || ( dist > halfExtents[ i ] ) ) {
				return false;
			}
		}
		return true;
	}


	AABB ToAABB() const
	{
		vec3f extent( 0.0f );
		for ( uint32_t i = 0; i < 3; ++i )
		{
			extent[ 0 ] += fabsf( axes[ i ][ 0 ] ) * halfExtents[ i ];
			extent[ 1 ] += fabsf( axes[ i ][ 1 ] ) * halfExtents[ i ];
			extent[ 2 ] += fabsf( axes[ i ][ 2 ] ) * halfExtents[ i ];
		}

		AABB result;
		result.Expand( center - extent );
		result.Expand( center + extent );
		return result;
	}


	inline const vec3f& GetCenter()					const { return center; }
	inline const vec3f& GetHalfExtents()			const { return halfExtents; }
	inline const vec3f& GetAxis( const uint32_t i )	const { return axes[ i ]; }
};
