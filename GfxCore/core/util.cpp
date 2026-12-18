#include "util.h"

mat4x4f RandomSolveableMatrix()
{
	while ( true )
	{
		mat4x4f M;

		for ( uint32_t r = 0; r < 4; ++r ) {
			for ( uint32_t c = 0; c < 4; ++c ) {
				M[ r ][ c ] = Random();
			}
		}

		float sum = 0.0f;
		for ( uint32_t c = 0; c < 4; ++c ) {
			sum += fabs( M[ 0 ][ c ] );
		}

		for ( uint32_t c = 0; c < 4; ++c ) {
			M[ c ][ c ] += sum;
		}

		bool invertible;
		mat4x4f IA = Invert( M, invertible );

		mat4x4f I = M * IA;
		Flush( I, 0.000001f );

		if ( invertible && IsIdentity( I, 0.000001f ) ) {
			return M;
		}
	}
	return mat4x4f::Identity();
}
