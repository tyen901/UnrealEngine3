/*=============================================================================
	UnCrcTable.h: Shared Core CRC lookup table.
=============================================================================*/

#pragma once

#include <array>
#include <cstdint>

extern const std::array<std::uint32_t, 256> GCRCTable;
