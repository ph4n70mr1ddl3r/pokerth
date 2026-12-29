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

#include "localplayer.h"
#include "handinterface.h"
#include "tools.h"
#include "cardsvalue.h"
#include <configfile.h>
#include <core/loghelper.h>
#include "game_defs.h"

#include <vector>
#include <climits>
#include <algorithm>

using namespace std;

struct RoundData {
	int hand;
	double data[4];
};

static const RoundData PreflopValues[] = {
	{     0, { 0.392398, 0.276545, 0.212940, 0.178564 } },
	{    10, { 0.341141, 0.213735, 0.153802, 0.121123 } },
	{    11, { 0.374930, 0.252093, 0.194671, 0.161691 } },
	{    20, { 0.351826, 0.220031, 0.160432, 0.127509 } },
	{    21, { 0.385048, 0.260354, 0.200738, 0.167674 } },
	{    30, { 0.362845, 0.227411, 0.167515, 0.132691 } },
	{    31, { 0.393682, 0.265876, 0.207630, 0.172295 } },
	{    40, { 0.364174, 0.220155, 0.158920, 0.124233 } },
	{    41, { 0.395005, 0.261673, 0.199692, 0.165581 } },
	{    50, { 0.368042, 0.220327, 0.157511, 0.119645 } },
	{    51, { 0.403993, 0.258386, 0.197324, 0.159935 } },
	{    60, { 0.389178, 0.234286, 0.164548, 0.126870 } },
	{    61, { 0.418772, 0.270658, 0.204814, 0.167860 } },
	{    70, { 0.411282, 0.248507, 0.175819, 0.133796 } },
	{    71, { 0.441392, 0.285024, 0.216091, 0.174384 } },
	{    80, { 0.440480, 0.268060, 0.190030, 0.147938 } },
	{    81, { 0.467023, 0.302555, 0.231871, 0.188436 } },
	{    90, { 0.467598, 0.292983, 0.206409, 0.159414 } },
	{    91, { 0.492893, 0.327706, 0.247315, 0.200483 } },
	{   100, { 0.500946, 0.321231, 0.229723, 0.176626 } },
	{   101, { 0.523507, 0.354234, 0.266130, 0.216512 } },
	{   110, { 0.546298, 0.361122, 0.262676, 0.202235 } },
	{   111, { 0.564731, 0.391539, 0.300782, 0.241582 } },
	{   120, { 0.612210, 0.437722, 0.333962, 0.266613 } },
	{   121, { 0.631711, 0.466625, 0.370526, 0.302552 } },
	{  1010, { 0.425249, 0.294167, 0.227440, 0.189070 } },
	{  1020, { 0.368338, 0.236502, 0.175148, 0.141144 } },
	{  1021, { 0.398522, 0.274875, 0.213918, 0.181193 } },
	{  1030, { 0.380584, 0.244160, 0.183336, 0.148602 } },
	{  1031, { 0.411600, 0.280911, 0.221748, 0.185122 } },
	{  1040, { 0.379182, 0.238104, 0.174768, 0.138399 } },
	{  1041, { 0.410886, 0.274157, 0.214447, 0.178769 } },
	{  1050, { 0.388704, 0.236244, 0.169994, 0.133749 } },
	{  1051, { 0.416815, 0.269452, 0.210729, 0.172591 } },
	{  1060, { 0.396943, 0.237112, 0.169488, 0.130860 } },
	{  1061, { 0.425483, 0.274880, 0.208163, 0.171587 } },
	{  1070, { 0.421637, 0.255125, 0.181848, 0.138975 } },
	{  1071, { 0.447019, 0.291320, 0.219969, 0.180664 } },
	{  1080, { 0.448126, 0.274144, 0.196289, 0.151646 } },
	{  1081, { 0.473606, 0.310826, 0.235919, 0.190739 } },
	{  1090, { 0.478501, 0.298148, 0.212041, 0.163683 } },
	{  1091, { 0.504431, 0.333231, 0.251471, 0.204792 } },
	{  1100, { 0.510525, 0.327482, 0.234555, 0.180396 } },
	{  1101, { 0.532065, 0.360810, 0.270922, 0.220332 } },
	{  1110, { 0.553686, 0.367362, 0.268589, 0.207489 } },
	{  1111, { 0.576153, 0.400387, 0.303690, 0.247722 } },
	{  1120, { 0.621342, 0.446336, 0.343233, 0.273911 } },
	{  1121, { 0.637968, 0.474715, 0.373390, 0.310121 } },
	{  2020, { 0.458947, 0.313939, 0.242610, 0.200423 } },
	{  2030, { 0.398033, 0.259838, 0.198458, 0.161070 } },
	{  2031, { 0.425525, 0.293960, 0.235756, 0.199501 } },
	{  2040, { 0.397817, 0.255376, 0.190636, 0.154640 } },
	{  2041, { 0.425873, 0.292207, 0.228006, 0.194654 } },
	{  2050, { 0.405126, 0.253793, 0.186274, 0.148799 } },
	{  2051, { 0.434334, 0.290140, 0.224181, 0.187256 } },
	{  2060, { 0.415893, 0.254033, 0.183065, 0.144964 } },
	{  2061, { 0.442020, 0.289907, 0.223390, 0.183388 } },
	{  2070, { 0.431662, 0.261557, 0.186207, 0.143897 } },
	{  2071, { 0.458148, 0.295690, 0.221357, 0.182633 } },
	{  2080, { 0.458244, 0.283182, 0.202632, 0.158355 } },
	{  2081, { 0.485387, 0.317359, 0.244065, 0.197194 } },
	{  2090, { 0.486843, 0.305900, 0.219227, 0.169682 } },
	{  2091, { 0.509158, 0.336822, 0.255117, 0.209493 } },
	{  2100, { 0.520532, 0.334651, 0.241959, 0.186116 } },
	{  2101, { 0.544106, 0.367181, 0.277500, 0.224167 } },
	{  2110, { 0.562867, 0.376359, 0.275377, 0.213308 } },
	{  2111, { 0.583419, 0.408087, 0.311465, 0.251205 } },
	{  2120, { 0.631754, 0.455162, 0.349977, 0.281266 } },
	{  2121, { 0.647554, 0.478675, 0.382699, 0.318028 } },
	{  3030, { 0.491574, 0.334918, 0.260822, 0.215129 } },
	{  3040, { 0.415659, 0.266638, 0.203475, 0.168118 } },
	{  3041, { 0.440987, 0.306280, 0.241409, 0.206000 } },
	{  3050, { 0.420281, 0.269759, 0.202282, 0.163709 } },
	{  3051, { 0.446296, 0.302118, 0.239135, 0.202622 } },
	{  3060, { 0.434861, 0.270280, 0.199293, 0.158721 } },
	{  3061, { 0.457776, 0.306309, 0.238337, 0.200351 } },
	{  3070, { 0.445102, 0.275557, 0.201226, 0.157838 } },
	{  3071, { 0.471762, 0.310139, 0.239625, 0.197345 } },
	{  3080, { 0.468139, 0.289426, 0.208934, 0.162483 } },
	{  3081, { 0.491828, 0.325417, 0.244964, 0.199125 } },
	{  3090, { 0.499743, 0.313642, 0.227720, 0.176322 } },
	{  3091, { 0.521336, 0.347760, 0.262093, 0.214462 } },
	{  3100, { 0.534472, 0.344431, 0.248543, 0.193602 } },
	{  3101, { 0.553252, 0.374123, 0.284209, 0.232423 } },
	{  3110, { 0.573378, 0.384744, 0.283403, 0.220253 } },
	{  3111, { 0.588956, 0.415055, 0.318031, 0.259790 } },
	{  3120, { 0.641023, 0.464428, 0.359995, 0.290579 } },
	{  3121, { 0.657020, 0.489627, 0.389187, 0.322193 } },
	{  4040, { 0.516006, 0.359183, 0.277032, 0.228881 } },
	{  4050, { 0.435729, 0.282211, 0.212923, 0.174751 } },
	{  4051, { 0.462412, 0.313824, 0.249562, 0.212472 } },
	{  4060, { 0.447638, 0.285155, 0.212276, 0.172773 } },
	{  4061, { 0.470266, 0.319709, 0.250671, 0.208987 } },
	{  4070, { 0.460265, 0.288142, 0.213646, 0.171749 } },
	{  4071, { 0.487225, 0.324893, 0.250578, 0.208518 } },
	{  4080, { 0.482136, 0.303300, 0.219496, 0.173420 } },
	{  4081, { 0.502701, 0.334032, 0.255191, 0.211497 } },
	{  4090, { 0.504535, 0.319118, 0.230051, 0.180925 } },
	{  4091, { 0.530570, 0.355567, 0.265668, 0.219096 } },
	{  4100, { 0.539041, 0.348698, 0.254279, 0.198336 } },
	{  4101, { 0.560032, 0.381288, 0.289776, 0.233638 } },
	{  4110, { 0.582704, 0.393881, 0.290373, 0.226942 } },
	{  4111, { 0.598407, 0.422241, 0.321170, 0.263919 } },
	{  4120, { 0.642734, 0.464127, 0.357691, 0.287758 } },
	{  4121, { 0.659588, 0.488409, 0.390229, 0.321964 } },
	{  5050, { 0.549268, 0.382451, 0.297085, 0.244325 } },
	{  5060, { 0.461289, 0.298799, 0.224119, 0.184892 } },
	{  5061, { 0.485634, 0.330149, 0.263757, 0.223014 } },
	{  5070, { 0.473494, 0.303907, 0.228508, 0.183815 } },
	{  5071, { 0.499667, 0.340404, 0.266624, 0.219160 } },
	{  5080, { 0.497160, 0.318137, 0.235993, 0.189195 } },
	{  5081, { 0.519271, 0.346657, 0.273157, 0.225601 } },
	{  5090, { 0.519085, 0.333791, 0.244852, 0.193839 } },
	{  5091, { 0.545203, 0.363052, 0.280410, 0.228881 } },
	{  5100, { 0.548230, 0.359064, 0.263356, 0.204509 } },
	{  5101, { 0.565488, 0.387187, 0.295925, 0.242237 } },
	{  5110, { 0.591864, 0.402174, 0.298403, 0.235400 } },
	{  5111, { 0.608657, 0.431376, 0.331219, 0.269897 } },
	{  5120, { 0.652519, 0.476460, 0.368421, 0.296733 } },
	{  5121, { 0.666606, 0.497720, 0.396138, 0.331399 } },
	{  6060, { 0.572002, 0.405822, 0.316323, 0.263300 } },
	{  6070, { 0.490941, 0.317838, 0.241244, 0.198071 } },
	{  6071, { 0.511400, 0.351731, 0.277871, 0.233745 } },
	{  6080, { 0.513155, 0.333109, 0.251517, 0.203524 } },
	{  6081, { 0.534313, 0.364968, 0.284903, 0.239425 } },
	{  6090, { 0.535497, 0.351791, 0.262208, 0.209001 } },
	{  6091, { 0.555172, 0.379223, 0.294741, 0.242575 } },
	{  6100, { 0.564425, 0.375204, 0.277724, 0.220820 } },
	{  6101, { 0.585780, 0.404858, 0.309063, 0.255885 } },
	{  6110, { 0.601187, 0.412856, 0.307546, 0.243076 } },
	{  6111, { 0.619748, 0.439626, 0.340543, 0.278683 } },
	{  6120, { 0.663506, 0.484994, 0.379012, 0.308522 } },
	{  6121, { 0.672680, 0.508199, 0.406539, 0.338819 } },
	{  7070, { 0.602459, 0.432679, 0.339776, 0.280706 } },
	{  7080, { 0.525674, 0.349554, 0.266348, 0.218304 } },
	{  7081, { 0.546982, 0.380494, 0.299939, 0.252933 } },
	{  7090, { 0.550741, 0.367646, 0.277965, 0.224762 } },
	{  7091, { 0.570817, 0.396292, 0.308852, 0.257872 } },
	{  7100, { 0.578107, 0.392576, 0.296196, 0.237797 } },
	{  7101, { 0.597385, 0.417610, 0.325814, 0.269943 } },
	{  7110, { 0.616725, 0.429318, 0.326413, 0.260805 } },
	{  7111, { 0.633622, 0.455894, 0.358718, 0.295226 } },
	{  7120, { 0.673638, 0.496498, 0.389773, 0.317947 } },
	{  7121, { 0.685843, 0.518038, 0.416296, 0.347696 } },
	{  8080, { 0.633155, 0.462777, 0.368277, 0.305162 } },
	{  8090, { 0.569903, 0.386443, 0.299307, 0.246643 } },
	{  8091, { 0.582209, 0.415800, 0.328378, 0.277974 } },
	{  8100, { 0.597204, 0.413220, 0.317080, 0.258892 } },
	{  8101, { 0.612997, 0.437354, 0.344853, 0.288854 } },
	{  8110, { 0.632288, 0.447764, 0.345514, 0.281554 } },
	{  8111, { 0.651514, 0.473083, 0.372330, 0.311285 } },
	{  8120, { 0.689345, 0.516179, 0.410605, 0.339648 } },
	{  8121, { 0.700118, 0.537866, 0.439058, 0.369618 } },
	{  9090, { 0.660660, 0.495556, 0.396267, 0.332142 } },
	{  9100, { 0.606741, 0.425296, 0.327092, 0.266201 } },
	{  9101, { 0.626335, 0.449237, 0.357001, 0.298544 } },
	{  9110, { 0.645998, 0.460582, 0.357830, 0.289691 } },
	{  9111, { 0.657509, 0.486536, 0.383815, 0.322174 } },
	{  9120, { 0.699304, 0.529890, 0.420874, 0.350739 } },
	{  9121, { 0.711152, 0.550163, 0.444167, 0.379029 } },
	{ 10100, { 0.698831, 0.534374, 0.436462, 0.369034 } },
	{ 10110, { 0.660376, 0.479650, 0.373328, 0.304814 } },
	{ 10111, { 0.677518, 0.502799, 0.401653, 0.334030 } },
	{ 10120, { 0.718249, 0.550870, 0.440722, 0.365350 } },
	{ 10121, { 0.732486, 0.566302, 0.463868, 0.391412 } },
	{ 11110, { 0.757306, 0.604317, 0.501322, 0.428978 } },
	{ 11120, { 0.745230, 0.580949, 0.472283, 0.393985 } },
	{ 11121, { 0.754219, 0.599772, 0.495033, 0.416241 } },
	{ 12120, { 0.855608, 0.736617, 0.642366, 0.562044 } }
};

LocalPlayer::LocalPlayer(ConfigFile *c, int id, unsigned uniqueId, PlayerType type, std::string name, std::string avatar, int sC, bool aS, bool sotS, int mB)
	: PlayerInterface(), myConfig(c), currentHand(nullptr), myID(id), myUniqueID(uniqueId), myType(type), myName(name), myAvatar(avatar),
	  myDude(0), myDude4(0), myCardsValueInt(0), myOdds(-1.0), logHoleCardsDone(false), myCash(sC), mySet(0), myLastRelativeSet(0), myAction(PLAYER_ACTION_NONE),
	  myButton(mB), myActiveStatus(aS), myStayOnTableStatus(sotS), myTurn(false), myCardsFlip(false), myRoundStartCash(0), myLastMoneyWon(0),
	  mySBluff(0), mySBluffStatus(false), myActionTimeoutCounter(0), myIsSessionActive(false), myIsKicked(false), myIsMuted(false)
{

	// !!!!!!!!!!!!!!!!!!!!!!!! testing !!!!!!!!!!!!!!!!!!!!!!!!
	////////////////////////////

	int i = 0;

	// Assign Dude
	Tools::GetRand(3, 5, 1, &myDude);

	// Assign Dude4
	const int interval = 7;
	const int count = 4;

	std::vector<int> tempArray(count);
	Tools::GetRand(0, 2*interval, count, tempArray.data());
	for(i=0; i<count; i++) {
		myDude4 += tempArray[i];
	}
	myDude4 = (myDude4/count)-interval;

	////////////////////////////

}


LocalPlayer::~LocalPlayer() noexcept
{
}


void LocalPlayer::setHand(HandInterface* br)
{
	currentHand = br;
}


void LocalPlayer::action()
{
	if (!currentHand) return;

	switch(currentHand->getCurrentRound()) {
	case 0: {

		if(myConfig->readConfigInt("EngineVersion")) {
			int oldSet = mySet;
			preflopEngine3();
			myLastRelativeSet = mySet - oldSet;
		}
		else {
			int oldSet = mySet;
			preflopEngine();
			myLastRelativeSet = mySet - oldSet;
		}

		currentHand->getBoard()->collectSets();
		currentHand->getGuiInterface()->refreshPot();

	}
	break;
	case 1: {

		if(myConfig->readConfigInt("EngineVersion")) {
			int oldSet = mySet;
			flopEngine3();
			myLastRelativeSet = mySet - oldSet;
		}
		else {
			int oldSet = mySet;
			flopEngine();
			myLastRelativeSet = mySet - oldSet;
		}

		currentHand->getBoard()->collectSets();
		currentHand->getGuiInterface()->refreshPot();

	}
	break;
	case 2: {

		if(myConfig->readConfigInt("EngineVersion")) {
			int oldSet = mySet;
			turnEngine3();
			myLastRelativeSet = mySet - oldSet;
		}
		else {
			int oldSet = mySet;
			turnEngine();
			myLastRelativeSet = mySet - oldSet;
		}

		currentHand->getBoard()->collectSets();
		currentHand->getGuiInterface()->refreshPot();

	}
	break;
	case 3: {

		if(myConfig->readConfigInt("EngineVersion")) {
			int oldSet = mySet;
			riverEngine3();
			myLastRelativeSet = mySet - oldSet;
		}
		else {
			int oldSet = mySet;
			riverEngine();
			myLastRelativeSet = mySet - oldSet;
		}

		currentHand->getBoard()->collectSets();
		currentHand->getGuiInterface()->refreshPot();

	}
	break;
	default: {
	}
	}

	myTurn = false;

	//set that i was the last active player. need this for unhighlighting groupbox
	currentHand->setPreviousPlayerID(myUniqueID);

	currentHand->getGuiInterface()->logPlayerActionMsg(myName, myAction, myLastRelativeSet);
	currentHand->getGuiInterface()->nextPlayerAnimation();

}

/// @brief Check if a player's action (call/bet/raise) is valid given their current state.
///        Validates the action against the player's available cash (myCash), chips already set (mySet),
///        and the current highest bet (highestSet).
///
/// @param targetAction The action to validate (PLAYER_ACTION_CALL, PLAYER_ACTION_BET, PLAYER_ACTION_RAISE, etc.)
/// @param targetBet    The bet amount for the action
/// @param highestSet   The current highest bet in the hand
/// @param minimumRaise The minimum raise amount required
/// @param smallBlind   The small blind amount (used for bet validation)
/// @return 0 if the action is valid, 1 if invalid
/// @note Validation rules:
///       - CALL requires the exact call amount, or a zero-amount call when
///         mySet >= highestSet; a positive amount with mySet >= highestSet
///         would be an unvalidated raise and is rejected.
///       - BET is only valid when highestSet == 0, affordable, and at least
///         2 * smallBlind.
///       - RAISE must be affordable, meet minimumRaise, and exceed highestSet.
///       - ALLIN must commit all remaining cash (or be a no-op when myCash is
///         zero and mySet already covers highestSet).
int LocalPlayer::checkMyAction(int targetAction, int targetBet, int highestSet, int minimumRaise, int smallBlind)
{

	switch(targetAction) {
	case PLAYER_ACTION_FOLD: {
		return 0;
	}
	break;
	case PLAYER_ACTION_CHECK: {
		if(getMySet() >= highestSet) {
			return 0;
		}
		return 1;
	}
	break;
	case PLAYER_ACTION_CALL: {
		if(getMySet() >= highestSet) {
			// Already covered the highest set: a zero-amount call (e.g. the big
			// blind checking) is valid, but any positive amount would be an
			// unvalidated raise.
			return targetBet == 0 ? 0 : 1;
		}
		if(getMyCash() <= 0 || targetBet < 0) {
			return 1;
		}
		const int toCall = highestSet - getMySet();
		if(targetBet == toCall && targetBet <= getMyCash()) {
			return 0;
		}
		return 1;
	}
	break;
	case PLAYER_ACTION_BET: {
		// An opening bet is only valid when nobody has bet yet this round, the
		// amount is affordable, and it meets the minimum bet of 2 * smallBlind.
		if(highestSet != 0) {
			return 1;
		}
		if(targetBet <= 0 || targetBet > getMyCash()) {
			return 1;
		}
		if(smallBlind > 0 && targetBet < 2 * smallBlind) {
			return 1;
		}
		return 0;
	}
	break;
	case PLAYER_ACTION_RAISE: {
		if(highestSet <= 0 || getMyCash() <= 0) {
			return 1;
		}
		if(targetBet <= 0 || targetBet > getMyCash()) {
			return 1;
		}
		// The resulting set must exceed highestSet by at least minimumRaise.
		const int newSet = getMySet() + targetBet;
		if(newSet <= highestSet || newSet - highestSet < minimumRaise) {
			return 1;
		}
		return 0;
	}
	break;
	case PLAYER_ACTION_ALLIN: {
		if(getMyCash() <= 0) {
			// With no cash left, all-in is only a no-op if the set already
			// covers the highest set.
			return getMySet() >= highestSet ? 0 : 1;
		}
		return targetBet == getMyCash() ? 0 : 1;
	}
	break;
	default: {

	}
	}

	return 1;

}

void LocalPlayer::preflopEngine()
{

	int bet = 0;
	int raise = 0;
	int cBluff = 0;
	int oldMySet = mySet;
	PlayerListConstIterator it_c;

	// Temporary: preflopValue and flopValue not yet adjusted for six and seven players
	int players = static_cast<int>(currentHand->getActivePlayerList()->size());
	if(players > 5) players = 5;
	// paranoia - ensure valid bounds for array access
	if(players < 2) players = 2;

	// Read myOdds
	calcMyOdds();

	// Set levels + Dude + number of opponents
	// 1. Fold -- Call
	myNiveau[0] = 43 + myDude4 - 6*(players - 2);
	// 3. Call -- Raise
	myNiveau[2] = 54 + myDude4 - 7*(players - 2);

	// Own possible highestSet
	int individualHighestSet = currentHand->getCurrentBeRo()->getHighestSet();
	if(individualHighestSet > myCash) individualHighestSet = myCash;

	if(individualHighestSet > 0) {
		// Ratio Set / Cash for call
		if(myCash/individualHighestSet >= 25) {
			myNiveau[0] += (25-myCash/individualHighestSet)/10;
		} else {
			myNiveau[0] += (25-myCash/individualHighestSet)/3;
		}

		// Ratio Set / Cash for raise
		if(myCash/individualHighestSet < 11) {
			myNiveau[2] += (21-myCash/individualHighestSet)/2;
		}
	}


	//	count number of active human players
	size_t countHumanPlayers = 0;
	for(const auto& player : *currentHand->getActivePlayerList()) {
		if(player->getMyType() == PLAYER_TYPE_HUMAN) {
			countHumanPlayers++;
		}
	}
	if(countHumanPlayers) {
		// local or network games and only one human player is active --> set aggValue
		if(countHumanPlayers == 1) {

			for(const auto& player : *currentHand->getActivePlayerList()) {
				if(player->getMyType() == PLAYER_TYPE_HUMAN &&  player->getMyAction() != PLAYER_ACTION_FOLD && player->getMyAction() != PLAYER_ACTION_NONE) {
					size_t activePlayerCount = currentHand->getActivePlayerList()->size();
					int aggValue = static_cast<int>((( player->getMyAggressive()*1.0)/7.0 - 1.0/(activePlayerCount > 0 ? activePlayerCount : 1))*21.0);
					myNiveau[0] -= aggValue;
					myNiveau[2] -= aggValue;
				}
			}
			// network game
		} else {
			myNiveau[0] -= 3;
			myNiveau[2] -= 3;
		}
	}


	// Generate Check-Bluff
	Tools::GetRand(1, 100, 1, &cBluff);

	// aktive oder passivie Situation ? -> im preflop nur passiv

	// raise (at high level)
	if(myOdds >= myNiveau[2]) {

		// Prevent raise-loop -> i.e. either call or all-in with a super hand
		if(currentHand->getCurrentBeRo()->getHighestSet() >= 12*currentHand->getSmallBlind()) {
			// all in
			if(myOdds >= myNiveau[2] + 8) {
				raise = myCash;
				myAction = PLAYER_ACTION_RAISE;
			}
			// just call
			else {
				// all in on close call
				if(myCash-currentHand->getCurrentBeRo()->getHighestSet() <= (myCash*1)/5) {
					raise = myCash;
					myAction = PLAYER_ACTION_RAISE;
				} else {
					myAction = PLAYER_ACTION_CALL;
				}
			}

			// Standard-Raise-Routine
		} else {
			// Determine raise amount
			raise = ((static_cast<int>(myOdds)-myNiveau[2])/2)*2*currentHand->getSmallBlind();
			// All-in with few chips or close raise
			if((myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6) || (raise >= (myCash*4)/5)) {
				raise = myCash;
			}
			myAction = PLAYER_ACTION_RAISE;
		}

		// Test cBluff --> call (or check) instead of raise
		if(cBluff > 90) {
			myAction = PLAYER_ACTION_CALL;
			// bigBlind --> check
			if(myButton == BUTTON_BIG_BLIND && mySet == currentHand->getCurrentBeRo()->getHighestSet()) myAction = PLAYER_ACTION_CHECK;
		}
		if(cBluff > 80 && myOdds >= myNiveau[2] + 4) {
			myAction = PLAYER_ACTION_CALL;
			// bigBlind --> check
			if(myButton == BUTTON_BIG_BLIND && mySet == currentHand->getCurrentBeRo()->getHighestSet()) myAction = PLAYER_ACTION_CHECK;
		}
		if(cBluff > 70 && myOdds >= myNiveau[2] + 8) {
			myAction = PLAYER_ACTION_CALL;
			// bigBlind --> check
			if(myButton == BUTTON_BIG_BLIND && mySet == currentHand->getCurrentBeRo()->getHighestSet()) myAction = PLAYER_ACTION_CHECK;
		}
		if(cBluff > 60 && myOdds >= myNiveau[2] + 12) {
			myAction = PLAYER_ACTION_CALL;
			// bigBlind --> check
			if(myButton == BUTTON_BIG_BLIND && mySet == currentHand->getCurrentBeRo()->getHighestSet()) myAction = PLAYER_ACTION_CHECK;
		}

	} else {
		// call
		if(myOdds >= myNiveau[0] || (mySet >= currentHand->getCurrentBeRo()->getHighestSet()/2 && myOdds >= myNiveau[0]-8)) {
			// bigBlind --> check
			if(myButton == BUTTON_BIG_BLIND && mySet == currentHand->getCurrentBeRo()->getHighestSet()) myAction = PLAYER_ACTION_CHECK;
			else {
				// all in on close call
				if(myCash-currentHand->getCurrentBeRo()->getHighestSet() <= (myCash*1)/5) {
					raise = myCash;
					myAction = PLAYER_ACTION_RAISE;
				} else {
					myAction = PLAYER_ACTION_CALL;
				}
			}
		}
		// fold
		else {
			// bigBlind -> check
			if(myButton == BUTTON_BIG_BLIND && mySet == currentHand->getCurrentBeRo()->getHighestSet()) myAction = PLAYER_ACTION_CHECK;
			else myAction = PLAYER_ACTION_FOLD;
		}
}

//

	// Test mySBluff --> raise instead of call or fold
	int activePlayerCount = static_cast<int>(currentHand->getActivePlayerList()->size());
	int bluffThreshold = (activePlayerCount > 2) ? 100/((activePlayerCount-2)*6)+3 : INT_MAX;
	if(((mySBluff < bluffThreshold) && myOdds < myNiveau[2] && currentHand->getCurrentBeRo()->getHighestSet() == 2*currentHand->getSmallBlind() && !mySBluffStatus) || mySBluffStatus) {

		mySBluffStatus = true;

		// Opponents also raise -> call
		if(currentHand->getCurrentBeRo()->getHighestSet() >= 4*currentHand->getSmallBlind()) {
			// all in on close call
			if(myCash-currentHand->getCurrentBeRo()->getHighestSet() <= (myCash*1)/6) {
				raise = myCash;
				myAction = PLAYER_ACTION_RAISE;
			} else {
				myAction = PLAYER_ACTION_CALL;
				// bigBlind --> check
				if(myButton == BUTTON_BIG_BLIND && mySet == currentHand->getCurrentBeRo()->getHighestSet()) myAction = PLAYER_ACTION_CHECK;
			}
		}
		// Standard-Raise-Routine
		else {
			// Determine raise amount
			raise = (mySBluff/(8-min(7,static_cast<int>(currentHand->getActivePlayerList()->size()))))*currentHand->getSmallBlind();
			// All-in with few chips or close raise
			if((myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6) || (raise >= (myCash*4)/5)) {
				raise = myCash;
			}
			myAction = PLAYER_ACTION_RAISE;
		}

		// Extremely high opponent bet -> end bluff
		if((currentHand->getCurrentBeRo()->getHighestSet() >= 12*currentHand->getSmallBlind() && myOdds < myNiveau[0]) || (currentHand->getCurrentBeRo()->getHighestSet() >= 20*currentHand->getSmallBlind() && myOdds < myNiveau[2])) {
			myAction = PLAYER_ACTION_FOLD;
		}


	}


evaluation(bet, raise);
	myCash = std::max(0, myCash);
	myLastRelativeSet = mySet - oldMySet;
}

void LocalPlayer::flopEngine()
{
	int raise = 0;
	int bet = 0;
	int cBluff = 0;
	int pBluff = 0;
	int randVal = 0;
	PlayerListConstIterator it_c;

	// Temporary: preflopValue and flopValue not yet adjusted
	int players = static_cast<int>(currentHand->getActivePlayerList()->size());
	if(players > 5) players = 5;
	// paranoia - ensure valid bounds for array access
	if(players < 2) players = 2;

	calcMyOdds();

	// Set levels + Dude + number of opponents
	// 1. Fold -- Call
	myNiveau[0] = 53 + myDude4 - 6*(players - 2);
	// 2. Check -- Bet
	myNiveau[1] = 56 + myDude4 - 6*(players - 2);
	// 3. Call -- Raise
	myNiveau[2] = 69 + myDude4 - 7*(players - 2);

	// Own possible highestSet
	int individualHighestSet = currentHand->getCurrentBeRo()->getHighestSet();
	if(individualHighestSet > myCash) individualHighestSet = myCash;


	// count number of active human players
	size_t countHumanPlayers = 0;
	for(it_c=currentHand->getActivePlayerList()->begin(); it_c!=currentHand->getActivePlayerList()->end(); ++it_c) {
		if((*it_c)->getMyType() == PLAYER_TYPE_HUMAN) {
			countHumanPlayers++;
		}
	}
	if(countHumanPlayers) {
		// local or network game and only one human player is active --> set aggValue
		if(countHumanPlayers == 1) {

			for(it_c=currentHand->getActivePlayerList()->begin(); it_c!=currentHand->getActivePlayerList()->end(); ++it_c) {
				if((*it_c)->getMyType() == PLAYER_TYPE_HUMAN &&  (*it_c)->getMyAction() != PLAYER_ACTION_FOLD && (*it_c)->getMyAction() != PLAYER_ACTION_NONE) {
					int aggValue = static_cast<int>((( (*it_c)->getMyAggressive()*1.0)/7.0 - 1.0/(currentHand->getActivePlayerList()->size() > 0 ? currentHand->getActivePlayerList()->size() : 1))*21.0);
					myNiveau[0] -= aggValue;
					myNiveau[1] -= aggValue;
					myNiveau[2] -= aggValue;
				}
			}
			// network game
		} else {
			myNiveau[0] -= 3;
			myNiveau[1] -= 3;
			myNiveau[2] -= 3;
		}
	}


	// Generate Check-Bluff
	Tools::GetRand(1, 100, 1, &cBluff);

	// Active or passive?
	if(currentHand->getCurrentBeRo()->getHighestSet() > 0 && individualHighestSet > 0) {

		// Ratio Set / Cash for call
		if(myCash/individualHighestSet >= 25) {
			myNiveau[0] += (25-myCash/individualHighestSet)/20;
		} else {
			myNiveau[0] += (25-myCash/individualHighestSet)/2;
		}

		// Ratio Set / Cash for raise
		if(myCash/individualHighestSet < 11) {
			myNiveau[2] += (21-myCash/individualHighestSet)/2;
		}

		// raise (at high level)
		if(myOdds >= myNiveau[2]) {

			// Prevent raise-loop -> i.e. either call or all-in with a super hand
			if(currentHand->getCurrentBeRo()->getHighestSet() >= 12*currentHand->getSmallBlind()) {
				// all in
				if(myOdds >= myNiveau[2] + 15) {
					raise = myCash;
					myAction = PLAYER_ACTION_RAISE;
				}
				// just call
				else {
					// all in on close call
					if(myCash-currentHand->getCurrentBeRo()->getHighestSet() <= (myCash*1)/5) {
						raise = myCash;
						myAction = PLAYER_ACTION_RAISE;
					} else {
						myAction = PLAYER_ACTION_CALL;
					}
				}

				// Standard-Raise-Routine
			} else {
				// Determine raise amount
				raise = ((static_cast<int>(myOdds)-myNiveau[2])/5)*2*currentHand->getSmallBlind();
				// All-in with few chips or close raise
				if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6 || raise >= (myCash*4.0)/5.0) {
					raise = myCash;
				}
				myAction = PLAYER_ACTION_RAISE;
			}

			// Test cBluff --> call instead of raise
			if(cBluff > 90) myAction = PLAYER_ACTION_CALL;
			if(cBluff > 80 && myOdds >= myNiveau[2] + 4) myAction = PLAYER_ACTION_CALL;
			if(cBluff > 70 && myOdds >= myNiveau[2] + 8) myAction = PLAYER_ACTION_CALL;
			if(cBluff > 60 && myOdds >= myNiveau[2] + 12) myAction = PLAYER_ACTION_CALL;

		} else {
			// call -> above niveau0, already bet in flop, already bet overall
			if(myOdds >= myNiveau[0] || (mySet >= currentHand->getCurrentBeRo()->getHighestSet()/2 && myOdds >= myNiveau[0]-5) || (myRoundStartCash-myCash > individualHighestSet && myOdds >= myNiveau[0]-3)) {
				// all in on close call
				if(currentHand->getCurrentBeRo()->getHighestSet() > (myCash*3.0)/4.0) {
					raise = myCash;
					myAction = PLAYER_ACTION_RAISE;
				} else myAction = PLAYER_ACTION_CALL;
			}
			// fold
			else {
				myAction = PLAYER_ACTION_FOLD;
			}
		}
	} else {
		// bet
		if(myOdds >= myNiveau[1]) {
			bet = ((static_cast<int>(myOdds)-myNiveau[1])/8)*2*currentHand->getSmallBlind();
			// bet too small
			if(bet == 0) {
				bet = 2*currentHand->getSmallBlind();
			}
			// All-in with few chips
			if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6) {
				bet = myCash;
			}
			// All-in on close bet
			if(bet > (myCash*4.0)/5.0) {
				bet = myCash;
			}
			myAction = PLAYER_ACTION_BET;

			// Test cBluff --> check instead of bet
			if(cBluff > 80) myAction = PLAYER_ACTION_CHECK;
			if(cBluff > 70 && myOdds >= myNiveau[1] + 4) myAction = PLAYER_ACTION_CHECK;
			if(cBluff > 60 && myOdds >= myNiveau[1] + 8) myAction = PLAYER_ACTION_CHECK;
			if(cBluff > 50 && myOdds >= myNiveau[1] + 12) myAction = PLAYER_ACTION_CHECK;
		}
		// check
		else {
			myAction = PLAYER_ACTION_CHECK;
			// Position
			if(myButton == 1) {
				// Generate Position-Bluff
				Tools::GetRand(1, 100, 1, &pBluff);
				if(pBluff <= 16) {
					bet = (pBluff/4)*2*currentHand->getSmallBlind();
					// bet too small
					if(bet == 0) {
						bet = 2*currentHand->getSmallBlind();
					}
					// All-in with few chips
					if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6) {
						bet = myCash;
					}
					// All-in on close bet
					if(bet > (myCash*4.0)/5.0) {
						bet = myCash;
					}
					myAction = PLAYER_ACTION_BET;
				}
			}
		}

	}

	// auf mySBluffStatus testen --> raise statt call und bet statt check

	// Active or passive?
	if(currentHand->getCurrentBeRo()->getHighestSet() > 0) {

		if(mySBluffStatus && myOdds < myNiveau[2]) {


			// Opponents bet -> call
			if(currentHand->getCurrentBeRo()->getHighestSet() >= 4*currentHand->getSmallBlind()) {
				myAction = PLAYER_ACTION_CALL;
			}
			// Standard-Raise-Routine
			else {
				// Determine raise amount
				Tools::GetRand(1, 8, 1, &randVal);
				raise = randVal*currentHand->getSmallBlind();
				// raise amount too small -> at least standard raise
				// 				if(raise < currentHand->getCurrentBeRo()->getHighestSet()) {
				// 					raise = currentHand->getCurrentBeRo()->getHighestSet();
				// 				}
				// All-in with few chips or close raise
				if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6 || raise >= (myCash*4)/5) {
					raise = myCash;
				}
				myAction = PLAYER_ACTION_RAISE;
			}

			// extrem hoher set der gegner -> bluff beenden
			if(currentHand->getCurrentBeRo()->getHighestSet() >= 10*currentHand->getSmallBlind()) {
				myAction = PLAYER_ACTION_FOLD;
			}
		}
	} else {
		if(mySBluffStatus && myOdds < myNiveau[1]) {


			Tools::GetRand(1, 8, 1, &randVal);
			bet = randVal*currentHand->getSmallBlind();
			// bet too small
			if(bet < 2*currentHand->getSmallBlind()) {
				bet = 2*currentHand->getSmallBlind();
			}
			// All-in with few chips
			if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6) {
				bet = myCash;
			}
			// All-in on close bet
			if(bet > (myCash*4.0)/5.0) {
				bet = myCash;
			}
			myAction = PLAYER_ACTION_BET;
		}

	}


	// minimum raise setting and resetting
	//        if(myAction == 5) {
	//
	//                if(raise < currentHand->getCurrentBeRo()->getMinimumRaise()) {
	//                        raise = currentHand->getCurrentBeRo()->getMinimumRaise();
	//                }
	//                currentHand->getCurrentBeRo()->setMinimumRaise(raise);
	//
	//        }
	//
	//        if(myAction == 4) { currentHand->getCurrentBeRo()->setMinimumRaise(bet); }

	evaluation(bet, raise);


}


void LocalPlayer::turnEngine()
{

	// 		int tempArray[6];
	// 		int boardCards[5];

	// 		for(i=0; i<2; i++) tempArray[i] = myCards[i];
	// 		currentBoard->getMyCards(boardCards);
	// 		for(i=0; i<4; i++) tempArray[2+i] = boardCards[i];


	int raise = 0;
	int bet = 0;
	int cBluff = 0;
	int pBluff = 0;
	int randVal = 0;
	PlayerListConstIterator it_c;

	calcMyOdds();

	// Set levels + Dude + number of opponents
	// 1. Fold -- Call
	myNiveau[0] = 53 + myDude4/* - 6*(currentHand->getActivePlayerList().size() - 2)*/;
	// 2. Check -- Bet
	myNiveau[1] = 56 + myDude4/* - 6*(currentHand->getActivePlayerList().size() - 2)*/;
	// 3. Call -- Raise
	myNiveau[2] = 69 + myDude4/* - 6*(currentHand->getActivePlayerList().size() - 2)*/;

	// count number of active human players
	size_t countHumanPlayers = 0;
	for(it_c=currentHand->getActivePlayerList()->begin(); it_c!=currentHand->getActivePlayerList()->end(); ++it_c) {
		if((*it_c)->getMyType() == PLAYER_TYPE_HUMAN) {
			countHumanPlayers++;
		}
	}
	if(countHumanPlayers) {
		// local or network game and only one human player is active --> set aggValue
		if(countHumanPlayers == 1) {

			for(it_c=currentHand->getActivePlayerList()->begin(); it_c!=currentHand->getActivePlayerList()->end(); ++it_c) {
				if((*it_c)->getMyType() == PLAYER_TYPE_HUMAN &&  (*it_c)->getMyAction() != PLAYER_ACTION_FOLD && (*it_c)->getMyAction() != PLAYER_ACTION_NONE) {
					int aggValue = static_cast<int>((( (*it_c)->getMyAggressive()*1.0)/7.0 - 1.0/(currentHand->getActivePlayerList()->size() > 0 ? currentHand->getActivePlayerList()->size() : 1))*21.0);
					myNiveau[0] -= aggValue;
					myNiveau[1] -= aggValue;
					myNiveau[2] -= aggValue;
				}
			}
			// network game
		} else {
			myNiveau[0] -= 3;
			myNiveau[1] -= 3;
			myNiveau[2] -= 3;
		}
	}


	// Determine own possible highestSet
	int individualHighestSet = currentHand->getCurrentBeRo()->getHighestSet();
	if(individualHighestSet > myCash) individualHighestSet = myCash;

	// Generate Check-Bluff
	Tools::GetRand(1, 100, 1, &cBluff);

	// Active or passive?
	if(currentHand->getCurrentBeRo()->getHighestSet() > 0 && individualHighestSet > 0) {

		//		Ratio of set / cash
		if(myCash/individualHighestSet >= 25) {
			myNiveau[0] += (25-myCash/individualHighestSet)/10;
		} else {
			myNiveau[0] += (25-myCash/individualHighestSet)/2;
		}

		// Ratio of set / cash for raise
		if(myCash/individualHighestSet < 11) {
			myNiveau[2] += (21-myCash/individualHighestSet)/2;
		}

		// raise (at high level)
		if(myOdds >= myNiveau[2]) {

			// raise-loop unterbinden -> d.h. entweder call oder bei superblatt all in
			if(currentHand->getCurrentBeRo()->getHighestSet() >= 12*currentHand->getSmallBlind()) {
				// all in
				if(myOdds >= myNiveau[2] + 15) {
					raise = myCash;
					myAction = PLAYER_ACTION_RAISE;
				}
				// just call
				else {
					// all in on close call
					if(myCash-currentHand->getCurrentBeRo()->getHighestSet() <= (myCash*1)/5) {
						raise = myCash;
						myAction = PLAYER_ACTION_RAISE;
					} else {
						myAction = PLAYER_ACTION_CALL;
					}
				}

				// Standard-Raise-Routine
			} else {
				// Determine raise amount
				raise = ((static_cast<int>(myOdds)-myNiveau[2])/4)*2*currentHand->getSmallBlind();
				// raise amount too small -> at least standard raise
				// 				if(raise < currentHand->getCurrentBeRo()->getHighestSet()) {
				// 					raise = currentHand->getCurrentBeRo()->getHighestSet();
				// 				}
				// All-in with few chips or close raise
				if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6 || raise >= (myCash*4.0)/5.0) {
					raise = myCash;
				}
				myAction = PLAYER_ACTION_RAISE;
			}
			// Test cBluff --> call instead of raise
			if(cBluff > 90) myAction = PLAYER_ACTION_CALL;
			if(cBluff > 80 && myOdds >= myNiveau[2] + 5) myAction = PLAYER_ACTION_CALL;
			if(cBluff > 70 && myOdds >= myNiveau[2] + 10) myAction = PLAYER_ACTION_CALL;
			if(cBluff > 60 && myOdds >= myNiveau[2] + 15) myAction = PLAYER_ACTION_CALL;
		} else {
			// call -> above niveau0, already bet in flop, already bet overall
			if(myOdds >= myNiveau[0] || (mySet >= currentHand->getCurrentBeRo()->getHighestSet()/2 && myOdds >= myNiveau[0]-5) || (myRoundStartCash-myCash > individualHighestSet && myOdds >= myNiveau[0]-3)) {
				// all in on close call
				if(currentHand->getCurrentBeRo()->getHighestSet() > (myCash*3.0)/4.0) {
					raise = myCash;
					myAction = PLAYER_ACTION_RAISE;
				} else myAction = PLAYER_ACTION_CALL;
			}
			// fold
			else {
				myAction = PLAYER_ACTION_FOLD;
			}
		}
	}
	// aktiv
	else {
		// bet
		if(myOdds >= myNiveau[1]) {
			bet = ((static_cast<int>(myOdds)-myNiveau[1])/6)*2*currentHand->getSmallBlind();
			if(bet == 0) {
				bet = 2*currentHand->getSmallBlind();
			}
			// All-in with few chips
			if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6) {
				bet = myCash;
			}
			// All-in on close bet
			if(bet > (myCash*4.0)/5.0) {
				bet = myCash;
			}
			myAction = PLAYER_ACTION_BET;

			// Test cBluff --> check instead of bet
			if(cBluff > 90) myAction = PLAYER_ACTION_CHECK;
			if(cBluff > 80 && myOdds >= myNiveau[1] + 5) myAction = PLAYER_ACTION_CHECK;
			if(cBluff > 70 && myOdds >= myNiveau[1] + 10) myAction = PLAYER_ACTION_CHECK;
			if(cBluff > 60 && myOdds >= myNiveau[1] + 15) myAction = PLAYER_ACTION_CHECK;
		}
		// check
		else {
			myAction = PLAYER_ACTION_CHECK;
			// Position
			if(myButton == 1) {
				// Generate Position-Bluff
				Tools::GetRand(1, 100, 1, &pBluff);
				if(pBluff <= 16) {
					bet = (pBluff/4)*2*currentHand->getSmallBlind();
					// bet too small
					if(bet == 0) {
						bet = 2*currentHand->getSmallBlind();
					}
					// All-in with few chips
					if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6) {
						bet = myCash;
					}
					// All-in on close bet
					if(bet > (myCash*4.0)/5.0) {
						bet = myCash;
					}
					myAction = PLAYER_ACTION_BET;
				}
			}
		}
	}

	// auf mySBluffStatus testen --> raise statt call und bet statt check

	// Active or passive?
	if(currentHand->getCurrentBeRo()->getHighestSet() > 0) {

		if(mySBluffStatus && myOdds < myNiveau[2]) {


			// Opponents bet -> call
			if(currentHand->getCurrentBeRo()->getHighestSet() >= 4*currentHand->getSmallBlind()) {
				myAction = PLAYER_ACTION_CALL;
			}
			// Standard-Raise-Routine
			else {
				// Determine raise amount
				Tools::GetRand(1, 8, 1, &randVal);
				raise = randVal*currentHand->getSmallBlind();
				// raise amount too small -> at least standard raise
				// 				if(raise < currentHand->getCurrentBeRo()->getHighestSet()) {
				// 					raise = currentHand->getCurrentBeRo()->getHighestSet();
				// 				}
				// All-in with few chips or close raise
				if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6 || raise >= (myCash*4)/5) {
					raise = myCash;
				}
				myAction = PLAYER_ACTION_RAISE;
			}

			// extrem hoher set der gegner -> bluff beenden
			if(currentHand->getCurrentBeRo()->getHighestSet() >= 10*currentHand->getSmallBlind()) {
				myAction = PLAYER_ACTION_FOLD;
			}
		}
	} else {
		if(mySBluffStatus && myOdds < myNiveau[1]) {


			Tools::GetRand(1, 8, 1, &randVal);
			bet = randVal*currentHand->getSmallBlind();
			// bet too small
			if(bet < 2*currentHand->getSmallBlind()) {
				bet = 2*currentHand->getSmallBlind();
			}
			// All-in with few chips
			if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6) {
				bet = myCash;
			}
			// All-in on close bet
			if(bet > (myCash*4.0)/5.0) {
				bet = myCash;
			}
			myAction = PLAYER_ACTION_BET;
		}

	}


	// minimum raise setting and resetting
	//        if(myAction == 5) {
	//
	//                if(raise < currentHand->getCurrentBeRo()->getMinimumRaise()) {
	//                        raise = currentHand->getCurrentBeRo()->getMinimumRaise();
	//                }
	//                currentHand->getCurrentBeRo()->setMinimumRaise(raise);
	//
	//        }
	//
	//        if(myAction == 4) { currentHand->getCurrentBeRo()->setMinimumRaise(bet); }

	evaluation(bet, raise);

}


void LocalPlayer::riverEngine()
{

	// 	int tempArray[6];
	// 	int boardCards[5];

	// 	for(i=0; i<2; i++) tempArray[i] = myCards[i];
	// 	currentBoard->getMyCards(boardCards);
	// 	for(i=0; i<4; i++) tempArray[2+i] = boardCards[i];


	int raise = 0;
	int bet = 0;
	int randVal = 0;
	int pBluff = 0;
	PlayerListConstIterator it_c;

	calcMyOdds();

	// Set levels + Dude + number of opponents
	// 1. Fold -- Call
	myNiveau[0] = 53 + myDude4/* - 6*(currentHand->getActivePlayerList().size() - 2)*/;
	// 2. Check -- Bet
	myNiveau[1] = 56 + myDude4/* - 6*(currentHand->getActivePlayerList().size() - 2)*/;
	// 3. Call -- Raise
	myNiveau[2] = 69 + myDude4/* - 6*(currentHand->getActivePlayerList().size() - 2)*/;


	// count number of active human players
	size_t countHumanPlayers = 0;
	for(it_c=currentHand->getActivePlayerList()->begin(); it_c!=currentHand->getActivePlayerList()->end(); ++it_c) {
		if((*it_c)->getMyType() == PLAYER_TYPE_HUMAN) {
			countHumanPlayers++;
		}
	}
	if(countHumanPlayers) {
		// local or network game and only one human player is active --> set aggValue
		if(countHumanPlayers == 1) {

			for(it_c=currentHand->getActivePlayerList()->begin(); it_c!=currentHand->getActivePlayerList()->end(); ++it_c) {
				if((*it_c)->getMyType() == PLAYER_TYPE_HUMAN &&  (*it_c)->getMyAction() != PLAYER_ACTION_FOLD && (*it_c)->getMyAction() != PLAYER_ACTION_NONE) {
					int aggValue = static_cast<int>((( (*it_c)->getMyAggressive()*1.0)/7.0 - 1.0/(currentHand->getActivePlayerList()->size() > 0 ? currentHand->getActivePlayerList()->size() : 1))*21.0);
					myNiveau[0] -= aggValue;
					myNiveau[1] -= aggValue;
					myNiveau[2] -= aggValue;
				}
			}
			// network game
		} else {
			myNiveau[0] -= 3;
			myNiveau[1] -= 3;
			myNiveau[2] -= 3;
		}
	}

	// Read aggressiveness of human player -> only if active!
	// 	it_c = currentHand->getActivePlayerIt(0);
	// 	if( it_c != currentHand->getActivePlayerList()->end() ) {
	// 		if( (*it_c)->getMyAction() != PLAYER_ACTION_FOLD && (*it_c)->getMyAction() != PLAYER_ACTION_NONE ) {
	// 			int aggValue = static_cast<int>((( (*it_c)->getMyAggressive()*1.0)/7.0 - 1.0/currentHand->getActivePlayerList()->size())*21.0);
	// 			for(i=0; i<3; i++) {
	// 				myNiveau[i] -= aggValue;
	// 			}
	// 		}
	//
	// 	}


	// Determine own possible highestSet
	int individualHighestSet = currentHand->getCurrentBeRo()->getHighestSet();
	if(individualHighestSet > myCash) individualHighestSet = myCash;

	// Active or passive?
	if(currentHand->getCurrentBeRo()->getHighestSet() > 0 && individualHighestSet > 0) {

		// Ratio of set / cash
		if(myCash/individualHighestSet >= 25) {
			myNiveau[0] += (25-myCash/individualHighestSet)/10;
		} else {
			myNiveau[0] += (25-myCash/individualHighestSet)/2;
		}

		// Ratio of set / cash for raise
		if(myCash/individualHighestSet < 11) {
			myNiveau[2] += (21-myCash/individualHighestSet)/2;
		}

		// raise (at high level)
		if(myOdds >= myNiveau[2]) {
			// raise-loop unterbinden -> d.h. entweder call oder bei superblatt all in
			if(currentHand->getCurrentBeRo()->getHighestSet() >= 12*currentHand->getSmallBlind()) {
				// all in
				if(myOdds >= myNiveau[2] + 15) {
					raise = myCash;
					myAction = PLAYER_ACTION_RAISE;
				}
				// just call
				else {
					// all in on close call
					if(myCash-currentHand->getCurrentBeRo()->getHighestSet() <= (myCash*1)/5) {
						raise = myCash;
						myAction = PLAYER_ACTION_RAISE;
					} else {
						myAction = PLAYER_ACTION_CALL;
					}
				}
			}
			// Standard-Raise-Routine
			else {
				// Determine raise amount
raise = ((static_cast<int>(myOdds)-myNiveau[2])/2)*2*currentHand->getSmallBlind();
				// raise amount too small -> at least standard raise
				// 				if(raise < currentHand->getCurrentBeRo()->getHighestSet()) {
				// 					raise = currentHand->getCurrentBeRo()->getHighestSet();
				// 				}
				// All-in with few chips
				if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 8) {
					raise = myCash;
				}
				myAction = PLAYER_ACTION_RAISE;
			}
		} else {
			// call -> above niveau0, already bet in flop, already bet overall
			if(myOdds >= myNiveau[0] || (mySet >= currentHand->getCurrentBeRo()->getHighestSet()/2 && myOdds >= myNiveau[0]-5) || (myRoundStartCash-myCash > individualHighestSet && myOdds >= myNiveau[0]-3)) {
				// all in on close call
				if(myCash-currentHand->getCurrentBeRo()->getHighestSet() <= (myCash*1)/4) {
					raise = myCash;
					myAction = PLAYER_ACTION_RAISE;
				} else myAction = PLAYER_ACTION_CALL;
			}
			// fold
			else {
				myAction = PLAYER_ACTION_FOLD;
			}
		}
	} else {
		// bet
		if(myOdds >= myNiveau[1]) {
			bet = ((static_cast<int>(myOdds)-myNiveau[1])/3)*2*currentHand->getSmallBlind();
			if(bet == 0) {
				bet = 2*currentHand->getSmallBlind();
			}
			// All-in with few chips
			if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6) {
				bet = myCash;
			}
			// All-in on close bet
			if(bet > (myCash*4.0)/5.0) {
				bet = myCash;
			}
			myAction = PLAYER_ACTION_BET;
		}
		// check
		else {
			myAction = PLAYER_ACTION_CHECK;
			// Position
			if(myButton == 1) {
				// Generate Position-Bluff
				Tools::GetRand(1, 100, 1, &pBluff);
				if(pBluff <= 20) {
					bet = (pBluff/4)*2*currentHand->getSmallBlind();
					// bet too small
					if(bet == 0) {
						bet = 2*currentHand->getSmallBlind();
					}
					// All-in with few chips
					if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6) {
						bet = myCash;
					}
					// All-in on close bet
					if(bet > (myCash*4.0)/5.0) {
						bet = myCash;
					}
					myAction = PLAYER_ACTION_BET;
				}
			}
		}

//        // lastPlayerAction for card flip order
//        currentHand->getCurrentBeRo()->setLastActionPlayer(myUniqueID);

	}

	// auf mySBluffStatus testen --> raise statt call und bet statt check

	// Active or passive?
	if(currentHand->getCurrentBeRo()->getHighestSet() > 0) {

		if(mySBluffStatus && myOdds < myNiveau[2]) {


			// Opponents bet -> call
			if(currentHand->getCurrentBeRo()->getHighestSet() >= 4*currentHand->getSmallBlind()) {
				myAction = PLAYER_ACTION_CALL;
			}
			// Standard-Raise-Routine
			else {
				// Determine raise amount
				Tools::GetRand(1, 8, 1, &randVal);
				raise = randVal*currentHand->getSmallBlind();
				// raise amount too small -> at least standard raise
				// 				if(raise < currentHand->getCurrentBeRo()->getHighestSet()) {
				// 					raise = currentHand->getCurrentBeRo()->getHighestSet();
				// 				}
				// All-in with few chips or close raise
				if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6 || raise >= (myCash*4)/5) {
					raise = myCash;
				}
				myAction = PLAYER_ACTION_RAISE;
			}

			// extrem hoher set der gegner -> bluff beenden
			if(currentHand->getCurrentBeRo()->getHighestSet() >= 10*currentHand->getSmallBlind()) {
				myAction = PLAYER_ACTION_FOLD;
			}
		}
	} else {
		if(mySBluffStatus && myOdds < myNiveau[1]) {


			Tools::GetRand(1, 8, 1, &randVal);
			bet = randVal*currentHand->getSmallBlind();
			// bet too small
			if(bet < 2*currentHand->getSmallBlind()) {
				bet = 2*currentHand->getSmallBlind();
			}
			// All-in with few chips
			if(myCash/(currentHand->getSmallBlind() > 0 ? 2*currentHand->getSmallBlind() : 1) <= 6) {
				bet = myCash;
			}
			// All-in on close bet
			if(bet > (myCash*4.0)/5.0) {
				bet = myCash;
			}
			myAction = PLAYER_ACTION_BET;
		}

	}


	evaluation(bet, raise);


}


/// @brief Apply the player's chosen betting action to mySet/myCash and update the
///        current BeRo's highest set.
///
/// @param bet  The bet amount placed by the player
/// @param raise The raise amount (if applicable)
/// @note Converts all-in calls/bets/raises to PLAYER_ACTION_ALLIN and records
///       minimum raise / last action player state for the hand.
void LocalPlayer::evaluation(int bet, int raise)
{

	int highestSet = currentHand->getCurrentBeRo()->getHighestSet();

	switch(myAction) {
	// none
	case 0: {
	}
	break;
	// fold
	case 1: {
	}
	break;
	// check
	case 2: {
	}
	break;
	// call
	case 3: {
		// all in
		if(highestSet >= myCash + mySet) {
			setMySet(myCash);
			myAction = PLAYER_ACTION_ALLIN;
		}
		// sonst
		else {
			setMySet(highestSet-mySet);
		}
	}
	break;
	// bet
	case 4: {
		// all in
		if(bet >= myCash) {
			if(myCash < 2*currentHand->getSmallBlind()) {
				// -> full bet rule
				currentHand->getCurrentBeRo()->setFullBetRule(true);
			}
			currentHand->getCurrentBeRo()->setMinimumRaise(myCash);
			setMySet(myCash);
			myAction = PLAYER_ACTION_ALLIN;
			highestSet = mySet;
		}
		// sonst
		else {
			currentHand->getCurrentBeRo()->setMinimumRaise(bet);
			setMySet(bet);
			highestSet = mySet;

		}
		// lastPlayerAction for card flip order
		currentHand->setLastActionPlayerID(myUniqueID);
	}
	break;
	// raise
	case 5: {
		if(currentHand->getCurrentBeRo()->getFullBetRule()) { // full bet rule -> only call possible
			// all in
			if(highestSet >= myCash + mySet) {
				setMySet(myCash);
				myAction = PLAYER_ACTION_ALLIN;
			}
			// sonst
			else {
				setMySet(highestSet-mySet);
				myAction = PLAYER_ACTION_CALL;
			}
		} else {
			if(raise < currentHand->getCurrentBeRo()->getMinimumRaise()) {
				raise = currentHand->getCurrentBeRo()->getMinimumRaise();
			}
			// all in
			if(highestSet + raise >= myCash + mySet) {
				if(highestSet + currentHand->getCurrentBeRo()->getMinimumRaise() > myCash + mySet) {
					// perhaps full bet rule
					if(highestSet >= myCash + mySet) {
						// only call all-in
						setMySet(myCash);
						myAction = PLAYER_ACTION_ALLIN;
					} else {
						// raise, but not enough --> full bet rule
						currentHand->getCurrentBeRo()->setFullBetRule(true);
						// lastPlayerAction for card flip order
						currentHand->setLastActionPlayerID(myUniqueID);

						setMySet(myCash);
						{ int _mr = mySet - highestSet; if(_mr > 0) currentHand->getCurrentBeRo()->setMinimumRaise(_mr); }
						myAction = PLAYER_ACTION_ALLIN;
						highestSet = mySet;
					}
				} else {
					// lastPlayerAction for card flip order
					currentHand->setLastActionPlayerID(myUniqueID);

					setMySet(myCash);
					{ int _mr = mySet - highestSet; if(_mr > 0) currentHand->getCurrentBeRo()->setMinimumRaise(_mr); }
					myAction = PLAYER_ACTION_ALLIN;
					highestSet = mySet;
				}
			}
			// sonst
			else {
				currentHand->getCurrentBeRo()->setMinimumRaise(raise);
				setMySet(highestSet+raise-mySet);
				highestSet = mySet;
				// lastPlayerAction for card flip order
				currentHand->setLastActionPlayerID(myUniqueID);
			}
		}
	}
	break;
	// all in
	case 6: {
	}
	break;
	default: {
	}
	}

	currentHand->getCurrentBeRo()->setHighestSet(highestSet);

}


void LocalPlayer::calcMyOdds()
{

	myOdds = -1.0;
	int handCode = 0;

	switch(currentHand->getCurrentRound()) {

	case 0: {

		handCode = CardsValue::holeCardsToIntCode(myCards.data());

		// Transition while preflopValue and flopValue are not yet adjusted
		int players = static_cast<int>(currentHand->getActivePlayerList()->size());
		if(players > 5) players = 5;
		// paranoia
		if(players < 2) players = 2;

		for (unsigned val = 0; val < NUM_PREFLOP_VALUES; val++) {
			if(handCode == PreflopValues[val].hand) {
				myOdds = 100.0*PreflopValues[val].data[players - 2];
				break;
			}
		}
		if (myOdds < 0) {
			LOG_ERROR(__FILE__ << " (" << __LINE__ << "): ERROR myOdds - " << handCode);
			myOdds = 50.0;
		}

	}
	break;
	case 1: {

		// Flop: enumerate turn, river and opponent hole cards to compute odds
		int i = 0, j = 0, k = 0, l = 0;
		std::array<int, 5> tempBoardCardsArray;
		int tempMyCardsArray[7];
		int tempOpponentCardsArray[7];
		currentHand->getBoard()->getMyCards(tempBoardCardsArray);

		tempMyCardsArray[0] = myCards[0];
		tempMyCardsArray[1] = myCards[1];
		tempMyCardsArray[2] = tempBoardCardsArray[0];
		tempMyCardsArray[3] = tempBoardCardsArray[1];
		tempMyCardsArray[4] = tempBoardCardsArray[2];

		tempOpponentCardsArray[2] = tempBoardCardsArray[0];
		tempOpponentCardsArray[3] = tempBoardCardsArray[1];
		tempOpponentCardsArray[4] = tempBoardCardsArray[2];

		int tempMyCardsValue = 0;
		int tempOpponentCardsValue = 0;

		int countAll = 0;
		int countMy = 0;
		int countTie = 0;

		for(i=0; i<52; i++) {
			if(i != myCards[0] && i != myCards[1] && i != tempBoardCardsArray[0] && i != tempBoardCardsArray[1] && i != tempBoardCardsArray[2]) {
				tempMyCardsArray[5] = i;
				tempOpponentCardsArray[5] = i;
				for(j=i + 1; j < 52; j++) {
					if(j != myCards[0] && j != myCards[1] && j != tempBoardCardsArray[0] && j != tempBoardCardsArray[1] && j != tempBoardCardsArray[2]) {
						tempMyCardsArray[6] = j;
						tempOpponentCardsArray[6] = j;
						for(k=0; k<52; k++) {
							if(k != myCards[0] && k != myCards[1] && k != tempBoardCardsArray[0] && k != tempBoardCardsArray[1] && k != tempBoardCardsArray[2] && k != i && k != j) {
								tempOpponentCardsArray[0] = k;
								for(l=k+1; l<52; l++) {
									if(l != myCards[0] && l != myCards[1] && l != tempBoardCardsArray[0] && l != tempBoardCardsArray[1] && l != tempBoardCardsArray[2] && l != i && l != j && l != k) {
										tempOpponentCardsArray[1] = l;
										countAll++;
										tempMyCardsValue = CardsValue::cardsValue(tempMyCardsArray, 0);
										tempOpponentCardsValue = CardsValue::cardsValue(tempOpponentCardsArray, 0);

										if(tempMyCardsValue > tempOpponentCardsValue) countMy++;
										else if(tempMyCardsValue == tempOpponentCardsValue) countTie++;
									}
								}
							}
						}
					}
				}
			}
		}

		if(countAll > 0) {
			myOdds = 100.0*(countMy + 0.5*countTie)/(countAll*1.0);
		} else {
			myOdds = 0;
		}

	}
	break;
	case 2: {

		// Turn: enumerate opponent hole cards and river card to compute odds.
		// The river card must be enumerated independently of the opponent cards
		// (excluding i and j), otherwise only 1 of 3 river assignments per
		// unknown-card triple is tested and the odds become biased.

		int i = 0, j = 0, k = 0;
		std::array<int, 5> tempBoardCardsArray;
		int tempMyCardsArray[7];
		int tempOpponentCardsArray[7];
		currentHand->getBoard()->getMyCards(tempBoardCardsArray);

		tempMyCardsArray[0] = myCards[0];
		tempMyCardsArray[1] = myCards[1];
		tempMyCardsArray[2] = tempBoardCardsArray[0];
		tempMyCardsArray[3] = tempBoardCardsArray[1];
		tempMyCardsArray[4] = tempBoardCardsArray[2];
		tempMyCardsArray[5] = tempBoardCardsArray[3];

		tempOpponentCardsArray[2] = tempBoardCardsArray[0];
		tempOpponentCardsArray[3] = tempBoardCardsArray[1];
		tempOpponentCardsArray[4] = tempBoardCardsArray[2];
		tempOpponentCardsArray[5] = tempBoardCardsArray[3];

		int tempMyCardsValue = 0;
		int tempOpponentCardsValue = 0;

		int countAll = 0;
		int countMy = 0;
		int countTie = 0;

		for(i=0; i<52; i++) {
			if(i != myCards[0] && i != myCards[1] && i != tempBoardCardsArray[0] && i != tempBoardCardsArray[1] && i != tempBoardCardsArray[2] && i != tempBoardCardsArray[3]) {
				for(j=i+1; j<52; j++) {
					if(j != myCards[0] && j != myCards[1] && j != tempBoardCardsArray[0] && j != tempBoardCardsArray[1] && j != tempBoardCardsArray[2] && j != tempBoardCardsArray[3]) {
						for(k=0; k<52; k++) {
							if(k != myCards[0] && k != myCards[1] && k != tempBoardCardsArray[0] && k != tempBoardCardsArray[1] && k != tempBoardCardsArray[2] && k != tempBoardCardsArray[3] && k != i && k != j) {

								countAll++;

								tempOpponentCardsArray[0] = i;
								tempOpponentCardsArray[1] = j;
								tempOpponentCardsArray[6] = k;
								tempMyCardsArray[6] = k;
								tempMyCardsValue = CardsValue::cardsValue(tempMyCardsArray,0);
								tempOpponentCardsValue = CardsValue::cardsValue(tempOpponentCardsArray,0);

								if(tempMyCardsValue > tempOpponentCardsValue) countMy++;
								else if(tempMyCardsValue == tempOpponentCardsValue) countTie++;
							}
						}
					}
				}
			}
		}

		if(countAll > 0) {
			myOdds = 100.0*(countMy + 0.5*countTie)/(countAll*1.0);
		} else {
			myOdds = 0;
		}

	}
	break;
	case 3: {

		// River: enumerate opponent hole cards to compute odds.

		int i = 0, j = 0;
		std::array<int, 5> tempBoardCardsArray;
		int tempMyCardsArray[7];
		int tempOpponentCardsArray[7];
		currentHand->getBoard()->getMyCards(tempBoardCardsArray);

		tempMyCardsArray[0] = myCards[0];
		tempMyCardsArray[1] = myCards[1];
		tempMyCardsArray[2] = tempBoardCardsArray[0];
		tempMyCardsArray[3] = tempBoardCardsArray[1];
		tempMyCardsArray[4] = tempBoardCardsArray[2];
		tempMyCardsArray[5] = tempBoardCardsArray[3];
		tempMyCardsArray[6] = tempBoardCardsArray[4];

		tempOpponentCardsArray[2] = tempBoardCardsArray[0];
		tempOpponentCardsArray[3] = tempBoardCardsArray[1];
		tempOpponentCardsArray[4] = tempBoardCardsArray[2];
		tempOpponentCardsArray[5] = tempBoardCardsArray[3];
		tempOpponentCardsArray[6] = tempBoardCardsArray[4];

		int tempMyCardsValue = 0;
		int tempOpponentCardsValue = 0;

		int countAll = 0;
		int countMy = 0;
		int countTie = 0;

		for(i=0; i<52; i++) {
			if(i != myCards[0] && i != myCards[1] && i != tempBoardCardsArray[0] && i != tempBoardCardsArray[1] && i != tempBoardCardsArray[2] && i != tempBoardCardsArray[3] && i != tempBoardCardsArray[4]) {
				for(j=i+1; j<52; j++) {
					if(j != myCards[0] && j != myCards[1] && j != tempBoardCardsArray[0] && j != tempBoardCardsArray[1] && j != tempBoardCardsArray[2] && j != tempBoardCardsArray[3] && j != tempBoardCardsArray[4]) {

						countAll++;

						tempOpponentCardsArray[0] = i;
						tempOpponentCardsArray[1] = j;
						tempMyCardsValue = CardsValue::cardsValue(tempMyCardsArray,0);
						tempOpponentCardsValue = CardsValue::cardsValue(tempOpponentCardsArray,0);

						if(tempMyCardsValue > tempOpponentCardsValue) countMy++;
						else if(tempMyCardsValue == tempOpponentCardsValue) countTie++;
					}
				}
			}
		}

		if(countAll > 0) {
			myOdds = 100.0*(countMy + 0.5*countTie)/(countAll*1.0);
		} else {
			myOdds = 0;
		}

	}
	break;
	default:
		LOG_ERROR(__FILE__ << " (" << __LINE__ << "): ERROR - wrong init of currentRound");
		myOdds = -1.0;

	}
}


void LocalPlayer::preflopEngine3()
{


	int oldMySet = mySet;

	// 	BauchgefÃ¯Â¿Ålig (zufÃ¯Â¿Ålig)
	int tempRand = 0;
	Tools::GetRand(1, 10, 1, &tempRand);

	// bluff, checkbluff
	int bluff = 0;
	Tools::GetRand(1, 100, 1, &bluff);


	// Potential
	int potential = 10*(4*(CardsValue::holeCardsClass(myCards[0], myCards[1]))+1*tempRand)/50-myDude;

	int setToHighest = currentHand->getCurrentBeRo()->getHighestSet() - mySet;

	// temp fr das Vielfache des Small Blind, sodass HighestSet zu hoch ist
	int tempFold = 0;
	// 	tempFold = (currentHand->getPlayerArray()[0]->getMyAverageSets())/(8*currentHand->getSmallBlind());
	Tools::GetRand(2, 3, 1, &tempFold);

	// FOLD --> when potential negative or HighestSet too high
	if( (potential*setToHighest<0 || (setToHighest > tempFold * currentHand->getSmallBlind() &&  potential<1) || (setToHighest > 2 * tempFold * currentHand->getSmallBlind() &&  potential<2) || (setToHighest > 4 * tempFold * currentHand->getSmallBlind() &&  potential<3) || (setToHighest > 10 * tempFold * currentHand->getSmallBlind() &&  potential<4))  && CardsValue::holeCardsClass(myCards[0], myCards[1]) < 9 && bluff > 15) {
		myAction = PLAYER_ACTION_FOLD;
	} else {
		// RAISE --> wenn hohes Potential
		if((potential >= 4 && 6 * currentHand->getSmallBlind() >= currentHand->getCurrentBeRo()->getHighestSet()) || bluff <= 6) {
			int raise = 0;
			// extrem hohes Potential --> groÃ¯Â¿År Raise
			if(potential>=6 || bluff <= 2) {

				// bluff - raise
				if(bluff <=2  && 4 * currentHand->getSmallBlind() > currentHand->getCurrentBeRo()->getHighestSet()) {
					raise = 3 * currentHand->getCurrentBeRo()->getHighestSet();
				} else {
					// bluff - call
					if(bluff >= 98) {
						if(currentHand->getCurrentBeRo()->getHighestSet() >= myCash + mySet) {

							mySet = oldMySet + myCash;
							myCash = 0;
							myAction = PLAYER_ACTION_ALLIN;

						}
						else {
							myCash = myCash - currentHand->getCurrentBeRo()->getHighestSet() + mySet;
							mySet = currentHand->getCurrentBeRo()->getHighestSet();
							myAction = PLAYER_ACTION_CALL;
						}
					} else {
						if(! (4 * currentHand->getSmallBlind() > currentHand->getCurrentBeRo()->getHighestSet())) {

							if(currentHand->getCurrentBeRo()->getHighestSet() >= myCash + mySet) {

								mySet = oldMySet + myCash;
								myCash = 0;
								myAction = PLAYER_ACTION_ALLIN;

							}
							else {
								myCash = myCash - currentHand->getCurrentBeRo()->getHighestSet() + mySet;
								mySet = currentHand->getCurrentBeRo()->getHighestSet();
								myAction = PLAYER_ACTION_CALL;
							}

						} else { raise = std::max(0, (potential - 4) * 2 * currentHand->getCurrentBeRo()->getHighestSet()); }
					}
				}
			}
			// High potential --> moderate raise
			else {
				// bluff - raise
				if(bluff <= 6 && 4 * currentHand->getSmallBlind() > currentHand->getCurrentBeRo()->getHighestSet()) {
					raise = 2*currentHand->getCurrentBeRo()->getHighestSet();
				} else {
					// bluff - call
					if(bluff >= 93) {

						// All In
						if(currentHand->getCurrentBeRo()->getHighestSet() >= myCash + mySet) {

							mySet = oldMySet + myCash;
							myCash = 0;
							myAction = PLAYER_ACTION_ALLIN;

						}
						// sonst
						else {
							myCash = myCash - currentHand->getCurrentBeRo()->getHighestSet() + mySet;
							mySet = currentHand->getCurrentBeRo()->getHighestSet();
							myAction = PLAYER_ACTION_CALL;
						}
					} else {
						// doch nich raisen, sondern nur checken, weil highestSets bereits sehr hoch !!!
						if(! (4 * currentHand->getSmallBlind() > currentHand->getCurrentBeRo()->getHighestSet())) {

							// All In
							if(currentHand->getCurrentBeRo()->getHighestSet() >= myCash + mySet) {

								mySet = oldMySet + myCash;
								myCash = 0;
								myAction = PLAYER_ACTION_ALLIN;

							}
							// sonst
							else {
								myCash = myCash - currentHand->getCurrentBeRo()->getHighestSet() + mySet;
								mySet = currentHand->getCurrentBeRo()->getHighestSet();
								myAction = PLAYER_ACTION_CALL;
							}
						} else { raise = std::max(0, (potential - 3) * currentHand->getCurrentBeRo()->getHighestSet()); }
					}
				}
			}

			if (raise > 0) {
				// All In
				if(currentHand->getCurrentBeRo()->getHighestSet() + raise >= myCash + mySet) {
					const int oldHighestSet = currentHand->getCurrentBeRo()->getHighestSet();
					const int oldMinimumRaise = currentHand->getCurrentBeRo()->getMinimumRaise();

					mySet = oldMySet + myCash;
					myCash = 0;
					myAction = PLAYER_ACTION_ALLIN;
					if(mySet > oldHighestSet && mySet - oldHighestSet < oldMinimumRaise) {
						currentHand->getCurrentBeRo()->setFullBetRule(true);
					}
					if(mySet > oldHighestSet) { currentHand->getCurrentBeRo()->setHighestSet(mySet); currentHand->getCurrentBeRo()->setMinimumRaise(mySet - oldHighestSet); }

				}
				// sonst
				else {

					myCash = myCash + mySet - currentHand->getCurrentBeRo()->getHighestSet() - raise;
					mySet = currentHand->getCurrentBeRo()->getHighestSet() + raise;
					{ int _oldHS = currentHand->getCurrentBeRo()->getHighestSet(); currentHand->getCurrentBeRo()->setHighestSet(mySet); if(mySet > _oldHS) currentHand->getCurrentBeRo()->setMinimumRaise(mySet - _oldHS); }
					myAction = PLAYER_ACTION_RAISE;
				}
			}
		}
		//CHECK und CALL
		else {
			// CHECK --> wenn alle Sets glieich bei BigBlind und nich zu hohem Potential
			if(mySet == currentHand->getCurrentBeRo()->getHighestSet()) {
				myAction = PLAYER_ACTION_CHECK;
			}
			// CALL --> bei normalen Potential
			else {
				// All In
				if(currentHand->getCurrentBeRo()->getHighestSet() >= myCash + mySet) {

					mySet = oldMySet + myCash;
					myCash = 0;
					myAction = PLAYER_ACTION_ALLIN;

				}
				// sonst
				else {
					myCash = myCash - currentHand->getCurrentBeRo()->getHighestSet() + mySet;
					mySet = currentHand->getCurrentBeRo()->getHighestSet();
					myAction = PLAYER_ACTION_CALL;
				}
			}
		}
	}
	myCash = std::max(0, myCash);
	myLastRelativeSet = mySet - oldMySet;
}

void LocalPlayer::flopEngine3()
{
	int oldMySet = mySet;
	// Prozent ausrechnen

	int i, j, k ,l;
	std::array<int, 5> tempBoardCardsArray;
	int tempMyCardsArray[7];
	int tempOpponentCardsArray[7];
	currentHand->getBoard()->getMyCards(tempBoardCardsArray);

	tempMyCardsArray[0] = myCards[0];
	tempMyCardsArray[1] = myCards[1];
	tempMyCardsArray[2] = tempBoardCardsArray[0];
	tempMyCardsArray[3] = tempBoardCardsArray[1];
	tempMyCardsArray[4] = tempBoardCardsArray[2];

		tempOpponentCardsArray[2] = tempBoardCardsArray[0];
		tempOpponentCardsArray[3] = tempBoardCardsArray[1];
		tempOpponentCardsArray[4] = tempBoardCardsArray[2];

		int tempMyCardsValue = 0;
		int tempOpponentCardsValue = 0;

		int countAll = 0;
		int countMy = 0;
		int countTie = 0;

	// Enumerate all opponent hole card and future board card combinations
	// independently to avoid the bias from constraining i<j<k<l which
	// systematically assigns lower-indexed cards to the opponent.
	for(i=0; i<52; i++) {
		if(i != myCards[0] && i != myCards[1] && i != tempBoardCardsArray[0] && i != tempBoardCardsArray[1] && i != tempBoardCardsArray[2]) {
			for(j=i+1; j<52; j++) {
				if(j != myCards[0] && j != myCards[1] && j != tempBoardCardsArray[0] && j != tempBoardCardsArray[1] && j != tempBoardCardsArray[2]) {
					tempOpponentCardsArray[0] = i;
					tempOpponentCardsArray[1] = j;
					for(k=0; k<52; k++) {
						if(k != myCards[0] && k != myCards[1] && k != tempBoardCardsArray[0] && k != tempBoardCardsArray[1] && k != tempBoardCardsArray[2] && k != i && k != j) {
							for(l=k+1; l<52; l++) {
								if(l != myCards[0] && l != myCards[1] && l != tempBoardCardsArray[0] && l != tempBoardCardsArray[1] && l != tempBoardCardsArray[2] && l != i && l != j) {

									countAll++;

									tempOpponentCardsArray[5] = k;
									tempOpponentCardsArray[6] = l;
									tempMyCardsArray[5] = k;
									tempMyCardsArray[6] = l;
									tempMyCardsValue = CardsValue::cardsValue(tempMyCardsArray,0);
									tempOpponentCardsValue = CardsValue::cardsValue(tempOpponentCardsArray,0);

									if(tempMyCardsValue > tempOpponentCardsValue) countMy++;
									else if(tempMyCardsValue == tempOpponentCardsValue) countTie++;

								}
							}
						}
					}
				}
			}
		}
	}

	double percent = (countAll > 0) ? (countMy + 0.5 * countTie) * 1.0 / (countAll * 1.0) : 0.0;

	// 	Bauchgefhl (zufï¿œlig)
	int tempRand = 0;
	{
		int lo = std::max(0, static_cast<int>(percent*10.)-2);
		int hi = std::max(lo, static_cast<int>(percent*10.)+2);
		Tools::GetRand(lo, hi, 1, &tempRand);
	}

	// bluff, checkbluff
	int bluff = 0;
	Tools::GetRand(1, 100, 1, &bluff);


	// 	Potential
	int potential = (10*(5*static_cast<int>(percent*100.)+10*tempRand*2))/700-myDude;

	int setToHighest = currentHand->getCurrentBeRo()->getHighestSet() - mySet;

	// temp fr das Vielfache des Small Blind, sodass HighestSet zu hoch ist
	int tempFold = 0;
	// 	tempFold = (currentHand->getPlayerArray()[0]->getMyAverageSets())/(8*currentHand->getSmallBlind());
	Tools::GetRand(2, 3, 1, &tempFold);

	// FOLD --> when potential negative or HighestSet too high
	if(( potential*setToHighest<0 || (setToHighest > tempFold * currentHand->getSmallBlind() &&  potential<1) || (setToHighest > 3 * tempFold * currentHand->getSmallBlind() &&  potential<2) || (setToHighest > 9 * tempFold * currentHand->getSmallBlind() &&  potential<3) || (setToHighest > 20*tempFold * currentHand->getSmallBlind() &&  potential<4) || (setToHighest > 40 *tempFold * currentHand->getSmallBlind() &&  potential<5)) && percent < 0.90 && bluff > 18) {
		myAction = PLAYER_ACTION_FOLD;
	} else {
		// CHECK und BET --> wenn noch keiner was gesetzt hat
		if(currentHand->getCurrentBeRo()->getHighestSet() == 0) {
			// CHECK --> wenn Potential klein oder check-bluff sonst bet oder bet-bluff
			if((potential<3 || bluff >= 80) && bluff > 15) {
				// check
				myAction = PLAYER_ACTION_CHECK;
			}
			// BET --> wenn Potential hoch
			else {
				if(bluff <= 5) mySet = (bluff+1) * currentHand->getSmallBlind();
				else {
					if(bluff <=15 ) mySet = 4 * currentHand->getSmallBlind();
					// Higher potential means higher bet (based on small blind)
					else { mySet = std::max(0, (potential-1) * 2 * currentHand->getSmallBlind()); }
				}

				// All In
				if(mySet >= myCash + oldMySet) {
					mySet = oldMySet + myCash;
					myCash = 0;
					myAction = PLAYER_ACTION_ALLIN;
					if(mySet < 2 * currentHand->getSmallBlind()) {
						currentHand->getCurrentBeRo()->setFullBetRule(true);
					}

				}
				// sonst
				else {
					int delta = mySet - oldMySet;
					if (delta > 0) {
						myCash -= delta;
					} else {
						mySet = oldMySet;
					}
					myAction = PLAYER_ACTION_BET;
				}
				{ int _oldHS = currentHand->getCurrentBeRo()->getHighestSet(); currentHand->getCurrentBeRo()->setHighestSet(mySet); if(mySet > _oldHS) currentHand->getCurrentBeRo()->setMinimumRaise(mySet - _oldHS); }

		}
		// CALL und RAISE --> wenn bereits gesetzt wurde
		else {
			// RAISE --> wenn Potential besonders gut
			if((potential >=4 && 2 * tempFold * currentHand->getSmallBlind() >= currentHand->getCurrentBeRo()->getHighestSet()) || (bluff <= 5 && 4 * tempFold * currentHand->getSmallBlind() >= currentHand->getCurrentBeRo()->getHighestSet())) {

				int raise = 0;

				// bluff - raise
				if(bluff <=5) raise = ((bluff+1)/2) * currentHand->getCurrentBeRo()->getHighestSet();
				// Betrag, der ber dem aktuell HighestSet gesetzt werden soll
				else raise = std::max(0, ((potential - 2) / 2) * currentHand->getCurrentBeRo()->getHighestSet());

				// All In
				if(currentHand->getCurrentBeRo()->getHighestSet() + raise >= myCash + mySet) {
					const int oldHighestSet = currentHand->getCurrentBeRo()->getHighestSet();
					const int oldMinimumRaise = currentHand->getCurrentBeRo()->getMinimumRaise();

					mySet = oldMySet + myCash;
					myCash = 0;
					myAction = PLAYER_ACTION_ALLIN;
					if(mySet > oldHighestSet && mySet - oldHighestSet < oldMinimumRaise) {
						currentHand->getCurrentBeRo()->setFullBetRule(true);
					}
					if(mySet > oldHighestSet) { currentHand->getCurrentBeRo()->setHighestSet(mySet); currentHand->getCurrentBeRo()->setMinimumRaise(mySet - oldHighestSet); }

				}
				// sonst
				else {

					myCash = myCash + mySet - currentHand->getCurrentBeRo()->getHighestSet() - raise;
					mySet = currentHand->getCurrentBeRo()->getHighestSet() + raise;
					{ int _oldHS = currentHand->getCurrentBeRo()->getHighestSet(); currentHand->getCurrentBeRo()->setHighestSet(mySet); if(mySet > _oldHS) currentHand->getCurrentBeRo()->setMinimumRaise(mySet - _oldHS); }
					myAction = PLAYER_ACTION_RAISE;
				}
			}
			// CALL --> bei normalen Potential
			else {

				// All In
				if(currentHand->getCurrentBeRo()->getHighestSet() >= myCash + mySet) {

					mySet = oldMySet + myCash;
					myCash = 0;
					myAction = PLAYER_ACTION_ALLIN;

				}
				// sonst
				else {
					myCash = myCash - currentHand->getCurrentBeRo()->getHighestSet() + mySet;
					mySet = currentHand->getCurrentBeRo()->getHighestSet();
					myAction = PLAYER_ACTION_CALL;
				}
			}
		}
	}
	}
	myCash = std::max(0, myCash);
	myLastRelativeSet = mySet - oldMySet;
}
/// @brief Execute the turn round engine for the local player.
///        Handles player actions (check, bet, call, raise, fold) during the turn phase.
///        Updates mySet, myCash, and myAction based on the player's AI decisions.
///
/// @note This is the main game logic function for turn street betting.
///       Handles both the betting phase and the transition to river state.
///       myCash and mySet are updated based on the chosen action.
/// myLastRelativeSet is calculated at the end of the function.
void LocalPlayer::turnEngine3()
{

	int oldMySet = mySet;
	// Prozent ausrechnen

	int i, j, k;
	std::array<int, 5> tempBoardCardsArray;
	int tempMyCardsArray[7];
	int tempOpponentCardsArray[7];
	currentHand->getBoard()->getMyCards(tempBoardCardsArray);

	tempMyCardsArray[0] = myCards[0];
	tempMyCardsArray[1] = myCards[1];
	tempMyCardsArray[2] = tempBoardCardsArray[0];
	tempMyCardsArray[3] = tempBoardCardsArray[1];
	tempMyCardsArray[4] = tempBoardCardsArray[2];
	tempMyCardsArray[5] = tempBoardCardsArray[3];

	tempOpponentCardsArray[2] = tempBoardCardsArray[0];
	tempOpponentCardsArray[3] = tempBoardCardsArray[1];
	tempOpponentCardsArray[4] = tempBoardCardsArray[2];
	tempOpponentCardsArray[5] = tempBoardCardsArray[3];

	int tempMyCardsValue = 0;
	int tempOpponentCardsValue = 0;

	int countAll = 0;
	int countMy = 0;
	int countTie = 0;

	// Enumerate opponent hole cards and future river card independently
	// to avoid the bias from constraining i<j<k which systematically
	// assigns lower-indexed cards to the opponent.
	for(i=0; i<52; i++) {
		if(i != myCards[0] && i != myCards[1] && i != tempBoardCardsArray[0] && i != tempBoardCardsArray[1] && i != tempBoardCardsArray[2] && i != tempBoardCardsArray[3]) {
			for(j=i+1; j<52; j++) {
				if(j != myCards[0] && j != myCards[1] && j != tempBoardCardsArray[0] && j != tempBoardCardsArray[1] && j != tempBoardCardsArray[2] && j != tempBoardCardsArray[3]) {
					tempOpponentCardsArray[0] = i;
					tempOpponentCardsArray[1] = j;
					for(k=0; k<52; k++) {
						if(k != myCards[0] && k != myCards[1] && k != tempBoardCardsArray[0] && k != tempBoardCardsArray[1] && k != tempBoardCardsArray[2] && k != tempBoardCardsArray[3] && k != i && k != j) {

							countAll++;

							tempOpponentCardsArray[6] = k;
							tempMyCardsArray[6] = k;
							tempMyCardsValue = CardsValue::cardsValue(tempMyCardsArray,0);
							tempOpponentCardsValue = CardsValue::cardsValue(tempOpponentCardsArray,0);

							if(tempMyCardsValue > tempOpponentCardsValue) countMy++;
							else if(tempMyCardsValue == tempOpponentCardsValue) countTie++;
						}
					}
				}
			}
		}
	}

	double percent = (countAll > 0) ? (countMy + 0.5 * countTie) * 1.0 / (countAll * 1.0) : 0.0;

	// 	Bauchgefhl (zufÃ¯Â¿Ålig)
	int tempRand = 0;
	{
		int lo = std::max(0, static_cast<int>(percent*10.)-2);
		int hi = std::max(lo, static_cast<int>(percent*10.)+2);
		Tools::GetRand(lo, hi, 1, &tempRand);
	}

	// bluff, checkbluff
	int bluff = 0;
	Tools::GetRand(1, 100, 1, &bluff);


	// 	Potential
	int potential = (10*(5*static_cast<int>(percent*100.)+10*tempRand*2))/700-myDude;

	int setToHighest = currentHand->getCurrentBeRo()->getHighestSet() - mySet;

	// temp fr das Vielfache des Small Blind, sodass HighestSet zu hoch ist
	int tempFold = 0;
	// 	tempFold = (currentHand->getPlayerArray()[0]->getMyAverageSets())/(7*currentHand->getSmallBlind());
	Tools::GetRand(3, 4, 1, &tempFold);

	// FOLD
	// --> wenn potential negativ oder HighestSet zu hoch
	if( (potential*setToHighest<0 || (setToHighest > tempFold * currentHand->getSmallBlind() &&  potential<1) || (setToHighest > 3 * tempFold * currentHand->getSmallBlind() &&  potential<2) || (setToHighest > 9 * tempFold * currentHand->getSmallBlind() &&  potential<3) || (setToHighest > 20*tempFold * currentHand->getSmallBlind() &&  potential<4) || (setToHighest > 40 *tempFold * currentHand->getSmallBlind() &&  potential<5)) && percent < 0.90 && bluff > 15) {
		myAction = PLAYER_ACTION_FOLD;
	} else {
		// CHECK und BET --> wenn noch keiner was gesetzt hat
		if(currentHand->getCurrentBeRo()->getHighestSet() == 0) {
			// CHECK --> wenn Potential klein
			if((potential<2 || bluff >= 80) && bluff > 10) {
				// check
				myAction = PLAYER_ACTION_CHECK;
			}
			// BET --> wenn Potential hoch
			else {

				if(bluff <= 3) mySet = bluff * 2 * currentHand->getSmallBlind();
				else {
					if(bluff <=10 ) mySet = ((bluff+2)/3) * currentHand->getSmallBlind();
					// je hÃ¯Â¿Åer das Potential, desto hÃ¯Â¿Åher der Einsatz (zur Basis SmallBlind)
					else { mySet = std::max(0, (potential-1) * 3 * currentHand->getSmallBlind()); }
				}

				// All In
				if(mySet >= myCash + oldMySet) {
					mySet = oldMySet + myCash;
					myCash = 0;
					myAction = PLAYER_ACTION_ALLIN;
					if(mySet < 2 * currentHand->getSmallBlind()) {
						currentHand->getCurrentBeRo()->setFullBetRule(true);
					}

				}
				// sonst
				else {
					int delta = mySet - oldMySet;
					if (delta > 0) {
						myCash -= delta;
					} else {
						mySet = oldMySet;
					}
					myAction = PLAYER_ACTION_BET;
				}
				{ int _oldHS = currentHand->getCurrentBeRo()->getHighestSet(); currentHand->getCurrentBeRo()->setHighestSet(mySet); if(mySet > _oldHS) currentHand->getCurrentBeRo()->setMinimumRaise(mySet - _oldHS); }
			}

		}
		// CALL und RAISE --> wenn bereits gesetzt wurde
		else {
			// RAISE --> wenn Potential besonders gut
			if((potential >=4 && 2 * tempFold * currentHand->getSmallBlind() >= currentHand->getCurrentBeRo()->getHighestSet()) || (bluff <= 4 && 3 * tempFold * currentHand->getSmallBlind() >= currentHand->getCurrentBeRo()->getHighestSet())) {

				int raise = 0;

				// bluff - raise
				if(bluff <= 4) raise = ((bluff+1)/2) * currentHand->getCurrentBeRo()->getHighestSet();
				// Betrag, der ber dem aktuell HighestSet gesetzt werden soll
				else raise = std::max(0, (potential - 3) * currentHand->getCurrentBeRo()->getHighestSet());

				// All In
				if(currentHand->getCurrentBeRo()->getHighestSet() + raise >= myCash + mySet) {
					const int oldHighestSet = currentHand->getCurrentBeRo()->getHighestSet();
					const int oldMinimumRaise = currentHand->getCurrentBeRo()->getMinimumRaise();

					mySet = oldMySet + myCash;
					myCash = 0;
					myAction = PLAYER_ACTION_ALLIN;
					if(mySet > oldHighestSet && mySet - oldHighestSet < oldMinimumRaise) {
						currentHand->getCurrentBeRo()->setFullBetRule(true);
					}
					if(mySet > oldHighestSet) { currentHand->getCurrentBeRo()->setHighestSet(mySet); currentHand->getCurrentBeRo()->setMinimumRaise(mySet - oldHighestSet); }

				}
				// sonst
				else {

					myCash = myCash + mySet - currentHand->getCurrentBeRo()->getHighestSet() - raise;
					mySet = currentHand->getCurrentBeRo()->getHighestSet() + raise;
					{ int _oldHS = currentHand->getCurrentBeRo()->getHighestSet(); currentHand->getCurrentBeRo()->setHighestSet(mySet); if(mySet > _oldHS) currentHand->getCurrentBeRo()->setMinimumRaise(mySet - _oldHS); }
					myAction = PLAYER_ACTION_RAISE;
				}
			}
			// CALL --> bei normalen Potential
			else {
				// All In
				if(currentHand->getCurrentBeRo()->getHighestSet() >= myCash + mySet) {

					mySet = oldMySet + myCash;
					myCash = 0;
					myAction = PLAYER_ACTION_ALLIN;

				}
				// sonst
				else {
					myCash = myCash - currentHand->getCurrentBeRo()->getHighestSet() + mySet;
					mySet = currentHand->getCurrentBeRo()->getHighestSet();
					myAction = PLAYER_ACTION_CALL;
				}
			}
		}
	}
	myCash = std::max(0, myCash);
	myLastRelativeSet = mySet - oldMySet;

}

/// @brief Execute the river round engine for the local player.
///        Handles player actions (check, bet, call, raise, fold) during the river phase.
///        Updates mySet, myCash, and myAction based on the player's AI decisions.
///
/// @note This is the main game logic function for river street betting.
///       This is the final betting round before showdown.
///       myCash and mySet are updated based on the chosen action.
///       myLastRelativeSet is calculated at the end of the function.
void LocalPlayer::riverEngine3()
{

	int oldMySet = mySet;
	// Prozent ausrechnen

	int i = 0, j = 0;
	std::array<int, 5> tempBoardCardsArray;
	int tempMyCardsArray[7];
	int tempOpponentCardsArray[7];
	currentHand->getBoard()->getMyCards(tempBoardCardsArray);

	tempMyCardsArray[0] = myCards[0];
	tempMyCardsArray[1] = myCards[1];
	tempMyCardsArray[2] = tempBoardCardsArray[0];
	tempMyCardsArray[3] = tempBoardCardsArray[1];
	tempMyCardsArray[4] = tempBoardCardsArray[2];
	tempMyCardsArray[5] = tempBoardCardsArray[3];
	tempMyCardsArray[6] = tempBoardCardsArray[4];

	tempOpponentCardsArray[2] = tempBoardCardsArray[0];
	tempOpponentCardsArray[3] = tempBoardCardsArray[1];
	tempOpponentCardsArray[4] = tempBoardCardsArray[2];
	tempOpponentCardsArray[5] = tempBoardCardsArray[3];
	tempOpponentCardsArray[6] = tempBoardCardsArray[4];

	int tempMyCardsValue = 0;
	int tempOpponentCardsValue = 0;

	int countAll = 0;
	int countMy = 0;
	int countTie = 0;

	for(i=0; i<52; i++) {
		if(i != myCards[0] && i != myCards[1] && i != tempBoardCardsArray[0] && i != tempBoardCardsArray[1] && i != tempBoardCardsArray[2] && i != tempBoardCardsArray[3] && i != tempBoardCardsArray[4]) {
			for(j=i+1; j<52; j++) {
				if(j != myCards[0] && j != myCards[1] && j != tempBoardCardsArray[0] && j != tempBoardCardsArray[1] && j != tempBoardCardsArray[2] && j != tempBoardCardsArray[3] && j != tempBoardCardsArray[4]) {

					countAll++;

					tempOpponentCardsArray[0] = i;
					tempOpponentCardsArray[1] = j;
					tempMyCardsValue = CardsValue::cardsValue(tempMyCardsArray,0);
					tempOpponentCardsValue = CardsValue::cardsValue(tempOpponentCardsArray,0);

					if(tempMyCardsValue > tempOpponentCardsValue) countMy++;
					else if(tempMyCardsValue == tempOpponentCardsValue) countTie++;
				}
			}
		}
	}

	double percent = (countAll > 0) ? (countMy + 0.5 * countTie) * 1.0 / (countAll * 1.0) : 0.0;

	// 	Bauchgefhl (zufÃ¯Â¿Ålig)
	int tempRand = 0;
	{
		int lo = std::max(0, static_cast<int>(percent*10.)-2);
		int hi = std::max(lo, static_cast<int>(percent*10.)+2);
		Tools::GetRand(lo, hi, 1, &tempRand);
	}

	// bluff, checkbluff
	int bluff = 0;
	Tools::GetRand(1, 100, 1, &bluff);


	// 	Potential
	int potential = (10*(5*static_cast<int>(percent*100.)+10*tempRand*1))/600-myDude;

	int setToHighest = currentHand->getCurrentBeRo()->getHighestSet() - mySet;

	// temp fr das Vielfache des Small Blind, sodass HighestSet zu hoch ist
	int tempFold = 0;
	// 		tempFold = (currentHand->getPlayerArray()[0]->getMyAverageSets())/(6*currentHand->getSmallBlind());
	Tools::GetRand(4, 6, 1, &tempFold);

	// FOLD
	// --> wenn potential negativ oder HighestSet zu hoch
	if( (potential*setToHighest<0 || (setToHighest > tempFold * currentHand->getSmallBlind() &&  potential<1) || (setToHighest > 3 * tempFold * currentHand->getSmallBlind() &&  potential<2) || (setToHighest > 9 * tempFold * currentHand->getSmallBlind() &&  potential<3) || (setToHighest > 20*tempFold * currentHand->getSmallBlind() &&  potential<4) || (setToHighest > 40 *tempFold * currentHand->getSmallBlind() &&  potential<5)) && percent < 0.90 && bluff > 15) {
		myAction = PLAYER_ACTION_FOLD;
	} else {
		// CHECK und BET --> wenn noch keiner was gesetzt hat
		if(currentHand->getCurrentBeRo()->getHighestSet() == 0) {
			// CHECK --> wenn Potential klein
			if((potential<2 || bluff >= 92) && bluff > 15) {
				// check
				myAction = PLAYER_ACTION_CHECK;
			}
			// BET --> wenn Potential hoch
			else {

				if(bluff <= 5) mySet = (bluff+3) * currentHand->getSmallBlind();
				else {
					if(bluff <= 15 ) mySet = ((bluff-1)/5) * 2 * currentHand->getSmallBlind();
					// je hÃ¯Â¿Åer das Potential, desto hÃ¯Â¿Åher der Einsatz (zur Basis SmallBlind)
					else { mySet = std::max(0, (potential-1) * 4 * currentHand->getSmallBlind()); }
				}

				// All In
				if(mySet >= myCash + oldMySet) {
					mySet = oldMySet + myCash;
					myCash = 0;
					myAction = PLAYER_ACTION_ALLIN;
					if(mySet < 2 * currentHand->getSmallBlind()) {
						currentHand->getCurrentBeRo()->setFullBetRule(true);
					}

				}
				// sonst
				else {
					int delta = mySet - oldMySet;
					if (delta > 0) {
						myCash -= delta;
					} else {
						mySet = oldMySet;
					}
					myAction = PLAYER_ACTION_BET;
				}
				{ int _oldHS = currentHand->getCurrentBeRo()->getHighestSet(); currentHand->getCurrentBeRo()->setHighestSet(mySet); if(mySet > _oldHS) currentHand->getCurrentBeRo()->setMinimumRaise(mySet - _oldHS); }
			}

		}
		// CALL und RAISE --> wenn bereits gesetzt wurde
		else {
			// RAISE --> wenn Potential besonders gut
			if((potential >=4 && 2 * tempFold * currentHand->getSmallBlind() >= currentHand->getCurrentBeRo()->getHighestSet()) || (bluff <= 2 && 4 * tempFold * currentHand->getSmallBlind() >= currentHand->getCurrentBeRo()->getHighestSet())) {

				int raise = 0;

				// bluff - raise
				if(bluff <= 2 ) raise = bluff * currentHand->getCurrentBeRo()->getHighestSet();
				// Betrag, der ber dem aktuell HighestSet gesetzt werden soll
				else raise = std::max(0, (potential - 3) * currentHand->getCurrentBeRo()->getHighestSet());

				// All In
				if(currentHand->getCurrentBeRo()->getHighestSet() + raise >= myCash + mySet) {
					const int oldHighestSet = currentHand->getCurrentBeRo()->getHighestSet();
					const int oldMinimumRaise = currentHand->getCurrentBeRo()->getMinimumRaise();

					mySet = oldMySet + myCash;
					myCash = 0;
					myAction = PLAYER_ACTION_ALLIN;
					if(mySet > oldHighestSet && mySet - oldHighestSet < oldMinimumRaise) {
						currentHand->getCurrentBeRo()->setFullBetRule(true);
					}
					if(mySet > oldHighestSet) { currentHand->getCurrentBeRo()->setHighestSet(mySet); currentHand->getCurrentBeRo()->setMinimumRaise(mySet - oldHighestSet); }

				}
				// sonst
				else {

					myCash = myCash + mySet - currentHand->getCurrentBeRo()->getHighestSet() - raise;
					mySet = currentHand->getCurrentBeRo()->getHighestSet() + raise;
					{ int _oldHS = currentHand->getCurrentBeRo()->getHighestSet(); currentHand->getCurrentBeRo()->setHighestSet(mySet); if(mySet > _oldHS) currentHand->getCurrentBeRo()->setMinimumRaise(mySet - _oldHS); }
					myAction = PLAYER_ACTION_RAISE;
				}
			}
			// CALL --> bei normalen Potential
			else {
				// All In
				if(currentHand->getCurrentBeRo()->getHighestSet() >= myCash + mySet) {

					mySet = oldMySet + myCash;
					myCash = 0;
					myAction = PLAYER_ACTION_ALLIN;

				}
				// sonst
				else {
					myCash = myCash - currentHand->getCurrentBeRo()->getHighestSet() + mySet;
					mySet = currentHand->getCurrentBeRo()->getHighestSet();
					myAction = PLAYER_ACTION_CALL;
				}
			}
		}
	}
	myCash = std::max(0, myCash);
	myLastRelativeSet = mySet - oldMySet;
}

void LocalPlayer::setIsSessionActive(bool active)
{
	myIsSessionActive = active;
}

bool LocalPlayer::isSessionActive() const
{
	return myIsSessionActive;
}

void LocalPlayer::setIsKicked(bool kicked)
{
	myIsKicked = kicked;
}

bool LocalPlayer::isKicked() const
{
	return myIsKicked;
}

void LocalPlayer::setIsMuted(bool muted)
{
	myIsMuted = muted;
}

bool LocalPlayer::isMuted() const
{
	return myIsMuted;
}

bool LocalPlayer::checkIfINeedToShowCards()
{
	if (!currentHand) return false;
	std::list<unsigned> playerNeedToShowCardsList = currentHand->getBoard()->getPlayerNeedToShowCards();
	for(auto it = playerNeedToShowCardsList.begin(); it != playerNeedToShowCardsList.end(); ++it) {
		if(*it == myUniqueID) return true;
	}

	return false;
}

void LocalPlayer::markRemoteAction()
{
	m_lastRemoteActionTimer.restart();
}

unsigned LocalPlayer::getTimeSecSinceLastRemoteAction() const
{
	return m_lastRemoteActionTimer.elapsed().total_seconds();
}
