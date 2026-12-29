/* Property editor */

#include "propedit.h"
#include "cbutton.h"
#include "designer.h"
#include "dlayout.h"
#include "dform.h"
#include "dialogs.h"
#include "res_designer.h"
#include <nflib/nflib.h>
#include <nflib/flayout.h>
#include <gui/gui.h>
#include <gui/cell.h>
#include <gui/comwin.h>
#include <gui/button.h>
#include <gui/edit.h>
#include <gui/imageview.h>
#include <gui/label.h>
#include <gui/layout.h>
#include <gui/listbox.h>
#include <gui/panel.h>
#include <gui/popup.h>
#include <gui/view.h>
#include <gui/updown.h>
#include <draw2d/color.h>
#include <draw2d/image.h>
#include <geom2d/s2d.h>
#include <core/arrpt.h>
#include <core/arrst.h>
#include <core/dbind.h>
#include <core/event.h>
#include <core/heap.h>
#include <core/strings.h>
#include <sewer/bmem.h>
#include <sewer/bstd.h>
#include <sewer/blib.h>
#include <sewer/cassert.h>
#include <sewer/ptr.h>
#include <sewer/unicode.h>

typedef struct _propdata_t PropData;
DeclPt(Cell);

struct _propdata_t
{
    Panel *inspect;
    DSelect cellsel;
    DSelect laysel;
    bool_t has_cell;
    bool_t has_layout;
    bool_t locked;
    Designer *app;
    DForm *form;
    Panel *cell_panel;
    ArrPt(Cell) *cell_drawers;
    ArrPt(Cell) *layout_drawers;
    Layout *layout_main_layout;
    Layout *layout_layout;
    Layout *column_layout;
    Layout *row_layout;
    Layout *cell_layout;
    Layout *cell_main_layout;
    Cell *tabstop_cell;
    Cell *cell_reduce_cell;
    Cell *layout_reduce_cell;
    Edit *cell_name_edit;
    Layout *label_layout;
    Layout *button_layout;
    Layout *check_layout;
    Layout *radio_layout;
    Layout *tool_layout;
    Layout *popup_layout;
    Layout *edit_layout;
    Layout *combo_layout;
    Layout *tabs_layout;
    Layout *listbox_layout;
    Layout *slider_layout;
    Layout *vslider_layout;
    Layout *progress_layout;
    Layout *view_layout;
    Layout *sview_layout;
    Layout *text_layout;
    Layout *image_layout;
    Layout *table_layout;
    Layout *date_layout;
    Layout *panell_layout;
    Layout *hline_layout;
    Layout *vline_layout;
    Layout *header_layout;
    ListBox *popup_list;
    ListBox *tabs_list;
    ListBox *listbox_list;
    ListBox *table_list;
    Cell *column_margin_cell;
    Cell *row_margin_cell;
    Label *layout_type_label;
    Label *cell_type_label;
    PopUp *column_popup;
    PopUp *row_popup;

    Label *label_tool_icon;
    ImageView *view_tool_icon;
    Button *button_tool_icon;
    Label *label_image_icon;
    ImageView *view_image_icon;
    Button *button_image_icon;
    Label *label_embed;
};

/*---------------------------------------------------------------------------*/

static const real32_t i_LABEL_COLUMN_MARGIN = 5;
static const real32_t i_CBUTTON_SIZE = 16;

/*---------------------------------------------------------------------------*/

static void i_remove_elem(FElem *elem)
{
    dbind_remove(elem, FElem);
}

/*---------------------------------------------------------------------------*/

static void i_remove_header(FHeader *header)
{
    dbind_remove(header, FHeader);
}

/*---------------------------------------------------------------------------*/

static Layout *i_no_sel_layout(void)
{
    return layout_create(1, 1);
}

/*---------------------------------------------------------------------------*/

static Layout *i_value_updown_layout(const char_t *tooltip)
{
    Layout *layout = layout_create(2, 1);
    Edit *edit = edit_create();
    UpDown *updown = updown_create();

    if (str_empty_c(tooltip) == FALSE)
        edit_tooltip(edit, tooltip);

    edit_align(edit, ekRIGHT);
    layout_edit(layout, edit, 0, 0);
    layout_updown(layout, updown, 1, 0);
    layout_hexpand(layout, 0);
    return layout;
}

/*---------------------------------------------------------------------------*/

/* Promote from Cell drawer, or from Layout drawer (only main layout) */
static const DSelect *i_promote_sel(const PropData *data)
{
    cassert_no_null(data);
    if (data->has_cell == TRUE)
        return &data->cellsel;
    cassert(data->has_layout == TRUE);
    return &data->laysel;
}

/*---------------------------------------------------------------------------*/

static void i_OnPromoteLeft(PropData *data, Event *e)
{
    cassert_no_null(data);
    unref(e);
    designer_promote_left(data->app, i_promote_sel(data));
}

/*---------------------------------------------------------------------------*/

static void i_OnPromoteRight(PropData *data, Event *e)
{
    cassert_no_null(data);
    unref(e);
    designer_promote_right(data->app, i_promote_sel(data));
}

/*---------------------------------------------------------------------------*/

static void i_OnPromoteTop(PropData *data, Event *e)
{
    cassert_no_null(data);
    unref(e);
    designer_promote_top(data->app, i_promote_sel(data));
}

/*---------------------------------------------------------------------------*/

static void i_OnPromoteBottom(PropData *data, Event *e)
{
    cassert_no_null(data);
    unref(e);
    designer_promote_bottom(data->app, i_promote_sel(data));
}

/*---------------------------------------------------------------------------*/

static void i_OnPromoteCell(PropData *data, Event *e)
{
    cassert_no_null(data);
    unref(e);
    designer_promote_cell(data->app, i_promote_sel(data));
}

/*---------------------------------------------------------------------------*/

static void i_OnReduceLayout(PropData *data, Event *e)
{
    cassert_no_null(data);
    unref(e);
    designer_reduce_layout(data->app, i_promote_sel(data));
}

/*---------------------------------------------------------------------------*/

static Layout *i_promote_buttons(PropData *data, const bool_t is_cell)
{
    Layout *layout = layout_create(6, 1);
    Button *button1 = button_flat();
    Button *button2 = button_flat();
    Button *button3 = button_flat();
    Button *button4 = button_flat();
    Button *button5 = button_flat();
    Button *button6 = button_flat();
    cassert_no_null(data);
    button_image(button1, gui_image(PROMOTE_LEFT16_PNG));
    button_image(button2, gui_image(PROMOTE_RIGHT16_PNG));
    button_image(button3, gui_image(PROMOTE_TOP16_PNG));
    button_image(button4, gui_image(PROMOTE_BOTTOM16_PNG));
    button_image(button5, gui_image(PROMOTE_CELL16_PNG));
    button_image(button6, gui_image(REDUCE_LAYOUT16_PNG));
    button_tooltip(button1, gui_text(is_cell ? TIP_CPROMOTE_LEFT : TIP_PROMOTE_LEFT));
    button_tooltip(button2, gui_text(is_cell ? TIP_CPROMOTE_RIGHT : TIP_PROMOTE_RIGHT));
    button_tooltip(button3, gui_text(is_cell ? TIP_CPROMOTE_TOP : TIP_PROMOTE_TOP));
    button_tooltip(button4, gui_text(is_cell ? TIP_CPROMOTE_BOTTOM : TIP_PROMOTE_BOTTOM));
    button_tooltip(button5, gui_text(is_cell ? TIP_CPROMOTE_CELL : TIP_PROMOTE_CELL));
    button_tooltip(button6, gui_text(TIP_REDUCE_LAYOUT));
    button_OnClick(button1, listener(data, i_OnPromoteLeft, PropData));
    button_OnClick(button2, listener(data, i_OnPromoteRight, PropData));
    button_OnClick(button3, listener(data, i_OnPromoteTop, PropData));
    button_OnClick(button4, listener(data, i_OnPromoteBottom, PropData));
    button_OnClick(button5, listener(data, i_OnPromoteCell, PropData));
    button_OnClick(button6, listener(data, i_OnReduceLayout, PropData));
    layout_button(layout, button1, 0, 0);
    layout_button(layout, button2, 1, 0);
    layout_button(layout, button3, 2, 0);
    layout_button(layout, button4, 3, 0);
    layout_button(layout, button5, 4, 0);
    layout_button(layout, button6, 5, 0);
    if (is_cell == TRUE)
        data->cell_reduce_cell = layout_cell(layout, 5, 0);
    else
        data->layout_reduce_cell = layout_cell(layout, 5, 0);
    return layout;
}

/*---------------------------------------------------------------------------*/

static Layout *i_taborder_layout(void)
{
    Layout *layout = layout_create(2, 1);
    Button *radio1 = button_radio();
    Button *radio2 = button_radio();
    button_text(radio1, gui_text(TEXT_COLUMNS));
    button_text(radio2, gui_text(TEXT_ROWS));
    button_tooltip(radio1, gui_text(TIP_TABORDER_COLS));
    button_tooltip(radio2, gui_text(TIP_TABORDER_ROWS));
    layout_button(layout, radio1, 0, 0);
    layout_button(layout, radio2, 1, 0);
    layout_hmargin(layout, 0, 5);
    return layout;
}

/*---------------------------------------------------------------------------*/

static Layout *i_color_layout(ResId tooltip)
{
    Layout *layout = layout_create(6, 1);
    Button *check = button_check();
    Label *label1 = label_create();
    Label *label2 = label_create();
    CButton *button1 = cbutton_create(s2df(i_CBUTTON_SIZE, i_CBUTTON_SIZE));
    CButton *button2 = cbutton_create(s2df(i_CBUTTON_SIZE, i_CBUTTON_SIZE));
    label_text(label1, gui_text(TEXT_LIGHT));
    label_text(label2, gui_text(TEXT_DARK));
    button_tooltip(check, gui_text(tooltip));
    cbutton_info(button1, gui_text(TIP_LIGHT_COLOR));
    cbutton_info(button2, gui_text(TIP_DARK_COLOR));
    layout_button(layout, check, 0, 0);
    layout_label(layout, label1, 1, 0);
    layout_label(layout, label2, 3, 0);
    layout_view(layout, cast(button1, View), 2, 0);
    layout_view(layout, cast(button2, View), 4, 0);
    layout_hmargin(layout, 1, 5);
    layout_hmargin(layout, 2, 5);
    layout_hmargin(layout, 3, 5);
    layout_hexpand(layout, 5);
    return layout;
}

/*---------------------------------------------------------------------------*/

static Layout *i_group_layout(void)
{
    Layout *layout = layout_create(3, 1);
    Button *check = button_check();
    Label *label = label_create();
    Edit *edit = edit_create();
    label_text(label, gui_text(TEXT_TITLE));
    button_tooltip(check, gui_text(TIP_GROUP));
    edit_tooltip(edit, gui_text(TIP_GROUP_TITLE));
    layout_button(layout, check, 0, 0);
    layout_label(layout, label, 1, 0);
    layout_edit(layout, edit, 2, 0);
    layout_hmargin(layout, 1, 5);
    layout_hexpand(layout, 2);
    cell_dbind(layout_cell(layout, 0, 0), FLayout, bool_t, with_group);
    cell_dbind(layout_cell(layout, 2, 0), FLayout, String *, group_title);
    return layout;
}

/*---------------------------------------------------------------------------*/

static Layout *i_lprops_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 10);
    Layout *layout3 = i_color_layout(TIP_BORDER);
    Layout *layout4 = i_color_layout(TIP_BACKGROUND);
    Layout *layout5 = i_group_layout();
    Layout *layout6 = i_promote_buttons(data, FALSE);
    Label *label1 = label_create();
    Label *label3 = label_create();
    Label *label4 = label_create();
    Label *label5 = label_create();
    Label *label6 = label_create();
    Label *label7 = label_create();
    Label *label8 = label_create();
    Label *label9 = label_create();
    Label *label10 = label_create();
    Label *label11 = label_create();
    Label *label12 = label_create();
    Layout *val1 = i_value_updown_layout(gui_text(TIP_TOP_MARGIN));
    Layout *val2 = i_value_updown_layout(gui_text(TIP_LEFT_MARGIN));
    Layout *val3 = i_value_updown_layout(gui_text(TIP_BOTTOM_MARGIN));
    Layout *val4 = i_value_updown_layout(gui_text(TIP_RIGHT_MARGIN));
    Layout *val5 = i_taborder_layout();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_TYPE));
    label_text(label3, gui_text(TEXT_TOP));
    label_text(label4, gui_text(TEXT_LEFT));
    label_text(label5, gui_text(TEXT_BOTTOM));
    label_text(label6, gui_text(TEXT_RIGHT));
    label_text(label7, gui_text(TEXT_TABORDER));
    label_text(label8, gui_text(TEXT_BORDER));
    label_text(label9, gui_text(TEXT_BACKGROUND));
    label_text(label10, gui_text(TEXT_GROUP));
    label_text(label11, gui_text(TEXT_PROMOTE));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label3, 0, 1);
    layout_label(layout1, label4, 0, 2);
    layout_label(layout1, label5, 0, 3);
    layout_label(layout1, label6, 0, 4);
    layout_label(layout1, label7, 0, 5);
    layout_label(layout1, label8, 0, 6);
    layout_label(layout1, label9, 0, 7);
    layout_label(layout1, label10, 0, 8);
    layout_label(layout1, label11, 0, 9);
    layout_label(layout1, label12, 1, 0);
    layout_layout(layout1, val1, 1, 1);
    layout_layout(layout1, val2, 1, 2);
    layout_layout(layout1, val3, 1, 3);
    layout_layout(layout1, val4, 1, 4);
    layout_layout(layout1, val5, 1, 5);
    layout_layout(layout1, layout3, 1, 6);
    layout_layout(layout1, layout4, 1, 7);
    layout_layout(layout1, layout5, 1, 8);
    layout_layout(layout1, layout6, 1, 9);
    layout_margin4(layout1, 1, 0, 0, 0);
    layout_vmargin(layout1, 0, 1);
    layout_vmargin(layout1, 4, 2);
    layout_vmargin(layout1, 5, 2);
    layout_vmargin(layout1, 6, 2);
    layout_vmargin(layout1, 7, 2);
    layout_halign(layout1, 1, 0, ekJUSTIFY);
    layout_halign(layout1, 1, 5, ekLEFT);
    layout_halign(layout1, 1, 6, ekLEFT);
    layout_halign(layout1, 1, 7, ekLEFT);
    layout_halign(layout1, 1, 9, ekLEFT);
    layout_valign(layout1, 0, 6, ekTOP);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    data->layout_type_label = label12;
    cell_dbind(layout_cell(layout1, 1, 1), FLayout, real32_t, margin_top);
    cell_dbind(layout_cell(layout1, 1, 2), FLayout, real32_t, margin_left);
    cell_dbind(layout_cell(layout1, 1, 3), FLayout, real32_t, margin_bottom);
    cell_dbind(layout_cell(layout1, 1, 4), FLayout, real32_t, margin_right);
    cell_dbind(layout_cell(layout1, 1, 5), FLayout, bool_t, row_tabstop);
    cell_dbind(layout_cell(layout3, 0, 0), FLayout, bool_t, with_border);
    cell_dbind(layout_cell(layout3, 2, 0), FLayout, uint32_t, border_light);
    cell_dbind(layout_cell(layout3, 4, 0), FLayout, uint32_t, border_dark);
    cell_dbind(layout_cell(layout4, 0, 0), FLayout, bool_t, with_background);
    cell_dbind(layout_cell(layout4, 2, 0), FLayout, uint32_t, backgd_light);
    cell_dbind(layout_cell(layout4, 4, 0), FLayout, uint32_t, backgd_dark);
    return layout1;
}

/*---------------------------------------------------------------------------*/

static void i_set_column_obj(PropData *data, const uint32_t col)
{
    FColumn *fcol = NULL;
    uint32_t ncols = 0;
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    fcol = flayout_column(data->laysel.flayout, col);
    ncols = flayout_ncols(data->laysel.flayout);
    layout_dbind_obj(data->column_layout, fcol, FColumn);
    cell_enabled(data->column_margin_cell, col < ncols - 1);
}

/*---------------------------------------------------------------------------*/

static void i_set_row_obj(PropData *data, const uint32_t row)
{
    FRow *frow = NULL;
    uint32_t nrows = 0;
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    frow = flayout_row(data->laysel.flayout, row);
    nrows = flayout_nrows(data->laysel.flayout);
    layout_dbind_obj(data->row_layout, frow, FRow);
    cell_enabled(data->row_margin_cell, row < nrows - 1);
}

/*---------------------------------------------------------------------------*/

static void i_OnColumnSelect(PropData *data, Event *e)
{
    const EvButton *p = event_params(e, EvButton);
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    i_set_column_obj(data, p->index);
    data->laysel.col = p->index;
    dform_update_sel(data->form, &data->laysel);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static void i_OnRowSelect(PropData *data, Event *e)
{
    const EvButton *p = event_params(e, EvButton);
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    i_set_row_obj(data, p->index);
    data->laysel.row = p->index;
    dform_update_sel(data->form, &data->laysel);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static void i_column_selector(PropData *data)
{
    uint32_t i, ncols, col = 0;
    char_t text[64];
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    ncols = flayout_ncols(data->laysel.flayout);
    popup_clear(data->column_popup);

    for (i = 0; i < ncols; ++i)
    {
        bstd_sprintf(text, sizeof(text), "%d", i);
        popup_add_elem(data->column_popup, text, NULL);
    }

    if (data->laysel.elem == ekLAYELEM_MARGIN_COLUMN || data->laysel.elem == ekLAYELEM_LAYOUT)
        col = data->laysel.col;

    popup_selected(data->column_popup, col);
    i_set_column_obj(data, col);
}

/*---------------------------------------------------------------------------*/

static void i_row_selector(PropData *data)
{
    uint32_t i, nrows, row = 0;
    char_t text[64];
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    nrows = flayout_nrows(data->laysel.flayout);
    popup_clear(data->row_popup);

    for (i = 0; i < nrows; ++i)
    {
        bstd_sprintf(text, sizeof(text), "%d", i);
        popup_add_elem(data->row_popup, text, NULL);
    }

    if (data->laysel.elem == ekLAYELEM_MARGIN_ROW || data->laysel.elem == ekLAYELEM_LAYOUT)
        row = data->laysel.row;

    popup_selected(data->row_popup, row);
    i_set_row_obj(data, row);
}

/*---------------------------------------------------------------------------*/

static void i_update_layout_type(const FLayout *flayout, Label *layout_type_label)
{
    char_t text[64];
    uint32_t ncols = flayout_ncols(flayout);
    uint32_t nrows = flayout_nrows(flayout);

    if (ncols == 1 && nrows == 1)
        blib_strcpy(text, sizeof(text), gui_text(TEXT_LTYPE_SING));
    else if (ncols == 1)
        bstd_sprintf(text, sizeof(text), gui_text(TEXT_LTYPE_VERT), nrows);
    else if (nrows == 1)
        bstd_sprintf(text, sizeof(text), gui_text(TEXT_LTYPE_HORZ), ncols);
    else
        bstd_sprintf(text, sizeof(text), gui_text(TEXT_LTYPE_GRID), ncols, nrows);

    label_text(layout_type_label, text);
}

/*---------------------------------------------------------------------------*/

static void i_update_reduce(PropData *data)
{
    cassert_no_null(data);
    if (data->has_cell == TRUE)
        cell_enabled(data->cell_reduce_cell, (bool_t)(!data->locked && dform_can_reduce(&data->cellsel)));
    else
        cell_enabled(data->layout_reduce_cell, dform_can_reduce(&data->laysel));
}

/*---------------------------------------------------------------------------*/

static void i_add_column(PropData *data, const uint32_t col_id)
{
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    cassert_no_null(data->laysel.dlayout);
    dform_insert_col(data->form, data->inspect, &data->laysel, col_id);
    data->laysel = dform_get_sel(data->form);
    i_column_selector(data);
    designer_canvas_update(data->app);
    i_update_layout_type(data->laysel.flayout, data->layout_type_label);
    i_update_reduce(data);
}

/*---------------------------------------------------------------------------*/

static void i_OnColumnLeft(PropData *data, Event *e)
{
    uint32_t col_id = 0;
    unref(e);
    cassert_no_null(data);
    col_id = popup_get_selected(data->column_popup);
    i_add_column(data, col_id);
}

/*---------------------------------------------------------------------------*/

static void i_OnColumnRight(PropData *data, Event *e)
{
    uint32_t col_id = 0;
    unref(e);
    cassert_no_null(data);
    col_id = popup_get_selected(data->column_popup);
    i_add_column(data, col_id + 1);
}

/*---------------------------------------------------------------------------*/

static void i_remove_column(PropData *data, const uint32_t col_id)
{
    Window *parent = NULL;
    const Font *font = NULL;
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    cassert_no_null(data->laysel.dlayout);
    parent = designer_main_window(data->app);
    font = designer_default_font(data->app);
    if (dlayout_ncols(data->laysel.dlayout) > 1)
    {
        if (dialog_remove_col(parent, font, dform_layout_name(data->form, data->laysel.flayout), col_id) == TRUE)
        {
            dform_remove_col(data->form, data->inspect, &data->laysel, col_id);
            data->laysel = dform_get_sel(data->form);
            i_column_selector(data);
            designer_canvas_update(data->app);
            i_update_layout_type(data->laysel.flayout, data->layout_type_label);
            i_update_reduce(data);
        }
    }
    else
    {
        dialog_no_remove_col(parent, font, dform_layout_name(data->form, data->laysel.flayout));
    }
}

/*---------------------------------------------------------------------------*/

static void i_OnColumnDelete(PropData *data, Event *e)
{
    uint32_t col_id = 0;
    unref(e);
    cassert_no_null(data);
    col_id = popup_get_selected(data->column_popup);
    i_remove_column(data, col_id);
}

/*---------------------------------------------------------------------------*/

static Layout *i_column_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 4);
    Layout *layout2 = layout_create(4, 1);
    Label *label1 = label_create();
    Label *label2 = label_create();
    Label *label3 = label_create();
    PopUp *popup = popup_create();
    Button *button1 = button_flat();
    Button *button2 = button_flat();
    Button *button3 = button_flat();
    Button *button4 = button_flatgle();
    Layout *val1 = i_value_updown_layout(gui_text(TIP_COLUMN_MARGIN));
    Layout *val2 = i_value_updown_layout(gui_text(TIP_COLUMN_WIDTH));
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_COLUMN));
    label_text(label2, gui_text(TEXT_RIGHT));
    label_text(label3, gui_text(TEXT_WIDTH));
    popup_tooltip(popup, gui_text(TIP_COLUMN));
    popup_OnSelect(popup, listener(data, i_OnColumnSelect, PropData));
    button_image(button1, gui_image(LCOL16_PNG));
    button_image(button2, gui_image(RCOL16_PNG));
    button_image(button3, gui_image(DCOL16_PNG));
    button_image(button4, gui_image(COLEXP16_PNG));
    button_tooltip(button1, gui_text(TIP_COLUMN_LEFT));
    button_tooltip(button2, gui_text(TIP_COLUMN_RIGHT));
    button_tooltip(button3, gui_text(TIP_COLUMN_DELETE));
    button_tooltip(button4, gui_text(TIP_COLUMN_EXPAND));
    button_OnClick(button1, listener(data, i_OnColumnLeft, PropData));
    button_OnClick(button2, listener(data, i_OnColumnRight, PropData));
    button_OnClick(button3, listener(data, i_OnColumnDelete, PropData));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_label(layout1, label3, 0, 2);
    layout_popup(layout1, popup, 1, 0);
    layout_button(layout2, button1, 0, 0);
    layout_button(layout2, button2, 1, 0);
    layout_button(layout2, button3, 2, 0);
    layout_button(layout2, button4, 3, 0);
    layout_layout(layout1, val1, 1, 1);
    layout_layout(layout1, val2, 1, 2);
    layout_layout(layout1, layout2, 1, 3);
    layout_halign(layout1, 1, 3, ekLEFT);
    layout_vmargin(layout1, 0, 1);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    layout_hmargin(layout2, 2, 5);
    data->column_popup = popup;
    data->column_margin_cell = layout_cell(layout1, 1, 1);
    cell_dbind(layout_cell(layout1, 1, 1), FColumn, real32_t, margin_right);
    cell_dbind(layout_cell(layout1, 1, 2), FColumn, real32_t, forced_width);
    cell_dbind(layout_cell(layout2, 3, 0), FColumn, bool_t, expand);
    return layout1;
}

/*---------------------------------------------------------------------------*/

static void i_add_row(PropData *data, const uint32_t row_id)
{
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    cassert_no_null(data->laysel.dlayout);
    dform_insert_row(data->form, data->inspect, &data->laysel, row_id);
    data->laysel = dform_get_sel(data->form);
    i_row_selector(data);
    designer_canvas_update(data->app);
    i_update_layout_type(data->laysel.flayout, data->layout_type_label);
    i_update_reduce(data);
}

/*---------------------------------------------------------------------------*/

static void i_OnRowTop(PropData *data, Event *e)
{
    uint32_t row_id = 0;
    unref(e);
    cassert_no_null(data);
    row_id = popup_get_selected(data->row_popup);
    i_add_row(data, row_id);
}

/*---------------------------------------------------------------------------*/

static void i_OnRowBottom(PropData *data, Event *e)
{
    uint32_t row_id = 0;
    unref(e);
    cassert_no_null(data);
    row_id = popup_get_selected(data->row_popup);
    i_add_row(data, row_id + 1);
}

/*---------------------------------------------------------------------------*/

static void i_remove_row(PropData *data, const uint32_t row_id)
{
    Window *parent = NULL;
    const Font *font = NULL;
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    cassert_no_null(data->laysel.dlayout);
    parent = designer_main_window(data->app);
    font = designer_default_font(data->app);
    if (dlayout_nrows(data->laysel.dlayout) > 1)
    {
        if (dialog_remove_row(parent, font, dform_layout_name(data->form, data->laysel.flayout), row_id) == TRUE)
        {
            dform_remove_row(data->form, data->inspect, &data->laysel, row_id);
            data->laysel = dform_get_sel(data->form);
            i_row_selector(data);
            designer_canvas_update(data->app);
            i_update_layout_type(data->laysel.flayout, data->layout_type_label);
            i_update_reduce(data);
        }
    }
    else
    {
        dialog_no_remove_row(parent, font, dform_layout_name(data->form, data->laysel.flayout));
    }
}

/*---------------------------------------------------------------------------*/

static void i_OnRowDelete(PropData *data, Event *e)
{
    uint32_t row_id = 0;
    unref(e);
    cassert_no_null(data);
    row_id = popup_get_selected(data->row_popup);
    i_remove_row(data, row_id);
}

/*---------------------------------------------------------------------------*/

static Layout *i_row_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 4);
    Layout *layout2 = layout_create(4, 1);
    Label *label1 = label_create();
    Label *label2 = label_create();
    Label *label3 = label_create();
    PopUp *popup = popup_create();
    Button *button1 = button_flat();
    Button *button2 = button_flat();
    Button *button3 = button_flat();
    Button *button4 = button_flatgle();
    Layout *val1 = i_value_updown_layout(gui_text(TIP_ROW_MARGIN));
    Layout *val2 = i_value_updown_layout(gui_text(TIP_ROW_HEIGHT));
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_ROW));
    label_text(label2, gui_text(TEXT_BOTTOM));
    label_text(label3, gui_text(TEXT_HEIGHT));
    popup_tooltip(popup, gui_text(TIP_ROW));
    popup_OnSelect(popup, listener(data, i_OnRowSelect, PropData));
    button_image(button1, gui_image(TROW16_PNG));
    button_image(button2, gui_image(BROW16_PNG));
    button_image(button3, gui_image(DROW16_PNG));
    button_image(button4, gui_image(ROWEXP16_PNG));
    button_tooltip(button1, gui_text(TIP_ROW_TOP));
    button_tooltip(button2, gui_text(TIP_ROW_BOTTOM));
    button_tooltip(button3, gui_text(TIP_ROW_DELETE));
    button_tooltip(button4, gui_text(TIP_ROW_EXPAND));
    button_OnClick(button1, listener(data, i_OnRowTop, PropData));
    button_OnClick(button2, listener(data, i_OnRowBottom, PropData));
    button_OnClick(button3, listener(data, i_OnRowDelete, PropData));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_label(layout1, label3, 0, 2);
    layout_popup(layout1, popup, 1, 0);
    layout_button(layout2, button1, 0, 0);
    layout_button(layout2, button2, 1, 0);
    layout_button(layout2, button3, 2, 0);
    layout_button(layout2, button4, 3, 0);
    layout_layout(layout1, val1, 1, 1);
    layout_layout(layout1, val2, 1, 2);
    layout_layout(layout1, layout2, 1, 3);
    layout_halign(layout1, 1, 3, ekLEFT);
    layout_vmargin(layout1, 0, 1);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    data->row_popup = popup;
    data->row_margin_cell = layout_cell(layout1, 1, 1);
    cell_dbind(layout_cell(layout1, 1, 1), FRow, real32_t, margin_bottom);
    cell_dbind(layout_cell(layout1, 1, 2), FRow, real32_t, forced_height);
    cell_dbind(layout_cell(layout2, 3, 0), FRow, bool_t, expand);
    return layout1;
}

/*---------------------------------------------------------------------------*/

static void i_OnLayoutNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    cassert(event_type(e) == ekGUI_EVENT_OBJCHANGE);
    cassert_unref(evbind_object(e, FLayout) == data->laysel.flayout, e);
    dform_synchro_layout(data->form, &data->laysel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static void i_OnColumnNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    cassert(event_type(e) == ekGUI_EVENT_OBJCHANGE);
    if (evbind_modify(e, FColumn, real32_t, margin_right) == TRUE || evbind_modify(e, FColumn, real32_t, forced_width) == TRUE)
    {
        FColumn *fcol = evbind_object(e, FColumn);
        uint32_t col = popup_get_selected(data->column_popup);
        dform_synchro_col(data->form, &data->laysel, fcol, col);
        dform_compose(data->form);
        designer_canvas_update(data->app);
    }
    else if (evbind_modify(e, FColumn, bool_t, expand) == TRUE)
    {
        dform_synchro_cols_expand(data->form, &data->laysel);
        dform_compose(data->form);
        designer_canvas_update(data->app);
    }
}

/*---------------------------------------------------------------------------*/

static void i_OnRowNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_layout == TRUE);
    cassert(event_type(e) == ekGUI_EVENT_OBJCHANGE);
    if (evbind_modify(e, FRow, real32_t, margin_bottom) == TRUE || evbind_modify(e, FRow, real32_t, forced_height) == TRUE)

    {
        FRow *frow = evbind_object(e, FRow);
        uint32_t row = popup_get_selected(data->row_popup);
        dform_synchro_row(data->form, &data->laysel, frow, row);
        dform_compose(data->form);
        designer_canvas_update(data->app);
    }
    else if (evbind_modify(e, FRow, bool_t, expand) == TRUE)
    {
        dform_synchro_rows_expand(data->form, &data->laysel);
        dform_compose(data->form);
        designer_canvas_update(data->app);
    }
}

/*---------------------------------------------------------------------------*/

/* The content is wrapped in a single cell. Disabling this cell, the whole drawer is grayed */
static Panel *i_drawer_panel(Layout *content_layout, ArrPt(Cell) *drawers)
{
    Panel *panel = panel_create();
    Layout *layout = layout_create(1, 1);
    layout_layout(layout, content_layout, 0, 0);
    panel_layout(panel, layout);
    arrpt_append(drawers, layout_cell(layout, 0, 0), Cell);
    return panel;
}

/*---------------------------------------------------------------------------*/

static void i_drawers_enabled(ArrPt(Cell) *drawers, const bool_t enabled)
{
    arrpt_foreach(cell, drawers, Cell)
        cell_enabled(cell, enabled);
    arrpt_end()
}

/*---------------------------------------------------------------------------*/

static void i_OnChangeEmbed(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    unref(e);
    designer_change_embed(data->app, &data->cellsel);
}

/*---------------------------------------------------------------------------*/

static Layout *i_embed_layout(PropData *data)
{
    Layout *layout = layout_create(3, 1);
    Label *label1 = label_create();
    Label *label2 = label_create();
    Button *button = button_push();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_FORM));
    button_text(button, "...");
    button_tooltip(button, gui_text(TIP_EMBED_CHANGE));
    button_OnClick(button, listener(data, i_OnChangeEmbed, PropData));
    button_hpadding(button, 20);
    layout_label(layout, label1, 0, 0);
    layout_label(layout, label2, 1, 0);
    layout_button(layout, button, 2, 0);
    layout_hmargin(layout, 0, i_LABEL_COLUMN_MARGIN);
    layout_hexpand(layout, 1);
    layout_halign(layout, 1, 0, ekJUSTIFY);
    data->label_embed = label2;
    return layout;
}

/*---------------------------------------------------------------------------*/

static Layout *i_layout_layout(PropData *data, const real32_t mright)
{
    Layout *layout1 = layout_create(1, 5);
    Layout *layout2 = i_lprops_layout(data);
    Layout *layout3 = i_column_layout(data);
    Layout *layout4 = i_row_layout(data);
    Layout *layout5 = i_embed_layout(data);
    Panel *panel1 = NULL;
    Panel *panel2 = NULL;
    Panel *panel3 = NULL;
    Panel *panel4 = NULL;
    Panel *panel5 = NULL;
    Panel *panel6 = NULL;
    Panel *panel7 = NULL;
    Panel *panel8 = NULL;
    cassert_no_null(data);
    panel1 = i_drawer_panel(layout2, data->layout_drawers);
    panel2 = i_drawer_panel(layout3, data->layout_drawers);
    panel3 = i_drawer_panel(layout4, data->layout_drawers);
    panel7 = i_drawer_panel(layout5, data->cell_drawers);
    panel4 = designer_drawer(data->app, panel1, ekDRAWER_LAYOUT_PROPS);
    panel5 = designer_drawer(data->app, panel2, ekDRAWER_COLUMN_PROPS);
    panel6 = designer_drawer(data->app, panel3, ekDRAWER_ROW_PROPS);
    panel8 = designer_drawer(data->app, panel7, ekDRAWER_EMBED_PROPS);
    layout_panel(layout1, panel8, 0, 0);
    layout_panel(layout1, panel4, 0, 1);
    layout_panel(layout1, panel5, 0, 2);
    layout_panel(layout1, panel6, 0, 3);
    layout_margin4(layout1, 0, mright, 0, 0);
    layout_vexpand(layout1, 4);
    layout_dbind(layout2, listener(data, i_OnLayoutNotify, PropData), FLayout);
    layout_dbind(layout3, listener(data, i_OnColumnNotify, PropData), FColumn);
    layout_dbind(layout4, listener(data, i_OnRowNotify, PropData), FRow);
    data->layout_main_layout = layout1;
    data->layout_layout = layout2;
    data->column_layout = layout3;
    data->row_layout = layout4;
    return layout1;
}

/*---------------------------------------------------------------------------*/

static Layout *i_empty_cell_layout(void)
{
    return layout_create(1, 1);
}

/*---------------------------------------------------------------------------*/

static Layout *i_drawer_layout(PropData *data, Layout *content_layout, const drawer_t drawer)
{
    Panel *panel = NULL;
    Layout *layout = layout_create(1, 1);
    Panel *dpanel = NULL;
    cassert_no_null(data);
    panel = i_drawer_panel(content_layout, data->cell_drawers);
    dpanel = designer_drawer(data->app, panel, drawer);
    layout_panel(layout, dpanel, 0, 0);
    return layout;
}

/*---------------------------------------------------------------------------*/

static void i_OnLabelNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_label(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_font_layout(PropData *data)
{
    Layout *layout1 = layout_create(1, 6);
    Layout *layout2 = i_value_updown_layout(TIP_FONT_SIZE);
    PopUp *popup = popup_create();
    Button *check1 = button_check();
    Button *check2 = button_check();
    Button *check3 = button_check();
    Button *check4 = button_check();
    unref(data);
    button_text(check1, gui_text(TEXT_BOLD));
    button_text(check2, gui_text(TEXT_ITALIC));
    button_text(check3, gui_text(TEXT_UNDERLINE));
    button_text(check4, gui_text(TEXT_STRIKEOUT));
    popup_tooltip(popup, gui_text(TIP_FONT_FAMILY));
    button_tooltip(check1, gui_text(TIP_FONT_BOLD));
    button_tooltip(check2, gui_text(TIP_FONT_ITALIC));
    button_tooltip(check3, gui_text(TIP_FONT_UNDERLINE));
    button_tooltip(check4, gui_text(TIP_FONT_STRIKEOUT));
    layout_popup(layout1, popup, 0, 0);
    layout_layout(layout1, layout2, 0, 1);
    layout_button(layout1, check1, 0, 2);
    layout_button(layout1, check2, 0, 3);
    layout_button(layout1, check3, 0, 4);
    layout_button(layout1, check4, 0, 5);
    cell_dbind(layout_cell(layout1, 0, 0), FFont, ffamily_t, family);
    cell_dbind(layout_cell(layout1, 0, 1), FFont, real32_t, size);
    cell_dbind(layout_cell(layout1, 0, 2), FFont, bool_t, bold);
    cell_dbind(layout_cell(layout1, 0, 3), FFont, bool_t, italic);
    cell_dbind(layout_cell(layout1, 0, 4), FFont, bool_t, underline);
    cell_dbind(layout_cell(layout1, 0, 5), FFont, bool_t, strikeout);
    layout_dbind(layout1, NULL, FFont);
    return layout1;
}

/*---------------------------------------------------------------------------*/

static Layout *i_font_family_layout(void)
{
    Layout *layout1 = layout_create(1, 2);
    Layout *layout2 = i_value_updown_layout(TIP_FONT_SIZE);
    PopUp *popup = popup_create();
    popup_tooltip(popup, gui_text(TIP_FONT_FAMILY));
    layout_popup(layout1, popup, 0, 0);
    layout_layout(layout1, layout2, 0, 1);
    cell_dbind(layout_cell(layout1, 0, 0), FFont, ffamily_t, family);
    cell_dbind(layout_cell(layout1, 0, 1), FFont, real32_t, size);
    layout_dbind(layout1, NULL, FFont);
    return layout1;
}

/*---------------------------------------------------------------------------*/

static Layout *i_label_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 7);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_LABEL_MWIDTH));
    Layout *layout3 = i_color_layout(TIP_LABEL_COLOR);
    Layout *layout4 = i_color_layout(TIP_LABEL_BGCOLOR);
    Layout *layout5 = i_font_layout(data);
    Label *label1 = label_create();
    Label *label2 = label_create();
    Label *label3 = label_create();
    Label *label4 = label_create();
    Label *label5 = label_create();
    Label *label6 = label_create();
    Label *label7 = label_create();
    Edit *edit = edit_create();
    Button *check = button_check();
    PopUp *popup = popup_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_TEXT));
    label_text(label2, gui_text(TEXT_MULTILINE));
    label_text(label3, gui_text(TEXT_WIDTH));
    label_text(label4, gui_text(TEXT_ALIGN));
    label_text(label5, gui_text(TEXT_COLOR));
    label_text(label6, gui_text(TEXT_BACKGROUND));
    label_text(label7, gui_text(TEXT_FONT));
    edit_tooltip(edit, gui_text(TIP_LABEL_TEXT));
    button_tooltip(check, gui_text(TIP_LABEL_MLINE));
    popup_tooltip(popup, gui_text(TIP_LABEL_ALIGN));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_label(layout1, label3, 0, 2);
    layout_label(layout1, label4, 0, 3);
    layout_label(layout1, label5, 0, 4);
    layout_label(layout1, label6, 0, 5);
    layout_label(layout1, label7, 0, 6);
    layout_edit(layout1, edit, 1, 0);
    layout_button(layout1, check, 1, 1);
    layout_layout(layout1, layout2, 1, 2);
    layout_popup(layout1, popup, 1, 3);
    layout_layout(layout1, layout3, 1, 4);
    layout_layout(layout1, layout4, 1, 5);
    layout_layout(layout1, layout5, 1, 6);
    layout_margin4(layout1, 0, 0, 1, 0);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    layout_valign(layout1, 0, 6, ekTOP);
    layout_vmargin(layout1, 3, 3);
    layout_vmargin(layout1, 4, 2);
    layout_vmargin(layout1, 5, 3);
    cell_dbind(layout_cell(layout1, 1, 0), FLabel, String *, text);
    cell_dbind(layout_cell(layout1, 1, 1), FLabel, bool_t, multiline);
    cell_dbind(layout_cell(layout1, 1, 2), FLabel, real32_t, min_width);
    cell_dbind(layout_cell(layout1, 1, 3), FLabel, halign_t, align);
    cell_dbind(layout_cell(layout1, 1, 6), FLabel, FFont, font);
    cell_dbind(layout_cell(layout3, 0, 0), FLabel, bool_t, with_color);
    cell_dbind(layout_cell(layout3, 2, 0), FLabel, uint32_t, color_light);
    cell_dbind(layout_cell(layout3, 4, 0), FLabel, uint32_t, color_dark);
    cell_dbind(layout_cell(layout4, 0, 0), FLabel, bool_t, with_bgcolor);
    cell_dbind(layout_cell(layout4, 2, 0), FLabel, uint32_t, bgcolor_light);
    cell_dbind(layout_cell(layout4, 4, 0), FLabel, uint32_t, bgcolor_dark);
    layout_dbind(layout1, listener(data, i_OnLabelNotify, PropData), FLabel);
    data->label_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_LABEL_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnButtonNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_button(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_button_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 5);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_BUTTON_WIDTH));
    Layout *layout3 = i_value_updown_layout(gui_text(TIP_BUTTON_HPAD));
    Layout *layout4 = i_value_updown_layout(gui_text(TIP_BUTTON_VPAD));
    Label *label1 = label_create();
    Label *label2 = label_create();
    Label *label3 = label_create();
    Label *label4 = label_create();
    Label *label5 = label_create();
    Edit *edit1 = edit_create();
    Edit *edit2 = edit_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_TEXT));
    label_text(label2, gui_text(TEXT_TOOLTIP));
    label_text(label3, gui_text(TEXT_WIDTH));
    label_text(label4, gui_text(TEXT_HPADDING));
    label_text(label5, gui_text(TEXT_VPADDING));
    edit_tooltip(edit1, gui_text(TIP_BUTTON_TEXT));
    edit_tooltip(edit2, gui_text(TIP_BUTTON_TOOLTIP));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_label(layout1, label3, 0, 2);
    layout_label(layout1, label4, 0, 3);
    layout_label(layout1, label5, 0, 4);
    layout_edit(layout1, edit1, 1, 0);
    layout_edit(layout1, edit2, 1, 1);
    layout_layout(layout1, layout2, 1, 2);
    layout_layout(layout1, layout3, 1, 3);
    layout_layout(layout1, layout4, 1, 4);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    cell_dbind(layout_cell(layout1, 1, 0), FButton, String *, text);
    cell_dbind(layout_cell(layout1, 1, 1), FButton, String *, tooltip);
    cell_dbind(layout_cell(layout1, 1, 2), FButton, real32_t, min_width);
    cell_dbind(layout_cell(layout1, 1, 3), FButton, real32_t, hpadding);
    cell_dbind(layout_cell(layout1, 1, 4), FButton, real32_t, vpadding);
    layout_dbind(layout1, listener(data, i_OnButtonNotify, PropData), FButton);
    data->button_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_BUTTON_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnCheckNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_check(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_check_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 1);
    Label *label = label_create();
    Edit *edit = edit_create();
    cassert_no_null(data);
    label_text(label, gui_text(TEXT_TEXT));
    edit_tooltip(edit, gui_text(TIP_CHECK_TEXT));
    layout_label(layout1, label, 0, 0);
    layout_edit(layout1, edit, 1, 0);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    cell_dbind(layout_cell(layout1, 1, 0), FCheck, String *, text);
    layout_dbind(layout1, listener(data, i_OnCheckNotify, PropData), FCheck);
    data->check_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_CHECKBOX_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnRadioNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_radio(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_radio_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 1);
    Label *label = label_create();
    Edit *edit = edit_create();
    cassert_no_null(data);
    label_text(label, gui_text(TEXT_TEXT));
    edit_tooltip(edit, gui_text(TIP_RADIO_TEXT));
    layout_label(layout1, label, 0, 0);
    layout_edit(layout1, edit, 1, 0);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    cell_dbind(layout_cell(layout1, 1, 0), FRadio, String *, text);
    layout_dbind(layout1, listener(data, i_OnRadioNotify, PropData), FRadio);
    data->radio_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_RADIO_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_update_icon(ImageView *view, Label *label, Button *button, const char_t *folder_path, const char_t *icon_path)
{
    String *path = str_cpath("%s/%s", folder_path, icon_path);
    Image *image = image_from_file(tc(path), NULL);

    if (image != NULL)
    {
        String *filename = NULL;
        str_split_pathname(icon_path, NULL, &filename);
        imageview_image(view, image);
        label_text(label, tc(filename));
        button_tooltip(button, icon_path);
        str_destroy(&filename);
        image_destroy(&image);
    }
    else
    {
        imageview_image(view, nflib_default_icon());
        label_text(label, gui_text(TEXT_DEFAULT));
        button_tooltip(button, gui_text(TEXT_LOAD_ICON));
    }

    str_destroy(&path);
}

/*---------------------------------------------------------------------------*/

static void i_OnLoadIcon(PropData *data, Event *e)
{
    const char_t *folder_path = NULL;
    const char_t *imgpath = NULL;
    Window *window = NULL;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    unref(e);
    folder_path = designer_folder_path(data->app);
    imgpath = comwin_open_file(window, NULL, NULL, 0, folder_path, NULL);
    window = designer_main_window(data->app);
    if (imgpath != NULL)
    {
        Image *image = image_from_file(imgpath, NULL);
        if (image != NULL)
        {
            String *relpath = str_relpath(ekLINUX, folder_path, imgpath);
            FCell *cell = dform_sel_fcell(&data->cellsel);
            const DColors *colors = designer_colors(data->app);
            cassert_no_null(cell);
            if (cell->type == ekCELL_TYPE_TOOL)
            {
                Button *button = layout_get_button(data->cellsel.glayout, data->cellsel.col, data->cellsel.row);
                button_image(button, image);
                str_upd(&cell->widget.tool->path, tc(relpath));
                layout_dbind_obj(data->tool_layout, cell->widget.tool, FTool);
                i_update_icon(data->view_tool_icon, data->label_tool_icon, data->button_tool_icon, folder_path, tc(cell->widget.tool->path));
            }
            else if (cell->type == ekCELL_TYPE_IMAGE)
            {
                ImageView *view = layout_get_imageview(data->cellsel.glayout, data->cellsel.col, data->cellsel.row);
                imageview_image(view, image);
                str_upd(&cell->widget.image->path, tc(relpath));
                layout_dbind_obj(data->image_layout, cell->widget.image, FImage);
                i_update_icon(data->view_image_icon, data->label_image_icon, data->button_image_icon, folder_path, tc(cell->widget.image->path));
            }
            else
            {
                cassert(FALSE);
            }

            dlayout_set_image(data->cellsel.dlayout, image, data->cellsel.col, data->cellsel.row, colors);
            dform_compose(data->form);
            designer_canvas_update(data->app);
            str_destroy(&relpath);
            image_destroy(&image);
            dform_set_need_save(data->form);
        }
    }
}

/*---------------------------------------------------------------------------*/

static Layout *i_icon_layout(PropData *data, Label **icon_label, ImageView **icon_view, Button **icon_button)
{
    Layout *layout = layout_create(3, 1);
    ImageView *view = imageview_create();
    Label *label = label_create();
    Button *button = button_push();
    cassert_no_null(data);
    cassert_no_null(icon_label);
    cassert_no_null(icon_view);
    cassert_no_null(icon_button);
    imageview_size(view, s2df(16, 16));
    imageview_scale(view, ekGUI_SCALE_ASPECT);
    /* label_ellipsis(label, ekELLIPBEGIN);    When NAppGUI supports */
    button_text(button, "...");
    button_tooltip(button, gui_text(TEXT_LOAD_ICON));
    button_OnClick(button, listener(data, i_OnLoadIcon, PropData));
    button_hpadding(button, 20);
    layout_imageview(layout, view, 0, 0);
    layout_label(layout, label, 1, 0);
    layout_button(layout, button, 2, 0);
    layout_hmargin(layout, 0, 3);
    layout_hexpand(layout, 1);
    layout_halign(layout, 1, 0, ekJUSTIFY);
    *icon_label = label;
    *icon_view = view;
    *icon_button = button;
    return layout;
}

/*---------------------------------------------------------------------------*/

static void i_OnToolNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_tool(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_tool_layout(PropData *data)
{
    Label *label_icon = NULL;
    ImageView *view_icon = NULL;
    Button *button_icon = NULL;
    Layout *layout1 = layout_create(2, 6);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_BUTTON_HPAD));
    Layout *layout3 = i_value_updown_layout(gui_text(TIP_BUTTON_VPAD));
    Layout *layout4 = i_icon_layout(data, &label_icon, &view_icon, &button_icon);
    Label *label1 = label_create();
    Label *label2 = label_create();
    Label *label3 = label_create();
    Label *label4 = label_create();
    Label *label5 = label_create();
    Label *label6 = label_create();
    Edit *edit1 = edit_create();
    Edit *edit2 = edit_create();
    PopUp *popup = popup_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_TEXT));
    label_text(label2, gui_text(TEXT_TOOLTIP));
    label_text(label3, gui_text(TEXT_IMAGE_POS));
    label_text(label4, gui_text(TEXT_HPADDING));
    label_text(label5, gui_text(TEXT_VPADDING));
    label_text(label6, gui_text(TEXT_ICON));
    edit_tooltip(edit1, gui_text(TIP_TOOL_TEXT));
    edit_tooltip(edit2, gui_text(TIP_BUTTON_TOOLTIP));
    popup_tooltip(popup, gui_text(TIP_TOOL_IMGPOS));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_label(layout1, label3, 0, 2);
    layout_label(layout1, label4, 0, 3);
    layout_label(layout1, label5, 0, 4);
    layout_label(layout1, label6, 0, 5);
    layout_edit(layout1, edit1, 1, 0);
    layout_edit(layout1, edit2, 1, 1);
    layout_popup(layout1, popup, 1, 2);
    layout_layout(layout1, layout2, 1, 3);
    layout_layout(layout1, layout3, 1, 4);
    layout_layout(layout1, layout4, 1, 5);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    cell_dbind(layout_cell(layout1, 1, 0), FTool, String *, text);
    cell_dbind(layout_cell(layout1, 1, 1), FTool, String *, tooltip);
    cell_dbind(layout_cell(layout1, 1, 2), FTool, pos_t, imgpos);
    cell_dbind(layout_cell(layout1, 1, 3), FTool, real32_t, hpadding);
    cell_dbind(layout_cell(layout1, 1, 4), FTool, real32_t, vpadding);
    layout_dbind(layout1, listener(data, i_OnToolNotify, PropData), FTool);
    data->label_tool_icon = label_icon;
    data->view_tool_icon = view_icon;
    data->button_tool_icon = button_icon;
    data->tool_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_TOOL_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_update_elem_list(const ArrSt(FElem) *elems, ListBox *list, const char_t *folder_path)
{
    listbox_clear(list);
    arrst_foreach_const(elem, elems, FElem)
        Image *image = NULL;
        if (str_empty(elem->iconpath) == FALSE)
        {
            String *path = str_cpath("%s/%s", folder_path, tc(elem->iconpath));
            image = image_from_file(tc(path), NULL);
            str_destroy(&path);
        }
        listbox_add_elem(list, tc(elem->text), image);
        ptr_destopt(image_destroy, &image, Image);
    arrst_end()
}

/*---------------------------------------------------------------------------*/

static void i_OnElementAdd(PropData *data, Event *e)
{
    Window *window = NULL;
    FCell *cell = NULL;
    const char_t *folder_path = NULL;
    const Font *font = NULL;
    ResId iconId = NULL;
    ResId headerId = NULL;
    String *caption = NULL;
    FElem *elem = NULL;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    unref(e);
    window = designer_main_window(data->app);
    cell = dform_sel_fcell(&data->cellsel);
    folder_path = designer_folder_path(data->app);
    font = designer_default_font(data->app);
    cassert_no_null(cell);

    if (cell->type == ekCELL_TYPE_POPUP)
    {
        iconId = POPUP_PNG;
        headerId = TEXT_ELEM_POPUP;
        caption = str_printf(gui_text(TEXT_NEW_ELEM_POPUP), tc(cell->name));
    }
    else if (cell->type == ekCELL_TYPE_TABS)
    {
        iconId = TABS24_PNG;
        headerId = TEXT_ELEM_TABS;
        caption = str_printf(gui_text(TEXT_NEW_ELEM_TABS), tc(cell->name));
    }
    else if (cell->type == ekCELL_TYPE_LISTBOX)
    {
        iconId = LISTVIEW_PNG;
        headerId = TEXT_ELEM_LIST;
        caption = str_printf(gui_text(TEXT_NEW_ELEM_LIST), tc(cell->name));
    }
    else
    {
        cassert(FALSE);
    }

    elem = dialog_new_elem(window, font, tc(caption), iconId, headerId, folder_path);

    if (elem != NULL)
    {
        const DColors *colors = designer_colors(data->app);
        if (cell->type == ekCELL_TYPE_POPUP)
        {
            FPopUp *fpopup = layout_dbind_get_obj(data->popup_layout, FPopUp);
            FElem *nelem = arrst_new(fpopup->elems, FElem);
            nelem->text = str_copy(elem->text);
            nelem->iconpath = str_copy(elem->iconpath);
            i_update_elem_list(fpopup->elems, data->popup_list, folder_path);
            dform_synchro_popup(data->form, &data->cellsel, folder_path);
            dlayout_synchro_elems(data->cellsel.dlayout, data->cellsel.col, data->cellsel.row, fpopup->elems, folder_path, colors);
        }
        else if (cell->type == ekCELL_TYPE_TABS)
        {
            FTabs *ftabs = layout_dbind_get_obj(data->tabs_layout, FTabs);
            FElem *nelem = arrst_new(ftabs->elems, FElem);
            nelem->text = str_copy(elem->text);
            nelem->iconpath = str_copy(elem->iconpath);
            i_update_elem_list(ftabs->elems, data->tabs_list, folder_path);
            dform_synchro_tabs(data->form, &data->cellsel, folder_path);
            dlayout_synchro_elems(data->cellsel.dlayout, data->cellsel.col, data->cellsel.row, ftabs->elems, folder_path, colors);
        }
        else if (cell->type == ekCELL_TYPE_LISTBOX)
        {
            FListBox *flistbox = layout_dbind_get_obj(data->listbox_layout, FListBox);
            FElem *nelem = arrst_new(flistbox->elems, FElem);
            nelem->text = str_copy(elem->text);
            nelem->iconpath = str_copy(elem->iconpath);
            i_update_elem_list(flistbox->elems, data->listbox_list, folder_path);
            dform_synchro_listbox(data->form, &data->cellsel, folder_path);
            dlayout_synchro_elems(data->cellsel.dlayout, data->cellsel.col, data->cellsel.row, flistbox->elems, folder_path, colors);
        }
        else
        {
            cassert(FALSE);
        }

        dform_compose(data->form);
        designer_canvas_update(data->app);
        dbind_destroy(&elem, FElem);
    }

    str_destopt(&caption);
}

/*---------------------------------------------------------------------------*/

static void i_OnElementRemove(PropData *data, Event *e)
{
    FCell *cell = NULL;
    const char_t *folder_path = NULL;
    const DColors *colors = NULL;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    unref(e);
    cell = dform_sel_fcell(&data->cellsel);
    folder_path = designer_folder_path(data->app);
    colors = designer_colors(data->app);
    cassert_no_null(cell);

    if (cell->type == ekCELL_TYPE_POPUP)
    {
        FPopUp *fpopup = layout_dbind_get_obj(data->popup_layout, FPopUp);
        uint32_t index = listbox_get_selected(data->popup_list);
        arrst_delete(fpopup->elems, index, i_remove_elem, FElem);
        i_update_elem_list(fpopup->elems, data->popup_list, folder_path);
        dform_synchro_popup(data->form, &data->cellsel, folder_path);
        dlayout_synchro_elems(data->cellsel.dlayout, data->cellsel.col, data->cellsel.row, fpopup->elems, folder_path, colors);
    }
    else if (cell->type == ekCELL_TYPE_TABS)
    {
        FTabs *ftabs = layout_dbind_get_obj(data->tabs_layout, FTabs);
        uint32_t index = listbox_get_selected(data->tabs_list);
        arrst_delete(ftabs->elems, index, i_remove_elem, FElem);
        i_update_elem_list(ftabs->elems, data->tabs_list, folder_path);
        dform_synchro_tabs(data->form, &data->cellsel, folder_path);
        dlayout_synchro_elems(data->cellsel.dlayout, data->cellsel.col, data->cellsel.row, ftabs->elems, folder_path, colors);
    }
    else if (cell->type == ekCELL_TYPE_LISTBOX)
    {
        FListBox *flistbox = layout_dbind_get_obj(data->listbox_layout, FListBox);
        uint32_t index = listbox_get_selected(data->listbox_list);
        arrst_delete(flistbox->elems, index, i_remove_elem, FElem);
        i_update_elem_list(flistbox->elems, data->listbox_list, folder_path);
        dform_synchro_listbox(data->form, &data->cellsel, folder_path);
        dlayout_synchro_elems(data->cellsel.dlayout, data->cellsel.col, data->cellsel.row, flistbox->elems, folder_path, colors);
    }
    else
    {
        cassert(FALSE);
    }

    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static void i_OnElementClear(PropData *data, Event *e)
{
    FCell *cell = NULL;
    const char_t *folder_path = NULL;
    const DColors *colors = NULL;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    unref(e);
    cell = dform_sel_fcell(&data->cellsel);
    folder_path = designer_folder_path(data->app);
    colors = designer_colors(data->app);
    cassert_no_null(cell);

    if (cell->type == ekCELL_TYPE_POPUP)
    {
        FPopUp *fpopup = layout_dbind_get_obj(data->popup_layout, FPopUp);
        arrst_clear(fpopup->elems, i_remove_elem, FElem);
        i_update_elem_list(fpopup->elems, data->popup_list, folder_path);
        dform_synchro_popup(data->form, &data->cellsel, folder_path);
        dlayout_synchro_elems(data->cellsel.dlayout, data->cellsel.col, data->cellsel.row, fpopup->elems, folder_path, colors);
    }
    else if (cell->type == ekCELL_TYPE_TABS)
    {
        FTabs *ftabs = layout_dbind_get_obj(data->tabs_layout, FTabs);
        arrst_clear(ftabs->elems, i_remove_elem, FElem);
        i_update_elem_list(ftabs->elems, data->tabs_list, folder_path);
        dform_synchro_tabs(data->form, &data->cellsel, folder_path);
        dlayout_synchro_elems(data->cellsel.dlayout, data->cellsel.col, data->cellsel.row, ftabs->elems, folder_path, colors);
    }
    else if (cell->type == ekCELL_TYPE_LISTBOX)
    {
        FListBox *flistbox = layout_dbind_get_obj(data->listbox_layout, FListBox);
        arrst_clear(flistbox->elems, i_remove_elem, FElem);
        i_update_elem_list(flistbox->elems, data->listbox_list, folder_path);
        dform_synchro_listbox(data->form, &data->cellsel, folder_path);
        dlayout_synchro_elems(data->cellsel.dlayout, data->cellsel.col, data->cellsel.row, flistbox->elems, folder_path, colors);
    }
    else
    {
        cassert(FALSE);
    }

    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_elems_layout(PropData *data, ListBox **elist)
{
    Layout *layout1 = layout_create(1, 3);
    Layout *layout2 = layout_create(3, 1);
    Label *label = label_create();
    ListBox *list = listbox_create();
    Button *button1 = button_flat();
    Button *button2 = button_flat();
    Button *button3 = button_flat();
    cassert_no_null(data);
    cassert_no_null(elist);
    label_text(label, gui_text(TEXT_ELEMENTS));
    button_image(button1, cast_const(PLUS16_PNG, Image));
    button_image(button2, cast_const(ERROR16_PNG, Image));
    button_image(button3, cast_const(RETRY16_PNG, Image));
    button_tooltip(button1, gui_text(TIP_ELEMENT_ADD));
    button_tooltip(button2, gui_text(TIP_ELEMENT_REMOVE));
    button_tooltip(button3, gui_text(TIP_ELEMENT_CLEAR));
    button_OnClick(button1, listener(data, i_OnElementAdd, PropData));
    button_OnClick(button2, listener(data, i_OnElementRemove, PropData));
    button_OnClick(button3, listener(data, i_OnElementClear, PropData));
    layout_label(layout1, label, 0, 0);
    layout_listbox(layout1, list, 0, 1);
    layout_button(layout2, button1, 0, 0);
    layout_button(layout2, button2, 1, 0);
    layout_button(layout2, button3, 2, 0);
    layout_layout(layout1, layout2, 0, 2);
    layout_halign(layout1, 0, 2, ekLEFT);
    *elist = list;
    return layout1;
}

/*---------------------------------------------------------------------------*/

static Layout *i_popup_layout(PropData *data)
{
    ListBox *list = NULL;
    Layout *layout1 = layout_create(1, 2);
    Layout *layout2 = i_elems_layout(data, &list);
    cassert_no_null(data);
    layout_layout(layout1, layout2, 0, 0);
    layout_vexpand(layout1, 1);
    layout_dbind(layout1, NULL, FPopUp);
    data->popup_layout = layout1;
    data->popup_list = list;
    return i_drawer_layout(data, layout1, ekDRAWER_POPUP_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnEditNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert(event_type(e) == ekGUI_EVENT_OBJCHANGE);
    if (evbind_modify(e, FEdit, bool_t, passmode) == TRUE || evbind_modify(e, FEdit, bool_t, autosel) == TRUE || evbind_modify(e, FEdit, halign_t, text_align) == TRUE || evbind_modify(e, FEdit, real32_t, min_width) == TRUE)
    {
        dform_synchro_edit(data->form, &data->cellsel);

        if (evbind_modify(e, FEdit, real32_t, min_width) == TRUE)
        {
            dform_compose(data->form);
            designer_canvas_update(data->app);
        }
    }
}

/*---------------------------------------------------------------------------*/

static Layout *i_edit_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 4);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_EDIT_MWIDTH));
    Label *label1 = label_create();
    Label *label2 = label_create();
    Label *label3 = label_create();
    Label *label4 = label_create();
    PopUp *popup = popup_create();
    Button *check1 = button_check();
    Button *check2 = button_check();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_TEXT_ALIGN));
    label_text(label2, gui_text(TEXT_WIDTH));
    label_text(label3, gui_text(TEXT_PASSMODE));
    label_text(label4, gui_text(TEXT_AUTOSELECT));
    popup_tooltip(popup, gui_text(TIP_EDIT_ALIGN));
    button_tooltip(check1, gui_text(TIP_EDIT_PASSMODE));
    button_tooltip(check2, gui_text(TIP_EDIT_AUTOSEL));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_label(layout1, label3, 0, 2);
    layout_label(layout1, label4, 0, 3);
    layout_popup(layout1, popup, 1, 0);
    layout_layout(layout1, layout2, 1, 1);
    layout_button(layout1, check1, 1, 2);
    layout_button(layout1, check2, 1, 3);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    cell_dbind(layout_cell(layout1, 1, 0), FEdit, halign_t, text_align);
    cell_dbind(layout_cell(layout1, 1, 1), FEdit, real32_t, min_width);
    cell_dbind(layout_cell(layout1, 1, 2), FEdit, bool_t, passmode);
    cell_dbind(layout_cell(layout1, 1, 3), FEdit, bool_t, autosel);
    layout_dbind(layout1, listener(data, i_OnEditNotify, PropData), FEdit);
    data->edit_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_EDIT_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnComboNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_combo(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_combo_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 4);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_COMBO_MWIDTH));
    Label *label1 = label_create();
    Label *label2 = label_create();
    Label *label3 = label_create();
    Label *label4 = label_create();
    PopUp *popup = popup_create();
    Button *check1 = button_check();
    Button *check2 = button_check();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_TEXT_ALIGN));
    label_text(label2, gui_text(TEXT_MIN_WIDTH));
    label_text(label3, gui_text(TEXT_PASSMODE));
    label_text(label4, gui_text(TEXT_AUTOSELECT));
    popup_tooltip(popup, gui_text(TIP_COMBO_ALIGN));
    button_tooltip(check1, gui_text(TIP_COMBO_PASSMODE));
    button_tooltip(check2, gui_text(TIP_COMBO_AUTOSEL));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_label(layout1, label3, 0, 2);
    layout_label(layout1, label4, 0, 3);
    layout_popup(layout1, popup, 1, 0);
    layout_layout(layout1, layout2, 1, 1);
    layout_button(layout1, check1, 1, 2);
    layout_button(layout1, check2, 1, 3);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    cell_dbind(layout_cell(layout1, 1, 0), FCombo, halign_t, text_align);
    cell_dbind(layout_cell(layout1, 1, 1), FCombo, real32_t, min_width);
    cell_dbind(layout_cell(layout1, 1, 2), FCombo, bool_t, passmode);
    cell_dbind(layout_cell(layout1, 1, 3), FCombo, bool_t, autosel);
    layout_dbind(layout1, listener(data, i_OnComboNotify, PropData), FCombo);
    data->combo_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_COMBO_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnTabCtrlNotify(PropData *data, Event *e)
{
    const char_t *folder_path = NULL;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    folder_path = designer_folder_path(data->app);
    dform_synchro_tabs(data->form, &data->cellsel, folder_path);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_tabs_layout(PropData *data)
{
    ListBox *list = NULL;
    Layout *layout1 = layout_create(1, 3);
    Layout *layout2 = layout_create(2, 1);
    Layout *layout3 = i_elems_layout(data, &list);
    Layout *layout4 = i_value_updown_layout(gui_text(TIP_TABS_MWIDTH));
    Label *label1 = label_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_WIDTH));
    layout_label(layout2, label1, 0, 0);
    layout_layout(layout2, layout4, 1, 0);
    layout_layout(layout1, layout2, 0, 0);
    layout_layout(layout1, layout3, 0, 1);
    layout_hmargin(layout2, 0, i_LABEL_COLUMN_MARGIN);
    layout_vexpand(layout1, 2);
    cell_dbind(layout_cell(layout2, 1, 0), FTabs, real32_t, min_width);
    layout_dbind(layout1, listener(data, i_OnTabCtrlNotify, PropData), FTabs);
    data->tabs_layout = layout1;
    data->tabs_list = list;
    return i_drawer_layout(data, layout1, ekDRAWER_TABS_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnListBoxNotify(PropData *data, Event *e)
{
    const char_t *folder_path = NULL;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    folder_path = designer_folder_path(data->app);
    dform_synchro_listbox(data->form, &data->cellsel, folder_path);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_listbox_layout(PropData *data)
{
    ListBox *list = NULL;
    Layout *layout1 = layout_create(1, 3);
    Layout *layout2 = layout_create(2, 2);
    Layout *layout3 = i_elems_layout(data, &list);
    Layout *layout4 = i_value_updown_layout(gui_text(TIP_LIST_MWIDTH));
    Layout *layout5 = i_value_updown_layout(gui_text(TIP_LIST_MHEIGHT));
    Label *label1 = label_create();
    Label *label2 = label_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_WIDTH));
    label_text(label2, gui_text(TEXT_HEIGHT));
    layout_label(layout2, label1, 0, 0);
    layout_label(layout2, label2, 0, 1);
    layout_layout(layout2, layout4, 1, 0);
    layout_layout(layout2, layout5, 1, 1);
    layout_layout(layout1, layout2, 0, 0);
    layout_layout(layout1, layout3, 0, 1);
    layout_hmargin(layout2, 0, i_LABEL_COLUMN_MARGIN);
    layout_vexpand(layout1, 2);
    cell_dbind(layout_cell(layout2, 1, 0), FListBox, real32_t, min_width);
    cell_dbind(layout_cell(layout2, 1, 1), FListBox, real32_t, min_height);
    layout_dbind(layout1, listener(data, i_OnListBoxNotify, PropData), FListBox);
    data->listbox_layout = layout1;
    data->listbox_list = list;
    return i_drawer_layout(data, layout1, ekDRAWER_LIST_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnSliderNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_slider(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_slider_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 2);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_SLIDER_MWIDTH));
    Label *label1 = label_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_WIDTH));
    layout_label(layout1, label1, 0, 0);
    layout_layout(layout1, layout2, 1, 0);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    cell_dbind(layout_cell(layout1, 1, 0), FSlider, real32_t, min_width);
    layout_dbind(layout1, listener(data, i_OnSliderNotify, PropData), FSlider);
    data->slider_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_HSLIDER_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnVSliderNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_vslider(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_vslider_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 2);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_SLIDER_MHEIGHT));
    Label *label1 = label_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_HEIGHT));
    layout_label(layout1, label1, 0, 0);
    layout_layout(layout1, layout2, 1, 0);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    cell_dbind(layout_cell(layout1, 1, 0), FVSlider, real32_t, min_height);
    layout_dbind(layout1, listener(data, i_OnVSliderNotify, PropData), FVSlider);
    data->vslider_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_VSLIDER_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnProgressNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_progress(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_progress_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 2);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_PROGRESS_MWIDTH));
    Label *label1 = label_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_WIDTH));
    layout_label(layout1, label1, 0, 0);
    layout_layout(layout1, layout2, 1, 0);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    cell_dbind(layout_cell(layout1, 1, 0), FProgress, real32_t, min_width);
    layout_dbind(layout1, listener(data, i_OnProgressNotify, PropData), FProgress);
    data->progress_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_PROGRESS_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnViewNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_view(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_view_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 3);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_VIEW_MWIDTH));
    Layout *layout3 = i_value_updown_layout(gui_text(TIP_VIEW_MHEIGHT));
    Label *label1 = label_create();
    Label *label2 = label_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_WIDTH));
    label_text(label2, gui_text(TEXT_HEIGHT));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_layout(layout1, layout2, 1, 0);
    layout_layout(layout1, layout3, 1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    layout_vexpand(layout1, 2);
    cell_dbind(layout_cell(layout1, 1, 0), FView, real32_t, min_width);
    cell_dbind(layout_cell(layout1, 1, 1), FView, real32_t, min_height);
    layout_dbind(layout1, listener(data, i_OnViewNotify, PropData), FView);
    data->view_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_VIEW_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnSViewNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_sview(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_sview_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 3);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_VIEW_MWIDTH));
    Layout *layout3 = i_value_updown_layout(gui_text(TIP_VIEW_MHEIGHT));
    Label *label1 = label_create();
    Label *label2 = label_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_WIDTH));
    label_text(label2, gui_text(TEXT_HEIGHT));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_layout(layout1, layout2, 1, 0);
    layout_layout(layout1, layout3, 1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    layout_vexpand(layout1, 2);
    cell_dbind(layout_cell(layout1, 1, 0), FSView, real32_t, min_width);
    cell_dbind(layout_cell(layout1, 1, 1), FSView, real32_t, min_height);
    layout_dbind(layout1, listener(data, i_OnSViewNotify, PropData), FSView);
    data->sview_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_SVIEW_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnTextNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_textview(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_text_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 4);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_TEXT_MWIDTH));
    Layout *layout3 = i_value_updown_layout(gui_text(TIP_TEXT_MHEIGHT));
    Label *label1 = label_create();
    Label *label2 = label_create();
    Label *label3 = label_create();
    Button *check = button_check();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_WIDTH));
    label_text(label2, gui_text(TEXT_HEIGHT));
    label_text(label3, gui_text(TEXT_READ_ONLY));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_label(layout1, label3, 0, 2);
    layout_layout(layout1, layout2, 1, 0);
    layout_layout(layout1, layout3, 1, 1);
    layout_button(layout1, check, 1, 2);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    layout_vexpand(layout1, 3);
    cell_dbind(layout_cell(layout1, 1, 0), FText, real32_t, min_width);
    cell_dbind(layout_cell(layout1, 1, 1), FText, real32_t, min_height);
    cell_dbind(layout_cell(layout1, 1, 2), FText, bool_t, read_only);
    layout_dbind(layout1, listener(data, i_OnTextNotify, PropData), FText);
    data->text_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_TEXT_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnImageNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_imageview(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_image_layout(PropData *data)
{
    Label *label_icon = NULL;
    ImageView *view_icon = NULL;
    Button *button_icon = NULL;
    Layout *layout1 = layout_create(2, 5);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_IMAGE_MWIDTH));
    Layout *layout3 = i_value_updown_layout(gui_text(TIP_IMAGE_MHEIGHT));
    Layout *layout4 = i_icon_layout(data, &label_icon, &view_icon, &button_icon);
    Label *label1 = label_create();
    Label *label2 = label_create();
    Label *label3 = label_create();
    Label *label4 = label_create();
    PopUp *popup = popup_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_WIDTH));
    label_text(label2, gui_text(TEXT_HEIGHT));
    label_text(label3, gui_text(TEXT_SCALE));
    label_text(label4, gui_text(TEXT_IMAGE));
    popup_tooltip(popup, gui_text(TIP_IMAGE_SCALE));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_label(layout1, label3, 0, 2);
    layout_label(layout1, label4, 0, 3);
    layout_layout(layout1, layout2, 1, 0);
    layout_layout(layout1, layout3, 1, 1);
    layout_popup(layout1, popup, 1, 2);
    layout_layout(layout1, layout4, 1, 3);
    layout_vexpand(layout1, 4);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    layout_vmargin(layout1, 2, 2);
    cell_dbind(layout_cell(layout1, 1, 0), FImage, real32_t, min_width);
    cell_dbind(layout_cell(layout1, 1, 1), FImage, real32_t, min_height);
    cell_dbind(layout_cell(layout1, 1, 2), FImage, scale_t, scale);
    layout_dbind(layout1, listener(data, i_OnImageNotify, PropData), FImage);
    data->label_image_icon = label_icon;
    data->view_image_icon = view_icon;
    data->button_image_icon = button_icon;
    data->image_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_IMAGE_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_init_column(const uint32_t id, FHeader *header)
{
    char_t title[64];
    cassert_no_null(header);
    dbind_init(header, FHeader);
    bstd_sprintf(title, sizeof(title), "Column-%d", id);
    str_upd(&header->title, title);
}

/*---------------------------------------------------------------------------*/

static void i_OnTableNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_table(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static void i_OnTableColumnAdd(PropData *data, Event *e)
{
    uint32_t id = 0;
    FTable *ftable = NULL;
    FHeader *fheader = NULL;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    ftable = layout_dbind_get_obj(data->table_layout, FTable);
    id = arrst_size(ftable->headers, FHeader);
    fheader = arrst_new0(ftable->headers, FHeader);
    i_init_column(id, fheader);
    listbox_add_elem(data->table_list, tc(fheader->title), NULL);
    listbox_select(data->table_list, id, TRUE);
    layout_dbind_obj(data->header_layout, fheader, FHeader);
    dform_synchro_table(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
    unref(e);
}

/*---------------------------------------------------------------------------*/

static void i_OnTableColumnRemove(PropData *data, Event *e)
{
    uint32_t id = 0;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    unref(e);
    id = listbox_get_selected(data->table_list);

    if (id != UINT32_MAX)
    {
        FTable *ftable = layout_dbind_get_obj(data->table_layout, FTable);
        FHeader *fheader = NULL;
        uint32_t n = 0;

        listbox_del_elem(data->table_list, id);
        arrst_delete(ftable->headers, id, i_remove_header, FHeader);
        n = arrst_size(ftable->headers, FHeader);

        if (n > 0)
        {
            cassert(id <= n);
            if (id == n)
                id -= 1;
            fheader = arrst_get(ftable->headers, id, FHeader);
            listbox_select(data->table_list, id, TRUE);
        }

        layout_dbind_obj(data->header_layout, fheader, FHeader);
        dform_synchro_table(data->form, &data->cellsel);
        dform_compose(data->form);
        designer_canvas_update(data->app);
    }
}

/*---------------------------------------------------------------------------*/

static void i_OnTableColumnClear(PropData *data, Event *e)
{
    FTable *ftable = NULL;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    unref(e);
    ftable = layout_dbind_get_obj(data->table_layout, FTable);
    listbox_clear(data->table_list);
    arrst_clear(ftable->headers, i_remove_header, FHeader);
    layout_dbind_obj(data->header_layout, NULL, FHeader);
    dform_synchro_table(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static void i_OnTableHeaderSelect(PropData *data, Event *e)
{
    const EvButton *p = event_params(e, EvButton);
    FTable *ftable = layout_dbind_get_obj(data->table_layout, FTable);
    FHeader *fheader = NULL;
    if (p->index != UINT32_MAX)
        fheader = arrst_get(ftable->headers, p->index, FHeader);
    layout_dbind_obj(data->header_layout, fheader, FHeader);
}

/*---------------------------------------------------------------------------*/

static void i_OnTableColumnNotify(PropData *data, Event *e)
{
    uint32_t id = UINT32_MAX;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert(event_type(e) == ekGUI_EVENT_OBJCHANGE);
    id = listbox_get_selected(data->table_list);
    dform_synchro_table(data->form, &data->cellsel);
    designer_canvas_update(data->app);

    if (evbind_modify(e, FHeader, String *, title) == TRUE)
    {
        FHeader *fheader = evbind_object(e, FHeader);
        listbox_set_elem(data->table_list, id, tc(fheader->title), NULL);
    }
}

/*---------------------------------------------------------------------------*/

static Layout *i_columns_layout(PropData *data, ListBox **hlist)
{
    Layout *layout1 = layout_create(1, 3);
    Layout *layout2 = layout_create(3, 1);
    Label *label = label_create();
    ListBox *list = listbox_create();
    Button *button1 = button_flat();
    Button *button2 = button_flat();
    Button *button3 = button_flat();
    cassert_no_null(data);
    cassert_no_null(hlist);
    label_text(label, gui_text(TEXT_COLUMNS));
    listbox_OnSelect(list, listener(data, i_OnTableHeaderSelect, PropData));
    button_image(button1, cast_const(PLUS16_PNG, Image));
    button_image(button2, cast_const(ERROR16_PNG, Image));
    button_image(button3, cast_const(RETRY16_PNG, Image));
    button_tooltip(button1, gui_text(TIP_COLUMN_ADD));
    button_tooltip(button2, gui_text(TIP_COLUMN_REMOVE));
    button_tooltip(button3, gui_text(TIP_COLUMN_CLEAR));
    button_OnClick(button1, listener(data, i_OnTableColumnAdd, PropData));
    button_OnClick(button2, listener(data, i_OnTableColumnRemove, PropData));
    button_OnClick(button3, listener(data, i_OnTableColumnClear, PropData));
    layout_label(layout1, label, 0, 0);
    layout_listbox(layout1, list, 0, 1);
    layout_button(layout2, button1, 0, 0);
    layout_button(layout2, button2, 1, 0);
    layout_button(layout2, button3, 2, 0);
    layout_layout(layout1, layout2, 0, 2);
    layout_halign(layout1, 0, 2, ekLEFT);
    *hlist = list;
    return layout1;
}

/*---------------------------------------------------------------------------*/

static Layout *i_table_frame_layout(PropData *data)
{
    ListBox *list = NULL;
    Layout *layout1 = layout_create(1, 3);
    Layout *layout2 = layout_create(2, 2);
    Layout *layout3 = i_columns_layout(data, &list);
    Layout *layout4 = i_value_updown_layout(gui_text(TIP_TABLE_MWIDTH));
    Layout *layout5 = i_value_updown_layout(gui_text(TIP_TABLE_MHEIGHT));
    Label *label1 = label_create();
    Label *label2 = label_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_WIDTH));
    label_text(label2, gui_text(TEXT_HEIGHT));
    layout_label(layout2, label1, 0, 0);
    layout_label(layout2, label2, 0, 1);
    layout_layout(layout2, layout4, 1, 0);
    layout_layout(layout2, layout5, 1, 1);
    layout_layout(layout1, layout2, 0, 0);
    layout_layout(layout1, layout3, 0, 1);
    layout_hmargin(layout2, 0, i_LABEL_COLUMN_MARGIN);
    layout_vexpand(layout1, 2);
    cell_dbind(layout_cell(layout2, 1, 0), FTable, real32_t, min_width);
    cell_dbind(layout_cell(layout2, 1, 1), FTable, real32_t, min_height);
    data->table_list = list;
    return layout1;
}

/*---------------------------------------------------------------------------*/

static Layout *i_table_column_layout(void)
{
    Layout *layout1 = layout_create(2, 7);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_COLUMN_TWIDTH));
    Layout *layout3 = i_value_updown_layout(gui_text(TIP_COLUMN_HALIGN));
    Layout *layout4 = i_value_updown_layout(gui_text(TIP_COLUMN_DALIGN));
    Label *label1 = label_create();
    Label *label2 = label_create();
    Label *label3 = label_create();
    Label *label4 = label_create();
    Label *label5 = label_create();
    Label *label6 = label_create();
    Label *label7 = label_create();
    Edit *edit = edit_create();
    PopUp *popup1 = popup_create();
    PopUp *popup2 = popup_create();
    Button *check = button_check();
    label_text(label1, gui_text(TEXT_TITLE));
    label_text(label2, gui_text(TEXT_ALIGN));
    label_text(label3, gui_text(TEXT_DALIGN));
    label_text(label4, gui_text(TEXT_WIDTH));
    label_text(label5, gui_text(TEXT_MIN_WIDTH));
    label_text(label6, gui_text(TEXT_MAX_WIDTH));
    label_text(label7, gui_text(TEXT_RESIZABLE));
    edit_tooltip(edit, gui_text(TIP_COLUMN_TITLE));
    popup_tooltip(popup1, gui_text(TIP_COLUMN_HALIGN));
    popup_tooltip(popup2, gui_text(TIP_COLUMN_DALIGN));
    button_tooltip(check, gui_text(TIP_COLUMN_RESIZE));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_label(layout1, label3, 0, 2);
    layout_label(layout1, label4, 0, 3);
    layout_label(layout1, label5, 0, 4);
    layout_label(layout1, label6, 0, 5);
    layout_label(layout1, label7, 0, 6);
    layout_edit(layout1, edit, 1, 0);
    layout_popup(layout1, popup1, 1, 1);
    layout_popup(layout1, popup2, 1, 2);
    layout_layout(layout1, layout2, 1, 3);
    layout_layout(layout1, layout3, 1, 4);
    layout_layout(layout1, layout4, 1, 5);
    layout_button(layout1, check, 1, 6);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    cell_dbind(layout_cell(layout1, 1, 0), FHeader, String *, title);
    cell_dbind(layout_cell(layout1, 1, 1), FHeader, halign_t, align);
    cell_dbind(layout_cell(layout1, 1, 2), FHeader, halign_t, dalign);
    cell_dbind(layout_cell(layout1, 1, 3), FHeader, real32_t, width);
    cell_dbind(layout_cell(layout1, 1, 4), FHeader, real32_t, min_width);
    cell_dbind(layout_cell(layout1, 1, 5), FHeader, real32_t, max_width);
    cell_dbind(layout_cell(layout1, 1, 6), FHeader, bool_t, resizable);
    return layout1;
}

/*---------------------------------------------------------------------------*/

static Layout *i_table_layout(PropData *data)
{
    Layout *layout1 = layout_create(1, 3);
    Layout *layout2 = i_table_frame_layout(data);
    Layout *layout3 = i_table_column_layout();
    Panel *panel1 = NULL;
    Panel *panel2 = NULL;
    Panel *panel3 = NULL;
    Panel *panel4 = NULL;
    cassert_no_null(data);
    panel1 = i_drawer_panel(layout2, data->cell_drawers);
    panel2 = i_drawer_panel(layout3, data->cell_drawers);
    panel3 = designer_drawer(data->app, panel1, ekDRAWER_TABLE_FRAME_PROPS);
    panel4 = designer_drawer(data->app, panel2, ekDRAWER_TABLE_COLS_PROPS);
    layout_panel(layout1, panel3, 0, 0);
    layout_panel(layout1, panel4, 0, 1);
    layout_vexpand(layout1, 2);
    layout_dbind(layout2, listener(data, i_OnTableNotify, PropData), FTable);
    layout_dbind(layout3, listener(data, i_OnTableColumnNotify, PropData), FHeader);
    data->table_layout = layout2;
    data->header_layout = layout3;
    return layout1;
}

/*---------------------------------------------------------------------------*/

static void i_OnDateNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_date(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_date_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 3);
    Layout *layout2 = i_font_family_layout();
    Label *label1 = label_create();
    Label *label2 = label_create();
    PopUp *popup = popup_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_FIRST_WDAY));
    label_text(label2, gui_text(TEXT_FONT));
    popup_tooltip(popup, gui_text(TIP_DATE_WDAY));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_popup(layout1, popup, 1, 0);
    layout_layout(layout1, layout2, 1, 1);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    layout_vmargin(layout1, 0, 3);
    layout_valign(layout1, 0, 1, ekTOP);
    layout_vexpand(layout1, 2);
    cell_dbind(layout_cell(layout1, 1, 0), FDate, fwday_t, first_wday);
    cell_dbind(layout_cell(layout1, 1, 1), FDate, FFont, font);
    layout_dbind(layout1, listener(data, i_OnDateNotify, PropData), FDate);
    data->date_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_DATEVIEW_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnPanelNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_panel(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_panel_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 4);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_PANEL_MWIDTH));
    Layout *layout3 = i_value_updown_layout(gui_text(TIP_PANEL_MHEIGHT));
    Label *label1 = label_create();
    Label *label2 = label_create();
    Label *label3 = label_create();
    Button *check = button_check();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_WIDTH));
    label_text(label2, gui_text(TEXT_HEIGHT));
    label_text(label3, gui_text(TEXT_AUTOSIZE));
    button_tooltip(check, gui_text(TIP_PANEL_AUTOSIZE));
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_label(layout1, label3, 0, 2);
    layout_layout(layout1, layout2, 1, 0);
    layout_layout(layout1, layout3, 1, 1);
    layout_button(layout1, check, 1, 2);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    layout_vexpand(layout1, 3);
    cell_dbind(layout_cell(layout1, 1, 0), FPanel, real32_t, min_width);
    cell_dbind(layout_cell(layout1, 1, 1), FPanel, real32_t, min_height);
    cell_dbind(layout_cell(layout1, 1, 2), FPanel, bool_t, autosize);
    layout_dbind(layout1, listener(data, i_OnPanelNotify, PropData), FPanel);
    data->panell_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_PANEL_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnHLineNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_hline(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_hline_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 2);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_HLINE_LENGTH));
    Label *label1 = label_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_LENGTH));
    layout_label(layout1, label1, 0, 0);
    layout_layout(layout1, layout2, 1, 0);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    cell_dbind(layout_cell(layout1, 1, 0), FHline, real32_t, length);
    layout_dbind(layout1, listener(data, i_OnHLineNotify, PropData), FHline);
    data->hline_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_HLINE_PROPS);
}

/*---------------------------------------------------------------------------*/

static void i_OnVLineNotify(PropData *data, Event *e)
{
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert_unref(event_type(e) == ekGUI_EVENT_OBJCHANGE, e);
    dform_synchro_vline(data->form, &data->cellsel);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

static Layout *i_vline_layout(PropData *data)
{
    Layout *layout1 = layout_create(2, 2);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_VLINE_LENGTH));
    Label *label1 = label_create();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_LENGTH));
    layout_label(layout1, label1, 0, 0);
    layout_layout(layout1, layout2, 1, 0);
    layout_hexpand(layout1, 1);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    cell_dbind(layout_cell(layout1, 1, 0), FVline, real32_t, length);
    layout_dbind(layout1, listener(data, i_OnVLineNotify, PropData), FVline);
    data->vline_layout = layout1;
    return i_drawer_layout(data, layout1, ekDRAWER_VLINE_PROPS);
}

/*---------------------------------------------------------------------------*/

static Panel *i_cell_content_panel(PropData *data)
{
    Layout *layout1 = i_empty_cell_layout();
    Layout *layout2 = i_layout_layout(data, 0);
    Layout *layout3 = i_label_layout(data);
    Layout *layout4 = i_button_layout(data);
    Layout *layout5 = i_check_layout(data);
    Layout *layout6 = i_radio_layout(data);
    Layout *layout7 = i_tool_layout(data);
    Layout *layout8 = i_popup_layout(data);
    Layout *layout9 = i_edit_layout(data);
    Layout *layout10 = i_combo_layout(data);
    Layout *layout11 = i_tabs_layout(data);
    Layout *layout12 = i_listbox_layout(data);
    Layout *layout13 = i_slider_layout(data);
    Layout *layout14 = i_vslider_layout(data);
    Layout *layout15 = i_progress_layout(data);
    Layout *layout16 = i_view_layout(data);
    Layout *layout17 = i_sview_layout(data);
    Layout *layout18 = i_text_layout(data);
    Layout *layout19 = i_image_layout(data);
    Layout *layout20 = i_table_layout(data);
    Layout *layout21 = i_date_layout(data);
    Layout *layout22 = i_panel_layout(data);
    Layout *layout23 = i_hline_layout(data);
    Layout *layout24 = i_vline_layout(data);
    Panel *panel = panel_create();
    cassert_no_null(data);
    panel_layout(panel, layout1);
    panel_layout(panel, layout2);
    panel_layout(panel, layout3);
    panel_layout(panel, layout4);
    panel_layout(panel, layout5);
    panel_layout(panel, layout6);
    panel_layout(panel, layout7);
    panel_layout(panel, layout8);
    panel_layout(panel, layout9);
    panel_layout(panel, layout10);
    panel_layout(panel, layout11);
    panel_layout(panel, layout12);
    panel_layout(panel, layout13);
    panel_layout(panel, layout14);
    panel_layout(panel, layout15);
    panel_layout(panel, layout16);
    panel_layout(panel, layout17);
    panel_layout(panel, layout18);
    panel_layout(panel, layout19);
    panel_layout(panel, layout20);
    panel_layout(panel, layout21);
    panel_layout(panel, layout22);
    panel_layout(panel, layout23);
    panel_layout(panel, layout24);
    panel_visible_layout(panel, 0);
    data->cell_panel = panel;
    return panel;
}

/*---------------------------------------------------------------------------*/

static void i_OnCellNotify(PropData *data, Event *e)
{
    FCell *fcell = NULL;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    cassert(event_type(e) == ekGUI_EVENT_OBJCHANGE);
    fcell = evbind_object(e, FCell);
    dform_synchro_cell(data->form, &data->cellsel, fcell, data->cellsel.col, data->cellsel.row);
    dform_compose(data->form);
    designer_canvas_update(data->app);
}

/*---------------------------------------------------------------------------*/

/* Duplicated names are allowed, but marked in red */
static void i_update_cell_name(PropData *data, const FCell *fcell)
{
    String *path = NULL;
    cassert_no_null(data);
    if (data->locked == FALSE && dform_cell_name_dup(data->form, fcell, &path) == TRUE)
    {
        String *text = str_printf(gui_text(TIP_CELL_DUPLICATED), tc(path));
        edit_color(data->cell_name_edit, dform_dup_color());
        edit_tooltip(data->cell_name_edit, tc(text));
        str_destroy(&text);
        str_destroy(&path);
    }
    else
    {
        edit_color(data->cell_name_edit, kCOLOR_DEFAULT);
        edit_tooltip(data->cell_name_edit, gui_text(TIP_CELL_NAME));
    }
}

/*---------------------------------------------------------------------------*/

/* The '.' is the level separator in qualified names. Not allowed in cell names */
static void i_remove_dots(const EvText *p, EvTextFilter *res)
{
    const char_t *text = NULL;
    uint32_t i = 0, n = 0;
    cassert_no_null(p);
    cassert_no_null(res);
    if (str_str(p->text, ".") == NULL)
        return;

    text = p->text;
    res->cpos = p->cpos;
    while (*text != '\0')
    {
        const char_t *next = unicode_next(text, ekUTF8);
        uint32_t nbytes = (uint32_t)(next - text);
        if (*text == '.')
        {
            if (i < p->cpos)
                res->cpos -= 1;
        }
        else if (n + nbytes < sizeof(res->text))
        {
            bmem_copy(cast(res->text + n, byte_t), cast_const(text, byte_t), nbytes);
            n += nbytes;
        }

        text = next;
        i += 1;
    }

    res->text[n] = '\0';
    res->apply = TRUE;
}

/*---------------------------------------------------------------------------*/

/* The cell name is updated while typing */
static void i_OnCellNameFilter(PropData *data, Event *e)
{
    const EvText *p = event_params(e, EvText);
    EvTextFilter *res = event_result(e, EvTextFilter);
    FCell *fcell = NULL;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    fcell = dform_sel_fcell(&data->cellsel);
    i_remove_dots(p, res);
    dform_cell_name(data->form, fcell, res->apply ? res->text : p->text);
    i_update_cell_name(data, fcell);
    designer_inspect_update(data->app);
}

/*---------------------------------------------------------------------------*/

static void i_OnCellNameChange(PropData *data, Event *e)
{
    const EvText *p = event_params(e, EvText);
    FCell *fcell = NULL;
    cassert_no_null(data);
    cassert(data->has_cell == TRUE);
    fcell = dform_sel_fcell(&data->cellsel);
    dform_cell_name(data->form, fcell, p->text);

    /* Empty text: Show the automatic name */
    if (str_empty_c(p->text) == TRUE)
        edit_text(data->cell_name_edit, tc(fcell->name));

    i_update_cell_name(data, fcell);
    designer_inspect_update(data->app);

    /* The edit has lost the focus, but the name may be the same */
    if (dform_is_changed(data->form) == TRUE)
        dform_set_need_save(data->form);
}

/*---------------------------------------------------------------------------*/

static Panel *i_cell_props_panel(PropData *data)
{
    Layout *layout1 = layout_create(2, 10);
    Layout *layout2 = i_value_updown_layout(gui_text(TIP_TOP_PADDING));
    Layout *layout3 = i_value_updown_layout(gui_text(TIP_LEFT_PADDING));
    Layout *layout4 = i_value_updown_layout(gui_text(TIP_BOTTOM_PADDING));
    Layout *layout5 = i_value_updown_layout(gui_text(TIP_RIGHT_PADDING));
    Layout *layout6 = i_promote_buttons(data, TRUE);
    Layout *layout7 = layout_create(3, 1);
    Label *label1 = label_create();
    Label *label2 = label_create();
    Label *label3 = label_create();
    Label *label4 = label_create();
    Label *label5 = label_create();
    Label *label6 = label_create();
    Label *label7 = label_create();
    Label *label8 = label_create();
    Label *label9 = label_create();
    Label *label10 = label_create();
    Label *label11 = label_create();
    Label *label12 = label_create();
    Edit *edit = edit_create();
    PopUp *popup1 = popup_create();
    PopUp *popup2 = popup_create();
    Button *check = button_check();
    Button *check2 = button_check();
    cassert_no_null(data);
    label_text(label1, gui_text(TEXT_TYPE));
    label_text(label2, gui_text(TEXT_NAME));
    label_text(label3, gui_text(TEXT_HALIGN));
    label_text(label4, gui_text(TEXT_VALIGN));
    label_text(label5, gui_text(TEXT_TABSTOP));
    label_text(label6, gui_text(TEXT_TOP));
    label_text(label7, gui_text(TEXT_LEFT));
    label_text(label8, gui_text(TEXT_BOTTOM));
    label_text(label9, gui_text(TEXT_RIGHT));
    label_text(label11, gui_text(TEXT_PROMOTE));
    label_text(label12, gui_text(TEXT_VISIBLE));
    edit_tooltip(edit, gui_text(TIP_CELL_NAME));
    popup_tooltip(popup1, gui_text(TIP_HALIGN));
    popup_tooltip(popup2, gui_text(TIP_VALIGN));
    button_tooltip(check, gui_text(TIP_CELL_TABSTOP));
    button_tooltip(check2, gui_text(TIP_CELL_VISIBLE));
    layout_button(layout7, check, 0, 0);
    layout_label(layout7, label12, 1, 0);
    layout_button(layout7, check2, 2, 0);
    layout_hmargin(layout7, 0, 15);
    layout_hmargin(layout7, 1, 5);
    layout_label(layout1, label1, 0, 0);
    layout_label(layout1, label2, 0, 1);
    layout_label(layout1, label3, 0, 2);
    layout_label(layout1, label4, 0, 3);
    layout_label(layout1, label5, 0, 4);
    layout_label(layout1, label6, 0, 5);
    layout_label(layout1, label7, 0, 6);
    layout_label(layout1, label8, 0, 7);
    layout_label(layout1, label9, 0, 8);
    layout_label(layout1, label11, 0, 9);
    layout_label(layout1, label10, 1, 0);
    layout_edit(layout1, edit, 1, 1);
    layout_popup(layout1, popup1, 1, 2);
    layout_popup(layout1, popup2, 1, 3);
    layout_layout(layout1, layout7, 1, 4);
    layout_layout(layout1, layout2, 1, 5);
    layout_layout(layout1, layout3, 1, 6);
    layout_layout(layout1, layout4, 1, 7);
    layout_layout(layout1, layout5, 1, 8);
    layout_layout(layout1, layout6, 1, 9);
    layout_margin4(layout1, 1, 0, 1, 0);
    layout_halign(layout1, 1, 9, ekLEFT);
    layout_halign(layout1, 1, 4, ekLEFT);
    layout_vmargin(layout1, 0, 1);
    layout_halign(layout1, 1, 0, ekJUSTIFY);
    layout_hmargin(layout1, 0, i_LABEL_COLUMN_MARGIN);
    layout_hexpand(layout1, 1);
    data->cell_type_label = label10;
    cell_dbind(layout_cell(layout1, 1, 2), FCell, halign_t, halign);
    cell_dbind(layout_cell(layout1, 1, 3), FCell, valign_t, valign);
    cell_dbind(layout_cell(layout7, 0, 0), FCell, bool_t, tabstop);
    cell_dbind(layout_cell(layout7, 2, 0), FCell, bool_t, visible);
    cell_dbind(layout_cell(layout1, 1, 5), FCell, real32_t, padding_top);
    cell_dbind(layout_cell(layout1, 1, 6), FCell, real32_t, padding_left);
    cell_dbind(layout_cell(layout1, 1, 7), FCell, real32_t, padding_bottom);
    cell_dbind(layout_cell(layout1, 1, 8), FCell, real32_t, padding_right);
    layout_dbind(layout1, listener(data, i_OnCellNotify, PropData), FCell);
    data->cell_layout = layout1;
    data->tabstop_cell = layout_cell(layout7, 0, 0);
    data->cell_name_edit = edit;
    edit_OnFilter(edit, listener(data, i_OnCellNameFilter, PropData));
    edit_OnChange(edit, listener(data, i_OnCellNameChange, PropData));
    return i_drawer_panel(layout1, data->cell_drawers);
}

/*---------------------------------------------------------------------------*/

static Layout *i_cell_layout(PropData *data, const real32_t mright)
{
    Layout *layout = layout_create(1, 3);
    Panel *panel1 = i_cell_props_panel(data);
    Panel *panel2 = i_cell_content_panel(data);
    Panel *panel3 = NULL;
    cassert_no_null(data);
    panel3 = designer_drawer(data->app, panel1, ekDRAWER_CELL_PROPS);
    layout_panel(layout, panel3, 0, 0);
    layout_panel(layout, panel2, 0, 1);
    layout_margin4(layout, 0, mright, 0, 0);
    layout_vexpand(layout, 2);
    data->cell_main_layout = layout;
    return layout;
}

/*---------------------------------------------------------------------------*/

static PropData *i_data(Designer *app, Panel *inspect)
{
    PropData *data = heap_new0(PropData);
    data->app = app;
    data->inspect = inspect;
    data->cell_drawers = arrpt_create(Cell);
    data->layout_drawers = arrpt_create(Cell);
    return data;
}

/*---------------------------------------------------------------------------*/

static void i_destroy_data(PropData **data)
{
    cassert_no_null(data);
    cassert_no_null(*data);
    arrpt_destroy(&(*data)->cell_drawers, NULL, Cell);
    arrpt_destroy(&(*data)->layout_drawers, NULL, Cell);
    heap_delete(data, PropData);
}

/*---------------------------------------------------------------------------*/

Panel *propedit_create(Designer *app, Panel *inspect)
{
    PropData *data = i_data(app, inspect);
    Panel *panel = panel_custom(FALSE, TRUE, FALSE);
    Layout *layout0 = i_no_sel_layout();
    Layout *layout1 = i_cell_layout(data, 0);
    panel_layout(panel, layout0);
    panel_layout(panel, layout1);
    panel_data(panel, &data, i_destroy_data, PropData);
    panel_visible_layout(panel, 0);
    return panel;
}

/*---------------------------------------------------------------------------*/

static void i_update_header_list(ArrSt(FHeader) *headers, ListBox *list, Layout *header_layout)
{
    FHeader *fheader = NULL;
    listbox_clear(list);
    arrst_foreach_const(header, headers, FHeader)
        listbox_add_elem(list, tc(header->title), NULL);
    arrst_end()

    if (arrst_size(headers, FHeader) > 0)
    {
        fheader = arrst_first(headers, FHeader);
        listbox_select(list, 0, TRUE);
    }

    layout_dbind_obj(header_layout, fheader, FHeader);
}

/*---------------------------------------------------------------------------*/

static void i_show_layout_drawers(PropData *data, const bool_t show_embed, const bool_t show_layout)
{
    cassert_no_null(data);
    layout_show_row(data->layout_main_layout, 0, show_embed);
    layout_show_row(data->layout_main_layout, 1, show_layout);
    layout_show_row(data->layout_main_layout, 2, show_layout);
    layout_show_row(data->layout_main_layout, 3, show_layout);
}

/*---------------------------------------------------------------------------*/

void propedit_set(Panel *panel, DForm *form, const DSelect *cellsel, const DSelect *laysel, const bool_t locked)
{
    PropData *data = panel_get_data(panel, PropData);
    cassert_no_null(data);
    data->form = form;
    data->locked = locked;

    if (cellsel != NULL)
    {
        cassert(cellsel->elem == ekLAYELEM_CELL);
        data->has_cell = TRUE;
        data->cellsel = *cellsel;
    }
    else
    {
        data->has_cell = FALSE;
    }

    if (laysel != NULL)
    {
        cassert(laysel->elem != ekLAYELEM_CELL);
        data->has_layout = TRUE;
        data->laysel = *laysel;
    }
    else
    {
        data->has_layout = FALSE;
    }

    /* Unbind all objects in edition */
    layout_dbind_obj(data->layout_layout, NULL, FLayout);
    layout_dbind_obj(data->cell_layout, NULL, FCell);
    layout_dbind_obj(data->label_layout, NULL, FLabel);
    layout_dbind_obj(data->button_layout, NULL, FButton);
    layout_dbind_obj(data->check_layout, NULL, FCheck);
    layout_dbind_obj(data->radio_layout, NULL, FRadio);
    layout_dbind_obj(data->tool_layout, NULL, FTool);
    layout_dbind_obj(data->popup_layout, NULL, FPopUp);
    layout_dbind_obj(data->edit_layout, NULL, FEdit);
    layout_dbind_obj(data->combo_layout, NULL, FCombo);
    layout_dbind_obj(data->tabs_layout, NULL, FTabs);
    layout_dbind_obj(data->listbox_layout, NULL, FListBox);
    layout_dbind_obj(data->slider_layout, NULL, FSlider);
    layout_dbind_obj(data->vslider_layout, NULL, FVSlider);
    layout_dbind_obj(data->progress_layout, NULL, FProgress);
    layout_dbind_obj(data->view_layout, NULL, FView);
    layout_dbind_obj(data->sview_layout, NULL, FSView);
    layout_dbind_obj(data->text_layout, NULL, FText);
    layout_dbind_obj(data->image_layout, NULL, FImage);
    layout_dbind_obj(data->table_layout, NULL, FTable);
    layout_dbind_obj(data->date_layout, NULL, FDate);
    layout_dbind_obj(data->panell_layout, NULL, FPanel);
    layout_dbind_obj(data->hline_layout, NULL, FHline);
    layout_dbind_obj(data->vline_layout, NULL, FVline);

    /* i_no_sel_layout */
    if (cellsel == NULL && laysel == NULL)
    {
        panel_visible_layout(panel, 0);
        designer_clipboard_controls(data->app, FALSE, FALSE, FALSE);
    }
    else
    {
        panel_visible_layout(panel, 1);

        /* Layout, Column and Row drawers (main layout or sublayout) */
        if (laysel != NULL)
        {
            i_update_layout_type(laysel->flayout, data->layout_type_label);
            i_column_selector(data);
            i_row_selector(data);
            layout_dbind_obj(data->layout_layout, laysel->flayout, FLayout);
            /* Promote from Layout drawer only in main layout. Sublayouts are promoted from Cell drawer */
            layout_show_row(data->layout_layout, 9, (bool_t)(cellsel == NULL));

            /* Margin clicked in canvas: Show its properties */
            if (laysel->elem == ekLAYELEM_MARGIN_COLUMN)
                designer_drawer_open(data->app, ekDRAWER_COLUMN_PROPS);
            else if (laysel->elem == ekLAYELEM_MARGIN_ROW)
                designer_drawer_open(data->app, ekDRAWER_ROW_PROPS);
            else if (laysel->elem == ekLAYELEM_MARGIN_LEFT || laysel->elem == ekLAYELEM_MARGIN_TOP || laysel->elem == ekLAYELEM_MARGIN_RIGHT || laysel->elem == ekLAYELEM_MARGIN_BOTTOM)
                designer_drawer_open(data->app, ekDRAWER_LAYOUT_PROPS);
        }

        /* Cell drawer is hidden in main layout (it is not contained in any cell) */
        layout_show_row(data->cell_main_layout, 0, (bool_t)(cellsel != NULL));

        i_update_reduce(data);

        /* Main layout */
        if (cellsel == NULL)
        {
            i_drawers_enabled(data->layout_drawers, TRUE);
            i_show_layout_drawers(data, FALSE, TRUE);
            panel_visible_layout(data->cell_panel, 1);
            designer_clipboard_controls(data->app, FALSE, TRUE, FALSE);
            panel_update(data->cell_panel);
        }
        /* Widget or sublayout */
        else
        {
            FCell *cell = dform_sel_fcell(cellsel);
            const char_t *type = dform_cell_type(cell->type);
            const char_t *folder_path = designer_folder_path(data->app);
            char_t text[64];
            bstd_sprintf(text, sizeof(text), "%s (%d,%d)", type, cellsel->col, cellsel->row);
            label_text(data->cell_type_label, text);
            layout_dbind_obj(data->cell_layout, cell, FCell);
            edit_text(data->cell_name_edit, tc(cell->name));
            i_update_cell_name(data, cell);

            cell_enabled(data->tabstop_cell, flayout_allow_tabstop(cell->type));

            /* The content of an embedded layout can only be edited in its own form */
            i_drawers_enabled(data->cell_drawers, !locked);
            i_drawers_enabled(data->layout_drawers, (bool_t)(!locked && cell->type != ekCELL_TYPE_EMBED));

            if (cell->type == ekCELL_TYPE_EMPTY)
            {
                panel_visible_layout(data->cell_panel, 0);
            }
            else if (cell->type == ekCELL_TYPE_LAYOUT)
            {
                cassert(laysel != NULL);
                cassert(laysel->flayout == cell->widget.layout);
                i_show_layout_drawers(data, FALSE, TRUE);
                panel_visible_layout(data->cell_panel, 1);
            }
            else if (cell->type == ekCELL_TYPE_LABEL)
            {
                layout_dbind_obj(data->label_layout, cell->widget.label, FLabel);
                panel_visible_layout(data->cell_panel, 2);
            }
            else if (cell->type == ekCELL_TYPE_BUTTON)
            {
                layout_dbind_obj(data->button_layout, cell->widget.button, FButton);
                panel_visible_layout(data->cell_panel, 3);
            }
            else if (cell->type == ekCELL_TYPE_CHECK)
            {
                layout_dbind_obj(data->check_layout, cell->widget.check, FCheck);
                panel_visible_layout(data->cell_panel, 4);
            }
            else if (cell->type == ekCELL_TYPE_RADIO)
            {
                layout_dbind_obj(data->radio_layout, cell->widget.radio, FRadio);
                panel_visible_layout(data->cell_panel, 5);
            }
            else if (cell->type == ekCELL_TYPE_TOOL)
            {
                layout_dbind_obj(data->tool_layout, cell->widget.tool, FTool);
                i_update_icon(data->view_tool_icon, data->label_tool_icon, data->button_tool_icon, folder_path, tc(cell->widget.tool->path));
                panel_visible_layout(data->cell_panel, 6);
            }
            else if (cell->type == ekCELL_TYPE_POPUP)
            {
                layout_dbind_obj(data->popup_layout, cell->widget.popup, FPopUp);
                i_update_elem_list(cell->widget.popup->elems, data->popup_list, folder_path);
                panel_visible_layout(data->cell_panel, 7);
            }
            else if (cell->type == ekCELL_TYPE_EDIT)
            {
                layout_dbind_obj(data->edit_layout, cell->widget.edit, FEdit);
                panel_visible_layout(data->cell_panel, 8);
            }
            else if (cell->type == ekCELL_TYPE_COMBO)
            {
                layout_dbind_obj(data->combo_layout, cell->widget.combo, FCombo);
                panel_visible_layout(data->cell_panel, 9);
            }
            else if (cell->type == ekCELL_TYPE_TABS)
            {
                layout_dbind_obj(data->tabs_layout, cell->widget.tabs, FTabs);
                i_update_elem_list(cell->widget.tabs->elems, data->tabs_list, folder_path);
                panel_visible_layout(data->cell_panel, 10);
            }
            else if (cell->type == ekCELL_TYPE_LISTBOX)
            {
                layout_dbind_obj(data->listbox_layout, cell->widget.listbox, FListBox);
                i_update_elem_list(cell->widget.listbox->elems, data->listbox_list, folder_path);
                panel_visible_layout(data->cell_panel, 11);
            }
            else if (cell->type == ekCELL_TYPE_SLIDER)
            {
                layout_dbind_obj(data->slider_layout, cell->widget.slider, FSlider);
                panel_visible_layout(data->cell_panel, 12);
            }
            else if (cell->type == ekCELL_TYPE_VSLIDER)
            {
                layout_dbind_obj(data->vslider_layout, cell->widget.vslider, FVSlider);
                panel_visible_layout(data->cell_panel, 13);
            }
            else if (cell->type == ekCELL_TYPE_PROGRESS)
            {
                layout_dbind_obj(data->progress_layout, cell->widget.progress, FProgress);
                panel_visible_layout(data->cell_panel, 14);
            }
            else if (cell->type == ekCELL_TYPE_VIEW)
            {
                layout_dbind_obj(data->view_layout, cell->widget.view, FView);
                panel_visible_layout(data->cell_panel, 15);
            }
            else if (cell->type == ekCELL_TYPE_SCROLL_VIEW)
            {
                layout_dbind_obj(data->sview_layout, cell->widget.sview, FSView);
                panel_visible_layout(data->cell_panel, 16);
            }
            else if (cell->type == ekCELL_TYPE_TEXT)
            {
                layout_dbind_obj(data->text_layout, cell->widget.text, FText);
                panel_visible_layout(data->cell_panel, 17);
            }
            else if (cell->type == ekCELL_TYPE_IMAGE)
            {
                layout_dbind_obj(data->image_layout, cell->widget.image, FImage);
                i_update_icon(data->view_image_icon, data->label_image_icon, data->button_image_icon, folder_path, tc(cell->widget.image->path));
                panel_visible_layout(data->cell_panel, 18);
            }
            else if (cell->type == ekCELL_TYPE_TABLEVIEW)
            {
                layout_dbind_obj(data->table_layout, cell->widget.table, FTable);
                i_update_header_list(cell->widget.table->headers, data->table_list, data->header_layout);
                panel_visible_layout(data->cell_panel, 19);
            }
            else if (cell->type == ekCELL_TYPE_DATEVIEW)
            {
                layout_dbind_obj(data->date_layout, cell->widget.date, FDate);
                panel_visible_layout(data->cell_panel, 20);
            }
            else if (cell->type == ekCELL_TYPE_PANEL)
            {
                layout_dbind_obj(data->panell_layout, cell->widget.panel, FPanel);
                panel_visible_layout(data->cell_panel, 21);
            }
            else if (cell->type == ekCELL_TYPE_HLINE)
            {
                layout_dbind_obj(data->hline_layout, cell->widget.hline, FHline);
                panel_visible_layout(data->cell_panel, 22);
            }
            else if (cell->type == ekCELL_TYPE_VLINE)
            {
                layout_dbind_obj(data->vline_layout, cell->widget.vline, FVline);
                panel_visible_layout(data->cell_panel, 23);
            }
            else if (cell->type == ekCELL_TYPE_EMBED)
            {
                label_text(data->label_embed, tc(cell->widget.embed->path));
                i_show_layout_drawers(data, TRUE, (bool_t)(laysel != NULL));
                panel_visible_layout(data->cell_panel, 1);
            }
            else
            {
                cassert(FALSE);
                panel_visible_layout(data->cell_panel, 0);
            }

            if (cell->type == ekCELL_TYPE_EMPTY)
                designer_clipboard_controls(data->app, FALSE, FALSE, !locked);
            else
                designer_clipboard_controls(data->app, !locked, TRUE, FALSE);

            panel_update(data->cell_panel);
        }
    }

    panel_update(panel);
}
