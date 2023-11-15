#pragma once

#include <string>
#include <QLabel>
#include <opencv2/opencv.hpp>
#include "playerPosition.h"
#include "dealerPosition.h"
#include <iostream>
#include <Windows.h>

#include "card.h"

DealerPosition getDealerPosition(Card card);

PlayerPosition getPlayerPosition(std::vector<Card> hand, bool dasOffered);

bool isSoftHand(std::vector<Card> cards);

std::string generateCardShortHandName(const Card& card);

bool isTenValueCard(const Rank& rank);

int getSoftTotalExcludingAces(std::vector<Card> hand);

int computeHandTotal(std::vector<Card> hand);

BOOL CALLBACK MonitorEnumProc(HMONITOR hMonitor, HDC hdcMonitor, LPRECT lprcMonitor, LPARAM dwData);
