/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#include "Texture.hh"

#include <QImageReader>
#include <QOpenGLContext>
#include <QOpenGLFunctions>

#include <algorithm>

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

// Which pixels of a row, or rows, become one of the smaller size, and how much of each
struct Share { int from, count; float parts[3]; };
static std::vector<Share> sharesOf(int before, int after) {
	std::vector<Share> shares;
	const double each = double(before)/after; // 1, 2, or a bit more than 2
	for ( int i = 0; i < after; i++ ) {
		const double low = i*each, high = low + each;
		Share s = { int(low), 0, { 0, 0, 0 } };
		for ( int k = s.from; k < before && k < high - 1e-9 && s.count < 3; k++ )
			s.parts[s.count++] = float((std::min(high, k + 1.0) - std::max(low, double(k)))/each);
		shares.push_back(s);
	}
	return shares;
}

std::vector<QImage> Texture::smallerSizes(const QImage& picture) {
	std::vector<QImage> all;
	QImage last = picture.convertToFormat(QImage::Format_RGBA8888);
	while ( last.width() > 1 || last.height() > 1 ) {
		QImage next(std::max(1, last.width()/2), std::max(1, last.height()/2), QImage::Format_RGBA8888);
		const std::vector<Share> across = sharesOf(last.width(), next.width()), down = sharesOf(last.height(), next.height());
		std::vector<float> row(size_t(next.width())*4);
		for ( int y = 0; y < next.height(); y++ ) {
			std::fill(row.begin(), row.end(), 0.f);
			for ( int j = 0; j < down[size_t(y)].count; j++ ) {
				const uchar *from = last.constScanLine(down[size_t(y)].from + j);
				for ( size_t x = 0; x < across.size(); x++ )
					for ( int i = 0; i < across[x].count; i++ )
						for ( size_t k = 0; k < 4; k++ )
							row[4*x + k] += down[size_t(y)].parts[j]*across[x].parts[i]*from[4*size_t(across[x].from + i) + k];
			}
			uchar *to = next.scanLine(y);
			for ( size_t n = 0; n < row.size(); n++ ) to[n] = uchar(row[n] + 0.5f);
		}
		all.push_back(next);
		last = next;
	}
	return all;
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
