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
*
* Short description of this file
*
* name of .hh file containing function prototypes
*
*/

#include "TopMod.hh"

#include <QCommandLineParser>
#include <QFileInfo>
#include <QFileOpenEvent>
#include <QMessageBox>
#include <QTimer>

#include <cstdio>
#include <string>
#include <utility>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace {

// Windows gives a program with windows no console of its own: this writes to the one
// that it was started from, if there is one
void sayInTerminal( const QString &text ) {
#ifdef Q_OS_WIN
	const DWORD kind = GetFileType( GetStdHandle( STD_ERROR_HANDLE ) );
	if ( kind != FILE_TYPE_DISK && kind != FILE_TYPE_PIPE ) {
		const bool attached = AttachConsole( ATTACH_PARENT_PROCESS );
		const HANDLE console = CreateFileW( L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL );
		if ( console != INVALID_HANDLE_VALUE ) {
			const std::wstring line = ( "\n" + text + "\n" ).toStdWString();
			DWORD written = 0;
			WriteConsoleW( console, line.c_str(), DWORD( line.size() ), &written, NULL );
			CloseHandle( console );
		}
		if ( attached )
			FreeConsole();
		return;
	}
#endif
	fprintf( stderr, "%s\n", qPrintable( text ) );
	fflush( stderr );
}

}

QStringList TopMod::unknownOptions( const QCommandLineParser &known, const QStringList &arguments ){
	// Those of Qt that it leaves in the command line, on one system or another
	static const QStringList ofQt = { "platform", "platformpluginpath", "platformtheme", "plugin", "style", "stylesheet", "widgetcount",
		"qwindowgeometry", "qwindowtitle", "qwindowicon", "geometry", "title", "icon", "display", "session", "reverse", "sync", "nograb",
		"dograb", "qmljsdebugger", "fontengine", "dialogs" };
	// What the Finder, Xcode and AppKit give to any program, such as -psn_0_12345,
	// -NSDocumentRevisionsDebugMode YES and -AppleLanguages (fr)
	static const QStringList ofMacOS = { "psn_", "NS", "Apple", "com.apple." };
	QStringList unknown;
	for ( int i = 1; i < arguments.size(); i++ ) {
		const QString &argument = arguments[i];
		if ( argument == "--" )
			break; // what follows isn't an option
		if ( argument == "--script" ) {
			i++; // the file
			continue;
		}
		if ( !argument.startsWith( '-' ) || argument == "-" )
			continue;
		const bool two = argument.startsWith( "--" );
		const QString name = argument.mid( two ? 2 : 1 ).section( '=', 0, 0 );
		if ( ofQt.contains( name ) || ( two ? !known.unknownOptionNames().contains( name ) : name == "h" ) )
			continue;
		bool passed = false;
		for ( const QString &begin : ofMacOS )
			passed = passed || ( !two && name.startsWith( begin ) );
		if ( !passed )
			unknown << ( two ? "--" : "-" ) + name;
	}
	return unknown;
}

TopMod::Drawing TopMod::drawingFor( const QStringList &arguments, QStringList *contradiction, Drawing usual ){
	// The first one wins
	static const std::pair<const char*, Drawing> options[] = { { "--old-drawing", OldOpenGL }, { "--opengl", OpenGL }, { "--qrhi", Rhi } };
	QStringList given;
	for ( int i = 1; i < arguments.size() && arguments[i] != "--"; i++ ) {
		if ( arguments[i] == "--script" )
			i++; // the file
		else
			given << arguments[i];
	}
	QStringList asked;
	Drawing drawing = usual;
	for ( const auto &[option, what] : options ) {
		if ( !given.contains( option ) )
			continue;
		if ( asked.isEmpty() )
			drawing = what;
		asked << option;
	}
	if ( contradiction )
		*contradiction = asked.size() > 1 ? asked : QStringList();
	return drawing;
}

TopMod::~TopMod(){
	delete mainWindow;
}

TopMod::TopMod(int & argc, char ** argv )
	: QApplication(argc,argv){
		
	setApplicationName("TopMod27");

	// TopMod27 [--opengl | --old-drawing | --qrhi] [--script file.py] [model]: opens the
	// model, as a double click on it does, and then runs the script. Arguments it
	// doesn't know are left alone. main() has already looked for the drawing.
	QCommandLineParser parser;
	const QCommandLineOption help( { "h", "help" }, tr( "Shows this help." ) );
	parser.addOption( help );
	const QCommandLineOption script( "script", tr( "Runs a Python script, after opening the model." ), "file.py" );
	parser.addOption( script );
	const bool usuallyRhi = usualDrawing == Rhi;
	parser.addOption( QCommandLineOption( "opengl", usuallyRhi
		? tr( "Draws the model with OpenGL instead of Metal. Use it if the picture is wrong, and please report that." )
		: tr( "Changes nothing here, where OpenGL is the usual one. On macOS, it draws the model with OpenGL instead of Metal." ) ) );
	parser.addOption( QCommandLineOption( "old-drawing", usuallyRhi
		? tr( "Draws the model with the old code, for OpenGL 2.1. Use it if the picture is wrong with --opengl too, and please report that." )
		: tr( "Draws the model with the old code, for OpenGL 2.1. Use it if the picture is wrong, and please report that." ) ) );
	parser.addOption( QCommandLineOption( "new-drawing", tr( "Changes nothing: the new code draws the model unless you ask for the old one." ) ) );
	parser.addOption( QCommandLineOption( "qrhi", usuallyRhi
		? tr( "Changes nothing: Metal draws the model unless you ask for OpenGL." )
		: tr( "A trial: draws the model with Direct3D 11 on Windows and with OpenGL on Linux, through QRhi of Qt." ) ) );
	parser.addPositionalArgument( "model", tr( "The model to open." ), "[model]" );
	parser.parse( arguments() );
	for ( const QString &option : unknownOptions( parser, arguments() ) )
		sayInTerminal( tr( "TopMod27 doesn't know the option %1 and starts without it. --help shows all options." ).arg( option ) );
	QStringList contradiction;
	const Drawing drawing = drawingFor( arguments(), &contradiction );
	if ( !contradiction.isEmpty() )
		sayInTerminal( tr( "These options contradict each other: %1. TopMod27 uses %2." ).arg( contradiction.join( ", " ), contradiction.first() ) );
	if ( parser.isSet( help ) )
		parser.showHelp(); // and ends the program

	// Before there is a window: all of them get the same kind of OpenGL, or none
	QString whyNot;
	bool noRhi = false;
	if ( drawing != Rhi )
		GLWidget::settleFormat();
	else if ( !GLWidget::useRhi( &whyNot ) ) {
		// Where it is the usual drawing, the user didn't ask for it: that needs no message box
		noRhi = !usuallyRhi;
		if ( noRhi )
			qWarning( "--qrhi isn't possible: %s. The model is drawn with OpenGL, as without it.", qPrintable( whyNot ) );
		else
			sayInTerminal( tr( "TopMod27 draws with OpenGL instead of Metal: %1." ).arg( whyNot ) );
	}

	mainWindow = new MainWindow();

	processEvents( );

	// What macOS asked to open while the window was being made
	if ( !pendingFiles.isEmpty() )
		QTimer::singleShot( 0, mainWindow, [this]() {
			const QStringList files = pendingFiles;
			pendingFiles.clear();
			for ( const QString &file : files )
				openFile( file );
		} );

	mainWindow->placeAtStart();
	mainWindow->show();
	// On Linux the window gets its title bar and borders once it is up
	QTimer::singleShot( 200, mainWindow, [this]() { mainWindow->placeAtStart(); } );
	QTimer::singleShot( 0, mainWindow, [this]() { mainWindow->tellAboutShortcuts(); } );

	if ( noRhi ) {
		// It doesn't wait for an answer, so that a script runs all the same
		QMessageBox *box = new QMessageBox( QMessageBox::Warning, tr( "TopMod27" ),
			tr( "--qrhi isn't possible: %1.\n\nThe model is drawn with OpenGL, as without it." ).arg( whyNot ), QMessageBox::Ok, mainWindow );
		box->setAttribute( Qt::WA_DeleteOnClose );
		box->setModal( false );
		box->show();
	}

	const QStringList models = parser.positionalArguments();
	const QString scriptFile = parser.value( script );
	if ( models.isEmpty() && scriptFile.isEmpty() )
		return;
	// Once the window is up
	QTimer::singleShot( 0, mainWindow, [this, models, scriptFile]() {
		if ( !models.isEmpty() )
			mainWindow->loadFile( QFileInfo( models.first() ).absoluteFilePath() );
		if ( !scriptFile.isEmpty() )
			mainWindow->runScript( QFileInfo( scriptFile ).absoluteFilePath() );
	} );
}

MainWindow *TopMod::getMainWindow(){
	return mainWindow;
}

void TopMod::openFile(const QString &fileName){
	mainWindow->loadFile(fileName);
	mainWindow->raise();
	mainWindow->activateWindow();
}

// On macOS, a file opened from the Finder (or with "open"), when TopMod27
// starts and while it runs
bool TopMod::event(QEvent *event){

	switch (event->type()) {
	case QEvent::FileOpen: {
		QFileOpenEvent *open = static_cast<QFileOpenEvent *>(event);
		const QString file = open->file().isEmpty() ? open->url().toLocalFile() : open->file();
		if ( file.isEmpty() )
			return false;
		if ( mainWindow )
			openFile(file);
		else
			pendingFiles.append(file);
		return true;
	}
	default:
		return QApplication::event(event);
	};
}

// #ifdef __APPLE__
// bool TopMod::macEventFilter( EventHandlerCallRef caller, EventRef event ){
// 	// std::cout << event << "\n";
// 	return false;
// }
// #endif
