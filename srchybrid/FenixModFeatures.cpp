#include "stdafx.h"
#include "emule.h"
#include "FenixModFeatures.h"
#include "Preferences.h"
#include "OtherFunctions.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

bool Fenix_IsGoodSourceIP(uint32 nIP)
{
	if (IsGoodIP(nIP))
		return true;
	if (!thePrefs.GetFenixLanCastEnabled())
		return false;
	if (nIP == 0 || (uint8)nIP == 127 || (uint8)nIP >= 224)
		return false;
	return IsLANIP(nIP);
}

bool Fenix_UseAdvancedA4AF()
{
	return thePrefs.GetFenixXtremeUploadEnabled()
		|| thePrefs.GetFenixEastShareEnabled()
		|| thePrefs.GetFenixMorphShareEnabled()
		|| thePrefs.GetFenixSivkaSlotsEnabled()
		|| thePrefs.GetFenixFileAdvancedEnabled();
}

bool Fenix_UseAutoSourceSaver()
{
	return thePrefs.GetFenixMorphShareEnabled()
		|| thePrefs.GetFenixEastShareEnabled()
		|| thePrefs.GetFenixXtremeUploadEnabled()
		|| thePrefs.GetFenixSivkaSlotsEnabled()
		|| thePrefs.GetFenixFileAdvancedEnabled();
}

bool Fenix_UseAutoSourceCleanup()
{
	return thePrefs.GetFenixSivkaSlotsEnabled()
		|| thePrefs.GetFenixEastShareEnabled()
		|| thePrefs.GetFenixXtremeUploadEnabled()
		|| thePrefs.GetFenixFileAdvancedEnabled();
}

bool Fenix_UseAdvancedUploadQueueClasses()
{
	return thePrefs.GetFenixXtremeUploadEnabled()
		|| thePrefs.GetFenixMorphShareEnabled()
		|| thePrefs.GetFenixEastShareEnabled()
		|| thePrefs.GetFenixSivkaSlotsEnabled()
		|| thePrefs.GetFenixFileAdvancedEnabled();
}

bool Fenix_UseNAFCAdapterFeedback()
{
	// USS mide latencia con pings; NAFC lee el adaptador en el throttler y no envia pings
	return thePrefs.IsDynUpEnabled();
}

