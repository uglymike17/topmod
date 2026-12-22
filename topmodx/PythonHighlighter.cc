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

#include "PythonHighlighter.hh"

PythonHighlighter::PythonHighlighter(QTextEdit *parent) 
  : QSyntaxHighlighter(parent) {
  pythonKeywords << "and" << "assert" << "break" << "class" << "continue" << "def"
								 << "del" << "elif" << "else" << "except" << "exec" << "finally"
								 << "for" << "from" << "global" << "if" << "import" << "in"
								 << "is" << "lambda" << "not" << "or" << "pass" << "print" << "raise"
								 << "return" << "try" << "while" << "yield" << "True" << "False";

  promptFormat.setForeground(QColor("greenyellow"));
  promptFormat.setFontWeight(QFont::Bold);
  promptFormat.setFontItalic(true);

  functionFormat.setForeground(QColor("royalblue"));
  functionFormat.setFontWeight(QFont::Bold);

  tupleFormat.setForeground(QColor("lightskyblue"));
  tupleFormat.setFontWeight(QFont::Bold);

  pythonFormat.setForeground(QColor("coral"));
  pythonFormat.setFontWeight(QFont::Bold);

  stringFormat.setForeground(QColor("crimson"));

  commentFormat.setForeground(QColor("orangered"));
  commentFormat.setFontItalic(true);
  compilePattern( );
}

PythonHighlighter::~PythonHighlighter( ) {  
	
}

void PythonHighlighter::compilePattern() {
  pythonPatterns.clear();
  QString delim("\\b");
  QStringList::iterator lit = pythonKeywords.begin();
  for (; lit != pythonKeywords.end(); lit++) {
    pythonPatterns.push_back(QRegularExpression(delim + *lit + delim));
  }

  stringPattern  = QRegularExpression("(\".*\")|'.*'");
  functionPattern = QRegularExpression("\\b[A-Za-z0-9_]+(?=\\()");
  tuplePattern = QRegularExpression("(\\((-?\\d+(\\.\\d*)?,[ ]*)+-?\\d+(\\.\\d*)?\\))|(\\[(-?\\d+(\\.\\d*)?,[ ]*)+-?\\d+(\\.\\d*)?\\])");
  promptPattern = QRegularExpression("dlfl>");
  commentPattern = QRegularExpression("#.*");
}

void PythonHighlighter::highlight(const QString& text, const QRegularExpression& pattern, const QTextCharFormat& format) {
  QRegularExpressionMatchIterator i = pattern.globalMatch(text);
  while (i.hasNext()) {
    QRegularExpressionMatch match = i.next();
    setFormat(match.capturedStart(), match.capturedLength(), format);
  }
}

void PythonHighlighter::highlightBlock(const QString& text) {
  if (text.startsWith(">")) return;

  for( int p = 0; p < pythonPatterns.size(); p++)
    highlight(text, pythonPatterns[p], pythonFormat);

  highlight(text, stringPattern, stringFormat);
  highlight(text, functionPattern, functionFormat);
  highlight(text, tuplePattern, tupleFormat);
  highlight(text, promptPattern, promptFormat);
  // Must be last to highlight correctly
  highlight(text, commentPattern, commentFormat);
}
