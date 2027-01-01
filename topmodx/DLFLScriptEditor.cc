#ifdef WITH_PYTHON

// Python comes first
#include "PythonInclude.hh"

#include "DLFLScriptEditor.hh"
#include "ColorMode.hh"
#include "DLFLModule.hh"

#include <QtGui>
#include <QtWidgets>
#include <QRegularExpression>

#ifdef Q_WS_MAC
#include <CoreFoundation/CFBundle.h>
#endif // Q_WS_MAC

DLFLScriptEditor::DLFLScriptEditor( DLFLObjectPtr obj, QWidget *parent, Qt::WindowFlags f ) 
	: QWidget(parent), mHaveModule(false), mObject(obj), mEchoing(true),pathPython(""),mTabWidth(3),addToPath(".") {

	setMinimumSize( 250, 120 );

	// Text Edit
  mHistoryBox = new QTextEdit;
	mHistoryBox->setTabChangesFocus(false);
  mCommandEdit = new Editor;
	mCommandEdit->setTabChangesFocus(false);
	mCommandEdit->setTabStopDistance( fontMetrics().horizontalAdvance( " " ) * mTabWidth ); // req. width in pixels
	
  QObject::connect(mCommandEdit, SIGNAL(ctrlReturnPressed()), this, SLOT(executeCommand()));
  QObject::connect( this, SIGNAL(addToHistory(const QString&)), mCommandEdit, SLOT(appendHistory(const QString&)) );

  QPalette whiteOnBlack, whiteOnGrey;
  mInputBgColor = QColor(0,0,5,255);
  whiteOnBlack.setColor(QPalette::Active, QPalette::Text, Qt::white );
  whiteOnBlack.setColor(QPalette::Active, QPalette::Base, mInputBgColor );
  whiteOnBlack.setColor(QPalette::Inactive, QPalette::Text, Qt::white );
  whiteOnBlack.setColor(QPalette::Inactive, QPalette::Base, mInputBgColor );
	whiteOnBlack.setColor(QPalette::Disabled, QPalette::Text, Qt::white );
  whiteOnBlack.setColor(QPalette::Disabled, QPalette::Base, mInputBgColor );

  mOutputBgColor = QColor(20,20,25,255);
  whiteOnGrey.setColor(QPalette::Active, QPalette::Text, Qt::white );
  whiteOnGrey.setColor(QPalette::Active, QPalette::Base, mOutputBgColor );
  whiteOnGrey.setColor(QPalette::Inactive, QPalette::Text, Qt::white );
  whiteOnGrey.setColor(QPalette::Inactive, QPalette::Base, mOutputBgColor );
  whiteOnGrey.setColor(QPalette::Disabled, QPalette::Text, Qt::white );
  whiteOnGrey.setColor(QPalette::Disabled, QPalette::Base, mOutputBgColor );

  mHistoryBox->setPalette( whiteOnGrey );
  mCommandEdit->setPalette( whiteOnBlack );

  mHistoryBox->setReadOnly(true);

  mHistoryBox->setTabStopDistance(fontMetrics().horizontalAdvance( " " ) * mTabWidth);
  mCommandEdit->setTabStopDistance(fontMetrics().horizontalAdvance( " " ) * mTabWidth);

  pyhigh = new PythonHighlighter(mHistoryBox);

	// Menu Actions
	mMenuBar = new QMenuBar(this);
	
	mScriptMenu = mMenuBar->addMenu(tr("&Script"));

	mExecFile = new QAction(modeIcon("applications-system.png"),tr("&Execute File"), this);
	mExecFile->setStatusTip(tr("Execute an existing Python script"));
	connect(mExecFile, SIGNAL(triggered()), this, SLOT(execFile()));
	mScriptMenu->addAction(mExecFile);

	mOpenFile = new QAction(modeIcon("folder-open.png"),tr("&Open File"), this);
	mOpenFile->setStatusTip(tr("Open the input window to a Python script"));
	connect(mOpenFile, SIGNAL(triggered()), this, SLOT(openFile()));
	mScriptMenu->addAction(mOpenFile);

	mSaveFile = new QAction(modeIcon("document-save-as.png"),tr("&Save File"), this);
	mSaveFile->setStatusTip(tr("Save the input window to a Python script"));
	connect(mSaveFile, SIGNAL(triggered()), this, SLOT(saveFile()));
	mScriptMenu->addAction(mSaveFile);

	mSaveOutput = new QAction(modeIcon("document-save-as.png"),tr("Save Out&put"), this);
	mSaveOutput->setStatusTip(tr("Save the output window to a Python script"));
	connect(mSaveOutput, SIGNAL(triggered()), this, SLOT(saveOutput()));
	mScriptMenu->addAction(mSaveOutput);

	mClearHistory = new QAction(modeIcon("clear_scriptoutput.png"),tr("Clear &History"), this);
	mClearHistory->setStatusTip(tr("Clears both output window and history"));
	connect(mClearHistory, SIGNAL(triggered()), this, SLOT(clearHistory()));
	mScriptMenu->addAction(mClearHistory);

	mClearInput = new QAction(modeIcon("clear_scriptinput.png"),tr("&Clear Input"), this);
	mClearInput->setStatusTip(tr("Clears everythin in the input window"));
	connect(mClearInput, SIGNAL(triggered()), this, SLOT(clearInput()));
	mScriptMenu->addAction(mClearInput);
	
	mToggleEchoing = new QAction(modeIcon("accessories-text-editor.png"),tr("&Toggle Echoing"), this);
	mToggleEchoing->setStatusTip(tr("Turn on/off command echoing"));
	connect(mToggleEchoing, SIGNAL(triggered()), this, SLOT(toggleEchoing()));
	mScriptMenu->addAction(mToggleEchoing);

	mFormatMenu = mMenuBar->addMenu(tr("&Format"));

	mConvertSpaces = new QAction(modeIcon("applications-system.png"),tr("&Convert Spaces To Tabs"), this);
	mConvertSpaces->setStatusTip((tr("Convert each set of spaces into a TAB character")));
	connect(mConvertSpaces, SIGNAL(triggered()), this, SLOT(spacesToTABs()));
	mFormatMenu->addAction(mConvertSpaces);

	mSetTabWidth = new QAction(modeIcon("applications-system.png"),tr("&Set Tab Width"), this);
	mSetTabWidth->setStatusTip((tr("Will affect conversion of spaces to Tabs")));
	connect(mSetTabWidth, SIGNAL(triggered()), this, SLOT(toggleTabWidthWidget()));
	mSetTabWidth->setCheckable(true);
	mSetTabWidth->setChecked(false);
	mFormatMenu->addAction(mSetTabWidth);

	mSetTabWidthWidget = new QSpinBox( this );
	mSetTabWidthWidget->setMinimum(1);
	mSetTabWidthWidget->setSingleStep(1);
	mSetTabWidthWidget->setValue( mTabWidth );
	mSetTabWidthWidget->setPrefix( "Tab Width: ");
	mSetTabWidthWidget->setSuffix( " space(s)");
	mSetTabWidthWidget->hide();
	connect( mSetTabWidthWidget, SIGNAL(valueChanged(int)), this, SLOT(setTabWidth(int)) );

	// Layout
  QVBoxLayout *mainLayout = new QVBoxLayout(this);
	mainLayout->setMenuBar(mMenuBar);
  mainLayout->addWidget(mHistoryBox);
  mainLayout->addWidget(mCommandEdit);
	mainLayout->addWidget(mSetTabWidthWidget);
  setLayout(mainLayout);

#ifdef Q_WS_MAC
	// Get path of bundle
	CFURLRef appUrlRef = CFBundleCopyBundleURL(CFBundleGetMainBundle());
	CFStringRef macPath = CFURLCopyFileSystemPath(appUrlRef,
																								kCFURLPOSIXPathStyle);
	const char *pathPtr = CFStringGetCStringPtr(macPath,
																							CFStringGetSystemEncoding());
	addToPath = QString(pathPtr);
	CFRelease(appUrlRef);
	CFRelease(macPath);
#endif

  PyInit( );
	if( mHaveModule )
		PyDLFL::setObject( obj );
}

// Python stays until the program ends: it can't be started a second time with
// the dlfl module in it.
DLFLScriptEditor::~DLFLScriptEditor( ) {
	if( PyDLFL::object() == mObject )
		PyDLFL::setObject( NULL );
}

// Runs a script as the Python prompt runs a line, so that a single
// expression shows its value. What the script prints and any error, with
// its line, come back as text. exit() ends the script but never TopMod27, and
// input() finds no input instead of waiting. A file finds its own name in
// __file__ while it runs, as with "python file.py", and imports modules
// from its own folder, which comes first in sys.path. Only while it runs:
// then the folder goes, and so do the modules imported from it, so that
// nothing finds them afterwards. (A folder that was in sys.path already
// stays, and so do its modules.)
static const char *runnerSource =
"import sys, os, io, linecache, traceback, dlfl\n"
"def same(a, b):\n"
"    return isinstance(a, str) and os.path.normcase(os.path.abspath(a)) == os.path.normcase(os.path.abspath(b))\n"
"def imported_from(folder, before):\n"
"    inside = os.path.join(os.path.normcase(os.path.abspath(folder)), '')\n"
"    names = []\n"
"    for name, module in list(sys.modules.items()):\n"
"        if name in before:\n"
"            continue\n"
"        try:\n"
"            where = [getattr(module, '__file__', None)] + list(getattr(module, '__path__', None) or [])\n"
"        except Exception:\n"
"            continue\n"
"        if any(isinstance(w, str) and os.path.normcase(os.path.abspath(w)).startswith(inside) for w in where):\n"
"            names.append(name)\n"
"    return names\n"
"def run(source, name, namespace, path):\n"
"    out = io.StringIO()\n"
"    folder = None\n"
"    error = ''\n"
"    if path:\n"
"        before = namespace.get('__file__')\n"
"        namespace['__file__'] = path\n"
"        folder = os.path.dirname(os.path.abspath(path))\n"
"        if any(same(p, folder) for p in sys.path):\n"
"            folder = None\n"
"        else:\n"
"            modules = set(sys.modules)\n"
"            sys.path.insert(0, folder)\n"
"    saved = sys.stdin, sys.stdout, sys.stderr\n"
"    sys.stdin, sys.stdout, sys.stderr = io.StringIO(), out, out\n"
"    linecache.cache[name] = (len(source), None, source.splitlines(True), name)\n"
"    try:\n"
"        try:\n"
"            code = compile(source, name, 'eval')\n"
"        except SyntaxError:\n"
"            code = None\n"
"        if code is None:\n"
"            exec(compile(source, name, 'exec'), namespace)\n"
"        else:\n"
"            sys.displayhook(eval(code, namespace))\n"
"    except SystemExit as e:\n"
"        if e.code is not None and e.code != 0:\n"
"            print(e.code)\n"
"        print('exit() ends the script; TopMod27 stays open')\n"
"    except BaseException as e:\n"
"        traceback.print_exception(type(e), e, e.__traceback__.tb_next)\n"
"        error = str(e)\n"
"        if not error or not isinstance(e, (ValueError, dlfl.error)):\n"
"            error = type(e).__name__ + (error and ': ' + error)\n"
"    finally:\n"
"        sys.stdin, sys.stdout, sys.stderr = saved\n"
"        linecache.cache.pop(name, None)\n"
"        if path and before is None:\n"
"            namespace.pop('__file__', None)\n"
"        elif path:\n"
"            namespace['__file__'] = before\n"
"        if folder:\n"
"            sys.path[:] = [p for p in sys.path if p != folder]\n"
"            for module in imported_from(folder, modules):\n"
"                sys.modules.pop(module, None)\n"
"            sys.path_importer_cache.pop(folder, None)\n"
"    return tuple(t.encode('utf-8', 'backslashreplace') for t in (out.getvalue(), error))\n";

// run() above. Python stays until the program ends, and so does this.
static PyObject *runner = NULL;

static PyObject *makeRunner( ) {
	PyObject *globals = PyDict_New( );
	if( !globals )
		return NULL;
	PyObject *function = NULL;
	if( PyDict_SetItemString( globals, "__builtins__", PyEval_GetBuiltins() ) == 0 ) {
		PyObject *result = PyRun_String( runnerSource, Py_file_input, globals, globals );
		if( result ) {
			function = PyDict_GetItemString( globals, "run" ); // borrowed
			Py_XINCREF( function );
		}
		Py_XDECREF( result );
	}
	Py_DECREF( globals );
	return function;
}

// The pending Python error as text, which it clears. PyErr_Print() is never
// used, because it ends the whole program on SystemExit.
static QString pythonError( ) {
	PyObject *type, *value, *trace;
	PyErr_Fetch( &type, &value, &trace );
	QString text( "unknown error" );
	PyObject *str = value ? PyObject_Str( value ) : NULL;
	const char *utf8 = str ? PyUnicode_AsUTF8( str ) : NULL;
	if( utf8 )
		text = QString::fromUtf8( utf8 );
	Py_XDECREF( str );
	Py_XDECREF( type );
	Py_XDECREF( value );
	Py_XDECREF( trace );
	PyErr_Clear( );
	return text;
}

QString DLFLScriptEditor::run( const QByteArray &source, const QString &name, bool file ) {
	if( !runner || !mHaveModule )
		return mLastError = tr( "Python is not running" );

	PyDLFL::setObject( mObject );
	PyDLFL::setLoader( [this]( const std::string &fileName, bool read ) {
		const QString why = mLoader ? mLoader( QString::fromUtf8( fileName.c_str() ), read ) : tr( "This window can't load a file" );
		return why.toUtf8().toStdString();
	} );
	// What the window says when a tool needs a closed model
	PyDLFL::setTranslator( []( const char *text ) { return QCoreApplication::translate( "MainWindow", text ).toStdString(); } );
	// The window keeps the model for undo and clears its selection, once,
	// just before the script first changes the model
	PyDLFL::setChangeHook( [this] { return ( mChangeHook ? mChangeHook() : QString() ).toUtf8().toStdString(); } );

	QString output;
	PyObject *main = PyImport_AddModule( "__main__" ); // borrowed
	PyObject *globals = main ? PyModule_GetDict( main ) : NULL; // borrowed
	const QByteArray utf8Name = name.toUtf8();
	PyObject *result = globals ? PyObject_CallFunction( runner, "s#sOs", source.constData(), Py_ssize_t( source.size() ),
		utf8Name.constData(), globals, file ? utf8Name.constData() : "" ) : NULL;
	const auto text = []( PyObject *bytes ) { return QString::fromUtf8( PyBytes_AsString( bytes ), PyBytes_Size( bytes ) ); };
	if( result && PyTuple_Check( result ) && PyTuple_GET_SIZE( result ) == 2 ) {
		output = text( PyTuple_GET_ITEM( result, 0 ) );
		mLastError = text( PyTuple_GET_ITEM( result, 1 ) );
	}
	else
		mLastError = output = tr( "The script could not run: %1" ).arg( pythonError() );
	Py_XDECREF( result );

	PyDLFL::setChangeHook( nullptr );
	PyDLFL::setLoader( nullptr );
	PyDLFL::setTranslator( nullptr );
	// Show the model, also when the script failed halfway
	emit cmdExecuted( );
	return output;
}

// The script in the history, and below it what it printed, as comments
void DLFLScriptEditor::showRun( const QString &script, const QString &output ) {
	QString text = "\n" + script;
	while( text.endsWith( '\n' ) )
		text.chop( 1 );
	QStringList lines = output.split( '\n' );
	if( !lines.isEmpty() && lines.last().isEmpty() )
		lines.removeLast( );
	for( const QString &line : lines )
		text += "\n# " + line; // # is a comment in python, for copy and paste
	mHistoryBox->moveCursor( QTextCursor::End );
	mHistoryBox->insertPlainText( text + "\n" );
	// Make sure history window is scrolled all the way down to latest command
	mHistoryBox->verticalScrollBar()->triggerAction( QAbstractSlider::SliderToMaximum );
}

void DLFLScriptEditor::executeCommand( ) {
	// The whole text runs as one script; or only the part that is selected
	const bool selection = mCommandEdit->textCursor().hasSelection();
	const QString command = selection ? mCommandEdit->textCursor().selection().toPlainText() : mCommandEdit->toPlainText();
	if( command.trimmed().isEmpty() )
		return;

	emit addToHistory( command );
	showRun( command, run( command.toUtf8(), "<script>" ) );

	if( !selection )
		clearInput( );
}

void DLFLScriptEditor::echoCommand( QString cmd ) {
	if( mEchoing ) {
		mHistoryBox->insertPlainText( "\n" + cmd + "\n" );
    emit addToHistory(cmd);
		QScrollBar *vBar = mHistoryBox->verticalScrollBar();
		vBar->triggerAction(QAbstractSlider::SliderToMaximum);
	}
}

void DLFLScriptEditor::PyInit( ) {
  // The packages have a Python of its own: on Windows next to topmod27.exe,
  // in the AppImage in usr/lib, next to usr/bin/topmod27, and in TopMod27.app
  // in Contents/Resources and Contents/Frameworks. Then only that one,
  // whatever else is installed.
  std::wstring home;
  const QString library = QString::fromStdWString( PyDLFL::bundledLibrary( ) );
  const QString dir = QCoreApplication::applicationDirPath( );
#ifdef _WIN32
  if( QFile::exists( dir + "/" + library ) )
    home = QDir::toNativeSeparators( dir ).toStdWString( );
#elif defined(Q_OS_MACOS)
  const QString contents = QDir::cleanPath( dir + "/.." );
  if( QFile::exists( contents + "/Resources/" + library ) )
    home = contents.toStdWString( );
#else
  const QString prefix = QDir::cleanPath( dir + "/.." );
  if( QFile::exists( prefix + "/lib/" + library ) )
    home = prefix.toStdWString( );
#endif
  std::string error;
  if( !PyDLFL::start( &error, home ) ) {
    mHistoryBox->append( "# Python could not start: " + QString::fromStdString( error ) );
    return;
  }
  // Tell the module we're working inside the GUI
  PyDLFL::useGUI( true );
  // The bundled Python looks for modules only in its own folder, not in the
  // current one
  loadDLFLModule( home.empty() ? addToPath : QString( ) );
  if( mHaveModule && !runner ) {
    runner = makeRunner( );
    if( !runner ) {
      mHaveModule = false;
      mHistoryBox->append( "# Scripts can't run: " + pythonError() );
    }
  }

  // Print out the standard version info and such
  mHistoryBox->append( "Python " + QString( Py_GetVersion() ) + "\n" );
  if( mHaveModule )
    mHistoryBox->append( "from dlfl import *\n" );
}

// A slot to pass the GUI object pointer to the DLFLModule
void DLFLScriptEditor::loadObject( DLFLObject *obj, QString fileName ) {
  if( !mHaveModule )
    return;
	mObject = obj;
	PyDLFL::setObject( obj ); // pass the object pointer to currObj in DLFLModule.cc
  // Print out the equivalent command to loading an object
  QString command = QString("load(\"")+fileName+"\")";
  mHistoryBox->insertPlainText( "\n" + command + "\n" );
}

// Appends a directory to where Python looks for modules
static bool syspath_append( const QString &dirname ) {
	PyObject *path = PySys_GetObject( "path" ); // borrowed
	if( !path || !PyList_Check( path ) )
		return false;
	PyObject *dir = PyUnicode_FromString( dirname.toUtf8().constData() );
	const bool appended = dir && PyList_Append( path, dir ) == 0;
	Py_XDECREF( dir );
	if( !appended )
		PyErr_Clear( );
	return appended;
}

void DLFLScriptEditor::loadDLFLModule( QString newPath ) {
	if( !Py_IsInitialized() )
		return;
	if( !newPath.isEmpty( ) )
		syspath_append( newPath );
	if( mHaveModule )
		return;
	// The commands are there in every script, as after "from dlfl import *"
	PyObject *main = PyImport_AddModule( "__main__" ); // borrowed
	PyObject *globals = main ? PyModule_GetDict( main ) : NULL; // borrowed
	PyObject *result = globals ? PyRun_String( "import sys\nfrom dlfl import *\n", Py_file_input, globals, globals ) : NULL;
	mHaveModule = result != NULL;
	Py_XDECREF( result );
	if( !mHaveModule )
		mHistoryBox->append( "# no dlfl python module found: " + pythonError() );
}

void DLFLScriptEditor::runFile( const QString &fileName ) {
	const QString title = QString("# Run ") + fileName;
	emit addToHistory( title );
	QFile file( fileName );
	if( !file.open( QIODevice::ReadOnly ) ) {
		mLastError = tr( "Can't read %1" ).arg( QDir::toNativeSeparators( fileName ) );
		showRun( title, mLastError );
		return;
	}
	const QByteArray source = file.readAll( );
	showRun( title, run( source, fileName, true ) );
}

void DLFLScriptEditor::execFile( ) {
	QString filename = 
		QFileDialog::getOpenFileName(this,
																 tr("Exec File"),
																 "$HOME",
																 tr("Python Files (*.py);;All Files (*)"));
	if( !filename.isEmpty() )
		runFile( filename );
}

void DLFLScriptEditor::openFile( ) {
	QString filename = 
		QFileDialog::getOpenFileName(this,
																 tr("Open Python File"),
																 "$HOME",
																 tr("Python Files (*.py);;All Files (*)"));
	if(!filename.isEmpty()) {
		QFile file(filename);
		if( !file.open(QIODevice::ReadOnly) )
			return;
		QByteArray ba = file.readAll();
		mCommandEdit->setPlainText(QString::fromUtf8(ba));
		file.close();
	}
}

void DLFLScriptEditor::saveFile( ) {
	QString filename = 
		QFileDialog::getSaveFileName(this,
																 tr("Save Python File"),
																 "myscript",
																 tr("Python Files (*.py);;All Files (*)"));
	if(!filename.isEmpty()) {
		QFile file(filename);
		if( !file.open(QIODevice::WriteOnly) )
			return;
		file.write(mCommandEdit->toPlainText().toUtf8());
		file.close();
	}
}

void DLFLScriptEditor::saveOutput( ) {
	QString filename = 
		QFileDialog::getSaveFileName(this,
																 tr("Save Python File"),
																 "myscript",
																 tr("Python Files (*.py);;All Files (*)"));
	if(!filename.isEmpty()) {
		QFile file(filename);
		if( !file.open(QIODevice::WriteOnly) )
			return;
		file.write(mHistoryBox->toPlainText().toUtf8());
		file.close();
	}
}

void DLFLScriptEditor::clearHistory( ) {
	mHistoryBox->clear();
	mCommandEdit->clearHistory();
	mCommandEdit->goToHistoryStart( );
}

void DLFLScriptEditor::clearInput( ) {
	mCommandEdit->clear();
	mCommandEdit->goToHistoryStart( );
}

void DLFLScriptEditor::toggleEchoing( ) {
	mEchoing = !mEchoing;
}

void DLFLScriptEditor::retranslateUi(){
	
}

void DLFLScriptEditor::spacesToTABs( ) {
	// Grab the input
  QString command = mCommandEdit->toPlainText();
	// regex for set of spaces
	QString rxs = QString("\n[ ]");//{") + QString().setNum(mTabWidth) + QString("})+");
	QRegularExpression rx(rxs);

	int pos = 0;
	QRegularExpressionMatch match;
	while( (pos = command.indexOf(rx, pos, &match)) != -1 ) {
		int spaces = 1;
		QString tabs = QString("");
		while( command.at(pos+1+spaces) == QChar(' ') ) {
			spaces++;
			if( spaces % 3 == 0 )
				tabs += QString("\t");
		}
		command.replace( pos+1, spaces, tabs );
		pos += match.capturedLength();
	}
	mCommandEdit->setPlainText( command );
}

void DLFLScriptEditor::toggleTabWidthWidget( ) {
	if( mSetTabWidthWidget->isVisible() ) {
		mSetTabWidthWidget->hide();
		mSetTabWidth->setChecked(false);
	} else {
		mSetTabWidthWidget->show();
		mSetTabWidth->setChecked(true);
	}
}

void DLFLScriptEditor::setTabWidth( int width ) {
	mTabWidth = width; // width in spaces
	mCommandEdit->setTabStopDistance( fontMetrics().horizontalAdvance( " " ) * mTabWidth ); // req. width in pixels¯
  mHistoryBox->setTabStopDistance(fontMetrics().horizontalAdvance( " " ) * mTabWidth );
	QString hist = mHistoryBox->toPlainText();
	mHistoryBox->setPlainText(hist);
	QString text = mCommandEdit->toPlainText();
	mCommandEdit->setPlainText(text);
}

#endif // WITH_PYTHON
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
*
* Short description of this file
*
* name of .hh file containing function prototypes
*
*/

