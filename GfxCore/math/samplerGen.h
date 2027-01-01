#pragma once

#include "../core/common.h"
#include "../core/util.h"
#include "vector.h"
#include <random>


// Returns uniform random samples (defaults within [0, 1])
class UniformSamplerGen
{
private:

	// Generalized to support multiple dimensions
	// Axis: X:0, Y:1, Z:2
	float ScaleFloat( const float t, const int axis = 0 ) const
	{
		return m_min[ axis ] + t * m_range[ axis ];
	}

	vec3f m_min   = vec3f( 0.0f );
	vec3f m_max   = vec3f( 1.0f );
	vec3f m_range = vec3f( 1.0f );

	std::mt19937 m_rng { std::random_device{}( ) };
	std::uniform_real_distribution<float> m_dist { 0.0f, 1.0f };

public:

    // Same range per axis
    void AddRange( const float min, const float max )
    {
        AddRange( vec3f( min, min, min ), vec3f( max, max, max ) );
    }

	// Same range per axis
	void AddRange( const vec2f& min, const vec2f& max )
	{
		AddRange( vec3f( min, 0.0f ), vec3f( max, 0.0f) );
	}

    // Unique range per axis
    void AddRange( const vec3f& min, const vec3f& max )
    {
        m_min = min;
        m_max = max;
        m_range = ( max - min );
    }

    [[nodiscard]]
    float Sample()
    {
        return ScaleFloat( m_dist( m_rng ), 0 );
    }

    [[nodiscard]]
    vec2f Sample2D()
    {
        return vec2f( ScaleFloat( m_dist( m_rng ), 0 ), ScaleFloat( m_dist( m_rng ), 1 ) );
    }

    [[nodiscard]]
    vec3f Sample3D()
    {
        return vec3f( ScaleFloat( m_dist( m_rng ), 0 ), ScaleFloat( m_dist( m_rng ), 1 ), ScaleFloat( m_dist( m_rng ), 2 ) );
    }
};


// Samples uniformly distributed points on a circle (Sample2D) or sphere surface (Sample3D).
class SphericalSamplerGen
{
private:

	std::mt19937 m_rng { std::random_device{}( ) };
	std::uniform_real_distribution<float> m_dist { 0.0f, 1.0f };
	float m_radius;
	bool m_sampleInterior = false;
	float m_thetaMin = 0.0f;
	float m_thetaMax = 2.0f * PI;
	float m_phiMin = 0.0f;
	float m_phiMax = PI;

public:

    SphericalSamplerGen( const float radius = 1.0f, const bool sampleInterior = false ) : m_radius( radius ), m_sampleInterior( sampleInterior ) {}

    void SetRadius( const float radius )
    {
        m_radius = radius;
    }

    void SetThetaRange( const float min, const float max )
    {
        m_thetaMin = min;
        m_thetaMax = max;
    }

    void SetPhiRange( const float min, const float max )
    {
        m_phiMin = min;
        m_phiMax = max;
    }

    [[nodiscard]]
    vec2f Sample2D()
    {
        const float radialScale = m_sampleInterior ? m_dist( m_rng ) : 1.0f;
        const float r = m_radius * radialScale;
        const float theta = m_thetaMin + m_dist( m_rng ) * ( m_thetaMax - m_thetaMin );
        return vec2f( r * std::cos( theta ), r * std::sin( theta ) );
    }

    [[nodiscard]]
    vec3f Sample3D()
    {
        const float radialScale = m_sampleInterior ? m_dist( m_rng ) : 1.0f;
        const float r = m_radius * radialScale;
        const float theta = m_thetaMin + m_dist( m_rng ) * ( m_thetaMax - m_thetaMin );
        const float phi = m_phiMin + m_dist( m_rng ) * ( m_phiMax - m_phiMin );
        return vec3f( r * std::sin( phi ) * std::cos( theta ), r * std::sin( phi ) * std::sin( theta ), r * std::cos( phi ) );
    }
};


// Shirley concentric disk mapping
// https://victorpoughon.fr/non-random-uniform-disk-sampling/
// https://www.adriancourreges.com/blog/2018/12/02/ue4-optimized-post-effects/
// Warping: https://www.slideshare.net/slideshow/graphics-gems-from-cryengine-3-siggraph-2013/25052583#33
class ShirleyConcentricSamplerGen
{
private:

	static float NgonBoundaryRadius( const float theta, const int N )
	{
		const float piOverN = PI / static_cast< float >( N );
		const float twoPiOverN = 2.0f * piOverN;
		const float t = theta - twoPiOverN * std::floor( theta / twoPiOverN ) - piOverN;
		return std::cos( piOverN ) / std::cos( t );
	}

	int32_t	m_sides;
	float	m_angle;
	int32_t	m_gridSize = 1;
	int32_t	m_index = 0;

public:

    ShirleyConcentricSamplerGen( const int sides = 0, const float angle = 0.0f )
        : m_sides( sides )
        , m_angle( angle )
    {}

    void SetBlades( const int sides ) { m_sides = sides; }
    void SetApertureAngle( const float angle ) { m_angle = angle; }
    void SetGridSize( const int gridSize ) { m_gridSize = Max( gridSize, 1 ); }

    [[nodiscard]]
    vec2f Sample2D()
    {
        const int gridN = m_gridSize;

        const int i = m_index % gridN;
        const int j = m_index / gridN;
        m_index = ( m_index + 1 ) % ( gridN * gridN );

        const float step = ( gridN > 1 ) ? 1.0f / static_cast<float>( gridN - 1 ) : 0.0f;
        const float a = 2.0f * ( i * step ) - 1.0f;
        const float b = 2.0f * ( j * step ) - 1.0f;

        float r = 0.0f;
        float phi = 0.0f;

        if ( ( a != 0.0f ) || ( b != 0.0f ) )
        {
            if ( std::abs( a ) > std::abs( b ) )
            {
                r = a;
                phi = ( PI / 4.0f ) * ( b / a );
            }
            else
            {
                r = b;
                phi = ( PI / 2.0f ) - ( PI / 4.0f ) * ( a / b );
            }
        }

        float x = r * std::cos( phi );
        float y = r * std::sin( phi );

        if ( m_sides >= 3 )
        {
            const float theta = std::atan2( y, x ) + m_angle;
            r = std::sqrt( x * x + y * y ) * NgonBoundaryRadius( theta, m_sides );
            x = r * std::cos( theta );
            y = r * std::sin( theta );
        }

        return vec2f( x, y );
    }
};


// Deterministic Halton Sequence
class HaltonSamplerGen
{
private:

	// https ://en.wikipedia.org/wiki/Halton_sequence
	float Halton( const int index, const int base ) const
	{
		float result = 0.0f;
		float f = 1.0f;
		int32_t i = index;
		while( i > 0 )
		{
			f /= static_cast< float >( base );
			result += f * static_cast< float >( i % base );
			i /= base;
		}
		return result;
	}

	int32_t m_index = 1;

public:

    [[nodiscard]]
    float Sample()
    {
		// Use prime number as base
        return Halton( m_index++, 2 );
    }

    [[nodiscard]]
    vec2f Sample2D()
    {
		// Use first two prime numbers as base
        const vec2f result( Halton( m_index, 2 ), Halton( m_index, 3 ) );
        ++m_index;
        return result;
    }

    [[nodiscard]]
    vec3f Sample3D()
    {
		// Use first three prime numbers as base
        const vec3f result( Halton( m_index, 2 ), Halton( m_index, 3 ), Halton( m_index, 5 ) );
        ++m_index;
        return result;
    }
};
