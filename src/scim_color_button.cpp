/* 
 * Copyright (C) 2005 Hiroyuki Ikezoe <poincare@ikezoe.net>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */
/*
 * The original code is gimpfgbgeditor.c in GIMP-2.3.2.
 * Copyright (C) 2004 Michael Natterer <mitch@gimp.org>
 */

#ifdef HAVE_CONFIG_H
  #include <config.h>
#endif

#ifdef HAVE_GETTEXT
  #include <libintl.h>
  #define _(String) dgettext(GETTEXT_PACKAGE,String)
  #define N_(String) (String)
#else
  #define _(String) (String)
  #define N_(String) (String)
#endif

#include "scim_color_button.h"

enum
{
    COLOR_CHANGED,
    LAST_SIGNAL
};

typedef enum
{
    INVALID_AREA,
    FOREGROUND_AREA,
    BACKGROUND_AREA,
    SWAP_AREA,
    DEFAULT_AREA
} FgBgTarget;

static guint button_signals[LAST_SIGNAL] = { 0 };

G_DEFINE_TYPE (ScimChewingColorButton, scim_color_button, GTK_TYPE_DRAWING_AREA)

static void
scim_color_button_draw_rect (cairo_t       *cr,
                             GtkWidget     *widget,
                             gint           x,
                             gint           y,
                             gint           width,
                             gint           height,
                             const GdkRGBA *color)
{
    GdkRGBA frame;

    gdk_cairo_set_source_rgba (cr, color);
    cairo_rectangle (cr, x, y, width, height);
    cairo_fill (cr);

    /* a thin frame in the theme's foreground color */
    gtk_widget_get_color (widget, &frame);
    frame.alpha *= 0.6;
    gdk_cairo_set_source_rgba (cr, &frame);
    cairo_set_line_width (cr, 1.0);
    cairo_rectangle (cr, x + 0.5, y + 0.5, width - 1, height - 1);
    cairo_stroke (cr);
}

static void
scim_color_button_draw (GtkDrawingArea *area,
                        cairo_t        *cr,
                        int             width,
                        int             height,
                        gpointer        user_data)
{
    ScimChewingColorButton *button = SCIM_COLOR_BUTTON (area);
    gint swap_w = 0, swap_h = 0;
    gint rect_w, rect_h;

    /*  draw the swap colors icon  */
    if (!button->swap_icon) {
        button->swap_icon = cairo_image_surface_create_from_png (
            SCIM_ICONDIR "/scim-chewing-swap-colors.png");
    }

    if (cairo_surface_status (button->swap_icon) == CAIRO_STATUS_SUCCESS) {
        swap_w = cairo_image_surface_get_width  (button->swap_icon);
        swap_h = cairo_image_surface_get_height (button->swap_icon);
    }

    if (swap_w > 0 && swap_w < width / 2 && swap_h < height / 2) {
        cairo_set_source_surface (cr, button->swap_icon, width - swap_w, 0);
        cairo_paint (cr);
    } else {
        swap_w = swap_h = 0;
    }

    rect_h = height - swap_h - 2;
    rect_w = width  - swap_w - 4;

    if (rect_h > (height * 3 / 4)) {
        rect_w = MAX (rect_w - (rect_h - ((height * 3 / 4))),
                      width * 2 / 3);
    }

    button->rect_width  = rect_w;
    button->rect_height = rect_h;

    if (rect_w <= 0 || rect_h <= 0)
        return;

    /*  draw the background area, then the foreground area over it  */
    scim_color_button_draw_rect (cr, GTK_WIDGET (area),
                                 width - rect_w, height - rect_h,
                                 rect_w, rect_h, &button->bg_color);
    scim_color_button_draw_rect (cr, GTK_WIDGET (area),
                                 0, 0, rect_w, rect_h, &button->fg_color);
}

static FgBgTarget
scim_color_button_target (ScimChewingColorButton *button,
                          gint                    x,
                          gint                    y)
{
    gint width  = gtk_widget_get_width  (GTK_WIDGET (button));
    gint height = gtk_widget_get_height (GTK_WIDGET (button));
    gint rect_w = button->rect_width;
    gint rect_h = button->rect_height;

    if (x > 0 && x < rect_w && y > 0 && y < rect_h)
        return FOREGROUND_AREA;
    else if (x > (width - rect_w)  && x < width  &&
             y > (height - rect_h) && y < height)
        return BACKGROUND_AREA;
    else if (x > 0      && x < (width - rect_w) &&
             y > rect_h && y < height)
        return DEFAULT_AREA;
    else if (x > rect_w && x < width &&
             y > 0      && y < (height - rect_h))
        return SWAP_AREA;

    return INVALID_AREA;
}

struct ColorDialogData
{
    ScimChewingColorButton *button;
    gboolean                fg;
};

static void
scim_color_button_color_chosen (GObject      *source,
                                GAsyncResult *result,
                                gpointer      user_data)
{
    ColorDialogData *data = static_cast<ColorDialogData *> (user_data);
    GdkRGBA *color = gtk_color_dialog_choose_rgba_finish (
        GTK_COLOR_DIALOG (source), result, NULL);

    if (color) {
        if (data->fg)
            data->button->fg_color = *color;
        else
            data->button->bg_color = *color;
        gdk_rgba_free (color);

        g_signal_emit (data->button, button_signals[COLOR_CHANGED], 0);
        gtk_widget_queue_draw (GTK_WIDGET (data->button));
    }

    g_object_unref (data->button);
    g_free (data);
}

static void
scim_color_button_open_color_dialog (ScimChewingColorButton *button, gboolean fg)
{
    GtkColorDialog *dialog = gtk_color_dialog_new ();
    GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (button));
    ColorDialogData *data = g_new0 (ColorDialogData, 1);

    data->button = SCIM_COLOR_BUTTON (g_object_ref (button));
    data->fg = fg;

    gtk_color_dialog_set_title (dialog,
                                fg ? _("Foreground color") : _("Background color"));
    gtk_color_dialog_set_with_alpha (dialog, FALSE);
    gtk_color_dialog_choose_rgba (dialog,
                                  (root && GTK_IS_WINDOW (root)) ? GTK_WINDOW (root) : NULL,
                                  fg ? &button->fg_color : &button->bg_color,
                                  NULL, scim_color_button_color_chosen, data);
    g_object_unref (dialog);
}

static void
scim_color_button_swap_color (ScimChewingColorButton *button)
{
    GdkRGBA tmp = button->fg_color;
    button->fg_color = button->bg_color;
    button->bg_color = tmp;

    g_signal_emit (button, button_signals[COLOR_CHANGED], 0);
    gtk_widget_queue_draw (GTK_WIDGET (button));
}

static void
scim_color_button_pressed (GtkGestureClick *gesture,
                           int              n_press,
                           double           x,
                           double           y,
                           gpointer         user_data)
{
    ScimChewingColorButton *button = SCIM_COLOR_BUTTON (user_data);

    if (n_press != 1)
        return;

    switch (scim_color_button_target (button, (gint) x, (gint) y)) {
        case FOREGROUND_AREA:
            scim_color_button_open_color_dialog (button, TRUE);
            break;
        case BACKGROUND_AREA:
            scim_color_button_open_color_dialog (button, FALSE);
            break;
        case SWAP_AREA:
            scim_color_button_swap_color (button);
            break;
        default:
            break;
    }
}

static void
scim_color_button_dispose (GObject *object)
{
    ScimChewingColorButton *button = SCIM_COLOR_BUTTON (object);

    if (button->swap_icon) {
        cairo_surface_destroy (button->swap_icon);
        button->swap_icon = NULL;
    }

    G_OBJECT_CLASS (scim_color_button_parent_class)->dispose (object);
}

static void
scim_color_button_class_init (ScimChewingColorButtonClass *klass)
{
    GObjectClass *object_class = G_OBJECT_CLASS (klass);

    object_class->dispose = scim_color_button_dispose;

    button_signals[COLOR_CHANGED] =
        g_signal_new ("color-changed",
                      G_TYPE_FROM_CLASS (klass),
                      G_SIGNAL_RUN_FIRST,
                      G_STRUCT_OFFSET (ScimChewingColorButtonClass, color_changed),
                      NULL, NULL,
                      g_cclosure_marshal_VOID__VOID,
                      G_TYPE_NONE, 0);
}

static void
scim_color_button_init (ScimChewingColorButton *button)
{
    GtkGesture *click;

    /* set default color */
    gdk_rgba_parse (&button->fg_color, "#000000");
    gdk_rgba_parse (&button->bg_color, "#ffffff");

    gtk_drawing_area_set_draw_func (GTK_DRAWING_AREA (button),
                                    scim_color_button_draw, NULL, NULL);

    click = gtk_gesture_click_new ();
    gtk_gesture_single_set_button (GTK_GESTURE_SINGLE (click), GDK_BUTTON_PRIMARY);
    g_signal_connect (click, "pressed",
                      G_CALLBACK (scim_color_button_pressed), button);
    gtk_widget_add_controller (GTK_WIDGET (button), GTK_EVENT_CONTROLLER (click));
}


/*  public functions  */

GtkWidget *
scim_color_button_new (void)
{
    return GTK_WIDGET (g_object_new (SCIM_TYPE_COLOR_BUTTON, NULL));
}

gboolean
scim_color_button_get_colors (ScimChewingColorButton *button,
                              String *fg_value,
                              String *bg_value)
{
    gchar fg_color_str[8], bg_color_str[8];

    g_snprintf (fg_color_str, G_N_ELEMENTS (fg_color_str),
                "#%02X%02X%02X",
                static_cast<unsigned int> (255 * button->fg_color.red   + 0.5),
                static_cast<unsigned int> (255 * button->fg_color.green + 0.5),
                static_cast<unsigned int> (255 * button->fg_color.blue  + 0.5));
    g_snprintf (bg_color_str, G_N_ELEMENTS (bg_color_str),
                "#%02X%02X%02X",
                static_cast<unsigned int> (255 * button->bg_color.red   + 0.5),
                static_cast<unsigned int> (255 * button->bg_color.green + 0.5),
                static_cast<unsigned int> (255 * button->bg_color.blue  + 0.5));

    *fg_value = String (fg_color_str);
    *bg_value = String (bg_color_str);

    return TRUE;
}

gboolean
scim_color_button_set_colors (ScimChewingColorButton *button,
                              const String &fg_value,
                              const String &bg_value)
{
    gdk_rgba_parse (&button->fg_color, fg_value.c_str ());
    gdk_rgba_parse (&button->bg_color, bg_value.c_str ());
    gtk_widget_queue_draw (GTK_WIDGET (button));

    return TRUE;
}

/*
vi:ts=4:nowrap:ai:expandtab
*/
