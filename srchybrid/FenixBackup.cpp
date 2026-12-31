//this file is part of eMule
//Copyright (C)2002-2024 Merkur ( strEmail.Format("%s@%s", "devteam", "emule-project.net") / https://www.emule-project.net )
//
//This program is free software; you can redistribute it and/or
//modify it under the terms of the GNU General Public License
//as published by the Free Software Foundation; either
//version 2 of the License, or (at your option) any later version.
//
//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.
//
//You should have received a copy of the GNU General Public License
//along with this program; if not, write to the Free Software
//Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
#include "stdafx.h"
#include "FenixBackup.h"
#include "Preferences.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

static CString FenixBackup_EnsureSlash(const CString &strDir)
{
	CString strResult(strDir);
	if (!strResult.IsEmpty() && strResult.Right(1) != _T("\\") && strResult.Right(1) != _T("/"))
		strResult += _T("\\");
	return strResult;
}

static int FenixBackup_CopyMask(const CString &strSourceDir, const CString &strTargetDir, LPCTSTR pszMask)
{
	int iCopied = 0;
	CFileFind finder;
	for (BOOL bFound = finder.FindFile(strSourceDir + pszMask); bFound;) {
		bFound = finder.FindNextFile();
		if (finder.IsDots() || finder.IsDirectory())
			continue;
		// Copy to a temp name and rename over the previous backup: CopyFile is
		// not atomic, so a failed copy must never truncate the last good backup.
		const CString strTarget = strTargetDir + finder.GetFileName();
		const CString strTemp = strTarget + _T(".fnxtmp");
		if (::CopyFile(finder.GetFilePath(), strTemp, FALSE)
			&& ::MoveFileEx(strTemp, strTarget, MOVEFILE_REPLACE_EXISTING))
		{
			++iCopied;
		} else
			::DeleteFile(strTemp);
	}
	finder.Close();
	return iCopied;
}

bool FenixBackup_CreateConfigBackup(bool bDoubleBackup)
{
	const CString strConfigDir = FenixBackup_EnsureSlash(thePrefs.GetMuleDirectory(EMULE_CONFIGDIR));
	if (strConfigDir.IsEmpty() || !::PathFileExists(strConfigDir))
		return false;

	const CString strBackupDir = strConfigDir + _T("Backup\\");
	const CString strBackup2Dir = strConfigDir + _T("Backup2\\");

	if (bDoubleBackup && ::PathFileExists(strBackupDir)) {
		if (::PathFileExists(strBackup2Dir) || ::CreateDirectory(strBackup2Dir, NULL))
			FenixBackup_CopyMask(strBackupDir, strBackup2Dir, _T("*.*"));
	}

	if (!::PathFileExists(strBackupDir) && !::CreateDirectory(strBackupDir, NULL))
		return false;

	int iCopied = 0;
	iCopied += FenixBackup_CopyMask(strConfigDir, strBackupDir, _T("*.ini"));
	iCopied += FenixBackup_CopyMask(strConfigDir, strBackupDir, _T("*.dat"));
	iCopied += FenixBackup_CopyMask(strConfigDir, strBackupDir, _T("*.met"));

	return iCopied > 0;
}
