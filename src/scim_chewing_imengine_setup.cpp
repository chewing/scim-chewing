/** @file scim_chewing_imengine_setup.cpp
 * implementation of SetupUI Module of chewing imengine module.
 */

/*
 * SCIM-chewing -
 *	Intelligent Chinese Phonetic IM Engine for SCIM.
 *
 * Copyright (c) 2005, 2006, 2008, 2012
 *	SCIM-chewing Developers. See ChangeLog for details.
 *
 * See the file "COPYING" for information on usage and redistribution
 * of this file.
 */

#define Uses_SCIM_CONFIG_BASE

#include <gtk/gtk.h>

#ifdef HAVE_CONFIG_H
#    include <config.h>
#endif

#ifdef HAVE_GETTEXT
#    include <libintl.h>
#    define _(String) dgettext(GETTEXT_PACKAGE,String)
#    define N_(String) (String)
#else
#    define _(String) (String)
#    define N_(String) (String)
#    define bindtextdomain(Package,Directory)
#    define textdomain(domain)
#    define bind_textdomain_codeset(domain,codeset)
#endif

#include <scim.h>
#include <gtk/scimkeyselection.h>
#include <chewing/chewing.h>
#include "scim_chewing_config_entry.h"
#include "scim_color_button.h"

#include <cstring>


using namespace scim;

#define scim_module_init chewing_imengine_setup_LTX_scim_module_init
#define scim_module_exit chewing_imengine_setup_LTX_scim_module_exit

#define scim_setup_module_create_ui       chewing_imengine_setup_LTX_scim_setup_module_create_ui
#define scim_setup_module_get_category    chewing_imengine_setup_LTX_scim_setup_module_get_category
#define scim_setup_module_get_name        chewing_imengine_setup_LTX_scim_setup_module_get_name
#define scim_setup_module_get_description chewing_imengine_setup_LTX_scim_setup_module_get_description
#define scim_setup_module_load_config     chewing_imengine_setup_LTX_scim_setup_module_load_config
#define scim_setup_module_save_config     chewing_imengine_setup_LTX_scim_setup_module_save_config
#define scim_setup_module_query_changed   chewing_imengine_setup_LTX_scim_setup_module_query_changed

static GtkWidget *create_setup_window();
static void load_config(const ConfigPointer & config);
static void save_config(const ConfigPointer & config);
static bool query_changed();

// Module Interface.
extern "C" {

void scim_module_init()
{
    bindtextdomain(GETTEXT_PACKAGE, SCIM_CHEWING_LOCALEDIR);
    bind_textdomain_codeset(GETTEXT_PACKAGE, "UTF-8");
    }

void scim_module_exit()
{
}


GtkWidget *scim_setup_module_create_ui()
{
    return create_setup_window();
}

String scim_setup_module_get_category()
{
    return String("IMEngine");
}

String scim_setup_module_get_name()
{
    return String(_("Chewing"));
}

String scim_setup_module_get_description()
{
    return String(_("An Intelligent Chinese Phonetic IMEngine Module."));
}

void scim_setup_module_load_config(const ConfigPointer & config)
{
    load_config(config);
}

void scim_setup_module_save_config(const ConfigPointer & config)
{
    save_config(config);
}

bool scim_setup_module_query_changed()
{
    return query_changed();
}

}                               // extern "C"

// Internal data structure
struct KeyboardConfigData {
    const char *key;
    const char *label;
    const char *title;
    const char *tooltip;
    GtkWidget *entry;
    GtkWidget *button;
    String data;
};

struct ColorConfigData {
    const char *fg_key;
    String fg_value;
    String fg_default_value;
    const char *bg_key;
    String bg_value;
    String bg_default_valuel;
    const char *label;
    const char *title;
    void *widget;
    bool changed;
};

// Internal data declaration.
// static bool __config_use_capslock = true;
static bool __config_add_phrase_forward = false;
static bool __config_phrase_choice_rearward = true;
static bool __config_auto_shift_cursor = true;
static bool __config_esc_clean_all_buffer = false;
static bool __config_space_as_selection = true;

// static bool __config_show_candidate_comment= true;
static String __config_kb_type_data;
static String __config_kb_type_data_translated;
static String __config_selKey_type_data;
static String __config_selKey_num_data;
static String __config_chieng_mode_data;
static bool __have_changed = false;

// static GtkWidget *__widget_use_capslock = 0;
static GtkWidget *__widget_add_phrase_forward = 0;
static GtkWidget *__widget_phrase_choice_rearward = 0;
static GtkWidget *__widget_auto_shift_cursor = 0;
static GtkWidget *__widget_esc_clean_all_buffer = 0;
static GtkWidget *__widget_space_as_selection = 0;
static GtkWidget *__widget_kb_type = 0;
static GtkWidget *__widget_selKey_type = 0;
static GtkWidget *__widget_selKey_num = 0;
static GtkWidget *__widget_chieng_mode = 0;

// static GtkWidget *__widget_show_candidate_comment= 0;

static KeyboardConfigData __config_keyboards[] = {
    {
        // key
        SCIM_CONFIG_IMENGINE_CHEWING_TRIGGER_KEY,
        // label
        _("Trigger keys:"),
        // title
        _("Select trigger keys"),
        // tooltip
        _("The key events to switch Chewing input mode. " "Click on the button on the right to edit it."),
        // entry
        NULL,
        // button
        NULL,
        // data
        "Control+space"
    },
    {
        // key
        SCIM_CONFIG_IMENGINE_CHEWING_CHI_ENG_KEY,
        // label
        _("Chewing CHI/ENG keys:"),
        // title
        _("Select CHI/ENG keys"),
        // tooltip
        _("The key events to switch English and Chinese mode. " "Click on the button on the right to edit it."),
        // entry
        NULL,
        // button
        NULL,
        // data
        "Shift+Shift_L+KeyRelease"},
    {
        // key
        NULL,
        // label
        NULL,
        // title
        NULL,
        // tooltip
        NULL,
        // entry
        NULL,
        // button
        NULL,
        // data
        ""
    },
};

/* XXX: It should be a pair of fg/bg colors */
#define FG_COLOR_DEFAULT "#000000"
#define FG_COLOR ""

static ColorConfigData config_color_common[] = {
    {
        FG_COLOR,
        FG_COLOR_DEFAULT,
        FG_COLOR_DEFAULT,
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_ "_1",
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_DEF_1,
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_DEF_1,
        _("Color #1"),
        _("The color of preediting text"),
        NULL,
        false
    },

    {
        FG_COLOR,
        FG_COLOR_DEFAULT,
        FG_COLOR_DEFAULT,
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_ "_2",
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_DEF_2,
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_DEF_2,
        _("Color #2"),
        _("The color of preediting text"),
        NULL,
        false
    },

    {
        FG_COLOR,
        FG_COLOR_DEFAULT,
        FG_COLOR_DEFAULT,
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_ "_3",
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_DEF_3,
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_DEF_3,
        _("Color #3"),
        _("The color of preediting text"),
        NULL,
        false
    },

    {
        FG_COLOR,
        FG_COLOR_DEFAULT,
        FG_COLOR_DEFAULT,
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_ "_4",
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_DEF_4,
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_DEF_4,
        _("Color #4"),
        _("The color of preediting text"),
        NULL,
        false
    },

    {
        FG_COLOR,
        FG_COLOR_DEFAULT,
        FG_COLOR_DEFAULT,
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_ "_5",
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_DEF_5,
        SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_DEF_5,
        _("Color #5"),
        _("The color of preediting text"),
        NULL,
        false
    }
};

// Declaration of internal functions.
static void on_default_editable_changed(GtkEditable *editable, gpointer user_data);

static void on_default_toggle_button_toggled(GtkCheckButton  *togglebutton, gpointer user_data);

static void on_default_key_selection_clicked(GtkButton * button, gpointer user_data);

static GtkWidget *create_color_button(const char *config_key);

static void on_color_button_changed(ScimChewingColorButton * button, gpointer user_data);

static void setup_widget_value();

static GtkWidget *create_options_page();

static GtkWidget *create_keyboard_page();

// Function implementations.
static GtkWidget *create_options_page()
{
    GtkWidget *vbox;

    vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

    __widget_add_phrase_forward = gtk_check_button_new_with_mnemonic(_("Add _Phrase forward"));
    gtk_box_append (GTK_BOX (vbox), __widget_add_phrase_forward);
    gtk_widget_set_margin_top (__widget_add_phrase_forward, 4);
    gtk_widget_set_margin_bottom (__widget_add_phrase_forward, 4);
    gtk_widget_set_margin_start (__widget_add_phrase_forward, 4);
    gtk_widget_set_margin_end (__widget_add_phrase_forward, 4);

    g_signal_connect((gpointer) __widget_add_phrase_forward, "toggled",
                     G_CALLBACK(on_default_toggle_button_toggled), &__config_add_phrase_forward);

    const gchar *show_add_phrase_forward_tooltip = _("Whether to add Phrase forward or not.");

    gtk_widget_set_tooltip_text(__widget_add_phrase_forward, show_add_phrase_forward_tooltip);

    __widget_phrase_choice_rearward = gtk_check_button_new_with_mnemonic(_("_Rearward phrase choice"));
    gtk_box_append (GTK_BOX (vbox), __widget_phrase_choice_rearward);
    gtk_widget_set_margin_top (__widget_phrase_choice_rearward, 4);
    gtk_widget_set_margin_bottom (__widget_phrase_choice_rearward, 4);
    gtk_widget_set_margin_start (__widget_phrase_choice_rearward, 4);
    gtk_widget_set_margin_end (__widget_phrase_choice_rearward, 4);

    g_signal_connect((gpointer) __widget_phrase_choice_rearward, "toggled",
                     G_CALLBACK(on_default_toggle_button_toggled), &__config_phrase_choice_rearward);

    const gchar *show_phrase_choice_rearward_tooltip = _("The behavior for phrase choice to be rearward or not.");

    gtk_widget_set_tooltip_text(__widget_phrase_choice_rearward, show_phrase_choice_rearward_tooltip);

    __widget_auto_shift_cursor = gtk_check_button_new_with_mnemonic(_("_Automatically shift cursor"));
    gtk_box_append (GTK_BOX (vbox), __widget_auto_shift_cursor);
    gtk_widget_set_margin_top (__widget_auto_shift_cursor, 4);
    gtk_widget_set_margin_bottom (__widget_auto_shift_cursor, 4);
    gtk_widget_set_margin_start (__widget_auto_shift_cursor, 4);
    gtk_widget_set_margin_end (__widget_auto_shift_cursor, 4);

    g_signal_connect((gpointer) __widget_auto_shift_cursor, "toggled",
                     G_CALLBACK(on_default_toggle_button_toggled), &__config_auto_shift_cursor);

    const gchar *show_auto_shift_cursor_tooltip = ("Automatically shift cursor after selection.");

    gtk_widget_set_tooltip_text(__widget_auto_shift_cursor, show_auto_shift_cursor_tooltip);

    __widget_esc_clean_all_buffer = gtk_check_button_new_with_mnemonic(_("_Esc key to clean all buffer"));
    gtk_box_append (GTK_BOX (vbox), __widget_esc_clean_all_buffer);
    gtk_widget_set_margin_top (__widget_esc_clean_all_buffer, 4);
    gtk_widget_set_margin_bottom (__widget_esc_clean_all_buffer, 4);
    gtk_widget_set_margin_start (__widget_esc_clean_all_buffer, 4);
    gtk_widget_set_margin_end (__widget_esc_clean_all_buffer, 4);

    g_signal_connect((gpointer) __widget_esc_clean_all_buffer, "toggled",
                     G_CALLBACK(on_default_toggle_button_toggled), &__config_esc_clean_all_buffer);

    const gchar *show_esc_clean_all_buffer_tooltip = _("Assign Esc key to clean all keyboard buffer or not.");

    gtk_widget_set_tooltip_text(__widget_esc_clean_all_buffer, show_esc_clean_all_buffer_tooltip);

    __widget_space_as_selection = gtk_check_button_new_with_mnemonic(_("_SpaceKey as selection key"));
    gtk_box_append (GTK_BOX (vbox), __widget_space_as_selection);
    gtk_widget_set_margin_top (__widget_space_as_selection, 4);
    gtk_widget_set_margin_bottom (__widget_space_as_selection, 4);
    gtk_widget_set_margin_start (__widget_space_as_selection, 4);
    gtk_widget_set_margin_end (__widget_space_as_selection, 4);

    g_signal_connect((gpointer) __widget_space_as_selection, "toggled",
                     G_CALLBACK(on_default_toggle_button_toggled), &__config_space_as_selection);

    const gchar *show_space_as_selection_tooltip = _("Whether SpaceKey is used as selection key or not.");

    gtk_widget_set_tooltip_text(__widget_space_as_selection, show_space_as_selection_tooltip);

    return vbox;
}

struct _builtin_keymap {
    const char *entry;
    String translated_name;
} builtin_keymaps[] = {
    {
        "KB_DEFAULT", String(_("Default Keyboard"))
    },
    {
        "KB_HSU", String(_("Hsu's Keyboard"))
    },
    {
        "KB_IBM", String(_("IBM Keyboard"))
    },
    {
        "KB_GIN_YEIH", String(_("Gin-Yieh Keyboard"))
    },
    {
        "KB_ET", String(_("ETen Keyboard"))
    },
    {
        "KB_ET26", String(_("ETen 26-key Keyboard"))
    },
    {
        "KB_DVORAK", String(_("Dvorak Keyboard"))
    },
    {
        "KB_DVORAK_HSU", String(_("Dvorak Keyboard with Hsu's support"))
    },
    {
        "KB_DACHEN_CP26", String(_("DACHEN_CP26 Keyboard"))
    },
    {
        "KB_HANYU_PINYIN", String(_("Han-Yu PinYin Keyboard"))
    },
    {
        "KB_THL_PINYIN", String(_("Taiwan Huayu Luomapinyin Keyboard"))
    },
    {
        "KB_MPS2_PINYIN", String(_("MPS2 PinYin Keyboard"))
    },
};

static const char *builtin_selectkeys[] = {
    SCIM_CONFIG_IMENGINE_CHEWING_SELECTION_KEYS,
    "asdfghjkl;",
    "asdfzxcv89",
    "asdfjkl789",
    "aoeuhtn789",
    "1234qweras",
};

static const char *builtin_selectkeys_num[] = {
    "10",
    "9",
    "8",
    "7",
    "6",
    "5"
};

static const struct _builtin_chieng_mode {
    const char *entry;
    const char *translated_name;
} builtin_chieng_mode[] = {
    {
        "Chi", _("Chi")
    },
    {
        "Eng", _("Eng")
    }
};

static GtkWidget *create_keyboard_page()
{
    GtkWidget *table;
    GtkWidget *label;

    table = gtk_grid_new ();

    size_t i;

    // Create keyboard setting.
    for (i = 0; __config_keyboards[i].key; ++i) {
        label = gtk_label_new(NULL);
        gtk_label_set_text_with_mnemonic(GTK_LABEL(label), _(__config_keyboards[i].label));
        gtk_label_set_xalign (GTK_LABEL (label), 1.0);
        gtk_label_set_yalign (GTK_LABEL (label), 0.5);
        gtk_widget_set_margin_start (label, 4);
        gtk_widget_set_margin_end (label, 4);
        gtk_grid_attach (GTK_GRID (table), label, 0, i, 1, 1);
        gtk_widget_set_margin_start (label, 4);
        gtk_widget_set_margin_end (label, 4);
        gtk_widget_set_margin_top (label, 4);
        gtk_widget_set_margin_bottom (label, 4);

        __config_keyboards[i].entry = gtk_entry_new();
        gtk_grid_attach (GTK_GRID (table), __config_keyboards[i].entry, 1, i, 1, 1);
        gtk_widget_set_hexpand (__config_keyboards[i].entry, TRUE);
        gtk_widget_set_margin_start (__config_keyboards[i].entry, 4);
        gtk_widget_set_margin_end (__config_keyboards[i].entry, 4);
        gtk_widget_set_margin_top (__config_keyboards[i].entry, 4);
        gtk_widget_set_margin_bottom (__config_keyboards[i].entry, 4);
        gtk_editable_set_editable(GTK_EDITABLE(__config_keyboards[i].entry), FALSE);

        __config_keyboards[i].button = gtk_button_new_with_label("...");
        gtk_grid_attach (GTK_GRID (table), __config_keyboards[i].button, 2, i, 1, 1);
        gtk_widget_set_margin_start (__config_keyboards[i].button, 4);
        gtk_widget_set_margin_end (__config_keyboards[i].button, 4);
        gtk_widget_set_margin_top (__config_keyboards[i].button, 4);
        gtk_widget_set_margin_bottom (__config_keyboards[i].button, 4);
        gtk_label_set_mnemonic_widget(GTK_LABEL(label), __config_keyboards[i].button);
    }

    // keyboard: trigger keys
    for (i = 0; __config_keyboards[i].key; ++i) {
        g_signal_connect((gpointer) __config_keyboards[i].button, "clicked",
                         G_CALLBACK(on_default_key_selection_clicked), &(__config_keyboards[i]));
        g_signal_connect((gpointer) __config_keyboards[i].entry, "changed",
                         G_CALLBACK(on_default_editable_changed), &(__config_keyboards[i].data));
    }

    for (i = 0; __config_keyboards[i].key; ++i) {
        gtk_widget_set_tooltip_text(__config_keyboards[i].entry, _(__config_keyboards[i].tooltip));
    }

    __widget_chieng_mode = gtk_combo_box_text_new_with_entry();

    for (i = 0; i < (sizeof(builtin_chieng_mode) / sizeof(builtin_chieng_mode[0])); i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(__widget_chieng_mode),
                                       builtin_chieng_mode[i].translated_name);
    }

    gtk_editable_set_editable(GTK_EDITABLE(gtk_combo_box_get_child(GTK_COMBO_BOX(__widget_chieng_mode))), FALSE);
    label = gtk_label_new(_("Initial trigger Chinese/English mode:"));
    gtk_label_set_xalign (GTK_LABEL (label), 1.0);
    gtk_label_set_yalign (GTK_LABEL (label), 0.5);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    gtk_grid_attach (GTK_GRID (table), label, 0, 2, 1, 1);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    gtk_widget_set_margin_top (label, 4);
    gtk_widget_set_margin_bottom (label, 4);
    gtk_grid_attach (GTK_GRID (table), __widget_chieng_mode, 1, 2, 1, 1);
    gtk_widget_set_hexpand (__widget_chieng_mode, TRUE);
    gtk_widget_set_margin_start (__widget_chieng_mode, 4);
    gtk_widget_set_margin_end (__widget_chieng_mode, 4);
    gtk_widget_set_margin_top (__widget_chieng_mode, 4);
    gtk_widget_set_margin_bottom (__widget_chieng_mode, 4);

    const gchar *show_chieng_mode_tooltip = _("Change the default Chinese/English mode on every trigger");

    gtk_widget_set_tooltip_text(gtk_combo_box_get_child(GTK_COMBO_BOX(__widget_chieng_mode)), show_chieng_mode_tooltip);
    g_signal_connect(
                        G_OBJECT(gtk_combo_box_get_child(GTK_COMBO_BOX(__widget_chieng_mode))),
                        "changed", G_CALLBACK(on_default_editable_changed), &(__config_chieng_mode_data));

    __widget_selKey_num = gtk_combo_box_text_new_with_entry();

    for (i = 0; i < (sizeof(builtin_selectkeys_num) / sizeof(builtin_selectkeys_num[0])); i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(__widget_selKey_num), builtin_selectkeys_num[i]);
    }

    gtk_editable_set_editable(GTK_EDITABLE(gtk_combo_box_get_child(GTK_COMBO_BOX(__widget_selKey_num))), FALSE);
    label = gtk_label_new(_("Number of Selection Keys :"));
    gtk_label_set_xalign (GTK_LABEL (label), 1.0);
    gtk_label_set_yalign (GTK_LABEL (label), 0.5);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    gtk_grid_attach (GTK_GRID (table), label, 0, 3, 1, 1);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    gtk_widget_set_margin_top (label, 4);
    gtk_widget_set_margin_bottom (label, 4);
    gtk_grid_attach (GTK_GRID (table), __widget_selKey_num, 1, 3, 1, 1);
    gtk_widget_set_hexpand (__widget_selKey_num, TRUE);
    gtk_widget_set_margin_start (__widget_selKey_num, 4);
    gtk_widget_set_margin_end (__widget_selKey_num, 4);
    gtk_widget_set_margin_top (__widget_selKey_num, 4);
    gtk_widget_set_margin_bottom (__widget_selKey_num, 4);

    const gchar *show_selKey_num_tooltip = _("Change the default number of selection keys");

    gtk_widget_set_tooltip_text(gtk_combo_box_get_child(GTK_COMBO_BOX(__widget_selKey_num)), show_selKey_num_tooltip);
    g_signal_connect(
                        G_OBJECT(gtk_combo_box_get_child(GTK_COMBO_BOX(__widget_selKey_num))),
                        "changed", G_CALLBACK(on_default_editable_changed), &(__config_selKey_num_data));

    __widget_selKey_type = gtk_combo_box_text_new_with_entry();

    for (i = 0; i < (sizeof(builtin_selectkeys) / sizeof(builtin_selectkeys[0])); i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(__widget_selKey_type), builtin_selectkeys[i]);
    }

    gtk_editable_set_editable(GTK_EDITABLE(gtk_combo_box_get_child(GTK_COMBO_BOX(__widget_selKey_type))), FALSE);
    label = gtk_label_new(_("Customized Selection Keys:"));
    gtk_label_set_xalign (GTK_LABEL (label), 1.0);
    gtk_label_set_yalign (GTK_LABEL (label), 0.5);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    gtk_grid_attach (GTK_GRID (table), label, 0, 4, 1, 1);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    gtk_widget_set_margin_top (label, 4);
    gtk_widget_set_margin_bottom (label, 4);
    gtk_grid_attach (GTK_GRID (table), __widget_selKey_type, 1, 4, 1, 1);
    gtk_widget_set_hexpand (__widget_selKey_type, TRUE);
    gtk_widget_set_margin_start (__widget_selKey_type, 4);
    gtk_widget_set_margin_end (__widget_selKey_type, 4);
    gtk_widget_set_margin_top (__widget_selKey_type, 4);
    gtk_widget_set_margin_bottom (__widget_selKey_type, 4);

    const gchar *show_selKey_type_tooltip = _("Change the default selection keys");

    gtk_widget_set_tooltip_text(gtk_combo_box_get_child(GTK_COMBO_BOX(__widget_selKey_type)), show_selKey_type_tooltip);
    g_signal_connect(
                        G_OBJECT(gtk_combo_box_get_child(GTK_COMBO_BOX(__widget_selKey_type))),
                        "changed", G_CALLBACK(on_default_editable_changed), &(__config_selKey_type_data));

    __widget_kb_type = gtk_combo_box_text_new_with_entry();

    for (i = 0; i < (int) (sizeof(builtin_keymaps) / sizeof(_builtin_keymap)); i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(__widget_kb_type),
                                       builtin_keymaps[i].translated_name.c_str());
    }

    gtk_editable_set_editable(GTK_EDITABLE(gtk_combo_box_get_child(GTK_COMBO_BOX(__widget_kb_type))), FALSE);

    label = gtk_label_new(_("Use keyboard type:"));
    gtk_label_set_xalign (GTK_LABEL (label), 1.0);
    gtk_label_set_yalign (GTK_LABEL (label), 0.5);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    gtk_grid_attach (GTK_GRID (table), label, 0, 5, 1, 1);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    gtk_widget_set_margin_top (label, 4);
    gtk_widget_set_margin_bottom (label, 4);
    gtk_grid_attach (GTK_GRID (table), __widget_kb_type, 1, 5, 1, 1);
    gtk_widget_set_hexpand (__widget_kb_type, TRUE);
    gtk_widget_set_margin_start (__widget_kb_type, 4);
    gtk_widget_set_margin_end (__widget_kb_type, 4);
    gtk_widget_set_margin_top (__widget_kb_type, 4);
    gtk_widget_set_margin_bottom (__widget_kb_type, 4);

    const gchar *show_kb_type_tooltip = _("Change the default keyboard layout type");

    gtk_widget_set_tooltip_text(gtk_combo_box_get_child(GTK_COMBO_BOX(__widget_kb_type)), show_kb_type_tooltip);
    g_signal_connect(
                        G_OBJECT(gtk_combo_box_get_child(GTK_COMBO_BOX(__widget_kb_type))),
                        "changed", G_CALLBACK(on_default_editable_changed), &(__config_kb_type_data_translated));

    return table;
}

static GtkWidget *create_color_button_page()
{
    GtkWidget *widget;
    GtkWidget *hbox;
    GtkWidget *table;
    char color_button_name_string[64] = { 0 };
    table = gtk_grid_new ();

    for (int i = 0; i < SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_NUM; i++) {
        hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
        sprintf(color_button_name_string, SCIM_CONFIG_IMENGINE_CHEWING_PREEDIT_BGCOLOR_ "_%d", i + 1);
        widget = create_color_button(color_button_name_string);
        gtk_box_append (GTK_BOX (hbox), widget);
        gtk_grid_attach (GTK_GRID (table), hbox, 4, i, 1, 1);
        gtk_widget_set_margin_start (hbox, 5);
        gtk_widget_set_margin_end (hbox, 5);
        gtk_widget_set_margin_top (hbox, 5);
        gtk_widget_set_margin_bottom (hbox, 5);
    }

    return table;
}

static GtkWidget *create_setup_window()
{
    static GtkWidget *window = 0;

    if (!window) {
        GtkWidget *notebook;
        GtkWidget *label;
        GtkWidget *page;


        // Create the Notebook.
        notebook = gtk_notebook_new();

        // Create the first page.
        page = create_options_page();

        // Create the label for this note page.
        label = gtk_label_new(_("Options"));
        gtk_notebook_append_page(GTK_NOTEBOOK(notebook), page, label);

        // Create the second page.
        page = create_keyboard_page();

        // Create the label for this note page.
        label = gtk_label_new(_("Keyboard"));
        gtk_notebook_append_page(GTK_NOTEBOOK(notebook), page, label);

        // Create the third page.
        page = create_color_button_page();

        // Create the label for this note page.
        label = gtk_label_new(_("Decorative Color"));
        gtk_notebook_append_page(GTK_NOTEBOOK(notebook), page, label);

        window = notebook;

        setup_widget_value();
    }

    return window;
}

void setup_widget_value()
{
    if (__widget_add_phrase_forward) {
        gtk_check_button_set_active (GTK_CHECK_BUTTON (__widget_add_phrase_forward), __config_add_phrase_forward);
    }

    if (__widget_phrase_choice_rearward) {
        gtk_check_button_set_active (GTK_CHECK_BUTTON (__widget_phrase_choice_rearward),
                                     __config_phrase_choice_rearward);
    }

    if (__widget_auto_shift_cursor) {
        gtk_check_button_set_active (GTK_CHECK_BUTTON (__widget_auto_shift_cursor), __config_auto_shift_cursor);
    }

    if (__widget_space_as_selection) {
        gtk_check_button_set_active (GTK_CHECK_BUTTON (__widget_space_as_selection), __config_space_as_selection);
    }

    if (__widget_esc_clean_all_buffer) {
        gtk_check_button_set_active (GTK_CHECK_BUTTON (__widget_esc_clean_all_buffer), __config_esc_clean_all_buffer);
    }


    for (int i = 0; __config_keyboards[i].key; ++i) {
        if (__config_keyboards[i].entry) {
            // GTK 4 emits "changed" mid-update and the handler rewrites
            // the source string, so pass a copy.
            const String text = __config_keyboards[i].data;
            gtk_editable_set_text (GTK_EDITABLE (__config_keyboards[i].entry), text.c_str());
        }
    }

    for (unsigned int i = 0; i < (sizeof(config_color_common) / sizeof((config_color_common)[0])); i++) {
        ColorConfigData & entry = config_color_common[i];
        if (entry.widget) {
            scim_color_button_set_colors(SCIM_COLOR_BUTTON(entry.widget), entry.fg_value, entry.bg_value);
        }
    }

    /* KB_TYPE */
    int index_keymap = (sizeof(builtin_keymaps) / sizeof(_builtin_keymap)) - 1;

    for (; index_keymap >= 0; index_keymap--) {
        if (__config_kb_type_data == builtin_keymaps[index_keymap].entry) {
            break;
        }
    }
    if (index_keymap < 0)
        index_keymap = 0;

    gtk_combo_box_set_active(GTK_COMBO_BOX(__widget_kb_type), index_keymap);

    /* selKey */
    int index_selectkeys = sizeof(builtin_selectkeys) / sizeof(builtin_selectkeys[0]) - 1;

    for (; index_selectkeys >= 0; index_selectkeys--) {
        if (__config_selKey_type_data == builtin_selectkeys[index_selectkeys]) {
            break;
        }
    }
    if (index_selectkeys < 0)
        index_selectkeys = 0;

    gtk_combo_box_set_active(GTK_COMBO_BOX(__widget_selKey_type), index_selectkeys);

    /* selKey_num */
    int index_selectkeys_num = sizeof(builtin_selectkeys_num) / sizeof(builtin_selectkeys_num[0]) - 1;

    for (; index_selectkeys_num >= 0; index_selectkeys_num--) {
        if (__config_selKey_num_data == builtin_selectkeys_num[index_selectkeys_num]) {
            break;
        }
    }
    if (index_selectkeys_num < 0)
        index_selectkeys_num = 0;

    gtk_combo_box_set_active(GTK_COMBO_BOX(__widget_selKey_num), index_selectkeys_num);

    /* chieng_mode */
    int index_chieng_mode = sizeof(builtin_chieng_mode) / sizeof(builtin_chieng_mode[0]) - 1;

    for (; index_chieng_mode >= 0; index_chieng_mode--) {
        if (__config_chieng_mode_data == builtin_chieng_mode[index_chieng_mode].entry) {
            break;
        }
    }
    if (index_chieng_mode < 0)
        index_chieng_mode = 0;

    gtk_combo_box_set_active(GTK_COMBO_BOX(__widget_chieng_mode), index_chieng_mode);
}

void load_config(const ConfigPointer & config)
{
    if (!config.null()) {
        __config_add_phrase_forward =
            config->read(String(SCIM_CONFIG_IMENGINE_CHEWING_ADD_PHRASE_FORWARD), __config_add_phrase_forward);

        __config_phrase_choice_rearward =
            config->read(String(SCIM_CONFIG_IMENGINE_CHEWING_PHRASE_CHOICE_REARWARD), __config_phrase_choice_rearward);

        __config_auto_shift_cursor =
            config->read(String(SCIM_CONFIG_IMENGINE_CHEWING_AUTO_SHIFT_CURSOR), __config_auto_shift_cursor);

        __config_esc_clean_all_buffer =
            config->read(String(SCIM_CONFIG_IMENGINE_CHEWING_ESC_CLEAN_ALL_BUFFER), __config_esc_clean_all_buffer);

        __config_space_as_selection =
            config->read(String(SCIM_CONFIG_IMENGINE_CHEWING_SPACE_AS_SELECTION), __config_space_as_selection);

        __config_kb_type_data = config->read(String(SCIM_CONFIG_IMENGINE_CHEWING_USER_KB_TYPE), __config_kb_type_data);

        __config_selKey_type_data =
            config->read(String(SCIM_CONFIG_IMENGINE_CHEWING_USER_SELECTION_KEYS), __config_selKey_type_data);

        __config_selKey_num_data = config->read(String(SCIM_CHEWING_SELECTION_KEYS_NUM), __config_selKey_num_data);

        __config_chieng_mode_data =
            config->read(String(SCIM_CONFIG_IMENGINE_CHEWING_CHI_ENG_MODE), __config_chieng_mode_data);


        for (int i = 0; __config_keyboards[i].key; ++i) {
            __config_keyboards[i].data = config->read(String(__config_keyboards[i].key), __config_keyboards[i].data);
        }

        for (unsigned int i = 0; i < (sizeof(config_color_common) / sizeof((config_color_common)[0])); i++) {
            ColorConfigData & entry = config_color_common[i];
            entry.bg_value = config->read(String(entry.bg_key), entry.bg_value);
        }

        setup_widget_value();

        __have_changed = false;
    }
}

void save_config(const ConfigPointer & config)
{
    if (!config.null()) {
        config->write(String(SCIM_CONFIG_IMENGINE_CHEWING_ADD_PHRASE_FORWARD), __config_add_phrase_forward);

        config->write(String(SCIM_CONFIG_IMENGINE_CHEWING_PHRASE_CHOICE_REARWARD), __config_phrase_choice_rearward);

        config->write(String(SCIM_CONFIG_IMENGINE_CHEWING_AUTO_SHIFT_CURSOR), __config_auto_shift_cursor);

        config->write(String(SCIM_CONFIG_IMENGINE_CHEWING_ESC_CLEAN_ALL_BUFFER), __config_esc_clean_all_buffer);

        config->write(String(SCIM_CONFIG_IMENGINE_CHEWING_SPACE_AS_SELECTION), __config_space_as_selection);

        // SCIM_CONFIG_IMENGINE_CHEWING_USER_KB_TYPE
        int index_keymap = (sizeof(builtin_keymaps) / sizeof(_builtin_keymap)) - 1;

        for (; index_keymap >= 0; index_keymap--) {
            if (__config_kb_type_data_translated == builtin_keymaps[index_keymap].translated_name) {
                break;
            }
        }
        if (index_keymap < 0)
            index_keymap = 0;
        __config_kb_type_data = builtin_keymaps[index_keymap].entry;

        config->write(String(SCIM_CONFIG_IMENGINE_CHEWING_USER_KB_TYPE), __config_kb_type_data);

        // SCIM_CONFIG_IMENGINE_CHEWING_USER_SELECTION_KEYS
        int index_selectkeys = sizeof(builtin_selectkeys) / sizeof(builtin_selectkeys[0]) - 1;

        for (; index_selectkeys >= 0; index_selectkeys--) {
            if (__config_selKey_type_data == builtin_selectkeys[index_selectkeys]) {
                break;
            }
        }
        if (index_selectkeys < 0)
            index_selectkeys = 0;
        __config_selKey_type_data = builtin_selectkeys[index_selectkeys];

        config->write(String(SCIM_CONFIG_IMENGINE_CHEWING_USER_SELECTION_KEYS), __config_selKey_type_data);

        // SCIM_CHEWING_SELECTION_KEYS_NUM
        int index_selectkeys_num = sizeof(builtin_selectkeys_num) / sizeof(builtin_selectkeys_num[0]) - 1;

        for (; index_selectkeys_num >= 0; index_selectkeys_num--) {
            if (__config_selKey_num_data == builtin_selectkeys_num[index_selectkeys_num]) {
                break;
            }
        }
        if (index_selectkeys_num < 0)
            index_selectkeys_num = 0;
        __config_selKey_num_data = builtin_selectkeys_num[index_selectkeys_num];

        config->write(String(SCIM_CHEWING_SELECTION_KEYS_NUM), __config_selKey_num_data);

        // SCIM_CONFIG_IMENGINE_CHEWING_CHI_ENG_MODE
        int index_chieng_mode = sizeof(builtin_chieng_mode) / sizeof(builtin_chieng_mode[0]) - 1;

        for (; index_chieng_mode >= 0; index_chieng_mode--) {
            if (__config_chieng_mode_data ==
                builtin_chieng_mode[index_chieng_mode].entry ||
                __config_chieng_mode_data == builtin_chieng_mode[index_chieng_mode].translated_name) {
                break;
            }
        }
        if (index_chieng_mode < 0)
            index_chieng_mode = 0;
        __config_chieng_mode_data = builtin_chieng_mode[index_chieng_mode].entry;

        config->write(String(SCIM_CONFIG_IMENGINE_CHEWING_CHI_ENG_MODE), __config_chieng_mode_data);

        for (int i = 0; __config_keyboards[i].key; ++i) {
            config->write(String(__config_keyboards[i].key), __config_keyboards[i].data);
        }

        for (unsigned int i = 0; i < (sizeof(config_color_common) / sizeof((config_color_common)[0])); i++) {
            ColorConfigData & entry = config_color_common[i];
            if (entry.changed) {
                config->write(String(entry.bg_key), entry.bg_value);
            }
            entry.changed = false;
        }


        __have_changed = false;
    }
}

bool query_changed()
{
    return __have_changed;
}

static void on_default_editable_changed(GtkEditable * editable, gpointer user_data)
{
    String *str = static_cast < String * >(user_data);

    if (str) {
        *str = String(gtk_editable_get_text (GTK_EDITABLE (editable)));
        __have_changed = true;
    }
}

static void on_default_toggle_button_toggled(GtkCheckButton * togglebutton, gpointer user_data)
{
    bool *toggle = static_cast < bool * >(user_data);

    if (toggle) {
        *toggle = gtk_check_button_get_active (togglebutton);
        __have_changed = true;
    }
}

static void on_key_selection_dialog_response(ScimKeySelectionDialog * dialog, gint response, gpointer user_data)
{
    KeyboardConfigData *data = static_cast < KeyboardConfigData * >(user_data);

    if (data && response == SCIM_KEY_SELECTION_RESPONSE_OK) {
        const gchar *keys = scim_key_selection_dialog_get_keys(dialog);

        if (!keys)
            keys = "";

        if (strcmp(keys, gtk_editable_get_text (GTK_EDITABLE (data->entry))) != 0)
            gtk_editable_set_text (GTK_EDITABLE (data->entry), keys);
    }

    gtk_window_destroy(GTK_WINDOW(dialog));
}

static void on_default_key_selection_clicked(GtkButton * button, gpointer user_data)
{
    KeyboardConfigData *data = static_cast < KeyboardConfigData * >(user_data);

    if (data) {
        GtkWidget *dialog = scim_key_selection_dialog_new(_(data->title));
        GtkRoot *root = gtk_widget_get_root(GTK_WIDGET(button));

        scim_key_selection_dialog_set_keys(SCIM_KEY_SELECTION_DIALOG(dialog),
                                           gtk_editable_get_text (GTK_EDITABLE (data->entry)));

        if (root && GTK_IS_WINDOW(root))
            gtk_window_set_transient_for(GTK_WINDOW(dialog), GTK_WINDOW(root));
        gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);

        g_signal_connect(dialog, "response",
                         G_CALLBACK(on_key_selection_dialog_response), data);
        gtk_window_present(GTK_WINDOW(dialog));
    }
}

static ColorConfigData *find_color_config_entry(const char *config_key)
{
    if (!config_key)
        return NULL;

    for (unsigned int i = 0; i < (sizeof(config_color_common) / sizeof((config_color_common)[0])); i++) {
        ColorConfigData *entry = &config_color_common[i];

        if (entry->fg_key && !strcmp(entry->bg_key, config_key))
            return entry;
    }

    return NULL;
}

static GtkWidget *create_color_button(const char *config_key)
{
    ColorConfigData *entry = find_color_config_entry(config_key);

    if (!entry)
        return NULL;

    GtkWidget *hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_margin_start (hbox, 4);
    gtk_widget_set_margin_end (hbox, 4);
    gtk_widget_set_margin_top (hbox, 4);
    gtk_widget_set_margin_bottom (hbox, 4);

    GtkWidget *label = NULL;

    if (entry->label) {
        label = gtk_label_new_with_mnemonic(_(entry->label));
        gtk_box_append (GTK_BOX (hbox), label);
        gtk_widget_set_margin_start (label, 2);
        gtk_widget_set_margin_end (label, 2);
    }

    entry->widget = scim_color_button_new();
    gtk_widget_set_size_request(GTK_WIDGET(entry->widget), 32, 24);
    g_signal_connect(G_OBJECT(entry->widget), "color-changed", G_CALLBACK(on_color_button_changed), entry);
    gtk_box_append (GTK_BOX (hbox), GTK_WIDGET(entry->widget));
    gtk_widget_set_margin_start (GTK_WIDGET(entry->widget), 2);
    gtk_widget_set_margin_end (GTK_WIDGET(entry->widget), 2);

    if (label) {
        gtk_label_set_mnemonic_widget(GTK_LABEL(label), GTK_WIDGET(entry->widget));

    }

    return hbox;
}

static void on_color_button_changed(ScimChewingColorButton * button, gpointer user_data)
{
    ColorConfigData *entry = static_cast < ColorConfigData * >(user_data);

    if (entry->widget) {
        scim_color_button_get_colors(button, &entry->fg_value, &entry->bg_value);
        entry->changed = true;
        __have_changed = true;
    }
}
