#pragma once
#include <guiddef.h>
#include <string>


GUID generateGuid();

std::string guidToString(const GUID& g);