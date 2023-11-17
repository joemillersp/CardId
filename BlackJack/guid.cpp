#include "guid.h"
#include <combaseapi.h>

#include <sstream>
#include <iomanip>
#include <iostream>

GUID generateGuid()
{
	GUID g;
	(void)CoCreateGuid(&g);
	return g;
}

std::string guidToString(const GUID& g)
{
	std::ostringstream ss;

	ss << std::hex << std::setfill('0')
		<< std::setw(8) << g.Data1 << "-"
		<< std::setw(4) << g.Data2 << "-"
		<< std::setw(4) << g.Data3 << "-";

	for (int i = 0; i < 2; ++i)
		ss << std::setw(2) << static_cast<int>(g.Data4[i]);

	ss << "-";

	for (int i = 2; i < 8; ++i)
		ss << std::setw(2) << static_cast<int>(g.Data4[i]);

	return ss.str();
}