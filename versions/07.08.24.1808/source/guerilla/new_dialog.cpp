/* ---------- headers */

#include "stdafx.h"
#include "architect/h2alang/h2alang.h"
#include "cseries/cseries.h"
#include "tag_files/tag_groups.h"
#include "guerilla/new_dialog.h"

/* ---------- message map */

BEGIN_MESSAGE_MAP(new_dialog, CDialog)
END_MESSAGE_MAP()

/* ---------- code */

new_dialog::new_dialog(CWnd* parent) :
	CDialog(new_dialog::IDD, parent)
{
	m_group_tag = NONE;
}

void new_dialog::DoDataExchange(CDataExchange* data_exchange)
{
	CDialog::DoDataExchange(data_exchange);
	DDX_Control(data_exchange, IDC_NEW_GROUP, m_group_combo_box);

	if (!data_exchange->m_bSaveAndValidate)
	{
		tag_group* group = tag_group_get_next(NULL);

		for (group = tag_group_get_next(NULL); group; group = tag_group_get_next(group))
		{
			// only the groups that the tools for the public can write
			if (group->child_count == 0 &&
				(group->group_tag == 'bitm' || group->group_tag == 'scnr' || group->group_tag == 'sky ' || group->group_tag == 'sbsp' || group->group_tag == 'shad'))
			{
				short index = m_group_combo_box.AddString(c_string_resource(group->name).c_str());

				if (index != CB_ERR)
				{
					m_group_combo_box.SetItemData(index, group->group_tag);
				}
			}
		}

		m_group_combo_box.SetCurSel(0);
	}
	else
	{
		short index = m_group_combo_box.GetCurSel();

		if (index != CB_ERR)
		{
			m_group_tag = m_group_combo_box.GetItemData(index);
		}
		else
		{
			m_group_tag = NONE;
		}
	}
}
