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

#ifdef POKERTH_DEDICATED_SERVER
#error This file is only for the client.
#endif

#include <core/loghelper.h>
#include <atomic>
#include <mutex>
#include <QDebug>


using namespace std;


static atomic<int> g_logLevel{1};
static mutex g_logMutex;

void
loghelper_init(const std::string & /*logDir*/, int logLevel)
{
	g_logLevel.store(logLevel);
}

// These functions are the backend for the LOG_ERROR/LOG_MSG/LOG_VERBOSE macros
// in loghelper.h. They must write to the stream directly: calling the macros
// here would recurse back into these functions (and deadlock on g_logMutex).
// Per AGENTS.md, error paths use qWarning(); informational output uses qDebug().
void
internal_log_err(const string &msg)
{
	lock_guard<mutex> lock(g_logMutex);
	qWarning() << QString::fromStdString(msg);
}

void
internal_log_msg(const std::string &msg)
{
	if (g_logLevel.load()) {
		lock_guard<mutex> lock(g_logMutex);
		qDebug() << QString::fromStdString(msg);
	}
}

void
internal_log_level(const std::string &msg, int logLevel)
{
	if (g_logLevel.load() >= logLevel) {
		lock_guard<mutex> lock(g_logMutex);
		qDebug() << QString::fromStdString(msg);
	}
}

