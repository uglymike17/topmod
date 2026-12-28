/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _PICTURE_PLACES_HH_
#define _PICTURE_PLACES_HH_

#include <algorithm>
#include <cmath>
#include <vector>

#include <DLFLPicture.hh>

/*!
	\file PicturePlaces.hh
	\brief Where a face is in the picture that the textured renderers show, for both drawings
*/

//! Directions in which a face stays within one copy of the picture. There, the pixels
//! at its border must not mix with those of the other edge.
enum PictureWithin { WithinAcross = 1, WithinDown = 2 };

//! From the texture coordinates of the corners of a face, which count from the bottom
//! left, to what OpenGL takes, which counts from the first row of the picture. Returns
//! in which directions the face is PictureWithin.
inline int picturePlaces(std::vector<Vector2d>& places) {
	const double little = 1e-5; // what a file with 6 digits can be off
	int within = 0;
	for ( int k = 0; k < 2; k++ ) {
		if ( places.empty() ) break;
		if ( k == 1 ) for ( Vector2d& p : places ) p[1] = 1 - p[1];
		double low = places[0][k], high = low;
		for ( const Vector2d& p : places ) { low = std::min(low, p[k]); high = std::max(high, p[k]); }
		if ( !std::isfinite(low) || !std::isfinite(high) ) continue;
		const double copy = low >= -little && high <= 1 + little ? 0 : std::floor(low + little);
		const bool one = high - copy <= 1 + little;
		if ( one ) within |= k == 0 ? WithinAcross : WithinDown;
		for ( Vector2d& p : places ) {
			const double v = p[k];
			p[k] = v - copy;
			if ( one ) { p[k] = std::min(1.0, std::max(0.0, p[k])); continue; }
			// The picture is repeated on this face. Where its border is one of the picture,
			// rounding must not take the pixels of the next copy.
			if ( std::fabs(v - std::floor(v + 0.5)) < little ) p[k] += v == low ? 1e-4 : v == high ? -1e-4 : 0;
		}
	}
	return within;
}

#endif /* _PICTURE_PLACES_HH_ */
