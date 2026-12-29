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
#include "cleanerconfig.h"
#include <core/loghelper.h>
#include <QtCore>
#include <QDomDocument>
#include <QDomElement>

#define MODUS 0711

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#endif

#include <sstream>
#include <cstdlib>
#include <fstream>

#include <sys/types.h>
#include <sys/stat.h>

using namespace std;

CleanerConfig::CleanerConfig()
{
	// !!!! Revisionsnummer der Configdefaults !!!!!
	configRev = 10;

	// Pfad und Dateinamen setzen
#ifdef _WIN32
	const char *appDataPath = getenv("AppData");
	if (appDataPath && appDataPath[0] != 0)
	{
		configFileName = appDataPath;
	}
	else
	{
		const int MaxPathSize = 1024;
		char curDir[MaxPathSize + 1];
		curDir[0] = 0;
		_getcwd(curDir, MaxPathSize);
		curDir[MaxPathSize] = 0;
		configFileName = curDir;
		// Testen ob das Verzeichnis beschreibbar ist
		ofstream tmpFile;
		const char *tmpFileName = "pokerth_test.tmp";
		tmpFile.open((configFileName + "\\" + tmpFileName).c_str());
		if (tmpFile)
		{
			// Erfolgreich, Verzeichnis beschreibbar.
			// Datei wieder loeschen.
			tmpFile.close();
			remove((configFileName + "\\" + tmpFileName).c_str());
		}
		else
		{
			// Fehlgeschlagen, Verzeichnis nicht beschreibbar
			curDir[0] = 0;
			GetTempPathA(MaxPathSize, curDir);
			curDir[MaxPathSize] = 0;
			configFileName = curDir;
		}
	}
	// define app-dir
	configFileName += "\\pokerth\\";
	////define log-dir
	// 	logDir = configFileName;
	// 	logDir += "log-files\\";

	// create directories on first start of app
	mkdir(configFileName.c_str());
	// 	mkdir(logDir.c_str());

#else
	// define app-dir
	const char *homePath = getenv("XDG_CONFIG_HOME");
	if (homePath == nullptr)
	{
		homePath = getenv("HOME");
	}
	if (homePath)
	{
		configFileName = homePath;
		configFileName += "/.pokerth/";
		////define log-dir
		// 		logDir = configFileName;
		// 		logDir += "log-files/";
		// create directories on first start of app
		mkdir(configFileName.c_str(), MODUS);
		// 		mkdir(logDir.c_str(), MODUS);
	}
	else
	{
		qWarning("Neither XDG_CONFIG_HOME nor HOME is set. Using current directory.");
		configFileName = "./.pokerth/";
		mkdir(configFileName.c_str(), MODUS);
	}

#endif

	ostringstream tempIntToString;
	tempIntToString << configRev;

	configList.push_back(ConfigInfo("ConfigRevision", CONFIG_TYPE_INT, tempIntToString.str()));
	configList.push_back(ConfigInfo("Language", CONFIG_TYPE_STRING, getDefaultLanguage()));

	configList.push_back(ConfigInfo("HostAddress", CONFIG_TYPE_STRING, "0.0.0.0"));
	configList.push_back(ConfigInfo("DefaultListenPort", CONFIG_TYPE_INT, "4327"));
	configList.push_back(ConfigInfo("ClientAuthString", CONFIG_TYPE_STRING, ""));
	configList.push_back(ConfigInfo("ServerAuthString", CONFIG_TYPE_STRING, ""));

	configList.push_back(ConfigInfo("WarnLevelToKick", CONFIG_TYPE_INT, "2"));
	configList.push_back(ConfigInfo("TextFloodLevelToTrigger", CONFIG_TYPE_INT, "3"));
	configList.push_back(ConfigInfo("CapsFloodCapsNumberToTrigger", CONFIG_TYPE_INT, "10"));
	configList.push_back(ConfigInfo("LetterRepeatingNumberToTrigger", CONFIG_TYPE_INT, "10"));

	configList.push_back(ConfigInfo("KickNumberToBan", CONFIG_TYPE_INT, "2"));
	configList.push_back(ConfigInfo("SecondsToForgetAboutKick", CONFIG_TYPE_INT, "1800"));

	list<string> badWordsList;
	badWordsList.push_back("arsch");
	badWordsList.push_back("asshole");
	badWordsList.push_back("bastard");
	badWordsList.push_back("bitch");
	badWordsList.push_back("cunt");
	badWordsList.push_back(" dick ");
	badWordsList.push_back("drecksau");
	badWordsList.push_back(" fag ");
	badWordsList.push_back("fagget");
	badWordsList.push_back("fotze");
	badWordsList.push_back("fuker");
	badWordsList.push_back("fuck");
	badWordsList.push_back(" fuk ");
	badWordsList.push_back("gay");
	badWordsList.push_back("horny");
	badWordsList.push_back("hure");
	badWordsList.push_back("idiot");
	badWordsList.push_back("mistgeburt");
	badWordsList.push_back("missgeburt");
	badWordsList.push_back("motherfucker");
	badWordsList.push_back("nazi");
	badWordsList.push_back("nigga");
	badWordsList.push_back("nigger");
	badWordsList.push_back("nutte");
	badWordsList.push_back("ommak");
	badWordsList.push_back("penis");
	badWordsList.push_back("pussy");
	badWordsList.push_back("schlampe");
	badWordsList.push_back("schwanz");
	badWordsList.push_back("sex");
	badWordsList.push_back("shit");
	badWordsList.push_back("sieg heil");
	badWordsList.push_back("slut");
	badWordsList.push_back("suck");
	badWordsList.push_back("whore");
	configList.push_back(ConfigInfo("BadWordsList", CONFIG_TYPE_STRING_LIST, "BadWords", badWordsList));

	list<string> badWordsExceptionList;
	badWordsExceptionList.push_back("idiots end");
	badWordsExceptionList.push_back("all-in-idiot");
	badWordsExceptionList.push_back("all-in idiot");
	badWordsExceptionList.push_back("allin idiot");
	badWordsExceptionList.push_back("all in idiot");
	configList.push_back(ConfigInfo("BadWordsException", CONFIG_TYPE_STRING_LIST, "BadWordsException", badWordsExceptionList));

	list<string> urlStringsList;
	urlStringsList.push_back("http://");
	urlStringsList.push_back(".com");
	urlStringsList.push_back(".net");
	urlStringsList.push_back(".org");
	urlStringsList.push_back(".de");
	configList.push_back(ConfigInfo("UrlStringsList", CONFIG_TYPE_STRING_LIST, "UrlStrings", urlStringsList));

	list<string> urlExceptionStringsList;
	urlExceptionStringsList.push_back("http://www.esl.");
	urlExceptionStringsList.push_back("https://www.pokerth.net");
	urlExceptionStringsList.push_back("pokerth.net");
	configList.push_back(ConfigInfo("UrlExceptionStringsList", CONFIG_TYPE_STRING_LIST, "UrlExceptionStrings", urlExceptionStringsList));

	// fill tempList firstTime
	configBufferList = configList;

	configFileName += "cleanerconfig.xml";

	// Check if config file exists --> otherwise create it
	QDomDocument xmlDoc;
	QFile file(QString::fromStdString(configFileName));
	if (!file.open(QIODevice::ReadOnly) || !xmlDoc.setContent(&file))
	{
		file.close();
		myConfigState = NONEXISTING;
		updateConfig(myConfigState);
	}
	else
	{
		file.close();
		// Check if config revision is ok. Otherwise --> update()
		int tempRevision = 0;

		QDomElement confRevision = xmlDoc.documentElement().firstChildElement("Configuration").firstChildElement("ConfigRevision");
		if (!confRevision.isNull())
		{
			// confRevision->QueryIntAttribute("value", &tempRevision );
			tempRevision = static_cast<int>(confRevision.attribute("value").toInt());
		}

		if (tempRevision < configRev)
		{ /*delete()*/
			myConfigState = OLD;
			updateConfig(myConfigState);
		}
	}

	fillBuffer();
}

CleanerConfig::~CleanerConfig() noexcept
{
}

void CleanerConfig::fillBuffer()
{

	QDomDocument xmlDoc;
	QFile file(QString::fromStdString(configFileName));
	if (file.open(QIODevice::ReadOnly) && xmlDoc.setContent(&file))
	{
		file.close();

		for (size_t i = 0; i < configBufferList.size(); i++)
		{
			QDomElement conf = xmlDoc.documentElement().firstChildElement("Configuration").firstChildElement(QString::fromStdString(configList[i].name));
			if (!conf.isNull())
			{

				configBufferList[i].defaultValue = conf.attribute("value", "").toStdString();

				std::string tmpStr2 = conf.attribute("type").toStdString();
				if (!tmpStr2.empty() && tmpStr2 == "list") {
					list<string> tempStringList2;

					QDomNode n = conf.firstChild();
	while (!n.isNull()) {
		if (n.isElement()) {
			tempStringList2.push_back(n.toElement().attribute("value").toStdString());
		}
		n = n.nextSibling();
	}

					configBufferList[i].defaultListValue = tempStringList2;
				}
			}
		}
	}
}

void CleanerConfig::writeBuffer() const
{
	QDomDocument xmlDoc;
	QDomProcessingInstruction xmlVers = xmlDoc.createProcessingInstruction("xml", "version=\"1.0\" encoding='utf-8'");
	xmlDoc.appendChild(xmlVers);

	QDomElement root = xmlDoc.createElement("PokerTHCleaner");
	xmlDoc.appendChild(root);

	QDomElement config = xmlDoc.createElement("Configuration");
	root.appendChild(config);

	size_t i;

	for (i = 0; i < configBufferList.size(); i++)
	{
		QDomElement tmpElement = xmlDoc.createElement(QString::fromStdString(configBufferList[i].name));
		config.appendChild(tmpElement);
		tmpElement.setAttribute("value", QString::fromStdString(configBufferList[i].defaultValue));

		if (configBufferList[i].type == CONFIG_TYPE_INT_LIST || configBufferList[i].type == CONFIG_TYPE_STRING_LIST)
		{

			tmpElement.setAttribute("type", "list");
			list<string> tempList = configBufferList[i].defaultListValue;
			for (auto it = tempList.begin(); it != tempList.end(); ++it)
			{

				QDomElement tmpSubElement = xmlDoc.createElement(QString::fromStdString(configBufferList[i].name));
				tmpElement.appendChild(tmpSubElement);
				tmpSubElement.setAttribute("value", QString::fromStdString(*it));
			}
		}
	}

	QFile file(QString::fromStdString(configFileName));
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		qWarning("Failed to open file for writing.");
	}
	else
	{
		QTextStream stream(&file);
		stream << xmlDoc.toString();
	}
	file.close();
}

void CleanerConfig::updateConfig(ConfigState myConfigState)
{

	size_t i;

	if (myConfigState == NONEXISTING)
	{
		QDomDocument xmlDoc;
		QDomProcessingInstruction xmlVers = xmlDoc.createProcessingInstruction("xml", "version=\"1.0\" encoding='utf-8'");
		xmlDoc.appendChild(xmlVers);

		QDomElement root = xmlDoc.createElement("PokerTHCleaner");
		xmlDoc.appendChild(root);

		QDomElement config = xmlDoc.createElement("Configuration");
		root.appendChild(config);

		for (i = 0; i < configList.size(); i++)
		{
			QDomElement tmpElement = xmlDoc.createElement(QString::fromStdString(configList[i].name));
			config.appendChild(tmpElement);
			tmpElement.setAttribute("value", QString::fromStdString(configList[i].defaultValue));

			if (configList[i].type == CONFIG_TYPE_INT_LIST || configList[i].type == CONFIG_TYPE_STRING_LIST)
			{

				tmpElement.setAttribute("type", "list");
				list<string> tempList = configList[i].defaultListValue;
				for (auto it = tempList.begin(); it != tempList.end(); ++it)
				{

				QDomElement tmpSubElement = xmlDoc.createElement(QString::fromStdString(configList[i].name));
					tmpElement.appendChild(tmpSubElement);
					tmpSubElement.setAttribute("value", QString::fromStdString(*it));
				}
			}
		}

		QFile file(QString::fromStdString(configFileName));
		if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
		{
			qWarning("Failed to open file for writing.");
		}
		else
		{
			QTextStream stream(&file);
			stream << xmlDoc.toString();
		}
		file.close();
	}

	if (myConfigState == OLD)
	{
		QDomDocument oldDoc;
		QFile file(QString::fromStdString(configFileName));
		if (file.open(QIODevice::ReadOnly) && oldDoc.setContent(&file))
		{
			file.close();

			QDomDocument newDoc;

			QDomProcessingInstruction xmlVers = newDoc.createProcessingInstruction("xml", "version=\"1.0\" encoding='utf-8'");
			newDoc.appendChild(xmlVers);

			QDomElement root = newDoc.createElement("PokerTHCleaner");
			newDoc.appendChild(root);

			QDomElement config = newDoc.createElement("Configuration");
			root.appendChild(config);

			QDomElement confElement0 = newDoc.createElement("ConfigRevision");
			config.appendChild(confElement0);
			confElement0.setAttribute("value", configRev);

			for (i = 0; i < configList.size(); i++)
			{
				QDomElement oldConf = oldDoc.documentElement().firstChildElement("Configuration").firstChildElement(QString::fromStdString(configList[i].name));

				if (!oldConf.isNull())
				{

					if (configList[i].name != "ConfigRevision")
					{
						QDomElement tmpElement = newDoc.createElement(QString::fromStdString(configList[i].name));
						config.appendChild(tmpElement);

						std::string tmpStr1 = oldConf.attribute("value").toStdString();
						tmpElement.setAttribute("value", QString::fromStdString(tmpStr1));

						std::string tmpStr2 = oldConf.attribute("type").toStdString();
						if (!tmpStr2.empty() && tmpStr2 == "list")
						{
							list<string> tempStringList2;

							QDomElement oldConfList = oldDoc.documentElement().firstChildElement("Configuration").firstChildElement(QString::fromStdString(configList[i].name));

							for (QDomElement n = oldConfList.firstChildElement(); !n.isNull(); n = n.nextSiblingElement())
							{
								tempStringList2.push_back(n.attribute("value").toStdString());
							}

							tmpElement.setAttribute("type", "list");
							list<string> tempList = tempStringList2;
							for (auto it = tempList.begin(); it != tempList.end(); ++it)
							{
								QDomElement tmpSubElement = newDoc.createElement(QString::fromStdString(configList[i].name));
								tmpElement.appendChild(tmpSubElement);
								tmpSubElement.setAttribute("value", QString::fromStdString(*it));
							}
						}
					}
				}
				else
				{
					QDomElement tmpElement = newDoc.createElement(QString::fromStdString(configList[i].name));
					config.appendChild(tmpElement);
					tmpElement.setAttribute("value", QString::fromStdString(configList[i].defaultValue));

					if (configList[i].type == CONFIG_TYPE_INT_LIST || configList[i].type == CONFIG_TYPE_STRING_LIST)
					{

						tmpElement.setAttribute("type", "list");
						list<string> tempList = configList[i].defaultListValue;
						for (auto it = tempList.begin(); it != tempList.end(); ++it)
						{

							QDomElement tmpSubElement = newDoc.createElement(QString::fromStdString(configList[i].name));
							tmpElement.appendChild(tmpSubElement);
							tmpSubElement.setAttribute("value", QString::fromStdString(*it));
						}
					}
				}
			}
			// newDoc.SaveFile(configFileName);
			QFile file(QString::fromStdString(configFileName));
			if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
			{
				qWarning("Failed to open file for writing.");
			}
			else
			{
				QTextStream stream(&file);
				stream << newDoc.toString();
			}
			file.close();
		}
		else
		{
			qWarning("Cannot update config file: Unable to load configuration.");
		}
	}
}

string CleanerConfig::readConfigString(string varName) const
{

	size_t i;
	string tempString("");
	bool found = false;

	for (i = 0; i < configBufferList.size(); i++)
	{

		if (configBufferList[i].name == varName)
		{
			tempString = configBufferList[i].defaultValue;
			found = true;
		}
	}

	if (!found) {
		LOG_ERROR("CleanerConfig::readConfigString: variable not found: " << varName);
	}

	return tempString;
}

int CleanerConfig::readConfigInt(string varName) const
{

	size_t i;
	string tempString("");
	int tempInt = 0;
	bool found = false;

	for (i = 0; i < configBufferList.size(); i++)
	{

		if (configBufferList[i].name == varName)
		{
			tempString = configBufferList[i].defaultValue;
			found = true;
		}
	}

	if (!found || tempString.empty()) {
		LOG_ERROR("CleanerConfig::readConfigInt: variable not found or empty: " << varName);
		return 0;
	}

	istringstream isst(tempString);
	isst >> tempInt;
	if (isst.fail()) {
		LOG_ERROR("CleanerConfig::readConfigInt: failed to parse integer for: " << varName << " value: " << tempString);
		return 0;
	}
	// operator>> stops at the first non-digit, so trailing garbage ("2junk")
	// leaves eof() unset. Skip trailing whitespace before requiring eof(); this
	// accepts a valid padded value ("2 ") while rejecting real garbage.
	isst >> ws;
	if (!isst.eof()) {
		LOG_ERROR("CleanerConfig::readConfigInt: failed to parse integer for: " << varName << " value: " << tempString);
		return 0;
	}

	return tempInt;
}

list<string> CleanerConfig::readConfigStringList(string varName) const
{

	size_t i;
	list<string> tempStringList;
	bool found = false;

	for (i = 0; i < configBufferList.size(); i++)
	{

		if (configBufferList[i].name == varName)
		{
			tempStringList = configBufferList[i].defaultListValue;
			found = true;
		}
	}

	if (!found) {
		LOG_ERROR("CleanerConfig::readConfigStringList: variable not found: " << varName);
	}

	return tempStringList;
}

list<int> CleanerConfig::readConfigIntList(string varName) const
{

	size_t i;
	list<string> tempStringList;
	list<int> tempIntList;
	bool found = false;

	for (i = 0; i < configBufferList.size(); i++)
	{

		if (configBufferList[i].name == varName)
		{
			tempStringList = configBufferList[i].defaultListValue;
			found = true;
		}
	}

	if (!found) {
		LOG_ERROR("CleanerConfig::readConfigIntList: variable not found: " << varName);
	}

	istringstream isst;
	for (auto it = tempStringList.begin(); it != tempStringList.end(); ++it)
	{
		int tempInt = 0;
		isst.str(*it);
		isst >> tempInt;
		// operator>> stops at the first non-digit. Check fail() before
		// skipping whitespace (at eof(), ">> ws" sets failbit), then require
		// eof() so a padded value stays valid but real garbage ("2junk")
		// is rejected -- mirrors readConfigInt() above.
		if (isst.fail()) {
			LOG_ERROR("CleanerConfig::readConfigIntList: parse error for: " << varName << " value: " << *it);
			tempInt = 0;
		} else {
			isst >> ws;
			if (!isst.eof()) {
				LOG_ERROR("CleanerConfig::readConfigIntList: parse error for: " << varName << " value: " << *it);
				tempInt = 0;
			}
		}
		tempIntList.push_back(tempInt);
		isst.str("");
		isst.clear();
	}

	return tempIntList;
}

void CleanerConfig::writeConfigInt(string varName, int varCont)
{

	size_t i;
	ostringstream intToString;
	bool found = false;

	for (i = 0; i < configBufferList.size(); i++)
	{

		if (configBufferList[i].name == varName)
		{
			intToString << varCont;
			configBufferList[i].defaultValue = intToString.str();
			found = true;
		}
	}

	if (!found) {
		LOG_ERROR("CleanerConfig::writeConfigInt: variable not found: " << varName);
	}
}

void CleanerConfig::writeConfigIntList(string varName, list<int> varCont)
{

	size_t i;
	ostringstream intToString;
	list<string> stringList;
	bool found = false;

	for (i = 0; i < configBufferList.size(); i++)
	{

		if (configBufferList[i].name == varName)
		{
			for (auto it = varCont.begin(); it != varCont.end(); ++it)
			{

				intToString << (*it);
				stringList.push_back(intToString.str());
				intToString.str("");
				intToString.clear();
			}

			configBufferList[i].defaultListValue = stringList;
			found = true;
		}
	}

	if (!found) {
		LOG_ERROR("CleanerConfig::writeConfigIntList: variable not found: " << varName);
	}
}

void CleanerConfig::writeConfigStringList(string varName, list<string> varCont)
{

	size_t i;
	bool found = false;

	for (i = 0; i < configBufferList.size(); i++)
	{

		if (configBufferList[i].name == varName)
		{

			configBufferList[i].defaultListValue = varCont;
			found = true;
		}
	}

	if (!found) {
		LOG_ERROR("CleanerConfig::writeConfigStringList: variable not found: " << varName);
	}
}

void CleanerConfig::writeConfigString(string varName, string varCont)
{

	size_t i;
	bool found = false;
	for (i = 0; i < configBufferList.size(); i++)
	{
		if (configBufferList[i].name == varName)
		{
			configBufferList[i].defaultValue = varCont;
			found = true;
		}
	}

	if (!found) {
		LOG_ERROR("CleanerConfig::writeConfigString: variable not found: " << varName);
	}
}
std::string CleanerConfig::stringToUtf8(const std::string &myString)
{

	QString tmpString = QString::fromStdString(myString);
	QByteArray utf8Data = tmpString.toUtf8();
	std::string myUtf8String(utf8Data.constData());

	return myUtf8String;
}

std::string CleanerConfig::stringFromUtf8(const std::string &myString)
{
	QString tmpString = QString::fromUtf8(myString.c_str());

	return tmpString.toStdString();
}

std::string CleanerConfig::getDefaultLanguage()
{
	return QLocale::system().name().toStdString();
}
