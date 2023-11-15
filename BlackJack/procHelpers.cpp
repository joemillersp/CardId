#include "procHelpers.h"

DealerPosition getDealerPosition(Card card)
{
	switch (card.getRank())
	{
	case Rank::TWO:  return DealerPosition::D_2;
	case Rank::THREE:  return DealerPosition::D_3;
	case Rank::FOUR:  return DealerPosition::D_4;
	case Rank::FIVE:  return DealerPosition::D_5;
	case Rank::SIX:  return DealerPosition::D_6;
	case Rank::SEVEN:  return DealerPosition::D_7;
	case Rank::EIGHT:  return DealerPosition::D_8;
	case Rank::NINE:  return DealerPosition::D_9;
	case Rank::TEN:  return DealerPosition::D_10;
	case Rank::JACK:  return DealerPosition::D_10;
	case Rank::QUEEN:  return DealerPosition::D_10;
	case Rank::KING:  return DealerPosition::D_10;
	case Rank::ACE:  return DealerPosition::D_A;
	default: return DealerPosition::ERR;
	}
}

PlayerPosition getPlayerPosition(std::vector<Card> hand, bool dasOffered)
{
	int playerTotal = computeHandTotal(hand);
	if (playerTotal > 21) {
		return PlayerPosition::BUST;
	}
	// SPLITS
	if (hand.size() == 2 && hand[0].getRank() == hand[1].getRank()) {
		switch (hand[0].getRank()) {
		case Rank::ACE: return dasOffered ? PlayerPosition::P_AA_DAS : PlayerPosition::P_AA;
		case Rank::TWO: return dasOffered ? PlayerPosition::P_22_DAS : PlayerPosition::P_22;
		case Rank::THREE: return dasOffered ? PlayerPosition::P_33_DAS : PlayerPosition::P_33;
		case Rank::FOUR: return dasOffered ? PlayerPosition::P_44_DAS : PlayerPosition::P_44;
		case Rank::FIVE: return dasOffered ? PlayerPosition::P_55_DAS : PlayerPosition::P_55;
		case Rank::SIX: return dasOffered ? PlayerPosition::P_66_DAS : PlayerPosition::P_66;
		case Rank::SEVEN: return dasOffered ? PlayerPosition::P_77_DAS : PlayerPosition::P_77;
		case Rank::EIGHT: return dasOffered ? PlayerPosition::P_88_DAS : PlayerPosition::P_88;
		case Rank::NINE: return dasOffered ? PlayerPosition::P_99_DAS : PlayerPosition::P_99;
		case Rank::TEN: return dasOffered ? PlayerPosition::P_1010_DAS : PlayerPosition::P_1010;
		case Rank::JACK: return dasOffered ? PlayerPosition::P_1010_DAS : PlayerPosition::P_1010;
		case Rank::KING: return dasOffered ? PlayerPosition::P_1010_DAS : PlayerPosition::P_1010;
		case Rank::QUEEN: return dasOffered ? PlayerPosition::P_1010_DAS : PlayerPosition::P_1010;
		}
	}

	// SOFT HAND
	if (isSoftHand(hand)) {
		switch (getSoftTotalExcludingAces(hand)) {
		case 2: return PlayerPosition::P_A2;
		case 3: return PlayerPosition::P_A3;
		case 4: return PlayerPosition::P_A4;
		case 5: return PlayerPosition::P_A5;
		case 6: return PlayerPosition::P_A6;
		case 7: return PlayerPosition::P_A7;
		case 8: return PlayerPosition::P_A8;
		case 9: return PlayerPosition::P_A9;

		}
	}

	// HARD HANDS
	switch (playerTotal) {
	case 4: return PlayerPosition::P_4;
	case 5: return PlayerPosition::P_5;
	case 6: return PlayerPosition::P_6;
	case 7: return PlayerPosition::P_7;
	case 8: return PlayerPosition::P_8;
	case 9: return PlayerPosition::P_9;
	case 10: return PlayerPosition::P_10;
	case 11: return PlayerPosition::P_11;
	case 12: return PlayerPosition::P_12;
	case 13: return PlayerPosition::P_13;
	case 14: return PlayerPosition::P_14;
	case 15: return PlayerPosition::P_15;
	case 16: return PlayerPosition::P_16;
	case 17: return PlayerPosition::P_17;
	case 18: return PlayerPosition::P_18;
	case 19: return PlayerPosition::P_19;
	case 20: return PlayerPosition::P_20;
	case 21: return PlayerPosition::P_21;
	}


	return PlayerPosition::ERR;
}

bool isSoftHand(std::vector<Card> cards) {
	int sum = 0;
	bool hasAce = false;
	for (const auto& card : cards) {
		Rank rank = card.getRank();
		if (rank == Rank::ACE) {
			hasAce = true; // Found an Ace
			sum += 11; // Optimistically count Ace as 11
		}
		else {
			// Add the value of the card to the sum
			sum += (rank >= Rank::TEN) ? 10 : static_cast<int>(rank);
		}
	}
	// If the total is over 21 and there's an Ace in the hand, count the Ace as 1 instead
	if (sum > 21 && hasAce) {
		sum -= 10; // Adjusting Ace value from 11 to 1
	}
	// A soft hand contains an Ace counted as 11 without busting
	return hasAce && sum <= 21;
}

std::string generateCardShortHandName(const Card& card) {
	std::string rank;
	std::string suit;

	switch (card.getRank()) {
	case Rank::ACE:  rank = "A-"; break;
	case Rank::JACK: rank = "J-"; break;
	case Rank::QUEEN: rank = "Q-"; break;
	case Rank::KING: rank = "K-"; break;
	default: rank = std::to_string(static_cast<int>(card.getRank())) + "-";
	}

	switch (card.getSuit()) {
	case Suit::Hearts:   suit = "Hearts"; break;
	case Suit::Diamonds: suit = "Diamonds"; break;
	case Suit::Clubs:    suit = "Clubs"; break;
	case Suit::Spades:   suit = "Spades"; break;
	}

	return rank + suit;
}

int getSoftTotalExcludingAces(std::vector<Card> hand) {
	int totalExcludingAces = 0;
	int aceCount = 0;

	// First, add up the total of the non-Ace cards and count the Aces.
	for (const Card& card : hand) {
		Rank rank = card.getRank();
		if (rank == Rank::ACE) {
			aceCount++; // Count the number of Aces
		}
		else {
			totalExcludingAces += (rank >= Rank::TEN) ? 10 : static_cast<int>(rank);
		}
	}

	// Now check if including an Ace as 11 would make the hand soft
	if (aceCount > 0 && (totalExcludingAces + 11 + (aceCount - 1) <= 21)) {
		// It's a soft hand because including one Ace as 11 does not bust the hand
		return totalExcludingAces;
	}
	else {
		// This error message might not be necessary since we don't have a soft hand here
		std::cerr << "Error: This is not a soft hand." << std::endl;
		return -1; // You may handle this error case as appropriate for your program
	}
}

bool isTenValueCard(const Rank& rank)
{
	return rank == Rank::TEN || rank == Rank::JACK || rank == Rank::QUEEN || rank == Rank::KING;
}

int computeHandTotal(std::vector<Card> hand)
{
	int total = 0;
	int aceCount = 0;

	// First, add up the total of the non-Ace cards and count the Aces.
	for (const Card& card : hand) {
		Rank rank = card.getRank();
		if (rank == Rank::ACE) {
			aceCount++;
		}
		else {
			// Add the value of the card to the total
			total += (rank >= Rank::TEN) ? 10 : static_cast<int>(rank);
		}
	}

	// Now, add the Aces to the total, using 11 for the first Ace if it doesn't bust the hand,
	// and 1 for the rest of the Aces.
	for (int i = 0; i < aceCount; ++i) {
		if (total + 11 > 21) {
			total += 1; // Use Ace as 1 if 11 would bust the hand
		}
		else {
			total += (i == 0) ? 11 : 1; // Use 11 for the first Ace, if possible
		}
	}

	return total;
}

BOOL CALLBACK MonitorEnumProc(HMONITOR hMonitor, HDC hdcMonitor, LPRECT lprcMonitor, LPARAM dwData) {
	MONITORINFOEX mi;
	mi.cbSize = sizeof(MONITORINFOEX);
	GetMonitorInfo(hMonitor, &mi);

	// Check if this is the primary monitor
	if (!(mi.dwFlags & MONITORINFOF_PRIMARY)) {
		// We use the rectangle of the monitor (left, top, right, bottom)
		// Copy the monitor rect to our passed-in LPARAM (which we know is a pointer to RECT)
		CopyRect((LPRECT)dwData, lprcMonitor);
		return FALSE;  // Stop enumeration after second monitor is found
	}

	return TRUE;
}