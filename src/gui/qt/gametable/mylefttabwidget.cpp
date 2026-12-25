/*****************************************************************************
 * PokerTH - The open source texas holdem engine                             *
 * Copyright (C) 2006-2012 Felix Hammer, Florian Thauer, Lothar May          *
 *                                                                           *
 * This program is free software: you can redistribute it and/or modify      *
 * it under the terms of the GNU Affero General Public License as            *
 * published by the Free Software Foundation, either version 3 of the        *
 * License, or (at your option) any later version.                           *
 *                                                                           *
 * This program is distributed in the hope that it will be useful,           *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of            *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the             *
 * GNU Affero General Public License for more details.                       *
 *                                                                           *
 * You should have received a copy of the GNU Affero General Public License  *
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.     *
 *                                                                           *
 *                                                                           *
 * Additional permission under GNU AGPL version 3 section 7                  *
 *                                                                           *
 * If you modify this program, or any covered work, by linking or            *
 * combining it with the OpenSSL project's OpenSSL library (or a             *
 * modified version of that library), containing parts covered by the        *
 * terms of the OpenSSL or SSLeay licenses, the authors of PokerTH           *
 * (Felix Hammer, Florian Thauer, Lothar May) grant you additional           *
 * permission to convey the resulting work.                                  *
 * Corresponding Source for a non-source form of such a combination          *
 * shall include the source code for the parts of OpenSSL used as well       *
 * as that of the covered work.                                              *
 *****************************************************************************/
#include "mylefttabwidget.h"

MyLeftTabWidget::MyLeftTabWidget(QGroupBox *parent)
	: QTabWidget(parent), chatBlinkTimer(new QTimer(this)), myTabBar(0), chatTabBlinded(false)
{
	myTabBar = this->tabBar();

	connect(chatBlinkTimer, SIGNAL(timeout()), this, SLOT(blinkChatTab()));
}


MyLeftTabWidget::~MyLeftTabWidget() noexcept
{
}


void MyLeftTabWidget::startBlinkChatTab()
{
	chatBlinkTimer->start(500);
}
void MyLeftTabWidget::stopBlinkChatTab()
{
	chatBlinkTimer->stop();
}
void MyLeftTabWidget::showDefaultChatTab()
{
	myTabBar->setTabTextColor(1, QColor(240,240,240));
}
void MyLeftTabWidget::disableTab(int tabIndex, bool yesNo)
{
	myTabBar->setTabEnabled(tabIndex, !yesNo);
}

void MyLeftTabWidget::blinkChatTab()
{
	// Chat tab blink functionality.
        // Note: Tab text color change may not be visible while stylesheet is
        // set; this requires stylesheet compatibility fix in a future update.
	if (chatTabBlinded) {
		myTabBar->setTabTextColor(1, QColor(240,240,240));
		chatTabBlinded = false;
	} else {
		myTabBar->setTabTextColor(1, QColor(0,0,255));
		chatTabBlinded = true;
	}
}

void MyLeftTabWidget::paintEvent(QPaintEvent * event)
{

	QTabWidget::paintEvent(event);

}