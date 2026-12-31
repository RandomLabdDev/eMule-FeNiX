#ifndef __MODVERSION_H__
#define __MODVERSION_H__

#if _MSC_VER > 1000
#pragma once
#endif

#ifndef _T
#define _T(x)	x
#endif

#define _chSTR(x)		_T(#x)
#define chSTR(x)		_chSTR(x)

#define MOD_VERSION_MJR     0
#define MOD_VERSION_MIN     70
#define MOD_VERSION_BUILD   2
#define MOD_VERSION         _T("Emule-Fenix 0.70a")
#define MOD_VERSION_LONG    _T("Emule-Fenix 0.70a")

#endif /* !__MODVERSION_H__ */
