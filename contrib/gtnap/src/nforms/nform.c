/* NAppGUI form */

#include "nform.h"
#include <nflib/fform.h>
#include <nflib/flayout.h>
#include <gui/button.h>
#include <gui/cell.h>
#include <gui/combo.h>
#include <gui/edit.h>
#include <gui/guicontrol.h>
#include <gui/imageview.h>
#include <gui/label.h>
#include <gui/layout.h>
#include <gui/listbox.h>
#include <gui/panel.h>
#include <gui/popup.h>
#include <gui/slider.h>
#include <gui/progress.h>
#include <gui/tabs.h>
#include <gui/textview.h>
#include <gui/view.h>
#include <gui/window.h>
#include <geom2d/r2d.h>
#include <core/heap.h>
#include <core/mask.h>
#include <core/strings.h>
#include <core/stream.h>
#include <sewer/bmath.h>
#include <sewer/bstd.h>
#include <sewer/cassert.h>

struct _nform_t
{
    FForm *fform;
    Layout *glayout;
};

/*---------------------------------------------------------------------------*/

static NForm *i_from_stream(Stream **stm)
{
    cassert_no_null(stm);
    if (*stm != NULL)
    {
        NForm *form = heap_new0(NForm);
        form->fform = fform_read(*stm);
        stm_close(stm);
        return form;
    }

    return NULL;
}

/*---------------------------------------------------------------------------*/

NForm *nform_from_data(const byte_t *data, const uint32_t size)
{
    Stream *stm = stm_from_block(data, size);
    return i_from_stream(&stm);
}

/*---------------------------------------------------------------------------*/

NForm *nform_from_file(const char_t *pathname, ferror_t *error)
{
    Stream *stm = stm_from_file(pathname, error);
    return i_from_stream(&stm);
}

/*---------------------------------------------------------------------------*/

void nform_destroy(NForm **form)
{
    cassert_no_null(form);
    cassert_no_null(*form);
    fform_destroy(&(*form)->fform);
    (*form)->glayout = NULL;
    heap_delete(form, NForm);
}

/*---------------------------------------------------------------------------*/

Window *nform_window(const NForm *form, const uint32_t flags, const char_t *resource_path)
{
    Layout *layout = NULL;
    Panel *panel = NULL;
    Window *window = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    layout = flayout_to_gui(form->fform->layout, resource_path, 40.f, 20.f);
    panel = panel_create();
    window = window_create(flags);
    panel_layout(panel, layout);
    window_panel(window, panel);
    cast(form, NForm)->glayout = layout;
    return window;
}

/*---------------------------------------------------------------------------*/

void nform_set_control_str(NForm *form, const char_t *cell_name, const char_t *value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        Button *button = guicontrol_button(control);
        Label *label = guicontrol_label(control);
        Edit *edit = guicontrol_edit(control);
        Combo *combo = guicontrol_combo(control);
        TextView *text = guicontrol_textview(control);

        if (button != NULL)
        {
            button_text(button, value);
        }
        else if (label != NULL)
        {
            label_text(label, value);
        }
        else if (edit != NULL)
        {
            edit_text(edit, value);
        }
        else if (combo != NULL)
        {
            combo_text(combo, value);
        }
        else if (text != NULL)
        {
            textview_clear(text);
            textview_writef(text, value);
        }
    }
}

/*---------------------------------------------------------------------------*/

void nform_add_control_str(NForm *form, const char_t *cell_name, const char_t *value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        TextView *text = guicontrol_textview(control);
        if (text != NULL)
            textview_writef(text, value);
    }
}

/*---------------------------------------------------------------------------*/

void nform_set_control_bool(NForm *form, const char_t *cell_name, const bool_t value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        Button *button = guicontrol_button(control);
        if (button != NULL)
            button_state(button, value == TRUE ? ekGUI_ON : ekGUI_OFF);
    }
}

/*---------------------------------------------------------------------------*/

void nform_set_control_int(NForm *form, const char_t *cell_name, const int32_t value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        Label *label = guicontrol_label(control);
        Edit *edit = guicontrol_edit(control);
        PopUp *popup = guicontrol_popup(control);
        ListBox *listbox = guicontrol_listbox(control);
        Tabs *tabs = guicontrol_tabs(control);

        if (label != NULL)
        {
            char_t text[32];
            bstd_sprintf(text, sizeof(text), "%d", value);
            label_text(label, text);
        }
        else if (edit != NULL)
        {
            char_t text[32];
            bstd_sprintf(text, sizeof(text), "%d", value);
            edit_text(edit, text);
        }
        else if (popup != NULL)
        {
            uint32_t n = popup_count(popup);
            if (n > 0)
            {
                uint32_t v = 0;
                if (value > 0)
                    v = (uint32_t)value - 1;
                if (v >= n)
                    v = n - 1;
                popup_selected(popup, v);
            }
        }
        else if (listbox != NULL)
        {
            uint32_t n = listbox_count(listbox);
            if (n > 0)
            {
                uint32_t v = 0;
                if (value > 0)
                    v = (uint32_t)value - 1;
                if (v >= n)
                    v = n - 1;
                listbox_select(listbox, v, TRUE);
            }
        }
        else if (tabs != NULL)
        {
            uint32_t n = tabs_count(tabs);
            if (n > 0)
            {
                uint32_t v = 0;
                if (value > 0)
                    v = (uint32_t)value - 1;
                if (v >= n)
                    v = n - 1;
                tabs_selected(tabs, v);
            }
        }
    }
}

/*---------------------------------------------------------------------------*/

static const Mask *i_number_mask(GuiControl *control, Edit **edit, Combo **combo)
{
    const Mask *mask = NULL;
    cassert_no_null(edit);
    cassert_no_null(combo);
    *edit = guicontrol_edit(control);
    *combo = guicontrol_combo(control);
    if (*edit != NULL)
        mask = edit_get_mask(*edit);
    else if (*combo != NULL)
        mask = combo_get_mask(*combo);

    if (mask != NULL && mask_is_number(mask) == TRUE)
        return mask;
    return NULL;
}

/*---------------------------------------------------------------------------*/

void nform_set_control_real(NForm *form, const char_t *cell_name, const real64_t value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        Slider *slider = guicontrol_slider(control);
        Progress *progress = guicontrol_progress(control);
        Label *label = guicontrol_label(control);
        Edit *edit = NULL;
        Combo *combo = NULL;
        const Mask *mask = i_number_mask(control, &edit, &combo);
        if (slider != NULL)
        {
            real32_t cvalue = bmath_clampf((real32_t)value, 0, 1);
            slider_value(slider, cvalue);
        }
        else if (progress != NULL)
        {
            real32_t cvalue = bmath_clampf((real32_t)value, 0, 1);
            progress_value(progress, cvalue);
        }
        else if (label != NULL || edit != NULL || combo != NULL)
        {
            char_t text[256];
            bool_t ok = TRUE;

            /* Numeric mask: the mask knows the format (separators, decimals, symbols) */
            if (mask != NULL)
                ok = mask_number_format(mask, value, text, sizeof(text));
            /* No mask: '.' decimal separator, 15 significant digits (real64_t precision) */
            else
                bstd_sprintf(text, sizeof(text), "%.15g", value);

            if (ok == TRUE)
            {
                if (label != NULL)
                    label_text(label, text);
                else if (edit != NULL)
                    edit_text(edit, text);
                else
                    combo_text(combo, text);
            }
        }
    }
}

/*---------------------------------------------------------------------------*/

bool_t nform_set_control_mask(NForm *form, const char_t *cell_name, const Mask *mask)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        Edit *edit = guicontrol_edit(control);
        Combo *combo = guicontrol_combo(control);

        if (edit != NULL)
        {
            edit_mask(edit, mask);
            return TRUE;
        }
        else if (combo != NULL)
        {
            combo_mask(combo, mask);
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

void nform_clear_control_list(NForm *form, const char_t *cell_name)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        PopUp *popup = guicontrol_popup(control);
        Combo *combo = guicontrol_combo(control);
        if (popup != NULL)
            popup_clear(popup);
        else if (combo != NULL)
            combo_clear(combo);
    }
}

/*---------------------------------------------------------------------------*/

void nform_add_control_item(NForm *form, const char_t *cell_name, const char_t *value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        PopUp *popup = guicontrol_popup(control);
        Combo *combo = guicontrol_combo(control);
        ListBox *list = guicontrol_listbox(control);
        if (popup != NULL)
            popup_add_elem(popup, value, NULL);
        else if (combo != NULL)
            combo_add_elem(combo, value, NULL);
        else if (list != NULL)
            listbox_add_elem(list, value, NULL);
    }
}

/*---------------------------------------------------------------------------*/

bool_t nform_get_control_str(const NForm *form, const char_t *cell_name, const char_t **value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    cassert_no_null(value);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        Edit *edit = guicontrol_edit(control);
        Combo *combo = guicontrol_combo(control);
        TextView *text = guicontrol_textview(control);
        if (edit != NULL)
        {
            *value = edit_get_text(edit);
            return TRUE;
        }
        else if (combo != NULL)
        {
            *value = combo_get_text(combo, UINT32_MAX);
            return TRUE;
        }
        else if (text != NULL)
        {
            *value = textview_get_text(text);
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t nform_get_control_bool(const NForm *form, const char_t *cell_name, bool_t *value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    cassert_no_null(value);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        Button *button = guicontrol_button(control);
        if (button != NULL)
        {
            gui_state_t state = button_get_state(button);
            *value = (state == ekGUI_OFF) ? FALSE : TRUE;
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t nform_get_control_int(const NForm *form, const char_t *cell_name, int32_t *value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    cassert_no_null(value);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        Edit *edit = guicontrol_edit(control);
        PopUp *popup = guicontrol_popup(control);
        ListBox *listbox = guicontrol_listbox(control);
        Tabs *tabs = guicontrol_tabs(control);

        if (edit != NULL)
        {
            const char_t *text = edit_get_text(edit);
            bool_t error = FALSE;
            int32_t v = str_to_i32(text, 10, &error);
            if (error == FALSE)
            {
                *value = v;
                return TRUE;
            }
        }
        else if (popup != NULL)
        {
            if (popup_count(popup) > 0)
                *value = (int32_t)popup_get_selected(popup) + 1;
            else
                *value = 0;

            return TRUE;
        }
        else if (listbox != NULL)
        {
            if (listbox_count(listbox) > 0)
                *value = (int32_t)listbox_get_selected(listbox) + 1;
            else
                *value = 0;

            return TRUE;
        }
        else if (tabs != NULL)
        {
            if (tabs_count(tabs) > 0)
                *value = (int32_t)tabs_get_selected(tabs) + 1;
            else
                *value = 0;

            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t nform_get_control_real(const NForm *form, const char_t *cell_name, real64_t *value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    cassert_no_null(value);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        Slider *slider = guicontrol_slider(control);
        Progress *progress = guicontrol_progress(control);
        Edit *edit = NULL;
        Combo *combo = NULL;
        const Mask *mask = i_number_mask(control, &edit, &combo);
        if (slider != NULL)
        {
            *value = (real64_t)slider_get_value(slider);
            return TRUE;
        }
        else if (progress != NULL)
        {
            *value = .5;
        }
        else if (edit != NULL || combo != NULL)
        {
            const char_t *text = edit != NULL ? edit_get_text(edit) : combo_get_text(combo, UINT32_MAX);

            /* Numeric mask: the mask knows the format (separators, decimals, symbols) */
            if (mask != NULL)
            {
                return mask_number_value(mask, text, value);
            }
            /* No mask: '.' decimal separator */
            else
            {
                bool_t error = FALSE;
                real64_t rvalue = str_to_r64(text, &error);
                if (error == FALSE)
                {
                    *value = rvalue;
                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t nform_change_embedded_panel(const NForm *form, const NForm *panel_form, const char_t *panel_resource_path, const char_t *cell_name)
{
    Panel *panel = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(panel_form);
    cassert_no_null(panel_form->fform);

    {
        Layout *layout = flayout_to_gui(panel_form->fform->layout, panel_resource_path, 40.f, 20.f);
        panel = panel_create();
        panel_layout(panel, layout);
        cast(panel_form, NForm)->glayout = layout;
    }

    if (panel != NULL)
    {
        Layout *layout = NULL;
        uint32_t col = UINT32_MAX;
        uint32_t row = UINT32_MAX;
        layout = flayout_search_cell_location(form->fform->layout, form->glayout, cell_name, &col, &row);
        if (layout != NULL)
        {
            layout_panel_replace(layout, panel, col, row);
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t nform_set_listener(NForm *form, const char_t *cell_name, Listener *listener)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        Button *button = guicontrol_button(control);
        Tabs *tabs = guicontrol_tabs(control);
        Edit *edit = guicontrol_edit(control);
        Combo *combo = guicontrol_combo(control);
        if (button != NULL)
        {
            button_OnClick(button, listener);
            return TRUE;
        }
        else if (tabs != NULL)
        {
            tabs_OnSelect(tabs, listener);
            return TRUE;
        }
        else if (edit != NULL)
        {
            edit_OnChange(edit, listener);
            return TRUE;
        }
        else if (combo != NULL)
        {
            combo_OnChange(combo, listener);
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t nform_set_cell_visible(NForm *form, const char_t *cell_name, const bool_t visible)
{
    Layout *layout = NULL;
    uint32_t col = UINT32_MAX, row = UINT32_MAX;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    layout = flayout_search_cell_location(form->fform->layout, form->glayout, cell_name, &col, &row);
    if (layout != NULL)
    {
        Cell *cell = layout_cell(layout, col, row);
        cell_visible(cell, visible);
        return TRUE;
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t nform_set_control_tooltip(NForm *form, const char_t *cell_name, const char_t *text)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        Button *button = guicontrol_button(control);
        Edit *edit = guicontrol_edit(control);
        Combo *combo = guicontrol_combo(control);
        PopUp *popup = guicontrol_popup(control);
        Slider *slider = guicontrol_slider(control);
        ImageView *image = guicontrol_imageview(control);
        View *view = guicontrol_view(control);

        if (button != NULL)
            button_tooltip(button, text);
        else if (edit != NULL)
            edit_tooltip(edit, text);
        else if (combo != NULL)
            combo_tooltip(combo, text);
        else if (popup != NULL)
            popup_tooltip(popup, text);
        else if (slider != NULL)
            slider_tooltip(slider, text);
        else if (image != NULL)
            imageview_tooltip(image, text);
        else if (view != NULL)
            view_tooltip(view, text);
        else
            return FALSE;

        return TRUE;
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

R2Df nform_get_control_frame(NForm *form, const char_t *cell_name, Window *window)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    if (control != NULL)
    {
        R2Df frame = window_control_frame(window, control);
        frame.pos = window_client_to_screen(window, frame.pos);
        return frame;
    }

    return kR2D_ZEROf;
}

/*---------------------------------------------------------------------------*/

TableView *nform_get_tableview(NForm *form, const char_t *cell_name)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    return guicontrol_tableview(control);
}

/*---------------------------------------------------------------------------*/

View *nform_get_view(NForm *form, const char_t *cell_name)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->glayout, cell_name);
    return guicontrol_view(control);
}
