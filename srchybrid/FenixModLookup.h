// eMule Fenix - GPL-2.0-or-later. See license.txt.
#pragma once

// Optional local data files under the active config directory:
// ip-to-country.csv, fakes.dat and opt-in fincan.met.
// Empty result means unknown. Informational lookups never alter scores/bans.
// The country list is large: it is loaded in the background on first use (empty
// results meanwhile) and hRepaint is redrawn once it is available.
CString Fenix_GetCountryName(uint32 networkIP, HWND hRepaint = NULL);
CString Fenix_GetFakeTitle(const uchar* hash, uint64 size);
CString Fenix_GetCommunityHashInfo(const uchar* hash);
// Starts reading fakes.dat in the background, before the first download needs it.
void Fenix_PreloadModDatabases();
void Fenix_ReloadModDatabases();
