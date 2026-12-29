/* NAppGUI form */

#include "nform.h"
#include <nflib/fembeds.h>
#include <nflib/fform.h>
#include <nflib/flayout.h>
#include <gui/button.h>
#include <gui/cell.h>
#include <gui/combo.h>
#include <gui/dateview.h>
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
#include <sewer/ptr.h>

struct _nform_t
{
    FForm *fform;
    FEmbeds *embeds;
    Layout *glayout;
};

/*---------------------------------------------------------------------------*/

static void i_set_error(String **error, const char_t *name, const char_t *msg)
{
    if (error != NULL && *error == NULL)
    {
        if (str_empty_c(name) == TRUE)
            *error = str_c(msg);
        else
            *error = str_printf("%s: %s", name, msg);
    }
}

/*---------------------------------------------------------------------------*/

/* If any embedded layout can't be read, the form is not created */
static NForm *i_from_stream(Stream **stm, const char_t *name, const char_t *embed_path, String **error)
{
    fferror_t err = ekFFORM_OK;
    FForm *fform = NULL;
    cassert_no_null(stm);
    fform = fform_read(*stm, &err);

    /* Close the file now, an embedded layout could need to read it again (cyclic) */
    stm_close(stm);
    if (fform != NULL)
    {
        String *embed_error = NULL;
        FEmbeds *embeds = fembeds_read(fform, embed_path, &embed_error);
        if (embed_error == NULL)
        {
            NForm *form = heap_new0(NForm);
            form->fform = fform;
            form->embeds = embeds;
            return form;
        }

        if (error != NULL)
            *error = embed_error;
        else
            str_destroy(&embed_error);

        fembeds_destroy(&embeds);
        fform_destroy(&fform);
    }
    else if (err == ekFFORM_NEWER)
    {
        i_set_error(error, name, "created with a newer version");
    }
    else
    {
        i_set_error(error, name, "corrupt file");
    }

    return NULL;
}

/*---------------------------------------------------------------------------*/

NForm *nform_from_data(const byte_t *data, const uint32_t size, const char_t *embed_path, String **error)
{
    Stream *stm = stm_from_block(data, size);
    ptr_assign(error, NULL);
    return i_from_stream(&stm, "", embed_path, error);
}

/*---------------------------------------------------------------------------*/

/* The embedded layouts are in the same folder as the form */
NForm *nform_from_file(const char_t *pathname, String **error)
{
    NForm *form = NULL;
    ferror_t ferr = ekFOK;
    Stream *stm = stm_from_file(pathname, &ferr);
    String *path = NULL;
    String *name = NULL;
    ptr_assign(error, NULL);
    str_split_pathext(pathname, &path, &name, NULL);

    if (stm != NULL)
    {
        form = i_from_stream(&stm, tc(name), tc(path), error);
    }
    else if (ferr == ekFNOPATH || ferr == ekFNOFILE)
    {
        i_set_error(error, tc(name), "file not found");
    }
    else
    {
        i_set_error(error, tc(name), "file can't be opened");
    }

    str_destroy(&path);
    str_destroy(&name);
    return form;
}

/*---------------------------------------------------------------------------*/

void nform_destroy(NForm **form)
{
    cassert_no_null(form);
    cassert_no_null(*form);
    fembeds_destroy(&(*form)->embeds);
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
    layout = flayout_to_gui(form->fform->layout, form->embeds, resource_path, 40.f, 20.f);
    panel = panel_create();
    window = window_create(flags);
    panel_layout(panel, layout);
    window_panel(window, panel);
    cast(form, NForm)->glayout = layout;
    return window;
}

/*---------------------------------------------------------------------------*/

static int32_t i_index_of(const char_t *value, const uint32_t n, const char_t *(*func_text)(const void *, const uint32_t), const void *control)
{
    uint32_t i;
    for (i = 0; i < n; ++i)
    {
        if (str_equ_c(func_text(control, i), value) == TRUE)
            return (int32_t)i;
    }
    return -1;
}

/*---------------------------------------------------------------------------*/

static const char_t *i_popup_text(const void *popup, const uint32_t index)
{
    return popup_get_text(cast_const(popup, PopUp), index);
}

/*---------------------------------------------------------------------------*/

static const char_t *i_listbox_text(const void *listbox, const uint32_t index)
{
    return listbox_get_text(cast_const(listbox, ListBox), index);
}

/*---------------------------------------------------------------------------*/

bool_t nform_set_control_str(NForm *form, const char_t *cell_name, const char_t *value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
    if (control != NULL)
    {
        Button *button = guicontrol_button(control);
        Label *label = guicontrol_label(control);
        Edit *edit = guicontrol_edit(control);
        Combo *combo = guicontrol_combo(control);
        TextView *text = guicontrol_textview(control);
        PopUp *popup = guicontrol_popup(control);
        ListBox *listbox = guicontrol_listbox(control);

        if (button != NULL)
        {
            button_text(button, value);
            return TRUE;
        }
        else if (label != NULL)
        {
            label_text(label, value);
            return TRUE;
        }
        else if (edit != NULL)
        {
            edit_text(edit, value);
            return TRUE;
        }
        else if (combo != NULL)
        {
            combo_text(combo, value);
            return TRUE;
        }
        else if (text != NULL)
        {
            textview_clear(text);
            textview_writef(text, value);
            return TRUE;
        }
        /* PopUp/ListBox: select the item with the same text */
        else if (popup != NULL)
        {
            int32_t index = i_index_of(value, popup_count(popup), i_popup_text, popup);
            if (index >= 0)
                popup_selected(popup, (uint32_t)index);
            return (bool_t)(index >= 0);
        }
        else if (listbox != NULL)
        {
            int32_t index = i_index_of(value, listbox_count(listbox), i_listbox_text, listbox);
            if (index >= 0)
                listbox_select(listbox, (uint32_t)index, TRUE);
            return (bool_t)(index >= 0);
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

void nform_add_control_str(NForm *form, const char_t *cell_name, const char_t *value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
    if (control != NULL)
    {
        TextView *text = guicontrol_textview(control);
        if (text != NULL)
            textview_writef(text, value);
    }
}

/*---------------------------------------------------------------------------*/

bool_t nform_set_control_bool(NForm *form, const char_t *cell_name, const bool_t value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
    if (control != NULL)
    {
        Button *button = guicontrol_button(control);
        if (button != NULL)
        {
            button_state(button, value == TRUE ? ekGUI_ON : ekGUI_OFF);
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

static uint32_t i_one_based(const int64_t value, const uint32_t n)
{
    uint32_t v = 0;
    cassert(n > 0);
    if (value > 0)
        v = value > (int64_t)n ? n - 1 : (uint32_t)value - 1;
    return v;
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

static void i_text_control(Label *label, Edit *edit, Combo *combo, const char_t *text)
{
    if (label != NULL)
        label_text(label, text);
    else if (edit != NULL)
        edit_text(edit, text);
    else if (combo != NULL)
        combo_text(combo, text);
}

/*---------------------------------------------------------------------------*/

static const char_t *i_control_text(Edit *edit, Combo *combo)
{
    if (edit != NULL)
        return edit_get_text(edit);
    cassert_no_null(combo);
    return combo_get_text(combo, UINT32_MAX);
}

/*---------------------------------------------------------------------------*/

bool_t nform_set_control_int(NForm *form, const char_t *cell_name, const int64_t value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
    if (control != NULL)
    {
        Label *label = guicontrol_label(control);
        PopUp *popup = guicontrol_popup(control);
        ListBox *listbox = guicontrol_listbox(control);
        Tabs *tabs = guicontrol_tabs(control);
        Button *button = guicontrol_button(control);
        Edit *edit = NULL;
        Combo *combo = NULL;
        const Mask *mask = i_number_mask(control, &edit, &combo);

        if (label != NULL || edit != NULL || combo != NULL)
        {
            char_t text[256];
            bool_t ok = TRUE;
            /* Numeric mask: the mask knows the format (separators, decimals, symbols) */
            if (mask != NULL)
                ok = mask_number_format(mask, (real64_t)value, text, sizeof(text));
            else
                bstd_sprintf(text, sizeof(text), "%" PRId64, value);

            if (ok == TRUE)
                i_text_control(label, edit, combo, text);
            return ok;
        }
        /* PopUp, ListBox, Tabs: 1-based index */
        else if (popup != NULL)
        {
            uint32_t n = popup_count(popup);
            if (n > 0)
                popup_selected(popup, i_one_based(value, n));
            return TRUE;
        }
        else if (listbox != NULL)
        {
            uint32_t n = listbox_count(listbox);
            if (n > 0)
                listbox_select(listbox, i_one_based(value, n), TRUE);
            return TRUE;
        }
        else if (tabs != NULL)
        {
            uint32_t n = tabs_count(tabs);
            if (n > 0)
                tabs_selected(tabs, i_one_based(value, n));
            return TRUE;
        }
        /* Check: 0 Off, other On */
        else if (button != NULL)
        {
            button_state(button, value != 0 ? ekGUI_ON : ekGUI_OFF);
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t nform_set_control_real(NForm *form, const char_t *cell_name, const real64_t value, const uint32_t decimals)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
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
            return TRUE;
        }
        else if (progress != NULL)
        {
            real32_t cvalue = bmath_clampf((real32_t)value, 0, 1);
            progress_value(progress, cvalue);
            return TRUE;
        }
        else if (label != NULL || edit != NULL || combo != NULL)
        {
            char_t text[256];
            bool_t ok = TRUE;

            /* Numeric mask: the mask knows the format (separators, decimals, symbols) */
            if (mask != NULL)
                ok = mask_number_format(mask, value, text, sizeof(text));
            /* No mask: '.' decimal separator and fixed decimals */
            else if (decimals != UINT32_MAX)
                bstd_sprintf(text, sizeof(text), "%.*f", (int)decimals, value);
            /* No mask, no decimals: 15 significant digits (real64_t precision) */
            else
                bstd_sprintf(text, sizeof(text), "%.15g", value);

            if (ok == TRUE)
                i_text_control(label, edit, combo, text);
            return ok;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t nform_set_control_date(NForm *form, const char_t *cell_name, const Date *date)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    cassert_no_null(date);
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
    if (control != NULL)
    {
        DateView *view = guicontrol_dateview(control);
        if (view != NULL)
        {
            dateview_select(view, date);
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t nform_set_control_mask(NForm *form, const char_t *cell_name, const Mask *mask)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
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
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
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
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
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
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
    if (control != NULL)
    {
        Edit *edit = guicontrol_edit(control);
        Combo *combo = guicontrol_combo(control);
        TextView *text = guicontrol_textview(control);
        PopUp *popup = guicontrol_popup(control);
        ListBox *listbox = guicontrol_listbox(control);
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
        /* PopUp/ListBox: text of the selected item */
        else if (popup != NULL)
        {
            if (popup_count(popup) > 0)
            {
                *value = popup_get_text(popup, popup_get_selected(popup));
                return TRUE;
            }
        }
        else if (listbox != NULL)
        {
            uint32_t sel = listbox_get_selected(listbox);
            if (sel < listbox_count(listbox))
            {
                *value = listbox_get_text(listbox, sel);
                return TRUE;
            }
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
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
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

bool_t nform_get_control_int(const NForm *form, const char_t *cell_name, int64_t *value)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    cassert_no_null(value);
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
    if (control != NULL)
    {
        PopUp *popup = guicontrol_popup(control);
        ListBox *listbox = guicontrol_listbox(control);
        Tabs *tabs = guicontrol_tabs(control);
        Button *button = guicontrol_button(control);
        Edit *edit = NULL;
        Combo *combo = NULL;
        const Mask *mask = i_number_mask(control, &edit, &combo);

        if (edit != NULL || combo != NULL)
        {
            const char_t *text = i_control_text(edit, combo);
            /* Numeric mask: the mask knows the format (separators, decimals, symbols) */
            if (mask != NULL)
            {
                real64_t rvalue = 0;
                if (mask_number_value(mask, text, &rvalue) == TRUE)
                {
                    *value = (int64_t)bmath_roundd(rvalue);
                    return TRUE;
                }
            }
            else
            {
                bool_t error = FALSE;
                int64_t v = str_to_i64(text, 10, &error);
                if (error == FALSE)
                {
                    *value = v;
                    return TRUE;
                }
            }
        }
        /* PopUp, ListBox, Tabs: 1-based index (0 if empty) */
        else if (popup != NULL)
        {
            *value = popup_count(popup) > 0 ? (int64_t)popup_get_selected(popup) + 1 : 0;
            return TRUE;
        }
        else if (listbox != NULL)
        {
            uint32_t sel = listbox_get_selected(listbox);
            *value = sel < listbox_count(listbox) ? (int64_t)sel + 1 : 0;
            return TRUE;
        }
        else if (tabs != NULL)
        {
            *value = tabs_count(tabs) > 0 ? (int64_t)tabs_get_selected(tabs) + 1 : 0;
            return TRUE;
        }
        /* Check: 0 Off, 1 On */
        else if (button != NULL)
        {
            *value = button_get_state(button) == ekGUI_OFF ? 0 : 1;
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
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
    if (control != NULL)
    {
        Slider *slider = guicontrol_slider(control);
        Edit *edit = NULL;
        Combo *combo = NULL;
        const Mask *mask = i_number_mask(control, &edit, &combo);
        if (slider != NULL)
        {
            *value = (real64_t)slider_get_value(slider);
            return TRUE;
        }
        else if (edit != NULL || combo != NULL)
        {
            const char_t *text = i_control_text(edit, combo);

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

bool_t nform_get_control_date(const NForm *form, const char_t *cell_name, Date *date)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    cassert_no_null(date);
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
    if (control != NULL)
    {
        DateView *view = guicontrol_dateview(control);
        if (view != NULL)
        {
            *date = dateview_selected(view);
            return TRUE;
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
        Layout *layout = flayout_to_gui(panel_form->fform->layout, panel_form->embeds, panel_resource_path, 40.f, 20.f);
        panel = panel_create();
        panel_layout(panel, layout);
        cast(panel_form, NForm)->glayout = layout;
    }

    if (panel != NULL)
    {
        Layout *layout = NULL;
        uint32_t col = UINT32_MAX;
        uint32_t row = UINT32_MAX;
        layout = flayout_search_cell_location(form->fform->layout, form->embeds, form->glayout, cell_name, &col, &row);
        if (layout != NULL && cell_control(layout_cell(layout, col, row)) != NULL)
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
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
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
    layout = flayout_search_cell_location(form->fform->layout, form->embeds, form->glayout, cell_name, &col, &row);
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
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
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
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
    if (control != NULL)
    {
        R2Df frame = window_control_frame(window, control);
        frame.pos = window_client_to_screen(window, frame.pos);
        return frame;
    }

    return kR2D_ZEROf;
}

/*---------------------------------------------------------------------------*/

GuiControl *nform_get_control(const NForm *form, const char_t *cell_name)
{
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    return flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
}

/*---------------------------------------------------------------------------*/

TableView *nform_get_tableview(NForm *form, const char_t *cell_name)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
    return guicontrol_tableview(control);
}

/*---------------------------------------------------------------------------*/

View *nform_get_view(NForm *form, const char_t *cell_name)
{
    GuiControl *control = NULL;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(form->glayout);
    control = flayout_search_gui_control(form->fform->layout, form->embeds, form->glayout, cell_name);
    return guicontrol_view(control);
}
