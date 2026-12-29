/*
 * HBNAP Forms API. Support for new full graphics applications.
 */

#include "hbnap.h"
#include "gtnap.inl"
#include "hbnap.ch"
#include <core/strings.h>

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_INIT_APP)
{
    PHB_ITEM main_block = hb_param(1, HB_IT_BLOCK);
    hbnap_forms_init_app(main_block);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_EXIT_APP)
{
    hbnap_forms_exit_app();
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_TIMER_START)
{
    real64_t interval_secs = hb_parnd(1);
    HB_ITEM *block = hb_param(2, HB_IT_BLOCK);
    uint32_t timer_id = hbnap_timer_start(interval_secs, block);
    hb_retni((int)timer_id);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_TIMER_STOP)
{
    uint32_t timer_id = (uint32_t)hb_parni(1);
    hbnap_timer_stop(timer_id);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_LOAD)
{
    const char_t *pathname = hb_parcx(1);
    const char_t *resource_path = hb_parcx(2);
    uint32_t flags = hb_parni(3);
    String *error = NULL;
    HbNapForm *form = hbnap_forms_load(pathname, resource_path, flags, &error);

    /* Optional parameter by reference: empty if the form has been loaded */
    if (HB_ISBYREF(4))
        hb_storc(error != NULL ? tc(error) : "", 4);

    str_destopt(&error);
    hb_retptr(form);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_DESTROY)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    hbnap_forms_destroy(&form);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_TITLE)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *text = hb_parcx(2);
    hbnap_forms_title(form, text);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_SET_TEXT)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    const char_t *text = hb_parcx(3);
    hbnap_forms_set_text(form, cell, text);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_SET_BOOL)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    bool_t value = (bool_t)hb_parl(3);
    bool_t ok = hbnap_forms_set_bool(form, cell, value);
    hb_retl(ok);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_SET_INT)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    int64_t value = (int64_t)hb_parnint(3);
    hbnap_forms_set_int(form, cell, value);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_SET_REAL)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    real64_t value = (real64_t)hb_parnd(3);
    hbnap_forms_set_real(form, cell, value);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_SET_DATE)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    long julian = hb_pardl(3);
    bool_t ok = hbnap_forms_set_date(form, cell, julian);
    hb_retl(ok);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_INSERT_TEXT)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    const char_t *text = hb_parcx(3);
    hbnap_forms_insert_text(form, cell, text);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_EDIT_MASK)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    const char_t *picture = hb_parcx(3);
    uint32_t type = HB_ISNUM(4) ? (uint32_t)hb_parni(4) : HBNAP_MASK_PICTURE;
    bool_t ok = hbnap_forms_edit_mask(form, cell, picture, type);
    hb_retl(ok);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_GET_BOOL)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    bool_t value = hbnap_forms_get_bool(form, cell);
    hb_retl(value);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_GET_INT)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    int64_t value = hbnap_forms_get_int(form, cell);
    hb_retnint((HB_MAXINT)value);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_GET_REAL)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    real64_t value = hbnap_forms_get_real(form, cell);
    hb_retnd((double)value);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_GET_DATE)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    long julian = hbnap_forms_get_date(form, cell);
    hb_retdl(julian);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_GET_TEXT)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    const char_t *text = hbnap_forms_get_text(form, cell);
    hb_retc(text);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_VISIBLE)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    bool_t visible = HB_ISLOG(3) ? (bool_t)hb_parl(3) : TRUE;
    bool_t ok = hbnap_forms_visible(form, cell, visible);
    hb_retl(ok);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_TOOLTIP)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    const char_t *text = hb_parcx(3);
    bool_t ok = hbnap_forms_tooltip(form, cell, text);
    hb_retl(ok);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_EMBED)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    HbNapForm *embedded_form = cast(hb_parptr(2), HbNapForm);
    const char_t *cell = hb_parcx(3);
    bool_t ok = hbnap_forms_embed(form, embedded_form, cell);
    hb_retl(ok);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_BIND)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    HB_ITEM *cell_bind = hb_param(2, HB_IT_ARRAY);
    hbnap_forms_bind(form, cell_bind);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_BIND_STORE)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    hbnap_forms_bind_store(form);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_TABLE_BIND)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    HB_ITEM *area = hb_param(3, HB_IT_STRING);
    HB_ITEM *columns = hb_param(4, HB_IT_ARRAY);
    hbnap_forms_table_bind(form, cell, area, columns);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_AREA_REFRESH)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    hbnap_forms_area_refresh(form);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_AREA_RECNO)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    uint32_t recno = hbnap_forms_area_recno(form);
    hb_retni(recno);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_TREE_BIND)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    HB_ITEM *areas = hb_param(3, HB_IT_ARRAY);
    HB_ITEM *relations = hb_param(4, HB_IT_ARRAY);
    HB_ITEM *columns = hb_param(5, HB_IT_ARRAY);
    hbnap_forms_tree_bind(form, cell, areas, relations, columns);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_ITEM_LIST)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    HB_ITEM *items = hb_param(3, HB_IT_ARRAY);
    hbnap_forms_item_list(form, cell, items);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_ONCLICK)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    HB_ITEM *block = hb_param(3, HB_IT_BLOCK);
    hbnap_forms_OnClick(form, cell, block);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_ONCHANGE)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    HB_ITEM *block = hb_param(3, HB_IT_BLOCK);
    bool_t ok = hbnap_forms_OnChange(form, cell, block);
    hb_retl(ok);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_HOTKEY)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    int key = hb_parni(2);
    int modifiers = hb_parni(3);
    HB_ITEM *block = hb_param(4, HB_IT_BLOCK);
    hbnap_hotkey(form, key, modifiers, block);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_ONKEY)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell = hb_parcx(2);
    int key = hb_parni(3);
    int modifiers = hb_parni(4);
    HB_ITEM *block = hb_param(5, HB_IT_BLOCK);
    bool_t ok = hbnap_forms_OnKey(form, cell, key, modifiers, block);
    hb_retl(ok);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_MAXIMIZE)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    hbnap_forms_maximize(form);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_SHOW)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    HB_ITEM *onclose_block = hb_param(2, HB_IT_BLOCK);
    hbnap_forms_show(form, onclose_block);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_ORIGIN)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    real32_t x = (real32_t)hb_parnd(2);
    real32_t y = (real32_t)hb_parnd(3);
    hbnap_forms_origin(form, x, y);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_MODAL)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    HbNapForm *parent = cast(hb_parptr(2), HbNapForm);
    HB_ITEM *onclose_block = hb_param(3, HB_IT_BLOCK);
    uint32_t ret = hbnap_forms_modal(form, parent, onclose_block);
    hb_retni(ret);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_MODAL_GTNAP)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    HB_ITEM *onclose_block = hb_param(2, HB_IT_BLOCK);
    uint32_t ret = hbnap_forms_modal_gtnap(form, onclose_block);
    hb_retni(ret);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_STOP_MODAL)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    uint32_t value = hb_parni(2);
    hbnap_forms_stop_modal(form, value);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_CONTROL_FRAME)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *cell_name = hb_parcx(2);
    R2Df frame = hbnap_forms_control_frame(form, cell_name);
    hb_reta(4);
    hb_storvnl((int32_t)frame.pos.x, -1, 1);
    hb_storvnl((int32_t)frame.pos.y, -1, 2);
    hb_storvnl((int32_t)frame.size.width, -1, 3);
    hb_storvnl((int32_t)frame.size.height, -1, 4);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_UPDATE)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    hbnap_forms_update(form);
}

/*---------------------------------------------------------------------------*/

HB_FUNC(HBNAP_FORMS_MAIN_COVER)
{
    HbNapForm *form = cast(hb_parptr(1), HbNapForm);
    const char_t *canvas_cell = hb_parcx(2);
    const char_t *title = hb_parcx(3);
    const char_t *logo_path = hb_parcx(4);
    HB_ITEM *cover_items = hb_param(5, HB_IT_ARRAY);
    hbnap_forms_main_cover(form, canvas_cell, title, logo_path, cover_items);
}

