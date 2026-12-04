#pragma once

#include <vector>
#include <cassert>
#include "../primitives/geom.h"
#include "../primitives/ray.h"

// Claude-rewritten implementation
// My version was slapped together and had issues. A lot of my implementation is still here though

enum octreeRegion_t : uint8_t
{
	XN_YN_ZN = 0x0,
	XN_YN_ZP = 0x1,
	XN_YP_ZN = 0x2,
	XN_YP_ZP = 0x3,
	XP_YN_ZN = 0x4,
	XP_YN_ZP = 0x5,
	XP_YP_ZN = 0x6,
	XP_YP_ZP = 0x7,
	REGION_COUNT
};


template<typename T>
class Octree
{
public:

	static const uint32_t MaxHeight			= 16;
	static const uint32_t MinItemsToSplit	= 8;

	Octree()
	{
	}

	Octree( const vec3f& _min, const vec3f& _max )
	{
		aabb.Expand( _min );
		aabb.Expand( _max );
	}


	// Note: `depth` is an internal recursion parameter -- callers should just pass bounds/item.
	bool Insert( const AABB& bounds, const T& item, const uint32_t depth = 0 )
	{
		if ( !aabb.Inside( bounds ) )
		{
			assert( ( depth > 0 ) && "Item bounds exceed the octree's root AABB -- item cannot be inserted. Grow the root or clip the item first." );
			return false;
		}

		if ( depth < MaxHeight )
		{
			if ( !HasChildren() && ( entries.size() >= MinItemsToSplit ) ) {
				Split();
			}

			if ( HasChildren() )
			{
				for ( uint32_t i = 0; i < REGION_COUNT; ++i )
				{
					if ( children[ i ].Insert( bounds, item, depth + 1 ) ) {
						return true;
					}
				}
			}
		}

		entries.push_back( entry_t{ bounds, item } );
		return true;
	}


	bool Intersect( const Ray& ray, std::vector<T>& hitItems ) const
	{
		float tNear, tFar;
		if ( !aabb.Intersect( ray, tNear, tFar ) ) {
			return false;
		}

		bool anyHit = false;

		for ( const Octree<T>& child : children )
		{
			if ( child.Intersect( ray, hitItems ) ) {
				anyHit = true;
			}
		}

		for ( const entry_t& entry : entries )
		{
			float itemNear, itemFar;
			if ( entry.bounds.Intersect( ray, itemNear, itemFar ) )
			{
				hitItems.push_back( entry.item );
				anyHit = true;
			}
		}

		return anyHit;
	}


	bool HasChildren() const
	{
		return ( children.size() > 0 );
	}


	bool IsEmpty() const
	{
		if ( !entries.empty() ) {
			return false;
		}
		for ( const Octree<T>& child : children )
		{
			if ( !child.IsEmpty() ) {
				return false;
			}
		}
		return true;
	}


	void Split()
	{
		if ( HasChildren() ) {
			return;
		}

		children.reserve( REGION_COUNT );
		for ( uint8_t i = 0; i < REGION_COUNT; ++i ) {
			AddChild( (octreeRegion_t)i );
		}

		std::vector<entry_t> remaining;
		for ( entry_t& entry : entries )
		{
			bool movedToChild = false;
			for ( uint32_t i = 0; i < REGION_COUNT; ++i )
			{
				if ( children[ i ].aabb.Inside( entry.bounds ) )
				{
					children[ i ].entries.push_back( entry );
					movedToChild = true;
					break;
				}
			}
			if ( !movedToChild ) {
				remaining.push_back( entry );
			}
		}
		entries = std::move( remaining );
	}


	void SplitChild( const octreeRegion_t region )
	{
		if ( HasChildren() ) {
			children[ region ].Split();
		}
	}


	void Clear()
	{
		entries.clear();
		children.clear();
	}


	AABB GetAABB() const
	{
		return aabb;
	}

private:
	struct entry_t
	{
		AABB	bounds;
		T		item;
	};

	void AddChild( const octreeRegion_t region )
	{
		const vec3f halfDist = 0.5f * ( aabb.max - aabb.min );

		const vec3f mask = vec3f(	( region & 0x04 ) ? 1.0f : 0.0f,
									( region & 0x02 ) ? 1.0f : 0.0f,
									( region & 0x01 ) ? 1.0f : 0.0f );

		const vec3f offset = vec3f( mask[ 0 ] * halfDist[ 0 ], mask[ 1 ] * halfDist[ 1 ], mask[ 2 ] * halfDist[ 2 ] );
		const vec3f nodeMin = aabb.min + offset;
		const vec3f nodeMax = nodeMin + halfDist;

		children.push_back( Octree( nodeMin, nodeMax ) );
	}

	AABB						aabb;
	std::vector<entry_t>		entries;
	std::vector< Octree<T> >	children;
};
