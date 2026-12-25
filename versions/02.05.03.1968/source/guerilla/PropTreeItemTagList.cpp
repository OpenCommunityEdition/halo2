/* ---------- headers */

#include "stdafx.h"
#include "guerilla/PropTree.h"
#include "guerilla/PropTreeItemTagList.h"
#include "guerilla/file_finder.h"

/* ---------- code */

CPropTreeItemTagList::CPropTreeItemTagList(unsigned long group_tag) :
	m_group_tag(group_tag)
{
}

bool CPropTreeItemTagList::valid_selection()
{
	return GetItemValue() != GetCount() - 2;
}

void CPropTreeItemTagList::OnCommit()
{
	LPARAM previous_value = GetItemValue();

	CPropTreeItemCombo::OnCommit();

	if (GetItemValue() == GetCount() - 1)
	{
		file_finder finder(&m_group_tag, 1);

		finder.set_title(CString("Find tag to replace '") + GetLabelText() + "'");

		if (finder.find())
		{
			CString path = finder.get_path();

			if (path.ReverseFind('.') != -1)
			{
				path = path.Left(path.ReverseFind('.'));
			}

			InsertString(0, path);
			SetItemValue(0);
			Check(TRUE);
		}
		else
		{
			SetItemValue(previous_value);
		}
	}
}
