#pragma once

#include <cassert>
#include <cfloat>
#include <vector>
#include <algorithm>
#include "../math/vector.h"

// Claude-code generated KD-tree implementation
// This is a standard data-structure so it's better leaving this to Claude
// Follows established codebase conventions
// I've made a superficial pass right now. Eventually I might make a deeper pass.
// Most of this code is "as-is"...that includes the crappy comments

// Generic 3D point KD-tree: balanced on Build(), supports nearest/k-nearest/radius
// queries. Intended for gameplay-side spatial queries (eg. nearest particles,
// agents, pickups) rather than ray/primitive acceleration -- see Octree<T> for that.
template<typename T>
class KdTree
{
public:
	KdTree();

	// Rebuilds the tree from scratch as a balanced tree (median-split, cycling axes).
	// Call this whenever the underlying points move -- eg. once per-frame for particles.
	void Build( const std::vector<vec3f>& points, const std::vector<T>& items );

	void Clear();

	bool IsEmpty() const;
	uint32_t Size() const;

	// Finds the entry closest to 'point'. Returns false if the tree is empty.
	bool FindNearest( const vec3f& point, T& outItem, float& outDistSq ) const;

	// Finds up to k entries closest to 'point', nearest first.
	void FindKNearest( const vec3f& point, const uint32_t k, std::vector<T>& outItems ) const;

	// Finds every entry within 'radius' of 'point'. Unordered.
	void FindInRadius( const vec3f& point, const float radius, std::vector<T>& outItems ) const;

private:
	static const uint32_t InvalidNode = ~0u;

	struct entry_t
	{
		vec3f	point;
		T		item;
	};

	struct node_t
	{
		uint32_t	entryIx;
		uint32_t	left;
		uint32_t	right;
		uint8_t		axis;
	};

	// Max-heap keyed on distSq so the current worst of the k-best sits at heap.front().
	struct heapEntry_t
	{
		float		distSq;
		uint32_t	entryIx;

		bool operator<( const heapEntry_t& other ) const
		{
			return ( distSq < other.distSq );
		}
	};

	std::vector<entry_t>	entries;
	std::vector<node_t>		nodes;
	uint32_t				root;

	uint32_t	BuildRecursive( uint32_t* indices, const uint32_t count, const uint32_t depth );
	void		NearestRecursive( const uint32_t nodeIx, const vec3f& point, uint32_t& bestIx, float& bestDistSq ) const;
	void		KNearestRecursive( const uint32_t nodeIx, const vec3f& point, const uint32_t k, std::vector<heapEntry_t>& heap ) const;
	void		RadiusRecursive( const uint32_t nodeIx, const vec3f& point, const float radiusSq, std::vector<T>& outItems ) const;


};


template<typename T>
KdTree<T>::KdTree()
{
	root = InvalidNode;
}


template<typename T>
void KdTree<T>::Build( const std::vector<vec3f>& points, const std::vector<T>& items )
{
	assert( points.size() == items.size() );

	nodes.clear();
	nodes.reserve( points.size() );

	entries.resize( points.size() );
	for ( size_t i = 0; i < points.size(); ++i )
	{
		entries[ i ].point = points[ i ];
		entries[ i ].item = items[ i ];
	}

	std::vector<uint32_t> indices( points.size() );
	for ( uint32_t i = 0; i < indices.size(); ++i ) {
		indices[ i ] = i;
	}

	root = BuildRecursive( indices.data(), static_cast<uint32_t>( indices.size() ), 0 );
}


template<typename T>
void KdTree<T>::Clear()
{
	nodes.clear();
	entries.clear();
	root = InvalidNode;
}


template<typename T>
bool KdTree<T>::IsEmpty() const
{
	return ( root == InvalidNode );
}


template<typename T>
uint32_t KdTree<T>::Size() const
{
	return static_cast<uint32_t>( entries.size() );
}


template<typename T>
bool KdTree<T>::FindNearest( const vec3f& point, T& outItem, float& outDistSq ) const
{
	if ( IsEmpty() ) {
		return false;
	}

	uint32_t	bestIx = InvalidNode;
	float		bestDistSq = FLT_MAX;

	NearestRecursive( root, point, bestIx, bestDistSq );

	outItem = entries[ nodes[ bestIx ].entryIx ].item;
	outDistSq = bestDistSq;
	return true;
}


template<typename T>
void KdTree<T>::FindKNearest( const vec3f& point, const uint32_t k, std::vector<T>& outItems ) const
{
	outItems.clear();

	if ( IsEmpty() || ( k == 0 ) ) {
		return;
	}

	std::vector<heapEntry_t> heap;
	heap.reserve( k );

	KNearestRecursive( root, point, k, heap );

	std::sort_heap( heap.begin(), heap.end() );

	outItems.reserve( heap.size() );
	for ( const heapEntry_t& entry : heap ) {
		outItems.push_back( entries[ entry.entryIx ].item );
	}
}


template<typename T>
void KdTree<T>::FindInRadius( const vec3f& point, const float radius, std::vector<T>& outItems ) const
{
	outItems.clear();

	if ( IsEmpty() ) {
		return;
	}

	const float radiusSq = radius * radius;
	RadiusRecursive( root, point, radiusSq, outItems );
}


template<typename T>
uint32_t KdTree<T>::BuildRecursive( uint32_t* indices, const uint32_t count, const uint32_t depth )
{
	if ( count == 0 ) {
		return InvalidNode;
	}

	const uint8_t axis = static_cast<uint8_t>( depth % 3 );
	const uint32_t mid = count / 2;

	std::nth_element( indices, indices + mid, indices + count,
		[ this, axis ]( const uint32_t a, const uint32_t b )
		{
			return ( entries[ a ].point[ axis ] < entries[ b ].point[ axis ] );
		} );

	const uint32_t entryIx = indices[ mid ];

	// Resolve both children -- which may push_back into 'nodes' and reallocate it --
	// before touching the vector ourselves, so there's no node index or reference of
	// our own left dangling across those calls.
	const uint32_t left = BuildRecursive( indices, mid, depth + 1 );
	const uint32_t right = BuildRecursive( indices + mid + 1, count - mid - 1, depth + 1 );

	node_t node;
	node.entryIx = entryIx;
	node.left = left;
	node.right = right;
	node.axis = axis;
	nodes.push_back( node );

	return static_cast<uint32_t>( nodes.size() - 1 );
}


template<typename T>
void KdTree<T>::NearestRecursive( const uint32_t nodeIx, const vec3f& point, uint32_t& bestIx, float& bestDistSq ) const
{
	if ( nodeIx == InvalidNode ) {
		return;
	}

	const node_t& node = nodes[ nodeIx ];
	const vec3f& nodePt = entries[ node.entryIx ].point;
	const vec3f d = nodePt - point;
	const float distSq = Dot( d, d );

	if ( distSq < bestDistSq )
	{
		bestDistSq = distSq;
		bestIx = nodeIx;
	}

	const float axisDist = point[ node.axis ] - nodePt[ node.axis ];
	const uint32_t nearSide = ( axisDist < 0.0f ) ? node.left : node.right;
	const uint32_t farSide = ( axisDist < 0.0f ) ? node.right : node.left;

	NearestRecursive( nearSide, point, bestIx, bestDistSq );

	// Only the far side can hold a closer point than the splitting plane itself.
	if ( ( axisDist * axisDist ) < bestDistSq ) {
		NearestRecursive( farSide, point, bestIx, bestDistSq );
	}
}


template<typename T>
void KdTree<T>::KNearestRecursive( const uint32_t nodeIx, const vec3f& point, const uint32_t k, std::vector<heapEntry_t>& heap ) const
{
	if ( nodeIx == InvalidNode ) {
		return;
	}

	const node_t& node = nodes[ nodeIx ];
	const vec3f& nodePt = entries[ node.entryIx ].point;
	const vec3f d = nodePt - point;
	const float distSq = Dot( d, d );

	if ( static_cast<uint32_t>( heap.size() ) < k )
	{
		heap.push_back( heapEntry_t{ distSq, node.entryIx } );
		std::push_heap( heap.begin(), heap.end() );
	}
	else if ( distSq < heap.front().distSq )
	{
		std::pop_heap( heap.begin(), heap.end() );
		heap.back() = heapEntry_t{ distSq, node.entryIx };
		std::push_heap( heap.begin(), heap.end() );
	}

	const float axisDist = point[ node.axis ] - nodePt[ node.axis ];
	const uint32_t nearSide = ( axisDist < 0.0f ) ? node.left : node.right;
	const uint32_t farSide = ( axisDist < 0.0f ) ? node.right : node.left;

	KNearestRecursive( nearSide, point, k, heap );

	if ( ( static_cast<uint32_t>( heap.size() ) < k ) || ( ( axisDist * axisDist ) < heap.front().distSq ) ) {
		KNearestRecursive( farSide, point, k, heap );
	}
}


template<typename T>
void KdTree<T>::RadiusRecursive( const uint32_t nodeIx, const vec3f& point, const float radiusSq, std::vector<T>& outItems ) const
{
	if ( nodeIx == InvalidNode ) {
		return;
	}

	const node_t& node = nodes[ nodeIx ];
	const vec3f& nodePt = entries[ node.entryIx ].point;
	const vec3f d = nodePt - point;
	const float distSq = Dot( d, d );

	if ( distSq <= radiusSq ) {
		outItems.push_back( entries[ node.entryIx ].item );
	}

	const float		axisDist = point[ node.axis ] - nodePt[ node.axis ];
	const uint32_t	nearSide = ( axisDist < 0.0f ) ? node.left : node.right;
	const uint32_t	farSide = ( axisDist < 0.0f ) ? node.right : node.left;

	RadiusRecursive( nearSide, point, radiusSq, outItems );

	if ( ( axisDist * axisDist ) <= radiusSq ) {
		RadiusRecursive( farSide, point, radiusSq, outItems );
	}
}
