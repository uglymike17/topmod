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

#include "qshortcutmanager.hh"

#include "qshortcutdialog.hh"

#include <QRegularExpression>
#include <QTextStream>

/*!
	\file qshortcutmanager.cpp
	\brief implementation of the QShortcutManager class
	
	\see QShortcutManager
*/

/*!
	\class QShortcutManager
	\brief Generic shortcut management class.
	
	This class manages shortcuts for the complete application, plugins included.
	The only thing needed is to register actions and to make sure not to override
	shortcuts of managed actions.
	
	\see registerAction()
	\see unregisterAction()
*/

#include <QDir>
#include <QStandardPaths>
#include <QFile>
// #include "qtglogal.h"
//typedef void* quintptr; // Has a previous declaration Qt 4.2

/*!
	\brief Constructor
*/
QShortcutManager::QShortcutManager()
 : sLang("en_us") {
	pDialog = new QShortcutDialog(this);
	pDoc = new QDomDocument("SHORTCUTS");
	readXml();
}

/*!
	\brief Destructor
*/
QShortcutManager::~QShortcutManager()
{
	writeXml();
	
	delete pDoc;
}

QShortcutDialog* QShortcutManager::getShortcutDialog(){
	return pDialog;
}

/*!
	\brief Shows the shortcut configuration dialog
*/
void QShortcutManager::configure()
{
	pDialog->exec();
}

/*!
	\brief Applies the changes
*/
void QShortcutManager::applyAll()
{
	
}

/*!
	\brief Applies the change
*/
void QShortcutManager::apply(const QString& s, const QString& t)
{
	
	#ifdef _DEBUG_
	//qDebug("target = %s;", qPrintable(t));
	#endif
	
	const QString name = nameOf(t), context = contextOf(t);
	
	if ( s.size() )
	{
		if ( m_shortcuts.contains(s) )
		{
			if ( m_shortcuts.value(s) == t )
				return;
			
			apply("", m_shortcuts.value(s));
		}
		
		m_shortcuts[s] = t;
	}
	
	#ifdef _DEBUG_
	qDebug("context = %s; name = %s; shortcut = %s;",
			qPrintable(context),
			qPrintable(name),
			qPrintable(s));
	#endif
	
	QDomElement e = node(name, context);
	
	// update XML config file
	e.setAttribute("shortcut", s);
	
	// apply shortcut sequences to registered actions
	foreach ( QAction *a, m_actions[t] )
	{
		a->setShortcut(s);
	}
	
}

/*!
	\brief changes shortcut data according to \a lang
	
	\param lang current language
	
	If another language was previously managed, shortcuts are automatically
	saved.
*/
void QShortcutManager::languageChanged(const QString& lang)
{
	if ( lang == sLang )
		return;
	
	#ifdef _DEBUG_
	qDebug() << "giving up " << sLang << " and switching to " << lang;
	#endif
	
	// save previous shortcuts
	writeXml();
	
	sLang = lang;
	
	// read new shortcuts
	readXml();
	
	QHash<QString, QList<QAction*> >::iterator i;
	
	for ( i = m_actions.begin(); i != m_actions.end(); i++ )
	{
		QDomElement e = node(nameOf(i.key()), contextOf(i.key()));
		QString ks = e.attribute("shortcut");
		
		if ( ks.isEmpty() )
		{
			apply(e.attribute("default"), i.key());
		} else {
			apply(ks, i.key());
		}
	}
	
	pDialog->retranslate();
}

/*!
	\internal
*/
void QShortcutManager::readXml()
{
	QFile f(file(sLang));
	
	#ifdef _EDYUK_DEBUG_
	qDebug() << "reading xml shortcut file : " << file(sLang) << " ...";
	#endif
	
	if ( !f.open(QFile::ReadOnly | QFile::Text) )
	{
		if ( !f.open(QFile::WriteOnly | QFile::Text) )
			qWarning("Unable to access shortcuts...");
		
		QString s = "<!DOCTYPE SHORTCUTS>\n<SHORTCUTS>\n\n</SHORTCUTS>\n";
		
		QTextStream out(&f);
		out << s;
		
		f.close();
		
		if ( !f.open(QFile::ReadOnly | QFile::Text) )
			return (void)qWarning("Unable to access shortcuts...");
	}
	
	if ( !pDoc->setContent(&f) || pDoc->documentElement().isNull() )
	{
		QDomElement root = pDoc->createElement("SHORTCUTS");
		
		pDoc->appendChild(root);
	}
}

/*!
	\internal
*/
void QShortcutManager::writeXml()
{
	if ( !sLang.isEmpty() )
	{
		QFile prev(file(sLang));
		QTextStream  out(&prev);
		
		if ( prev.open(QFile::WriteOnly | QFile::Text) )
			out << pDoc->toString(4).replace("    ", "\t");
		else
			qWarning("Can\'t save %s shortcuts : check out permissions",
					qPrintable(sLang));
	}
}

/*!
	\brief check if action \a a is already registered
	
	\return true if a is found, otherwise false
*/
bool QShortcutManager::contains(QAction *a) const
{
	foreach ( QList<QAction*> l, m_actions )
		if ( l.contains(a) )
			return true;
	
	return false;
}

/*!
	\brief register an action in the shortcut manager
	
	\param a action to register
	\param cxt context of the action, usually a menu/toolbar name
	\param def default shortcut
*/
void QShortcutManager::registerAction(QAction *a, const QString& cxt, const QString& def)
{
	if ( !a || contains(a) )
		return;
	
	#ifdef _DEBUG_
	qDebug() << "adding action : " << a->text()
			<< " from " << cxt
			<< " with " << def;
	#endif
	
	connect(a	, SIGNAL( destroyed(QObject*) ),
			this, SLOT  ( destroyed(QObject*) ) );
	
	const QString path = cxt + "/" + a->text();
	m_actions[path] << a;
	
	QDomElement e = node(a, cxt);
	
	e.setAttribute("default", def);
	
	QString sh = e.attribute("shortcut");
	
	if ( sh.size() )
		m_saved << path;
	else if ( !m_shortcuts.contains(def) && holder(def, path).isEmpty() )
		sh = def;
	
	// With one key for two actions Qt runs neither. Only one keeps it: the one that the
	// user gave it to, and not the one that has it by default. Otherwise the first one.
	const QString other = holder(sh, path);
	if ( !other.isEmpty() )
	{
		QDomElement o = node(nameOf(other), contextOf(other));
		const auto chosen = [](const QDomElement& of, const QString& key) {
			return QKeySequence(key) != QKeySequence(of.attribute("default"));
		};
		if ( chosen(e, sh) && !chosen(o, sh) )
		{
			// If it only got its default key again, it had none at the last start either
			if ( m_saved.contains(other) )
				m_news << News{ path, sh, other, QString() };
			m_shortcuts.remove(o.attribute("shortcut"));
			o.setAttribute("shortcut", "");
			foreach ( QAction *b, m_actions[other] )
				b->setShortcut(QKeySequence());
		} else {
			m_news << News{ other, sh, path, QString() };
			sh.clear();
			e.setAttribute("shortcut", "");
		}
	}
	
	if ( sh.size() )
	{
		e.setAttribute("shortcut", sh);
		m_shortcuts[sh] = cxt + "/" + a->text();
		
		a->setShortcut(QKeySequence(sh));
	}
	
	//apply(def, cxt + "/" + a->text());
}

/*!
	\brief the registered action that has a key, as context/name; empty if there is none
*/
QString QShortcutManager::holder(const QString& key, const QString& except) const
{
	const QKeySequence keys(key);
	if ( keys.isEmpty() )
		return QString();
	
	for ( auto i = m_actions.begin(); i != m_actions.end(); ++i )
		if ( i.key() != except )
			for ( QAction *a : i.value() )
				if ( a->shortcut() == keys )
					return i.key();
	
	return QString();
}

/*!
	\brief gives the keys that the user saved to entries with a new name
	
	\param cxt context of the entries
	\param mark is kept in the file, so that this is done once: a name can have been that
	of another entry before
	\param names the names before and now. If two entries became one, the first pair of
	them that had a key gives it.
	
	Before the actions are registered.
*/
void QShortcutManager::takeOver(const QString& cxt, const QString& mark, const QList<Renamed>& names)
{
	QDomElement root = pDoc->documentElement();
	if ( root.hasAttribute(mark) )
		return;
	root.setAttribute(mark, "1");
	
	// All of the old ones first, then the new ones
	QStringList keys;
	for ( const Renamed& r : names )
	{
		QDomElement old = node(r.before, cxt);
		keys << old.attribute("shortcut");
		root.removeChild(old);
	}
	
	for ( int i = 0; i < names.size(); i++ )
	{
		if ( QKeySequence(keys[i]).isEmpty() )
			continue;
		
		QDomElement e = node(names[i].now, cxt);
		const QString has = e.attribute("shortcut");
		m_takenOver = true;
		if ( has.isEmpty() )
			e.setAttribute("shortcut", keys[i]);
		else if ( QKeySequence(has) != QKeySequence(keys[i]) )
			m_news << News{ cxt + "/" + names[i].now, has, cxt + "/" + names[i].before, keys[i] };
	}
}

/*!
	\brief gives an entry the key that was saved under a wrong context and name
	
	\param cxt the wrong context
	\param name the wrong name
	\param path context/name of the entry
	
	That key never worked after a new start. So an entry that has it now keeps it, also
	if that is its usual key, and the user is told. After all actions are registered.
*/
void QShortcutManager::takeOverMisnamed(const QString& cxt, const QString& name, const QString& path)
{
	const QDomNodeList nodes = pDoc->elementsByTagName("action");
	QDomElement old;
	for ( int i = 0; i < nodes.size() && old.isNull(); i++ )
	{
		const QDomElement e = nodes.at(i).toElement();
		if ( e.attribute("context") == cxt && e.attribute("name") == name )
			old = e;
	}
	if ( old.isNull() )
		return;
	
	const QString key = old.attribute("shortcut");
	old.parentNode().removeChild(old);
	m_takenOver = true;
	
	// It can have got one since then
	const bool has = !node(nameOf(path), contextOf(path)).attribute("shortcut").isEmpty();
	if ( has || QKeySequence(key).isEmpty() )
		return;
	
	const QString other = holder(key, path);
	if ( other.isEmpty() )
		apply(key, path);
	else
		m_news << News{ other, key, path, QString() };
}

/*!
	\brief true if the file has to be written, or the user has to be told something
*/
bool QShortcutManager::hasNews() const
{
	return m_takenOver || !m_news.isEmpty();
}

// The name in the language of the menus, without what marks its letter: E&xit, or in
// Hindi ...(&X)
QString QShortcutManager::shownName(const QString& path) const
{
	static const QRegularExpression letterAtEnd("\\(&\\w\\)"), letter("&(.)");
	const QList<QAction*> actions = m_actions.value(path);
	QString name = actions.isEmpty() ? nameOf(path) : actions.first()->text();
	return name.remove(letterAtEnd).replace(letter, "\\1").remove("...");
}

// The groups of the entries, as registerAction() gets them
QString QShortcutManager::shownContext(const QString& cxt)
{
	static const char *const names[] = {
		QT_TR_NOOP("Basics Modes"), QT_TR_NOOP("Conical Operations"), QT_TR_NOOP("Display"), QT_TR_NOOP("Display Menu"),
		QT_TR_NOOP("Edit Menu"), QT_TR_NOOP("Experimental"), QT_TR_NOOP("Extrusion Operations"), QT_TR_NOOP("File Menu"),
		QT_TR_NOOP("Help Menu"), QT_TR_NOOP("High Genus Operations"), QT_TR_NOOP("Languages"), QT_TR_NOOP("Primitives Menu"),
		QT_TR_NOOP("Remeshing"), QT_TR_NOOP("Remeshing Menu"), QT_TR_NOOP("Renderer Menu"), QT_TR_NOOP("Selection"),
		QT_TR_NOOP("Settings"), QT_TR_NOOP("Texturing Operations"), QT_TR_NOOP("Tools"), QT_TR_NOOP("Tools Menu"),
		QT_TR_NOOP("View Menu"), QT_TR_NOOP("Window Menu") };
	for ( const char *name : names )
		if ( cxt == name )
			return tr(name);
	return cxt;
}

/*!
	\brief which entry kept a key that two had; empty if there was none
*/
QString QShortcutManager::news() const
{
	QStringList lines;
	for ( const News& n : m_news )
	{
		const QString key = QKeySequence(n.key).toString(QKeySequence::NativeText);
		if ( n.freed.isEmpty() )
			lines << tr("%1 was the key of both \"%2\" and \"%3\". \"%2\" keeps it, and \"%3\" has no key now.")
				.arg(key, shownName(n.keeps), shownName(n.loses));
		else
			lines << tr("\"%1\" and \"%2\" are one entry now, \"%1\". It keeps the key %3, and %4 is free.")
				.arg(shownName(n.keeps), shownName(n.loses), key, QKeySequence(n.freed).toString(QKeySequence::NativeText));
	}
	return lines.join("\n\n");
}

/*!
	\brief unregister an action from the shortcut manager
	
	\param a action to unregister
*/
void QShortcutManager::unregisterAction(QAction *a)
{
	if ( !a )
		return;
	
	foreach ( QList<QAction*> l, m_actions )
	{
		if ( l.contains(a) )
		{
			l.removeAll(a);
			a->setShortcut(QKeySequence(""));
		}
	}
}

/*!
 	\param lang Language whose shortcut file is asked
 	\return file name of the shrtcut file corresponding to language \a lang
*/
QString QShortcutManager::file(const QString& lang)
{
	// In the folder for the user's settings, not in the current folder
	const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
	QDir().mkpath(dir);
	return dir + "/shortcuts_" + lang + ".xml";
}

/*!
	\overload
	
	\param a action whose xml representation is searched
	\param cxt context of the action (usually menu/toolbar name)
	
	\return the corresponding dom element, if none found, one is created.
*/
QDomElement QShortcutManager::node(QAction *a, const QString& cxt)
{
	if ( !a )
		qFatal("Can\'t find xml for a NULL action!!!");
	
	return node(a->text(), cxt);
}

/*!
	\brief find the xml element representing the name \a n in context \a cxt
	
	\param a action whose xml representation is searched
	\param cxt context of the action (usually menu/toolbar name)
	
	\return the corresponding dom element, if none found, one is created.
*/
QDomElement QShortcutManager::node(const QString& n, const QString& cxt)
{
	QDomElement elem;
	QDomNodeList nodes = pDoc->elementsByTagName("action");
	
	for ( int i = 0; i < nodes.size(); i++ )
	{
		elem = nodes.at(i).toElement();
		
		if ( elem.attribute("name") == n && elem.attribute("context") == cxt )
			return elem;
	}
	
	elem = pDoc->createElement("action");
	
	elem.setAttribute("name", n);
	elem.setAttribute("context", cxt);
	
	pDoc->documentElement().appendChild(elem);
	
	return elem;
}

/*!
	\internal
*/
void QShortcutManager::destroyed(QObject *o)
{
	if ( !o )
		return;
	
	//qDebug("spotted deletion...");
	
	foreach ( QList<QAction*> l, m_actions )
	{
		QList<QAction*>::iterator i = l.begin();
		
		while ( i != l.end() )
		{
			if ( quintptr(*i) == quintptr(o) )
			{
				//qDebug("erasing occurence of %s", qPrintable((*i)->text()));
				i = l.erase(i);
			} else {
				i++;
			}
		}
	}
}

