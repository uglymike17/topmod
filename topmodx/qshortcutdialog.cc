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


/****************************************************************************
**
** Copyright (C) 2006 FullMetalCoder
**
** This file is part of the Edyuk project (beta version)
** 
** This file may be used under the terms of the GNU General Public License
** version 2 as published by the Free Software Foundation and appearing in the
** file GPL.txt included in the packaging of this file.
**
** Notes :	Parts of the project are derivative work of Trolltech's QSA library
** or Trolltech's Qt4 framework but, unless notified, every single line of code
** is the work of the Edyuk team or a contributor. 
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

#include "qshortcutdialog.hh"

#include "qshortcutmanager.hh"

/*!
	\file qshortcutdialog.cpp
	\brief Implementation of the QShortcutDialog class
	
	\see QShortcutDialog
*/

// #include <QA// pplication>
#include <QHash>
#include <QLabel>
#include <QString>
#include <QShortcut>
#include <QLineEdit>
#include <QKeyEvent>
#include <QPushButton>
#include <QTreeWidgetItem>

/*!
	\ingroup gui
	@{
	
	\class QShortcutDialog
	\brief A simple dialog used to set shortcuts on run-time.
	
	\note Changes are immediately propagated to the registered actions
	
	\see QShortcutDialog
*/

static QHash<int, const char*> keyMap;

static void initKeyMap()
{
	if ( !keyMap.isEmpty() )
		return;
	
	/*
		I'm a bit unsure about these one...
	*/
	keyMap[Qt::Key_Escape] = "Escape";
	keyMap[Qt::Key_Space] = "Space";
	keyMap[Qt::Key_Return] = "Return";
	keyMap[Qt::Key_Enter] = "Enter";
	keyMap[Qt::Key_Insert] = "Ins";
	keyMap[Qt::Key_Delete] = "Delete";
	keyMap[Qt::Key_Home] = "Home";
	keyMap[Qt::Key_End] = "End";
	keyMap[Qt::Key_Left] = "Left";
	keyMap[Qt::Key_Up] = "Up";
	keyMap[Qt::Key_Right] = "Right";
	keyMap[Qt::Key_Down] = "Down";
	keyMap[Qt::Key_PageUp] = "PageUp";
	keyMap[Qt::Key_PageDown] = "PageDown";
	keyMap[Qt::Key_CapsLock] = "CapsLock";
	keyMap[Qt::Key_NumLock] = "NumLock";
	keyMap[Qt::Key_ScrollLock] = "ScrollLock";
	
	/*
		These one are quite sure...
	*/
	keyMap[Qt::Key_F1] = "F1";
	keyMap[Qt::Key_F2] = "F2";
	keyMap[Qt::Key_F3] = "F3";
	keyMap[Qt::Key_F4] = "F4";
	keyMap[Qt::Key_F5] = "F5";
	keyMap[Qt::Key_F6] = "F6";
	keyMap[Qt::Key_F7] = "F7";
	keyMap[Qt::Key_F8] = "F8";
	keyMap[Qt::Key_F9] = "F9";
	keyMap[Qt::Key_F10] = "F10";
	keyMap[Qt::Key_F11] = "F11";
	keyMap[Qt::Key_F12] = "F12";
	keyMap[Qt::Key_F13] = "F13";
	keyMap[Qt::Key_F14] = "F14";
	keyMap[Qt::Key_F15] = "F15";
	keyMap[Qt::Key_F16] = "F16";
	keyMap[Qt::Key_F17] = "F17";
	keyMap[Qt::Key_F18] = "F18";
	keyMap[Qt::Key_F19] = "F19";
	keyMap[Qt::Key_F20] = "F20";
	keyMap[Qt::Key_F21] = "F21";
	keyMap[Qt::Key_F22] = "F22";
	keyMap[Qt::Key_F23] = "F23";
	keyMap[Qt::Key_F24] = "F24";
	keyMap[Qt::Key_F25] = "F25";
	keyMap[Qt::Key_F26] = "F26";
	keyMap[Qt::Key_F27] = "F27";
	keyMap[Qt::Key_F28] = "F28";
	keyMap[Qt::Key_F29] = "F29";
	keyMap[Qt::Key_F30] = "F30";
	keyMap[Qt::Key_F31] = "F31";
	keyMap[Qt::Key_F32] = "F32";
	keyMap[Qt::Key_F33] = "F33";
	keyMap[Qt::Key_F34] = "F34";
	keyMap[Qt::Key_F35] = "F35";
	
	keyMap[Qt::Key_Exclam] = "!";
	keyMap[Qt::Key_QuoteDbl] = "\"";
	keyMap[Qt::Key_NumberSign] = "-";
	keyMap[Qt::Key_Dollar] = "$";
	keyMap[Qt::Key_Percent] = "%";
	keyMap[Qt::Key_Ampersand] = "&amp;";
	keyMap[Qt::Key_Apostrophe] = "\'";
	keyMap[Qt::Key_ParenLeft] = "(";
	keyMap[Qt::Key_ParenRight] = ")";
	keyMap[Qt::Key_Asterisk] = "*";
	keyMap[Qt::Key_Plus] = "+";
	keyMap[Qt::Key_Comma] = ",";
	keyMap[Qt::Key_Minus] = "-";
	keyMap[Qt::Key_Period] = "Period";
	keyMap[Qt::Key_Slash] = "/";
	
	keyMap[Qt::Key_0] = "0";
	keyMap[Qt::Key_1] = "1";
	keyMap[Qt::Key_2] = "2";
	keyMap[Qt::Key_3] = "3";
	keyMap[Qt::Key_4] = "4";
	keyMap[Qt::Key_5] = "5";
	keyMap[Qt::Key_6] = "6";
	keyMap[Qt::Key_7] = "7";
	keyMap[Qt::Key_8] = "8";
	keyMap[Qt::Key_9] = "9";
	
	keyMap[Qt::Key_Colon] = ":";
	keyMap[Qt::Key_Semicolon] = ";";
	keyMap[Qt::Key_Less] = "<";
	keyMap[Qt::Key_Equal] = "=";
	keyMap[Qt::Key_Greater] = ">";
	keyMap[Qt::Key_Question] = "?";
	keyMap[Qt::Key_At] = "@";
	
	keyMap[Qt::Key_A] = "A";
	keyMap[Qt::Key_B] = "B";
	keyMap[Qt::Key_C] = "C";
	keyMap[Qt::Key_D] = "D";
	keyMap[Qt::Key_E] = "E";
	keyMap[Qt::Key_F] = "F";
	keyMap[Qt::Key_G] = "G";
	keyMap[Qt::Key_H] = "H";
	keyMap[Qt::Key_I] = "I";
	keyMap[Qt::Key_J] = "J";
	keyMap[Qt::Key_K] = "K";
	keyMap[Qt::Key_L] = "L";
	keyMap[Qt::Key_M] = "M";
	keyMap[Qt::Key_N] = "N";
	keyMap[Qt::Key_O] = "O";
	keyMap[Qt::Key_P] = "P";
	keyMap[Qt::Key_Q] = "Q";
	keyMap[Qt::Key_R] = "R";
	keyMap[Qt::Key_S] = "S";
	keyMap[Qt::Key_T] = "T";
	keyMap[Qt::Key_U] = "U";
	keyMap[Qt::Key_V] = "V";
	keyMap[Qt::Key_W] = "W";
	keyMap[Qt::Key_X] = "X";
	keyMap[Qt::Key_Y] = "Y";
	keyMap[Qt::Key_Z] = "Z";
	
	keyMap[Qt::Key_BracketLeft] = "[";
	keyMap[Qt::Key_Backslash] = "\\";
	keyMap[Qt::Key_BracketRight] = "]";
	
	keyMap[Qt::Key_Underscore] = "_";
	keyMap[Qt::Key_BraceLeft] = "{";
	keyMap[Qt::Key_Bar] = "|";
	keyMap[Qt::Key_BraceRight] = "}";
	keyMap[Qt::Key_AsciiTilde] = "~";
	
}

static QString keyToString(int k)
{
	if (	k == Qt::Key_Shift || k == Qt::Key_Control || k == Qt::Key_Meta ||
			k == Qt::Key_Alt || k == Qt::Key_AltGr )
		return QString();
	
	initKeyMap();
	
	return keyMap[k];
}

// Not translated: the text is what is saved, and what QKeySequence reads
static QStringList modToString(Qt::KeyboardModifiers k)
{
	QStringList l;
	
	if ( k & Qt::ShiftModifier )
		l << QString("Shift");
	if ( k & Qt::ControlModifier )
		l << QString("Ctrl");
	if ( k & Qt::AltModifier )
		l << QString("Alt");
	if ( k & Qt::MetaModifier )
		l << QString("Meta");
	
	return l;
}

class ShortcutGetter : public QDialog {
	// Not Q_OBJECT, so it needs this for its texts
	Q_DECLARE_TR_FUNCTIONS(ShortcutGetter)
	public:
		ShortcutGetter(QWidget *p = 0)
		 : QDialog(p)
		{
			setWindowTitle(tr("Shortcut getter"));
			
			QVBoxLayout *vbox = new QVBoxLayout(this);
			vbox->setContentsMargins(2,2,2,2);
			vbox->setSpacing(4);
			
			QLabel *l = new QLabel(this);
			l->setText(tr("Press the key combination\nyou want to assign."));
			vbox->addWidget(l);
			
			leKey = new QLineEdit(this);
			leKey->setReadOnly(true);
			leKey->installEventFilter(this);
			vbox->addWidget(leKey);
			
			QHBoxLayout *hbox = new QHBoxLayout;
			hbox->setContentsMargins(2,2,2,2);
			hbox->setSpacing(4);
			
			QPushButton *b;
			
			 b = new QPushButton(QIcon(":/ok.png"), tr("OK"), this);
			connect(b	, SIGNAL( clicked() ),
					this, SLOT  ( accept() ) );
			hbox->addWidget(b);
			
			b = new QPushButton(QIcon(":/cancel.png"), tr("Cancel"), this);
			connect(b	, SIGNAL( clicked() ),
					this, SLOT  ( reject() ) );
			hbox->addWidget(b);
			
			vbox->addLayout(hbox);
		}
		
		using QDialog::exec;

		QString exec(const QString& s)
		{
			bStop = false;
			leKey->setText(s);
			
			if ( QDialog::exec() == QDialog::Accepted )
				return leKey->text();
			
			return QString();
		}
		
	protected:
		bool event(QEvent *e)
		{
			QString key;
			QStringList mods;
			QKeyEvent *k = static_cast<QKeyEvent*>(e);
			
			switch ( e->type() )
			{
				case QEvent::KeyPress :
					
					if ( bStop )
					{
						lKeys.clear();
						bStop = false;
						
					}
					
					
					key = keyToString(k->key());
					mods = modToString(k->modifiers());
					
					if ( key.size() || mods.size() )
					{
						
						if ( key.size() && !lKeys.contains(key) )
							lKeys << key;
						
						foreach ( key, mods )
							if ( !lKeys.contains(key) )
								lKeys << key;
						
					} else {
						key = k->text();
						
						if ( !lKeys.contains(key) )
							lKeys << key;
					}
					
					setText();
					break;
					
				case QEvent::KeyRelease :
					
					bStop = true;
					break;
					
					/*
				case QEvent::ShortcutOverride :
					leKey->setText("Shortcut override");
					break;
					*/
					
				default:
					return QDialog::event(e);
					break;
			}
			
			return true;
		}
		
		bool eventFilter(QObject *o, QEvent *e)
		{
			if (	e->type() == QEvent::KeyPress ||
					e->type() ==QEvent::KeyRelease )
				return event(e);
			else
				return QDialog::eventFilter(o, e);
		}
		
		void setText()
		{
			QStringList seq;
			
			if ( lKeys.contains(QString("Shift")) )
				seq << QString("Shift");
			
			if ( lKeys.contains(QString("Ctrl")) )
				seq << QString("Ctrl");
				
			if ( lKeys.contains(QString("Alt")) )
				seq << QString("Alt");
			
			if ( lKeys.contains(QString("Meta")) )
				seq << QString("Meta");
			
			foreach ( QString s, lKeys )
				if ( s != QString("Shift") && s != QString("Ctrl")
					&& s != QString("Alt") && s != QString("Meta") )
					seq << s;
			
			leKey->setText(seq.join("+"));
		}
		
	private:
		bool bStop;
		QLineEdit *leKey;
		QStringList lKeys;
};

enum NodeType
{
	Null,
	Menu,
	Action
};

QShortcutDialog::QShortcutDialog(QShortcutManager *m, QWidget *p)
 : QWidget(p), pManager(m)
{
	setupUi(this);
}

void QShortcutDialog::retranslate()
{
	retranslateUi(this);
}

void QShortcutDialog::changeEvent(QEvent *event)
{
	if ( event->type() == QEvent::LanguageChange )
		retranslate();
	QWidget::changeEvent(event);
}

void QShortcutDialog::exec()
{
	twShortcuts->clear();
	
	// The texts are for the user, in the language of the program. The entry itself is
	// known by its context/name in English.
	QHash<QString, QTreeWidgetItem*> groups;
	for ( auto i = pManager->m_actions.begin(); i != pManager->m_actions.end(); i++ )
	{
		if ( i->isEmpty() )
			continue;
		
		const QString cxt = QShortcutManager::contextOf(i.key());
		QTreeWidgetItem *&group = groups[cxt];
		if ( !group )
		{
			group = new QTreeWidgetItem(QStringList(QShortcutManager::shownContext(cxt)), Menu);
			twShortcuts->addTopLevelItem(group);
			twShortcuts->expandItem(group);
		}
		
		QTreeWidgetItem *item = new QTreeWidgetItem(QStringList(pManager->shownName(i.key())) << i->at(0)->shortcut().toString(), Action);
		item->setData(0, Qt::UserRole, i.key());
		group->addChild(item);
	}
	
	// QDialog::exec();
	fitTexts();
	
	pManager->writeXml();
}

// The list is wide enough for its names and keys, so that it only scrolls down
void QShortcutDialog::fitTexts()
{
	twShortcuts->resizeColumnToContents(0);
	
	int keys = 0;
	for ( QTreeWidgetItemIterator i(twShortcuts); *i; ++i )
		keys = qMax(keys, twShortcuts->fontMetrics().horizontalAdvance((*i)->text(1)));
	const int margins = 2*(style()->pixelMetric(QStyle::PM_FocusFrameHMargin, nullptr, twShortcuts) + 1);
	twShortcuts->setMinimumWidth(twShortcuts->columnWidth(0) + keys + margins
		+ twShortcuts->verticalScrollBar()->sizeHint().width() + 2*twShortcuts->frameWidth());
}

void QShortcutDialog::on_twShortcuts_itemDoubleClicked(QTreeWidgetItem *i, int col)
{
	if ( !i || col != 1 )
		return;
	
	if ( i->type() != Action )
		return;
	
	
	const QString path = i->data(0, Qt::UserRole).toString();
	const QString ns = ShortcutGetter().exec( pManager->node(QShortcutManager::nameOf(path), QShortcutManager::contextOf(path)).attribute("shortcut") );
	
	if ( ns.isNull() )
		return;
	
	i->setText(1, ns);
	pManager->apply(ns, path);
	// At once: nothing else writes it before the program ends
	pManager->writeXml();
}

/*! @} */
