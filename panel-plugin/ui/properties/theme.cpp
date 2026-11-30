/*
 * OU Setting: Theme sub-page.
 *
 * Overrides GTK and icon theme selection from one place. Both the GNOME
 * gsettings keys and the XFCE xsettings channel are written so XFCE and
 * GTK applications agree on the active theme.
 *
 * Licensed under GPL-2.0-or-later, same as the upstream MeowMenu project.
 */

#include "settings-dialog.h"

#include "ui/properties/common.h"
#include "ui/slot.h"

#include <gtk/gtk.h>
#include <glib/gi18n-lib.h>
#include <xfconf/xfconf.h>
#include <pango/pango.h>

#include <set>
#include <string>
#include <vector>

using namespace WhiskerMenu;

namespace
{

/* Clip long theme names so the page keeps its compact width. */
void limit_combo_width(GtkWidget* combo)
{
	gtk_widget_set_hexpand(combo, false);
	gtk_widget_set_size_request(combo, 180, -1);

	GList* cells = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(combo));
	for (GList* item = cells; item != nullptr; item = item->next)
	{
		if (GTK_IS_CELL_RENDERER_TEXT(item->data))
		{
			g_object_set(item->data,
				"ellipsize", PANGO_ELLIPSIZE_END,
				"max-width-chars", 20,
				nullptr);
		}
	}
	g_list_free(cells);
}

std::vector<std::string> find_theme_dirs(const std::vector<std::string>& roots,
	const std::string& marker)
{
	std::set<std::string> unique;
	for (const std::string& root : roots)
	{
		GDir* dir = g_dir_open(root.c_str(), 0, nullptr);
		if (dir == nullptr)
			continue;

		const gchar* name = nullptr;
		while ((name = g_dir_read_name(dir)) != nullptr)
		{
			if (name[0] == '.')
				continue;
			const std::string candidate = root + "/" + name + "/" + marker;
			if (g_file_test(candidate.c_str(), G_FILE_TEST_EXISTS))
				unique.insert(name);
		}
		g_dir_close(dir);
	}
	return std::vector<std::string>(unique.begin(), unique.end());
}

std::string current_setting(const char* schema, const char* key,
	const char* channel, const char* property)
{
	std::string result;
	GSettings* settings = g_settings_new(schema);
	if (settings != nullptr)
	{
		gchar* value = g_settings_get_string(settings, key);
		if (value != nullptr)
		{
			result = value;
			g_free(value);
		}
		g_object_unref(settings);
	}
	if (result.empty())
	{
		gchar* value = xfconf_channel_get_string(
			xfconf_channel_get(channel), property, nullptr);
		if (value != nullptr)
		{
			result = value;
			g_free(value);
		}
	}
	return result;
}

void fill_combo(GtkComboBoxText* combo, const std::vector<std::string>& values,
	const std::string& current)
{
	for (const std::string& value : values)
		gtk_combo_box_text_append(combo, value.c_str(), value.c_str());
	if (!current.empty())
		gtk_combo_box_set_active_id(GTK_COMBO_BOX(combo), current.c_str());
}

bool run_command(const std::string& command, std::string& message)
{
	gchar* stdout_text = nullptr;
	gchar* stderr_text = nullptr;
	gint status = 0;
	GError* error = nullptr;
	const bool ok = g_spawn_command_line_sync(command.c_str(), &stdout_text,
		&stderr_text, &status, &error);

	if (!ok || status != 0)
	{
		message = error != nullptr
			? error->message
			: (stderr_text != nullptr && *stderr_text != '\0'
				? std::string(stderr_text)
				: std::string("Theme was not changed."));
	}
	if (error != nullptr)
		g_error_free(error);
	g_free(stdout_text);
	g_free(stderr_text);
	return ok && status == 0;
}

bool has_xfwm4_theme(const std::string& theme)
{
	if (theme.empty())
		return false;
	const std::string data = std::string(g_get_user_data_dir()) + "/themes";
	const std::string home = std::string(g_get_home_dir()) + "/.themes";
	return g_file_test((data + "/" + theme + "/xfwm4").c_str(), G_FILE_TEST_IS_DIR)
		|| g_file_test((home + "/" + theme + "/xfwm4").c_str(), G_FILE_TEST_IS_DIR)
		|| g_file_test(("/usr/share/themes/" + theme + "/xfwm4").c_str(), G_FILE_TEST_IS_DIR);
}

void apply_theme(const std::string& gtk_theme, const std::string& icon_theme,
	GtkWidget* status)
{
	std::string message;
	bool ok = true;

	if (!gtk_theme.empty())
	{
		gchar* quoted = g_shell_quote(gtk_theme.c_str());
		std::string command = std::string("gsettings set org.gnome.desktop.interface gtk-theme ") + quoted;
		ok &= run_command(command, message);
		command = std::string("xfconf-query -c xsettings -p /Net/ThemeName -s ") + quoted + " --create";
		ok &= run_command(command, message);

		/* Window decorations are drawn by xfwm4, not GTK: match them to the
		 * selected theme when it ships an xfwm4 variant. */
		if (has_xfwm4_theme(gtk_theme))
		{
			command = std::string("xfconf-query -c xfwm4 -p /general/theme -s ")
				+ quoted + " --create";
			ok &= run_command(command, message);
		}
		g_free(quoted);
	}

	if (!icon_theme.empty())
	{
		gchar* quoted = g_shell_quote(icon_theme.c_str());
		std::string command = std::string("gsettings set org.gnome.desktop.interface icon-theme ") + quoted;
		ok &= run_command(command, message);
		command = std::string("xfconf-query -c xsettings -p /Net/IconThemeName -s ") + quoted + " --create";
		ok &= run_command(command, message);
		g_free(quoted);
	}

	gtk_label_set_text(GTK_LABEL(status), ok
		? "Theme updated. Some applications need restarting."
		: message.c_str());
}

std::string theme_slug(const std::string& name)
{
	std::string slug;
	for (char c : name)
	{
		if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
			slug += c;
		else if (c >= 'A' && c <= 'Z')
			slug += static_cast<char>(c - 'A' + 'a');
		else if (c == ' ' || c == '-' || c == '_')
			slug += '-';
	}
	return slug;
}

std::string first_existing(const std::vector<std::string>& paths)
{
	for (const std::string& path : paths)
	{
		if (g_file_test(path.c_str(), G_FILE_TEST_IS_REGULAR))
			return path;
	}
	return std::string();
}

/* Locate the desktop / login wallpapers a theme ships, if any. */
void theme_wallpapers(const std::string& theme, std::string& desktop, std::string& login)
{
	const std::string slug = theme_slug(theme);
	const std::string data = std::string(g_get_user_data_dir()) + "/backgrounds";
	const std::string home = g_get_home_dir();

	desktop = first_existing({
		data + "/" + slug + ".png",
		data + "/" + slug + ".jpg",
		"/usr/share/backgrounds/" + slug + "/wallpaper.png",
		"/usr/share/backgrounds/" + slug + "/desktop.png",
		"/usr/share/backgrounds/" + slug + ".png",
		home + "/.themes/" + theme + "/wallpapers/" + slug + ".png",
		"/usr/share/themes/" + theme + "/wallpapers/" + slug + ".png"
	});

	login = first_existing({
		data + "/" + slug + "-login.png",
		"/usr/share/backgrounds/" + slug + "/login.png",
		"/usr/share/backgrounds/" + slug + "/login-background.png",
		"/usr/share/backgrounds/" + slug + "/login-" + slug + ".png",
		home + "/.themes/" + theme + "/wallpapers/" + slug + "-login.png",
		"/usr/share/themes/" + theme + "/wallpapers/" + slug + "-login.png"
	});
}

} // namespace

/* init_theme_tab:
 * Builds the Theme page: installed GTK and icon themes, and an Apply button
 * that writes both gsettings and xfconf so the choice is system-wide.
 */
GtkWidget* SettingsDialog::init_theme_tab()
{
	const std::string current_gtk = current_setting(
		"org.gnome.desktop.interface", "gtk-theme", "xsettings", "/Net/ThemeName");
	const std::string current_icons = current_setting(
		"org.gnome.desktop.interface", "icon-theme", "xsettings", "/Net/IconThemeName");

	GtkBox* page = GTK_BOX(gtk_box_new(GTK_ORIENTATION_VERTICAL, 18));
	gtk_container_set_border_width(GTK_CONTAINER(page), 12);

	GtkWidget* grid = make_two_column_section();
	GtkSizeGroup* labels = gtk_size_group_new(GTK_SIZE_GROUP_HORIZONTAL);

	GtkWidget* theme_label = gtk_label_new_with_mnemonic("_GTK theme:");
	GtkWidget* theme_combo = gtk_combo_box_text_new();
	GtkWidget* icon_label = gtk_label_new_with_mnemonic("_Icon theme:");
	GtkWidget* icon_combo = gtk_combo_box_text_new();

	limit_combo_width(theme_combo);
	limit_combo_width(icon_combo);

	/* Rescan on demand: themes installed after the dialog opened are not
	 * visible until the lists are rebuilt. */
	auto refresh = [theme_combo, icon_combo, current_gtk, current_icons]()
	{
		const std::vector<std::string> gtk_themes = find_theme_dirs({
			"/usr/share/themes", "/usr/local/share/themes",
			std::string(g_get_home_dir()) + "/.themes",
			std::string(g_get_user_data_dir()) + "/themes"
		}, "gtk-3.0");
		const std::vector<std::string> icon_themes = find_theme_dirs({
			"/usr/share/icons", "/usr/local/share/icons",
			std::string(g_get_home_dir()) + "/.icons",
			std::string(g_get_user_data_dir()) + "/icons"
		}, "index.theme");

		gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(theme_combo));
		gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(icon_combo));
		fill_combo(GTK_COMBO_BOX_TEXT(theme_combo), gtk_themes, current_gtk);
		fill_combo(GTK_COMBO_BOX_TEXT(icon_combo), icon_themes, current_icons);
	};
	refresh();

	add_form_row(grid, COLUMN_C1, 0, theme_label, theme_combo, false, labels);
	add_form_row(grid, COLUMN_C1, 1, icon_label, icon_combo, false, labels);
	gtk_label_set_mnemonic_widget(GTK_LABEL(theme_label), theme_combo);
	gtk_label_set_mnemonic_widget(GTK_LABEL(icon_label), icon_combo);

	GtkWidget* use_desktop_wallpaper = gtk_check_button_new_with_label(
		_("Use the theme's desktop wallpaper"));
	GtkWidget* use_login_wallpaper = gtk_check_button_new_with_label(
		_("Use the theme's login wallpaper"));
	gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(use_desktop_wallpaper), TRUE);
	gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(use_login_wallpaper), TRUE);
	add_form_row(grid, COLUMN_C1, 2, nullptr, use_desktop_wallpaper, false, nullptr);
	add_form_row(grid, COLUMN_C2, 2, nullptr, use_login_wallpaper, false, nullptr);
	gtk_widget_set_hexpand(use_desktop_wallpaper, false);
	gtk_widget_set_hexpand(use_login_wallpaper, false);

	gtk_box_pack_start(GTK_BOX(page), make_aligned_frame("Theme", grid), false, false, 0);

	GtkWidget* status = gtk_label_new("");
	gtk_label_set_line_wrap(GTK_LABEL(status), TRUE);
	gtk_label_set_max_width_chars(GTK_LABEL(status), 56);
	gtk_label_set_xalign(GTK_LABEL(status), 0.0);
	gtk_widget_set_halign(status, GTK_ALIGN_START);

	GtkWidget* apply = gtk_button_new_with_mnemonic("_Apply theme");
	connect(apply, "clicked", [theme_combo, icon_combo, status,
		use_desktop_wallpaper, use_login_wallpaper](GtkButton*)
	{
		const gchar* theme = gtk_combo_box_get_active_id(GTK_COMBO_BOX(theme_combo));
		const gchar* icons = gtk_combo_box_get_active_id(GTK_COMBO_BOX(icon_combo));
		apply_theme(theme != nullptr ? theme : "",
			icons != nullptr ? icons : "", status);

		if (theme == nullptr)
			return;

		std::string desktop;
		std::string login;
		theme_wallpapers(theme, desktop, login);
		std::string text = gtk_label_get_text(GTK_LABEL(status));

		std::string saved_desktop;
		std::string saved_login;
		if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(use_desktop_wallpaper))
			&& !desktop.empty())
		{
			set_desktop_wallpaper(desktop);
			saved_desktop = desktop;
			text += "\nDesktop wallpaper set from theme.";
		}

		if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(use_login_wallpaper))
			&& !login.empty())
		{
			std::string message;
			if (set_login_wallpaper(login, message))
			{
				saved_login = login;
				text += "\nLogin wallpaper set from theme.";
			}
			else
				text += "\n" + message;
		}

		/* Keep the autostart persistence file in sync: without this the next
		 * login restores the previously selected wallpapers. */
		if (!saved_desktop.empty() || !saved_login.empty())
			remember_wallpapers(saved_desktop, saved_login);

		gtk_label_set_text(GTK_LABEL(status), text.c_str());
	});
	GtkWidget* refresh_button = gtk_button_new_with_mnemonic(_("_Refresh themes"));
	connect(refresh_button, "clicked", [refresh](GtkButton*)
	{
		refresh();
	});

	GtkWidget* buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
	gtk_box_pack_start(GTK_BOX(buttons), apply, false, false, 0);
	gtk_box_pack_start(GTK_BOX(buttons), refresh_button, false, false, 0);
	gtk_box_pack_start(GTK_BOX(page), buttons, false, false, 0);
	gtk_box_pack_start(GTK_BOX(page), status, false, false, 0);

	GtkWidget* note = gtk_label_new(
		"The choice is stored in both XFCE and GNOME settings; window decorations "
		"follow the GTK theme when it ships an xfwm4 variant. When the theme ships "
		"wallpapers they can be applied with it; the Day / Night control on the "
		"Opacity page still switches to Adwaita / Adwaita-dark.");
	gtk_label_set_line_wrap(GTK_LABEL(note), TRUE);
	gtk_label_set_max_width_chars(GTK_LABEL(note), 56);
	gtk_label_set_xalign(GTK_LABEL(note), 0.0);
	gtk_widget_set_halign(note, GTK_ALIGN_START);
	gtk_box_pack_start(GTK_BOX(page), note, false, false, 0);

	gtk_box_pack_start(GTK_BOX(page), build_wallpaper_section(), false, false, 0);

	g_object_unref(labels);
	return wrap_in_scrolled(GTK_WIDGET(page));
}
