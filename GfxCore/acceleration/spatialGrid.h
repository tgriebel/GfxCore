#pragma once

#include <cfloat>
#include <vector>
#include "../core/common.h"
#include "../math/vector.h"

// Claude-code generated uniform grid (spatial hash)
// Follows the same conventions as KdTree<T> in this folder.

// Generic 3D uniform grid: buckets points into fixed-size cells over a bounded
// domain, built from scratch on Build() via counting sort -- O(n), no per-cell heap
// allocations. Rebuild whenever the underlying points move, eg. once per-frame for
// moving agents. Best suited to a bounded world with roughly uniform point density;
// KdTree<T> degrades more gracefully under clustering, at O(n log n) build cost.
// Intended for gameplay-side spatial queries (nearest neighbor, proximity/collision).
// For a 2D-only query, pass cellsZ = 1 and a constant z in every point/query -- every
// cell then clamps to the same z layer and the grid behaves exactly like a 2D one.
template<typename T>
class SpatialGrid
{
public:
	// 'getEntry(i, outPoint, outItem)' fetches entry i directly from whatever
	// container the caller already has (eg. a fixed pool) -- no pre-built points/items
	// vectors required on the caller's side, and the data is never touched except to
	// read it once per entry here.
	template< typename Fn >
	void Build( const int32_t count, const float cellSize, const int32_t cellsX, const int32_t cellsY, const int32_t cellsZ, const vec3f& gridOrigin, const Fn& getEntry );

	void Clear();

	bool IsEmpty() const;
	uint32_t Size() const;

	// Maps a world position to the cell it falls in. Out-of-bounds positions are
	// clamped to the nearest edge cell.
	void CellCoords( const vec3f& pos, int32_t& outCx, int32_t& outCy, int32_t& outCz ) const;

	// Visits every (item, point) pair in cell (cx,cy,cz). Out-of-range coords (eg. a
	// query shell that runs past the grid edge) are skipped rather than clamped.
	template< typename Fn >
	void ForEachInCell( const int32_t cx, const int32_t cy, const int32_t cz, const Fn& fn ) const;

	// Finds the entry closest to 'point' for which 'isValid' returns true. Returns
	// false if there's no such entry (eg. the grid is empty, or everything in it was
	// rejected by the predicate).
	template< typename Predicate >
	bool FindNearest( const vec3f& point, const Predicate& isValid, T& outItem, float& outDistSq ) const;

	int32_t CellsX() const		{ return cellsX; }
	int32_t CellsY() const		{ return cellsY; }
	int32_t CellsZ() const		{ return cellsZ; }
	float	CellSize() const	{ return cellSize; }

private:
	struct entry_t
	{
		vec3f	point;
		T		item;
	};

	int32_t CellIndex( const vec3f& pos ) const;

	std::vector<entry_t>	bucket;
	std::vector<int32_t>	cellStart; // size cellsX*cellsY*cellsZ + 1
	float					cellSize = 1.0f;
	int32_t					cellsX = 0;
	int32_t					cellsY = 0;
	int32_t					cellsZ = 0;
	vec3f					gridOrigin = vec3f( 0.0f, 0.0f, 0.0f );
};


template<typename T>
template< typename Fn >
void SpatialGrid<T>::Build( const int32_t count, const float cellSize, const int32_t cellsX, const int32_t cellsY, const int32_t cellsZ, const vec3f& gridOrigin, const Fn& getEntry )
{
	this->cellSize = cellSize;
	this->cellsX = cellsX;
	this->cellsY = cellsY;
	this->cellsZ = cellsZ;
	this->gridOrigin = gridOrigin;

	const int32_t cellCount = cellsX * cellsY * cellsZ;

	// Pass 1: fetch each entry via the callback (one call per entry -- the caller
	// never has to pre-build a points/items vector of its own) and bucket it by cell.
	std::vector<entry_t> entries( count );
	std::vector<int32_t> entryCellIx( count );
	std::vector<int32_t> cellCounts( cellCount, 0 );
	for ( int32_t i = 0; i < count; ++i )
	{
		getEntry( i, entries[ i ].point, entries[ i ].item );

		const int32_t cellIx = CellIndex( entries[ i ].point );
		entryCellIx[ i ] = cellIx;
		++cellCounts[ cellIx ];
	}

	// Prefix sum -> each cell's start offset into the flat bucket array.
	cellStart.assign( cellCount + 1, 0 );
	for ( int32_t c = 0; c < cellCount; ++c ) {
		cellStart[ c + 1 ] = cellStart[ c ] + cellCounts[ c ];
	}

	// Pass 2: scatter entries into their cell's slice, using a scratch write-cursor
	// per cell so repeated writes to the same cell land back-to-back.
	std::vector<int32_t> writeCursor( cellStart.begin(), cellStart.end() - 1 );
	bucket.resize( count );
	for ( int32_t i = 0; i < count; ++i )
	{
		const int32_t cellIx = entryCellIx[ i ];
		bucket[ writeCursor[ cellIx ]++ ] = entries[ i ];
	}
}


template<typename T>
void SpatialGrid<T>::Clear()
{
	bucket.clear();
	cellStart.clear();
	cellsX = 0;
	cellsY = 0;
	cellsZ = 0;
}


template<typename T>
bool SpatialGrid<T>::IsEmpty() const
{
	return bucket.empty();
}


template<typename T>
uint32_t SpatialGrid<T>::Size() const
{
	return static_cast<uint32_t>( bucket.size() );
}


template<typename T>
void SpatialGrid<T>::CellCoords( const vec3f& pos, int32_t& outCx, int32_t& outCy, int32_t& outCz ) const
{
	outCx = Clamp( static_cast<int32_t>( ( pos.x - gridOrigin.x ) / cellSize ), 0, cellsX - 1 );
	outCy = Clamp( static_cast<int32_t>( ( pos.y - gridOrigin.y ) / cellSize ), 0, cellsY - 1 );
	outCz = Clamp( static_cast<int32_t>( ( pos.z - gridOrigin.z ) / cellSize ), 0, cellsZ - 1 );
}


template<typename T>
int32_t SpatialGrid<T>::CellIndex( const vec3f& pos ) const
{
	int32_t cx, cy, cz;
	CellCoords( pos, cx, cy, cz );
	return ( cz * cellsY * cellsX ) + ( cy * cellsX ) + cx;
}


template<typename T>
template< typename Fn >
void SpatialGrid<T>::ForEachInCell( const int32_t cx, const int32_t cy, const int32_t cz, const Fn& fn ) const
{
	if ( ( cx < 0 ) || ( cx >= cellsX ) || ( cy < 0 ) || ( cy >= cellsY ) || ( cz < 0 ) || ( cz >= cellsZ ) ) {
		return;
	}

	const int32_t cellIx = ( cz * cellsY * cellsX ) + ( cy * cellsX ) + cx;
	for ( int32_t i = cellStart[ cellIx ]; i < cellStart[ cellIx + 1 ]; ++i ) {
		fn( bucket[ i ].item, bucket[ i ].point );
	}
}


template<typename T>
template< typename Predicate >
bool SpatialGrid<T>::FindNearest( const vec3f& point, const Predicate& isValid, T& outItem, float& outDistSq ) const
{
	int32_t cx, cy, cz;
	CellCoords( point, cx, cy, cz );

	// Points straight into `bucket` rather than copying candidates as they're found,
	// so T only ever needs to be copy-assignable (already implied by storing it in a
	// vector), not default-constructible.
	const T* bestItem = nullptr;
	float bestDistSq = FLT_MAX;

	auto visit = [ & ]( const T& item, const vec3f& itemPos )
	{
		if ( !isValid( item ) ) {
			return;
		}

		const vec3f diff = itemPos - point;
		const float distSq = ( diff.x * diff.x ) + ( diff.y * diff.y ) + ( diff.z * diff.z );
		if ( distSq < bestDistSq )
		{
			bestDistSq = distSq;
			bestItem = &item;
		}
	};

	// Expanding-shell search: check the query's own cell first, then grow outward one
	// cell-border shell at a time. Same pruning idea as KdTree<T>::NearestRecursive --
	// stop once no unchecked shell could possibly hold anything closer than what's
	// already been found.
	const int32_t maxRadius = Max( Max( cellsX, cellsY ), cellsZ );
	for ( int32_t r = 0; r <= maxRadius; ++r )
	{
		if ( ( bestItem != nullptr ) && ( r > 0 ) )
		{
			const float minPossibleDist = static_cast<float>( r - 1 ) * cellSize;
			if ( ( minPossibleDist * minPossibleDist ) > bestDistSq ) {
				break;
			}
		}

		if ( r == 0 )
		{
			ForEachInCell( cx, cy, cz, visit );
			continue;
		}

		// Surface of the (2r+1)^3 box centered on (cx,cy,cz), split into:
		// - the top/bottom caps (z at the extremes) -- every cell there is already at
		//   Chebyshev distance r from the z coordinate alone, so the full (2r+1)x(2r+1)
		//   square is part of the shell.
		for ( int32_t x = cx - r; x <= cx + r; ++x )
		{
			for ( int32_t y = cy - r; y <= cy + r; ++y )
			{
				ForEachInCell( x, y, cz - r, visit );
				ForEachInCell( x, y, cz + r, visit );
			}
		}

		// - the middle layers, where only the outer ring of each layer is new -- anything
		//   off that ring is strictly inside the box already covered at a smaller radius.
		for ( int32_t z = cz - r + 1; z <= cz + r - 1; ++z )
		{
			for ( int32_t x = cx - r; x <= cx + r; ++x )
			{
				ForEachInCell( x, cy - r, z, visit );
				ForEachInCell( x, cy + r, z, visit );
			}
			for ( int32_t y = cy - r + 1; y <= cy + r - 1; ++y )
			{
				ForEachInCell( cx - r, y, z, visit );
				ForEachInCell( cx + r, y, z, visit );
			}
		}
	}

	if ( bestItem == nullptr ) {
		return false;
	}

	outItem = *bestItem;
	outDistSq = bestDistSq;
	return true;
}
