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

#ifdef QCOMPLETER

#include "CommandCompleter.hh"
#include <QPixmap>
#include <QBitmap>

	/*!
	* \brief Constructor
	* 
	* @param m the actionList passed from the MainWindow class after each Mode class is instantiated
	* @param parent the MainWindow parent widget 
	* @param f window flags for the QDialog constructor
	* 
	*/
	CommandCompleter::CommandCompleter ( QWidget *m, QWidget * parent, Qt::WindowFlags f) : QDialog(parent, f) {
		setSizeGripEnabled(false);
		
 		#ifdef LINUX
		setWindowFlags(Qt::Dialog);
		#else
		setWindowFlags(Qt::SplashScreen);
		#endif
		setModal(true);
		//setWindowOpacity(1.0);
		this->resize(341,134);
		
		//this->setWindowFlags(Qt::FramelessWindowHint);
		//this->setAttribute(Qt::WA_NoSystemBackground);
		
		// QStyle* plastiqueStyle = new QPlastiqueStyle;
		mQuickCommandLabel = new QLabel;
		
		//this->setAutoFillBackground(true);
		// this->setStyle(plastiqueStyle);
		QPalette p = this->palette();
		//QBrush b(QImage(QString(":/images/commandcompleter.png")));
		//p.setColor(QPalette::Window, QColor(0,0,0,0));
		p.setBrush(QPalette::Window, QPixmap(QString(":images/commandcompleter.png")));
		//this->setBackgroundMode( Qt::NoBackground );
		this->setPalette(p);	
		
		QPixmap pixmap(":/images/commandcompleter.png");
		//this->setPixmap(pixmap);
		this->setMask(pixmap.mask());
	 
		mLineEdit = new QLineEdit(this);
		mCompleter = new QCompleter(this);
		mCommands = m;

		mCompleter->setCaseSensitivity(Qt::CaseInsensitive);
		mCompleter->setCompletionMode(QCompleter::PopupCompletion);
		mModel = new QStringListModel(words(),mCompleter);
		mCompleter->setModel(mModel);
		mLineEdit->setCompleter(mCompleter);
		
		mLineEdit->setFocusPolicy(Qt::StrongFocus);
		
		QVBoxLayout *vbox = new QVBoxLayout(this);
		vbox->setContentsMargins(60,40,60,50);
		vbox->addWidget(mQuickCommandLabel);
		vbox->addWidget(mLineEdit);

		// QShortcut *shortcut = new QShortcut(QKeySequence(tr("Enter")),this);
		connect(mLineEdit, SIGNAL(editingFinished()), this, SLOT(accept()));
	}

	// The names of the commands, in the language of the program
	QStringList CommandCompleter::words() const {
		QStringList list;
		for ( const QAction *command : mCommands->actions() )
			list << command->toolTip();
		return list;
	}

	int CommandCompleter::exec(){
		// Each time anew, as the language can have changed. The place in the list is
		// that of the command, so the list and the text must be of one language.
		const QStringList list = words();
		mModel->setStringList(list);
		mQuickCommandLabel->setText(tr("<font color=\"white\">Type a command:</font>"));
		mLineEdit->clear();
		if ( QDialog::exec() == QDialog::Accepted )
			return list.indexOf(mLineEdit->text());
		return -2;
	}

#endif