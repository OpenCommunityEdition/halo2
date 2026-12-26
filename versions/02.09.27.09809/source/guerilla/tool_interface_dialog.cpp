/* ---------- headers */

#include "stdafx.h"
#include "cseries/cseries.h"
#include "tag_files/tag_groups.h"
#include "guerilla/tool_interface_dialog.h"
#include "guerilla/PropTree.h"
#include "guerilla/PropTreeItemCombo.h"
#include "guerilla/PropTreeItemEdit.h"
#include "guerilla/PropTreeItemFilePath.h"
#include "guerilla/error_dialog.h"
#include "guerilla/guerilla_application.h"
#include "guerilla/resource.h"
#include "guerilla/tag_import_windows.h"
#include "guerilla/tool_command_history.h"
#include "guerilla/windows_import_output_generator.h"

#include <map>

/* ---------- constants */

#define THIS_FILE ".\\tool_interface_dialog.cpp"

/* ---------- types */

// a combo box that shows only the items that belong to its current selection
class CPropTreeOptionCombo : public CPropTreeItemCombo
{
public:
	virtual void OnCommit()
	{
		CPropTreeItemCombo::OnCommit();

		long selection = GetCurSel();

		if (selection != last_selection)
		{
			CPropTreeItem* item = reinterpret_cast<CPropTreeItem*>(GetItemData(last_selection));

			if (item && item != reinterpret_cast<CPropTreeItem*>(CB_ERR))
			{
				item->Hide(TRUE);
			}

			item = reinterpret_cast<CPropTreeItem*>(GetItemData(selection));

			if (item && item != reinterpret_cast<CPropTreeItem*>(CB_ERR))
			{
				item->Hide(FALSE);
			}
		}

		last_selection = selection;
	}

	virtual void AddOptionTree(CPropTreeItem* first_item, CString name, long value)
	{
		long index = AddString(name);

		if (index != CB_ERR)
		{
			values[index] = value;
			SetItemData(index, reinterpret_cast<DWORD_PTR>(first_item));

			if (first_item)
			{
				first_item->Hide(TRUE);
			}
		}
	}

	virtual void SetInitialSelection(long selection)
	{
		last_selection = NONE;
		SetCurSel(selection);
		OnCommit();
	}

	virtual void extract_arguments(long* value, CStringArray* arguments)
	{
		CString name = GetItemText();

		arguments->Add(name);
		*value = values[last_selection];

		CPropTreeItem* item = reinterpret_cast<CPropTreeItem*>(GetItemData(last_selection));

		if (item && item != reinterpret_cast<CPropTreeItem*>(CB_ERR))
		{
			while (item)
			{
				CString argument = item->GetItemText();

				arguments->Add(argument);
				item = item->GetGroupSibling();
			}
		}
	}

private:
	long last_selection;
	std::map<long, long> values;
};

// a check box whose text is "yes" or "no"
class tool_interface_dialog::CPropTreeCheckItem : public CPropTreeItem
{
public:
	virtual CString GetItemText()
	{
		return CString(IsChecked() ? "yes" : "no");
	}

	virtual void SetItemText(CString text)
	{
		Check(text.CompareNoCase("no") != 0);
	}
};

/* ---------- message map */

BEGIN_MESSAGE_MAP(tool_interface_dialog, property_tree_dialog_base)
END_MESSAGE_MAP()

/* ---------- code */

tool_interface_dialog::tool_interface_dialog(CWnd* parent) :
	property_tree_dialog_base(NONE, parent)
{
}

tool_interface_dialog::~tool_interface_dialog()
{
}

void tool_interface_dialog::OnOK()
{
	CDialog::OnOK();

	windows_import_output_generator output_generator;
	CString command_line;
	CStringArray arguments;
	CString verb;
	bool use_release = false;
	long command_index;

	command_combo->extract_arguments(&command_index, &arguments);

	import_class const* import = tool_command_history_get_class(command_index);

	verb = arguments[0];
	arguments[0].Replace(' ', '-');

	for (long argument_index = 0; argument_index < arguments.GetSize(); argument_index++)
	{
		CString argument = arguments[argument_index];

		// the first one is the verb
		if (argument_index > 0)
		{
			import_class_argument const* class_argument = &import->arguments[argument_index - 1];

			switch (class_argument->type)
			{
			case _import_argument_tag_file:
				if (argument.ReverseFind('.') != -1)
				{
					argument = argument.Left(argument.ReverseFind('.'));
				}
				break;
			case _import_argument_flag:
				use_release = argument.CompareNoCase("yes") == 0;
				break;
			}
		}

		if (argument.IsEmpty() || argument.Find(' ') != -1)
		{
			argument = "\"" + argument + "\"";
		}

		command_line += argument;
		command_line += " ";
	}

	import_command_begin();
	output_generator.set_header(command_line);
	import_command_exec(command_line, use_release, &output_generator);
	import_command_end();

	if (!output_generator.m_output.IsEmpty())
	{
		error_dialog dialog(IDD_TOOL_OUTPUT);

		dialog.message = output_generator.m_output;
		dialog.DoModal();
	}

	arguments.RemoveAt(0);
	tool_command_history_set_last_used(verb, arguments);
}

void tool_interface_dialog::initialize_property_tree(CPropTree* property_tree)
{
	CPropTreeItem* root_item = command_combo = static_cast<CPropTreeOptionCombo*>(property_tree->InsertItem(new CPropTreeOptionCombo()));

	command_combo->CreateComboBox(WS_CHILD | WS_VSCROLL | CBS_DROPDOWNLIST);
	command_combo->ResetContent();
	command_combo->Expand();
	command_combo->Lock();
	root_item->SetLabelText("Tool Command");
	root_item->SetInfoText("");
	root_item->Expand();

	long command_count = tool_command_history_get_count();

	for (long command_index = 0; command_index < command_count; command_index++)
	{
		import_class const* import = tool_command_history_get_class(command_index);
		char const* verb = import->verb;

		if (*verb != '~')
		{
			CPropTreeItem* first_item = NULL;
			CPropTreeItem* previous_item = NULL;
			CStringArray arguments;

			tool_command_history_get_arguments(command_index, &arguments);
			arguments.SetSize(import->argument_count);

			long argument_index = 0;

			if (import->argument_count > 0)
			{
			for (; argument_index < import->argument_count; argument_index++)
			{
				import_class_argument const* argument = &import->arguments[argument_index];
				CPropTreeItem* item = NULL;

				switch (argument->type)
				{
				case _import_argument_source_directory:
				case _import_argument_data_file:
					item = property_tree->InsertItem(new CPropTreeItemFilePath(argument->type == _import_argument_source_directory, false, get_root_directory() + "\\data", static_cast<char const*>(argument->definition)), root_item);
					break;
				case _import_argument_relative_directory:
				case _import_argument_tag_file:
				case _import_argument_any_tag_file:
					item = property_tree->InsertItem(new CPropTreeItemFilePath(argument->type == _import_argument_relative_directory, argument->type == _import_argument_tag_file, get_root_directory() + "\\tags", static_cast<char const*>(argument->definition)), root_item);
					break;
				case _import_argument_directory:
				case _import_argument_font_file:
					item = property_tree->InsertItem(new CPropTreeItemFilePath(argument->type == _import_argument_directory, false, "", static_cast<char const*>(argument->definition)), root_item);
					break;
				case _import_argument_unused8:
				case _import_argument_string:
					item = property_tree->InsertItem(new CPropTreeItemEdit(), root_item);
					switch (argument->type)
					{
					case _import_argument_unused8:
						static_cast<CPropTreeItemEdit*>(item)->SetValueFormat(CPropTreeItemEdit::ValueFormatNumber);
						break;
					case _import_argument_string:
						static_cast<CPropTreeItemEdit*>(item)->SetValueFormat(CPropTreeItemEdit::ValueFormatText);
						break;
					}
					break;
				case _import_argument_flag:
					item = property_tree->InsertItem(new CPropTreeCheckItem(), root_item);
					item->HasCheckBox(NULL, TRUE);
					break;
				case _import_argument_enum:
				{
					CPropTreeItemCombo* combo = new CPropTreeItemCombo();
					enum_definition const* definition;

					item = property_tree->InsertItem(combo, root_item);
					combo->CreateComboBox(WS_CHILD | WS_VSCROLL | CBS_DROPDOWNLIST);
					combo->ResetContent();
					definition = static_cast<enum_definition const*>(argument->definition);

					if (definition)
					{
						for (long string_index = 0; string_index < definition->count; string_index++)
						{
							if (strlen(definition->strings[string_index]))
							{
								combo->AddString(definition->strings[string_index]);
							}
						}
					}

					combo->SetCurSel(0);
					break;
				}
				case _import_argument_options:
				{
					CPropTreeItemCombo* combo = new CPropTreeItemCombo();

					item = property_tree->InsertItem(combo, root_item);
					combo->CreateComboBox(WS_CHILD | WS_VSCROLL | CBS_DROPDOWNLIST);
					combo->ResetContent();

					if (argument->definition)
					{
						CString options(static_cast<char const*>(argument->definition));
						csstrtok_data data;
						char* buffer = options.GetBuffer(options.GetLength() + 1);
						char* option = csstrtok(buffer, "|", false, &data);

						while (option && *option)
						{
							combo->AddString(option);
							option = csstrtok(NULL, "|", false, &data);
						}
					}

					combo->SetCurSel(0);
					break;
				}
				default:
					match_unreachable(THIS_FILE, 313);
					break;
				}

				item->SetLabelText(argument->name);
				item->SetInfoText(argument->description);
				item->SetItemText(arguments[argument_index]);

				if (previous_item)
				{
					previous_item->SetGroupSibling(item);
				}

				previous_item = item;

				if (!first_item)
				{
					first_item = item;
				}
			}
			}

			command_combo->AddOptionTree(first_item, verb, command_index);
		}
	}

	command_combo->SetInitialSelection(0);
}
