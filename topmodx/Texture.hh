/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _TEXTURE_HH_
#define _TEXTURE_HH_

#include <QImage>
#include <QString>
#include <QStringList>

#include <vector>

#include <Graphics/OpenGL.hh>

/*!
	\file Texture.hh
	\brief The picture that the textured renderers lay over the model

	OpenGL gets it once, the first time that it is drawn, and forgets it when
	another picture takes its place or the view goes away.
*/

class Texture {
public :
	//! The picture in a file of any format that Qt reads. If that fails, an empty
	//! one, and why.
	static QImage read(const QString& fileName, QString *why);
	//! What a file dialog shows, such as "*.bmp *.jpg"
	static QString filePatterns();

	bool isValid() const { return !image.isNull(); }
	//! The picture, with four bytes for each pixel, and not larger than this many
	//! pixels in each direction
	QImage picture(int most) const;
	//! The same in half the size, a quarter and so on, down to a single pixel: each pixel is
	//! the mean of those that it stands for, also where the size isn't a power of two. The
	//! graphics APIs make those in different ways.
	static std::vector<QImage> smallerSizes(const QImage& picture);
	//! Another number for each picture
	int number() const { return pictures; }

	// These are called with the OpenGL context of the view current. Without bind(), as with
	// --qrhi and ShaderDrawing, they don't call OpenGL and need none.

	void setImage(const QImage& picture);
	void bind();
	//! Frees what OpenGL has of it. The next bind() makes it again.
	void release();

	GLuint id() const { return name; } //!< 0 while OpenGL doesn't have it

private :
	QImage image;
	int pictures = 0;
	GLuint name = 0;
};

#endif /* _TEXTURE_HH_ */
