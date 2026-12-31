#pragma once

// MFC's CMenu methods take UINT menu identifiers. Passing a submenu HMENU
// as that identifier truncates the handle on x64. Find the submenu by its
// pointer-sized handle and operate on its position instead.
inline int FindSubMenuPosition(const CMenu &parent, const CMenu &child)
{
	const HMENU hParent = parent.GetSafeHmenu();
	const HMENU hChild = child.GetSafeHmenu();
	if (hParent == NULL || hChild == NULL)
		return -1;

	const int iCount = ::GetMenuItemCount(hParent);
	for (int i = 0; i < iCount; ++i)
		if (::GetSubMenu(hParent, i) == hChild)
			return i;
	return -1;
}

inline bool SetSubMenuEnabled(CMenu &parent, const CMenu &child, UINT uState)
{
	const int iPosition = FindSubMenuPosition(parent, child);
	if (iPosition < 0)
		return false;
	return ::EnableMenuItem(parent.GetSafeHmenu(), static_cast<UINT>(iPosition),
		MF_BYPOSITION | (uState & (MF_DISABLED | MF_GRAYED))) != static_cast<UINT>(-1);
}

inline bool RemoveSubMenu(CMenu &parent, const CMenu &child)
{
	const int iPosition = FindSubMenuPosition(parent, child);
	return iPosition >= 0
		&& ::RemoveMenu(parent.GetSafeHmenu(), static_cast<UINT>(iPosition),
			MF_BYPOSITION) != FALSE;
}
