/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#include "Texture.hh"

#include <QImageReader>
#include <QOpenGLContext>
#include <QOpenGLFunctions>

QImage Texture::read(const QString& fileName, QString *why) {
	QImageReader reader(fileName);
	const QImage picture = reader.read();
	if ( picture.isNull() && why ) *why = reader.errorString();
	return picture;
}

QString Texture::filePatterns() {
	QStringList patterns;
	for ( const QByteArray& format : QImageReader::supportedImageFormats() )
		patterns << "*." + QString::fromLatin1(format);
	return patterns.join(' ');
}

void Texture::setImage(const QImage& picture) {
	release();
	// Four bytes for each pixel: red, green, blue and alpha, as OpenGL takes them
	image = picture.convertToFormat(QImage::Format_RGBA8888);
	pictures++;
}

QImage Texture::picture(int most) const {
	if ( most <= 0 || qMax(image.width(), image.height()) <= most ) return image;
	return image.scaled(most, most, Qt::KeepAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGBA8888);
}

void Texture::bind() {
	if ( name ) { glBindTexture(GL_TEXTURE_2D, name); return; }
	if ( !isValid() ) return;
	GLint most = 0;
	glGetIntegerv(GL_MAX_TEXTURE_SIZE, &most);
	const QImage fits = picture(most);
	glGenTextures(1, &name);
	glBindTexture(GL_TEXTURE_2D, name);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, fits.width(), fits.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, fits.constBits());
	QOpenGLContext::currentContext()->functions()->glGenerateMipmap(GL_TEXTURE_2D);
}

void Texture::release() {
	if ( name ) glDeleteTextures(1, &name);
	name = 0;
}
