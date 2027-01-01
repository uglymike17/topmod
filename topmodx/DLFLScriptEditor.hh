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
* Contributor(s): Stuart Tett.
*
* ***** END GPL LICENSE BLOCK *****
*/

#ifndef _DLFLSCRIPT_EDITOR_HH_
#define _DLFLSCRIPT_EDITOR_HH_

#ifdef WITH_PYTHON

#include <QWidget>
#include <QMenuBar>
#include <QToolBar>
#include <QPushButton>
#include <QSpinBox>
#include <iostream>
#include <functional>

//class QLineEdit;
class QTextEdit;
class QProcess;

#include <DLFLObject.hh>
#include "editor.hh"

#include "PythonHighlighter.hh"

using namespace DLFL;

class DLFLScriptEditor : public QWidget {
Q_OBJECT

public:
  DLFLScriptEditor( DLFLObjectPtr obj = NULL, QWidget *parent = 0, Qt::WindowFlags f = Qt::Tool );
  ~DLFLScriptEditor( );

  QColor& outputBgColor( ) { return mOutputBgColor; };
  QColor& inputBgColor( ) { return mInputBgColor; };
	void retranslateUi();

	// Reads a file into the window's model, for load() in a script: as
	// PyDLFL::Loader, but in Qt's text
	using Loader = std::function<QString(const QString &fileName, bool read)>;
	void setLoader( Loader loader ) { mLoader = loader; }

	// Called just before a script first changes the model, once in each run: for
	// undo, and to clear the selection. It gives why the script can't change
	// it, or an empty text.
	using ChangeHook = std::function<QString()>;
	void setChangeHook( ChangeHook hook ) { mChangeHook = hook; }

	// Runs a Python file, as Execute File does
	void runFile( const QString &fileName );

	// What stopped the last run, without the traceback, or an empty text. For
	// ValueError and dlfl.error, which scripts raise on purpose, only their text.
	QString lastError( ) const { return mLastError; }

signals :
  // After each run, to show the model again
  void cmdExecuted( );
  void addToHistory( const QString& item );
private slots :
  void executeCommand( );
	void echoCommand( QString cmd );
	void toggleTabWidthWidget( );
public slots :
  void loadObject( DLFLObject* obj, QString fileName );
	void loadDLFLModule( QString newPath );
	void execFile( );
	void openFile( );
	void saveFile( );
	void saveOutput( );
	void clearHistory( );
	void clearInput( );
	void toggleEchoing( );
	// Run this function to convert spaces to TABs
	void setTabWidth( int width );
	void spacesToTABs( );
private :
	// The place where the user types the commands (multiline)
  Editor *mCommandEdit;
	// The place where executed commands are executed
  QTextEdit *mHistoryBox;
	// The menubar with some options
	QMenuBar *mMenuBar;
	QMenu *mScriptMenu;
	QAction *mExecFile, *mOpenFile, *mSaveFile, *mSaveOutput;
	QAction *mClearHistory;
	QAction *mClearInput;
	QAction *mToggleEchoing;

	// For Spaces to TABs conversion
	QMenu *mFormatMenu;
	QAction *mSetTabWidth;
	QAction *mConvertSpaces;

  PythonHighlighter *pyhigh;

  QColor mOutputBgColor;
  QColor mInputBgColor;

  void PyInit();
  // Runs a script and gives what it printed, and the error if any. The name
  // is that of the file if file is true.
  QString run( const QByteArray &source, const QString &name, bool file = false );
  void showRun( const QString &script, const QString &output );
  Loader mLoader;
  ChangeHook mChangeHook;
  QString mLastError;
  // Whether "import dlfl" worked
  bool mHaveModule;
  // The model of this window
  DLFLObjectPtr mObject;

	bool mEchoing;

	QString pathPython;

	// The number of spaces equal to a TAB
	// will get converted at the beginning of a line
	int mTabWidth;
	QSpinBox *mSetTabWidthWidget;

public :
	QString addToPath;
};

#endif

#endif // _DLFLSCRIPT_EDITOR_HH_
