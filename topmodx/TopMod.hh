/*
*
* ***** BEGIN GPL LICENSE BLOCK *****
*
* This program is free software; you can redistribute it and/or
* modify it under the terms of the GNU General Public License
* as published by the Free Software Foundation; either version 2
* of the License, or (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, write to the Free Software  Foundation,
* Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*
* The Original Code is Copyright (C) 2005 by xxxxxxxxxxxxxx
* All rights reserved.
*
* The Original Code is: all of this file.
*
* Contributor(s): none yet.
*
* ***** END GPL LICENSE BLOCK *****
*/

#ifndef _TOPMOD_H
#define _TOPMOD_H

#include <QApplication>
#include <QEvent>
#include <QStringList>

class QCommandLineParser;
// 
#include "MainWindow.hh"

class TopMod : public QApplication {
	Q_OBJECT

private:
		MainWindow *mainWindow = nullptr;
		// Files that macOS asked to open before the window was there
		QStringList pendingFiles;
		void openFile(const QString &fileName);
		// void loadFile(const QString &fileName);

public:
	TopMod( int & argc, char ** argv );
	~TopMod();
	MainWindow *getMainWindow();
	// The options in a command line that neither TopMod27 nor, as far as we know, Qt
	// and macOS have
	static QStringList unknownOptions( const QCommandLineParser &known, const QStringList &arguments );

	// What draws the model. Metal through QRhi is the usual one on macOS, and OpenGL elsewhere.
	enum Drawing { OpenGL, OldOpenGL, Rhi };
#ifdef Q_OS_MACOS
	static constexpr Drawing usualDrawing = Rhi;
#else
	static constexpr Drawing usualDrawing = OpenGL;
#endif
	// The one that a command line asks for. main() needs it before there is an application
	// object. If its options contradict each other, OpenGL wins over QRhi, and the old
	// code over the new one, because they are there for a picture that is wrong. Then
	// contradiction gets all of these options, first the one that is used.
	static Drawing drawingFor( const QStringList &arguments, QStringList *contradiction = nullptr, Drawing usual = usualDrawing );
	
	// #ifdef __APPLE__
	// bool macEventFilter( EventHandlerCallRef caller, EventRef event );
	// #endif
	
protected:
	bool event(QEvent *event) override;
	
};

#endif
