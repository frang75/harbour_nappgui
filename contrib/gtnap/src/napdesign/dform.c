/* Design form */

#include "dform.h"
#include "designer.h"
#include "dlayout.h"
#include "dialogs.h"
#include "inspect.h"
#include "propedit.h"
#include "res_designer.h"
#include <nflib/nflib.h>
#include <nflib/fbutton.h>
#include <nflib/fcheck.h>
#include <nflib/fcombo.h>
#include <nflib/fedit.h>
#include <nflib/fform.h>
#include <nflib/fimage.h>
#include <nflib/flabel.h>
#include <nflib/flayout.h>
#include <nflib/flistbox.h>
#include <nflib/fpanel.h>
#include <nflib/fpopup.h>
#include <nflib/fprogress.h>
#include <nflib/fradio.h>
#include <nflib/fslider.h>
#include <nflib/fvslider.h>
#include <nflib/ftable.h>
#include <nflib/fdate.h>
#include <nflib/ftabs.h>
#include <nflib/ftext.h>
#include <nflib/ftool.h>
#include <nflib/fview.h>
#include <nflib/fsview.h>
#include <nflib/fhline.h>
#include <nflib/fvline.h>
#include <nflib/fembed.h>
#include <nflib/fembeds.h>
#include <gui/guicontrol.h>
#include <gui/button.h>
#include <gui/edit.h>
#include <gui/combo.h>
#include <gui/gui.h>
#include <gui/popup.h>
#include <gui/label.h>
#include <gui/listbox.h>
#include <gui/imageview.h>
#include <gui/tableview.h>
#include <gui/dateview.h>
#include <gui/tabs.h>
#include <gui/textview.h>
#include <gui/layout.h>
#include <gui/layouth.h>
#include <gui/line.h>
#include <gui/panel.h>
#include <gui/panel.inl>
#include <gui/slider.h>
#include <gui/progress.h>
#include <gui/view.h>
#include <gui/window.h>
#include <draw2d/color.h>
#include <draw2d/image.h>
#include <geom2d/v2d.h>
#include <geom2d/s2d.h>
#include <core/arrpt.h>
#include <core/arrst.h>
#include <core/dbind.h>
#include <core/heap.h>
#include <core/stream.h>
#include <core/strings.h>
#include <sewer/bmem.h>
#include <sewer/bstd.h>
#include <sewer/cassert.h>
#include <sewer/ptr.h>

typedef struct _undoframe_t UndoFrame;

typedef enum _newres_t
{
    ekNEW_NONE,
    ekNEW_ADDED,
    ekNEW_CANCEL
} newres_t;

struct _undoframe_t
{
    FForm *fform;
    uint32_t mem;
    V2Df cellpos;
};

struct _dform_t
{
    Designer *app;
    FForm *fform;
    FEmbeds *embeds;
    DLayout *dlayout;
    Layout *glayout;
    Window *window;
    V2Df origin;
    DSelect hover;
    DSelect sel;
    ArrSt(UndoFrame) *undo_stack;
    ArrSt(DSelect) *temp_path;
    ArrSt(DSelect) *sel_path;
    uint32_t undo_pos;
    bool_t need_save;
};

/*---------------------------------------------------------------------------*/

DeclSt(UndoFrame);
static real32_t i_EMPTY_CELL_WIDTH = 40;
static real32_t i_EMPTY_CELL_HEIGHT = 20;
static const char_t *i_EMPTY_NAME = "empty";

/*---------------------------------------------------------------------------*/

static void i_remove_undo_frame(UndoFrame *frame)
{
    dbind_destroy(&frame->fform, FForm);
}

/*---------------------------------------------------------------------------*/

static const char_t *i_name_prefix(const celltype_t type)
{
    switch (type)
    {
    case ekCELL_TYPE_LABEL:
        return "label";
    case ekCELL_TYPE_BUTTON:
        return "button";
    case ekCELL_TYPE_CHECK:
        return "check";
    case ekCELL_TYPE_RADIO:
        return "radio";
    case ekCELL_TYPE_TOOL:
        return "tool";
    case ekCELL_TYPE_POPUP:
        return "popup";
    case ekCELL_TYPE_EDIT:
        return "edit";
    case ekCELL_TYPE_COMBO:
        return "combo";
    case ekCELL_TYPE_TABS:
        return "tabs";
    case ekCELL_TYPE_LISTBOX:
        return "list";
    case ekCELL_TYPE_SLIDER:
        return "slider";
    case ekCELL_TYPE_VSLIDER:
        return "vslider";
    case ekCELL_TYPE_PROGRESS:
        return "progress";
    case ekCELL_TYPE_VIEW:
        return "view";
    case ekCELL_TYPE_SCROLL_VIEW:
        return "sview";
    case ekCELL_TYPE_TEXT:
        return "text";
    case ekCELL_TYPE_IMAGE:
        return "image";
    case ekCELL_TYPE_TABLEVIEW:
        return "table";
    case ekCELL_TYPE_DATEVIEW:
        return "date";
    case ekCELL_TYPE_PANEL:
        return "panel";
    case ekCELL_TYPE_HLINE:
        return "hline";
    case ekCELL_TYPE_VLINE:
        return "vline";
    case ekCELL_TYPE_LAYOUT:
        return "layout";
    case ekCELL_TYPE_EMBED:
        return "embed";
    case ekCELL_TYPE_EMPTY:
        return i_EMPTY_NAME;
    default:
        cassert_default(type);
    }

    return i_EMPTY_NAME;
}

/*---------------------------------------------------------------------------*/

static const FLayout *i_sublayout(const FEmbeds *embeds, const FCell *cell)
{
    cassert_no_null(cell);
    if (cell->type == ekCELL_TYPE_LAYOUT)
        return cell->widget.layout;
    else if (cell->type == ekCELL_TYPE_EMBED)
        return fembeds_layout(embeds, tc(cell->widget.embed->path));
    else
        return NULL;
}

/*---------------------------------------------------------------------------*/

/* 'embeds' (optional): Look also inside the embedded layouts */
static bool_t i_name_exists(const FLayout *flayout, const FEmbeds *embeds, const char_t *name, const FCell *except)
{
    cassert_no_null(flayout);
    arrst_foreach_const(fcell, flayout->cells, FCell)
        const FLayout *sublayout = i_sublayout(embeds, fcell);
        if (fcell != except && str_equ(fcell->name, name) == TRUE)
            return TRUE;

        if (sublayout != NULL)
        {
            if (i_name_exists(sublayout, embeds, name, except) == TRUE)
                return TRUE;
        }
    arrst_end()
    return FALSE;
}

/*---------------------------------------------------------------------------*/

/*
 * Automatic cell naming (Designer policy, not nflib):
 * - Empty cells: 'empty' (no suffix, can be repeated).
 * - Cells with content: '<prefix><n>', 'n' the first free number for that prefix
 *   (the names inside the embedded layouts are also taken into account).
 * - Cells renamed by the user (user_name == TRUE) never change.
 */
static void i_cell_autoname_as(const DForm *form, FCell *fcell, const celltype_t type)
{
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(fcell);
    if (fcell->user_name == TRUE)
        return;

    if (type == ekCELL_TYPE_EMPTY)
    {
        str_upd(&fcell->name, i_EMPTY_NAME);
    }
    else
    {
        const char_t *prefix = i_name_prefix(type);
        char_t name[64];
        uint32_t n = 1;
        for (;;)
        {
            bstd_sprintf(name, sizeof(name), "%s%d", prefix, n);
            if (i_name_exists(form->fform->layout, form->embeds, name, fcell) == FALSE)
                break;
            n += 1;
        }

        str_upd(&fcell->name, name);
    }
}

/*---------------------------------------------------------------------------*/

static void i_cell_autoname(const DForm *form, FCell *fcell)
{
    cassert_no_null(fcell);
    i_cell_autoname_as(form, fcell, fcell->type);
}

/*---------------------------------------------------------------------------*/

static void i_cell_empty_name(FLayout *flayout, const uint32_t col, const uint32_t row)
{
    FCell *fcell = flayout_cell(flayout, col, row);
    cassert_no_null(fcell);
    str_upd(&fcell->name, i_EMPTY_NAME);
    fcell->user_name = FALSE;
}

/*---------------------------------------------------------------------------*/

/* All cells of a new layout are named 'empty' */
static void i_layout_obj_names(FLayout *flayout)
{
    uint32_t i, ncols = flayout_ncols(flayout);
    uint32_t j, nrows = flayout_nrows(flayout);
    for (j = 0; j < nrows; ++j)
        for (i = 0; i < ncols; ++i)
            i_cell_empty_name(flayout, i, j);
}

/*---------------------------------------------------------------------------*/

static void i_update_undo_stack(DForm *form)
{
    uint32_t size = 0;
    cassert_no_null(form);
    arrst_foreach_const(frame, form->undo_stack, UndoFrame)
        size += frame->mem;
    arrst_end()
    designer_undo_stack(form->app, size);
}

/*---------------------------------------------------------------------------*/

static void i_undo_add_frame(DForm *form)
{
    uint32_t n = 0;
    UndoFrame *frame = NULL;
    cassert_no_null(form);
    n = arrst_size(form->undo_stack, UndoFrame);

    /* Remove all redo operations before current stack position */
    if (form->undo_pos != UINT32_MAX)
    {
        uint32_t i, rn = 0;
        cassert(form->undo_pos < n);
        rn = n - form->undo_pos - 1;
        for (i = 0; i < rn; ++i)
        {
            arrst_delete(form->undo_stack, form->undo_pos + 1, i_remove_undo_frame, UndoFrame);
            n -= 1;
        }
    }

    form->undo_pos = n;
    frame = arrst_new0(form->undo_stack, UndoFrame);
    frame->fform = dbind_copy(form->fform, FForm);
    frame->mem = dbind_sizeof(frame->fform, FForm);
    if (form->sel.dlayout != NULL)
    {
        R2Df rect = dlayout_sel_rect(&form->sel);
        frame->cellpos = rect.pos;
        frame->cellpos.x -= form->origin.x;
        frame->cellpos.y -= form->origin.y;
    }
    else
    {
        frame->cellpos.x = -1;
        frame->cellpos.y = -1;
    }

    i_update_undo_stack(form);
}

/*---------------------------------------------------------------------------*/

static void i_need_save(DForm *form, const bool_t undo)
{
    cassert_no_null(form);
    form->need_save = TRUE;
    designer_need_save(form->app);
    if (undo == TRUE)
    {
        i_undo_add_frame(form);
        designer_undo_controls(form->app, TRUE, FALSE);
    }
}

/*---------------------------------------------------------------------------*/

static DForm *i_dform(Designer *app, FForm **fform)
{
    DForm *form = heap_new0(DForm);
    form->app = app;
    form->fform = ptr_dget(fform, FForm);
    form->undo_stack = arrst_create(UndoFrame);
    form->temp_path = arrst_create(DSelect);
    form->sel_path = arrst_create(DSelect);
    form->undo_pos = UINT32_MAX;
    return form;
}

/*---------------------------------------------------------------------------*/

DForm *dform_empty(Designer *app)
{
    FForm *fform = fform_create();
    DForm *form = i_dform(app, &fform);
    cassert_no_null(form->fform);
    i_layout_obj_names(form->fform->layout);
    i_need_save(form, TRUE);
    return form;
}

/*---------------------------------------------------------------------------*/

DForm *dform_read(Stream *stm, Designer *app, fferror_t *error)
{
    FForm *fform = fform_read(stm, error);
    if (fform != NULL)
    {
        DForm *form = i_dform(app, &fform);
        cassert_no_null(form);
        cassert_no_null(form->fform->layout);
        i_undo_add_frame(form);
        return form;
    }

    return NULL;
}

/*---------------------------------------------------------------------------*/

DForm *dform_copy(const DForm *form)
{
    FForm *fform = NULL;
    DForm *cform = NULL;
    cassert_no_null(form);
    fform = dbind_copy(form->fform, FForm);
    cform = i_dform(form->app, &fform);
    cassert_no_null(cform->fform->layout);
    cform->need_save = TRUE;
    i_undo_add_frame(cform);
    return cform;
}

/*---------------------------------------------------------------------------*/

void dform_destroy(DForm **form)
{
    cassert_no_null(form);
    cassert_no_null(*form);
    fform_destroy(&(*form)->fform);
    ptr_destopt(fembeds_destroy, &(*form)->embeds, FEmbeds);
    arrst_destroy(&(*form)->undo_stack, i_remove_undo_frame, UndoFrame);
    arrst_destroy(&(*form)->temp_path, NULL, DSelect);
    arrst_destroy(&(*form)->sel_path, NULL, DSelect);
    if ((*form)->window != NULL)
    {
        cassert((*form)->glayout != NULL);
        dlayout_destroy(&(*form)->dlayout);
        window_destroy(&(*form)->window);
    }
    else
    {
        cassert((*form)->dlayout == NULL);
        cassert((*form)->glayout == NULL);
    }

    heap_delete(form, DForm);
}

/*---------------------------------------------------------------------------*/

void dform_write(Stream *stm, DForm *form)
{
    cassert_no_null(form);
    fform_write(stm, form->fform);
    form->need_save = FALSE;
}

/*---------------------------------------------------------------------------*/

static void i_read_embeds(DForm *form)
{
    cassert_no_null(form);
    ptr_destopt(fembeds_destroy, &form->embeds, FEmbeds);
    form->embeds = fembeds_read(form->fform, designer_folder_path(form->app), NULL);
}

/*---------------------------------------------------------------------------*/

void dform_compose(DForm *form)
{
    cassert_no_null(form);
    if (form->glayout == NULL)
    {
        Panel *panel = panel_create();
        const char_t *resource_path = designer_folder_path(form->app);
        const DColors *colors = designer_colors(form->app);
        cassert_no_null(form->fform);
        cassert(form->window == NULL);
        cassert(form->dlayout == NULL);
        i_read_embeds(form);
        form->dlayout = dlayout_from_flayout(form->fform->layout, form->embeds, resource_path, colors);
        form->glayout = flayout_to_gui(form->fform->layout, form->embeds, resource_path, i_EMPTY_CELL_WIDTH, i_EMPTY_CELL_HEIGHT);
        panel_layout(panel, form->glayout);
        form->window = window_create(ekWINDOW_TITLE | ekWINDOW_CLOSE);
        window_panel(form->window, panel);
    }

    window_update(form->window);
    dlayout_synchro_visual(form->dlayout, form->glayout, form->origin, form->origin);
}

/*---------------------------------------------------------------------------*/

void dform_description(DForm *form, const char_t *desc)
{
    cassert_no_null(form);
    cassert_no_null(form->fform);
    if (str_equ(form->fform->description, desc) == FALSE)
    {
        str_upd(&form->fform->description, desc);
        form->need_save = TRUE;
    }
}

/*---------------------------------------------------------------------------*/

const char_t *dform_get_description(const DForm *form)
{
    cassert_no_null(form);
    cassert_no_null(form->fform);
    return tc(form->fform->description);
}

/*---------------------------------------------------------------------------*/

void dform_embed_paths(const DForm *form, ArrPt(String) *paths)
{
    cassert_no_null(form);
    cassert_no_null(form->fform);
    flayout_embed_paths(form->fform->layout, paths);
}

/*---------------------------------------------------------------------------*/

/* The undo frames are also updated. Otherwise, the old name would be recovered */
void dform_embed_rename(DForm *form, const char_t *path, const char_t *new_path)
{
    cassert_no_null(form);
    cassert_no_null(form->fform);
    flayout_embed_rename(form->fform->layout, path, new_path);
    arrst_foreach(frame, form->undo_stack, UndoFrame)
        if (flayout_embed_rename(frame->fform->layout, path, new_path) == TRUE)
            frame->mem = dbind_sizeof(frame->fform, FForm);
    arrst_end()
}

/*---------------------------------------------------------------------------*/

static const DSelect *i_parent_sel(const ArrSt(DSelect) *path, const DSelect *sel)
{
    cassert_no_null(sel);
    arrst_foreach_const(nsel, path, DSelect)
        if (nsel->dlayout == sel->dlayout)
        {
            if (nsel_i > 0)
                return nsel - 1;
        }
    arrst_end()
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* The selected element belongs to an embedded layout: It can't be edited here, only in its own form */
static bool_t i_sel_in_embed(const ArrSt(DSelect) *path, const DSelect *sel)
{
    cassert_no_null(sel);
    arrst_foreach_const(nsel, path, DSelect)
        if (nsel->dlayout == sel->dlayout)
            return FALSE;

        if (nsel->elem == ekLAYELEM_CELL && flayout_ccell(nsel->flayout, nsel->col, nsel->row)->type == ekCELL_TYPE_EMBED)
            return TRUE;
    arrst_end()
    return FALSE;
}

/*---------------------------------------------------------------------------*/

/* Selection of the sublayout (own or embedded) contained in the selected cell */
static bool_t i_sublayout_sel(const DForm *form, const DSelect *sel, DSelect *laysel)
{
    const DCell *dcell = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(laysel);
    dcell = dlayout_cell(sel->dlayout, sel->col, sel->row);
    cassert_no_null(dcell);
    if (dcell->sublayout == NULL)
        return FALSE;

    /* The sublayout is in the selection path */
    arrst_foreach_const(nsel, form->sel_path, DSelect)
        if (nsel->dlayout == dcell->sublayout)
        {
            *laysel = *nsel;
            if (laysel->elem == ekLAYELEM_CELL)
                laysel->elem = ekLAYELEM_LAYOUT;
            return TRUE;
        }
    arrst_end()

    laysel->dlayout = dcell->sublayout;
    laysel->flayout = cast(i_sublayout(form->embeds, flayout_ccell(sel->flayout, sel->col, sel->row)), FLayout);
    laysel->glayout = layout_get_layout(sel->glayout, sel->col, sel->row);
    laysel->elem = ekLAYELEM_LAYOUT;
    laysel->col = 0;
    laysel->row = 0;
    return TRUE;
}

/*---------------------------------------------------------------------------*/

/* If the selection is inside an embedded layout, select the cell that contains it */
static void i_exit_embed(ArrSt(DSelect) *path, DSelect *sel)
{
    cassert_no_null(sel);
    while (sel->dlayout != NULL && i_sel_in_embed(path, sel) == TRUE)
    {
        arrst_pop(path, NULL, DSelect);
        *sel = *arrst_last_const(path, DSelect);
    }
}

/*---------------------------------------------------------------------------*/

/*
 * Property editor shows a single node for each object:
 * - Widget:      [Cell][Widget]                         --> cellsel
 * - Sublayout:   [Cell][Layout][Column][Row]            --> cellsel + laysel
 * - Embedded:    [Cell][Embedded][Layout][Column][Row]  --> cellsel + laysel (if it can be read)
 * - Main layout: [Layout][Column][Row]                  --> laysel
 * 'cellsel' always points to the parent layout (ekLAYELEM_CELL).
 * 'laysel' always points to the edited layout (ekLAYELEM_LAYOUT or margins).
 */
static void i_propedit_set(DForm *form, Panel *propedit, const DSelect *sel)
{
    cassert_no_null(form);
    cassert_no_null(sel);
    if (sel->flayout == NULL)
    {
        propedit_set(propedit, form, NULL, NULL, FALSE);
    }
    else if (sel->elem == ekLAYELEM_CELL)
    {
        DSelect laysel;
        bool_t has_layout = i_sublayout_sel(form, sel, &laysel);
        bool_t locked = i_sel_in_embed(form->sel_path, sel);
        propedit_set(propedit, form, sel, has_layout ? &laysel : NULL, locked);
    }
    else
    {
        /* Layout or margin selected: Main layout, sublayout or embedded layout node */
        const DSelect *psel = NULL;
        bool_t locked = FALSE;
        if (sel->flayout != form->fform->layout)
        {
            psel = i_parent_sel(form->sel_path, sel);
            cassert_no_null(psel);
            cassert(psel->elem == ekLAYELEM_CELL);
            locked = i_sel_in_embed(form->sel_path, psel);
        }

        propedit_set(propedit, form, psel, sel, locked);
    }
}

/*---------------------------------------------------------------------------*/

void dform_set(DForm *form, Panel *inspect, Panel *propedit)
{
    cassert_no_null(form);
    inspect_set(inspect, form);
    i_propedit_set(form, propedit, &form->sel);
}

/*---------------------------------------------------------------------------*/

static bool_t i_sel_equ(const DSelect *sel1, const DSelect *sel2)
{
    cassert_no_null(sel1);
    cassert_no_null(sel2);
    if (sel1->dlayout != sel2->dlayout)
        return FALSE;

    if (sel1->dlayout == NULL && sel2->dlayout == NULL)
        return TRUE;

    if (sel1->elem == sel2->elem && sel1->col == sel2->col && sel1->row == sel2->row)
        return TRUE;
    else
        return FALSE;
}

/*---------------------------------------------------------------------------*/

static bool_t i_path_at_mouse(DLayout *dlayout, FLayout *flayout, const FEmbeds *embeds, Layout *glayout, const real32_t mouse_x, const real32_t mouse_y, ArrSt(DSelect) *selpath, DSelect *sel)
{
    cassert_no_null(sel);
    arrst_clear(selpath, NULL, DSelect);
    dlayout_path_at_pos(dlayout, flayout, embeds, glayout, mouse_x, mouse_y, selpath);
    if (arrst_size(selpath, DSelect) > 0)
    {
        *sel = *arrst_last(selpath, DSelect);
        return TRUE;
    }
    else
    {
        sel->dlayout = NULL;
        sel->flayout = NULL;
        sel->glayout = NULL;
        sel->elem = ENUM_MAX(layelem_t);
        sel->col = UINT32_MAX;
        sel->row = UINT32_MAX;
        return FALSE;
    }
}

/*---------------------------------------------------------------------------*/

bool_t dform_need_save(const DForm *form)
{
    cassert_no_null(form);
    return form->need_save;
}

/*---------------------------------------------------------------------------*/

bool_t dform_can_undo(const DForm *form)
{
    cassert_no_null(form);
    return (form->undo_pos > 0);
}

/*---------------------------------------------------------------------------*/

bool_t dform_can_redo(const DForm *form)
{
    uint32_t n = 0;
    cassert_no_null(form);
    n = arrst_size(form->undo_stack, UndoFrame);
    if (n > 0 && form->undo_pos < n - 1)
        return TRUE;
    else
        return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnMove(DForm *form, const real32_t mouse_x, const real32_t mouse_y)
{
    DSelect hover;
    bool_t equ = TRUE;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    i_path_at_mouse(form->dlayout, form->fform->layout, form->embeds, form->glayout, mouse_x, mouse_y, form->temp_path, &hover);
    equ = i_sel_equ(&form->hover, &hover);
    form->hover = hover;
    return !equ;
}

/*---------------------------------------------------------------------------*/

static align_t i_halign(const halign_t halign)
{
    switch (halign)
    {
    case ekHALIGN_LEFT:
        return ekLEFT;
    case ekHALIGN_CENTER:
        return ekCENTER;
    case ekHALIGN_RIGHT:
        return ekRIGHT;
    case ekHALIGN_JUSTIFY:
        return ekJUSTIFY;
    default:
        cassert_default(halign);
    }
    return ekLEFT;
}

/*---------------------------------------------------------------------------*/

static align_t i_valign(const valign_t valign)
{
    switch (valign)
    {
    case ekVALIGN_TOP:
        return ekTOP;
    case ekVALIGN_CENTER:
        return ekCENTER;
    case ekVALIGN_BOTTOM:
        return ekBOTTOM;
    case ekVALIGN_JUSTIFY:
        return ekJUSTIFY;
    default:
        cassert_default(valign);
    }
    return ekTOP;
}

/*---------------------------------------------------------------------------*/

static void i_sel_remove_cell(const DSelect *sel)
{
    cassert_no_null(sel);
    flayout_remove_cell(sel->flayout, sel->col, sel->row);
    dlayout_remove_cell(sel->dlayout, sel->col, sel->row);
    layout_remove_cell(sel->glayout, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_paste_cell_name(const DForm *form, FCell *fcell)
{
    cassert_no_null(form);
    cassert_no_null(fcell);
    if (fcell->user_name == TRUE && i_name_exists(form->fform->layout, NULL, tc(fcell->name), fcell) == TRUE)
        fcell->user_name = FALSE;

    i_cell_autoname(form, fcell);

    if (fcell->type == ekCELL_TYPE_LAYOUT)
    {
        arrst_foreach(scell, fcell->widget.layout->cells, FCell)
            i_paste_cell_name(form, scell);
        arrst_end()
    }
}

/*---------------------------------------------------------------------------*/

static void i_copy_cell_props(const FCell *fcell, const DSelect *sel)
{
    FCell *sfcell = NULL;
    cassert_no_null(fcell);
    cassert_no_null(sel);
    sfcell = flayout_cell(sel->flayout, sel->col, sel->row);
    cassert(sfcell->type == fcell->type);
    str_upd(&sfcell->name, tc(fcell->name));
    sfcell->user_name = fcell->user_name;
    sfcell->halign = fcell->halign;
    sfcell->valign = fcell->valign;
}

/*---------------------------------------------------------------------------*/

static void i_sel_synchro_cell(const DSelect *sel)
{
    const FCell *fcell = NULL;
    align_t halign = ENUM_MAX(align_t);
    align_t valign = ENUM_MAX(align_t);
    cassert_no_null(sel);
    fcell = flayout_ccell(sel->flayout, sel->col, sel->row);
    halign = i_halign(fcell->halign);
    valign = i_valign(fcell->valign);
    layout_halign(sel->glayout, sel->col, sel->row, halign);
    layout_valign(sel->glayout, sel->col, sel->row, valign);
}

/*---------------------------------------------------------------------------*/

static bool_t i_sel_empty_cell(const DSelect *sel)
{
    cassert_no_null(sel);
    if (sel->flayout != NULL)
    {
        cassert_no_null(sel->glayout);
        cassert_no_null(sel->dlayout);
        if (sel->elem == ekLAYELEM_CELL)
        {
            const FCell *cell = flayout_ccell(sel->flayout, sel->col, sel->row);
            cassert_no_null(cell);
            if (cell->type == ekCELL_TYPE_EMPTY)
                return TRUE;
        }
    }
    else
    {
        cassert(sel->glayout == NULL);
        cassert(sel->dlayout == NULL);
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

static void i_sel_copy_path(ArrSt(DSelect) *dest, const ArrSt(DSelect) *src)
{
    const DSelect *all = arrst_all_const(src, DSelect);
    uint32_t n = arrst_size(src, DSelect);
    DSelect *ins = NULL;
    arrst_clear(dest, NULL, DSelect);
    ins = arrst_insert_n(dest, 0, n, DSelect);
    bmem_copy_n(ins, all, n, DSelect);
}

/*---------------------------------------------------------------------------*/

static void i_no_sel(DSelect *sel)
{
    cassert_no_null(sel);
    sel->dlayout = NULL;
    sel->flayout = NULL;
    sel->glayout = NULL;
    sel->elem = ENUM_MAX(layelem_t);
    sel->col = UINT32_MAX;
    sel->row = UINT32_MAX;
}

/*---------------------------------------------------------------------------*/

static void i_destroy_visual(DForm *form)
{
    cassert_no_null(form);
    if (form->window != NULL)
    {
        window_destroy(&form->window);
        dlayout_destroy(&form->dlayout);
        form->glayout = NULL;
    }
    else
    {
        cassert(form->glayout == NULL);
        cassert(form->dlayout == NULL);
    }

    i_no_sel(&form->hover);
}

/*---------------------------------------------------------------------------*/

static bool_t i_has_embeds(const FLayout *flayout)
{
    ArrPt(String) *paths = arrpt_create(String);
    bool_t has = FALSE;
    flayout_embed_paths(flayout, paths);
    has = (bool_t)(arrpt_size(paths, String) > 0);
    arrpt_destroy(&paths, str_destroy, String);
    return has;
}

/*---------------------------------------------------------------------------*/

static bool_t i_valid_step(const FLayout *flayout, const DSelect *sel)
{
    uint32_t ncols = flayout_ncols(flayout);
    uint32_t nrows = flayout_nrows(flayout);
    cassert_no_null(sel);
    if (sel->elem == ekLAYELEM_CELL)
        return (bool_t)(sel->col < ncols && sel->row < nrows);
    else if (sel->elem == ekLAYELEM_MARGIN_COLUMN)
        return (bool_t)(sel->col + 1 < ncols);
    else if (sel->elem == ekLAYELEM_MARGIN_ROW)
        return (bool_t)(sel->row + 1 < nrows);
    else
        return TRUE;
}

/*---------------------------------------------------------------------------*/

/*
 * Read again the embedded layouts and rebuild the visual layouts from the model.
 * All DLayout, Layout and embedded FLayout objects are destroyed, so the selection is
 * restored by position. If a step no longer exists, the selection ends in its layout.
 */
static void i_rebuild(DForm *form, DSelect *sel)
{
    ArrSt(DSelect) *path = arrst_create(DSelect);
    uint32_t sel_id = UINT32_MAX;
    FLayout *flayout = NULL;
    DLayout *dlayout = NULL;
    Layout *glayout = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    i_sel_copy_path(path, form->sel_path);
    arrst_foreach(step, path, DSelect)
        if (step->dlayout == sel->dlayout)
        {
            *step = *sel;
            sel_id = step_i;
        }
    arrst_end()

    i_destroy_visual(form);
    dform_compose(form);
    arrst_clear(form->sel_path, NULL, DSelect);
    i_no_sel(sel);
    flayout = form->fform->layout;
    dlayout = form->dlayout;
    glayout = form->glayout;

    arrst_foreach_const(step, path, DSelect)
        if (flayout != NULL)
        {
            DSelect *nstep = arrst_new(form->sel_path, DSelect);
            *nstep = *step;
            nstep->flayout = flayout;
            nstep->dlayout = dlayout;
            nstep->glayout = glayout;
            flayout = NULL;

            if (i_valid_step(nstep->flayout, step) == FALSE)
            {
                nstep->elem = ekLAYELEM_LAYOUT;
                nstep->col = 0;
                nstep->row = 0;
            }
            else if (step->elem == ekLAYELEM_CELL)
            {
                DCell *dcell = dlayout_cell(dlayout, step->col, step->row);
                if (dcell->sublayout != NULL)
                {
                    const FCell *fcell = flayout_ccell(nstep->flayout, step->col, step->row);
                    flayout = cast(i_sublayout(form->embeds, fcell), FLayout);
                    dlayout = dcell->sublayout;
                    glayout = layout_get_layout(glayout, step->col, step->row);
                }
            }

            if (step_i <= sel_id)
                *sel = *nstep;
        }
    arrst_end()

    form->sel = *sel;
    arrst_destroy(&path, NULL, DSelect);
}

/*---------------------------------------------------------------------------*/

bool_t dform_update_embeds(DForm *form)
{
    cassert_no_null(form);
    if (form->window != NULL && i_has_embeds(form->fform->layout) == TRUE)
    {
        i_rebuild(form, &form->sel);
        return TRUE;
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

static void i_after_new_widget(DForm *form, Panel *inspect, Panel *propedit, DSelect *sel)
{
    cassert_no_null(form);
    cassert_no_null(sel);
    i_cell_autoname(form, flayout_cell(sel->flayout, sel->col, sel->row));
    i_sel_synchro_cell(sel);
    dform_compose(form);
    i_propedit_set(form, propedit, sel);
    inspect_set(inspect, form);
    form->sel = *sel;
    i_need_save(form, TRUE);
}

/*---------------------------------------------------------------------------*/

static void i_new_label(FLabel *flabel, const DSelect *sel)
{
    Label *label = label_create();
    cassert_no_null(sel);
    flabel_synchro(flabel, label);
    flayout_add_label(sel->flayout, flabel, sel->col, sel->row);
    layout_label(sel->glayout, label, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_button(FButton *fbutton, const DSelect *sel)
{
    Button *button = button_push();
    cassert_no_null(sel);
    fbutton_synchro(fbutton, button);
    flayout_add_button(sel->flayout, fbutton, sel->col, sel->row);
    layout_button(sel->glayout, button, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_check(FCheck *fcheck, const DSelect *sel)
{
    Button *button = button_check();
    cassert_no_null(sel);
    fcheck_synchro(fcheck, button);
    flayout_add_check(sel->flayout, fcheck, sel->col, sel->row);
    layout_button(sel->glayout, button, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_radio(FRadio *fradio, const DSelect *sel)
{
    Button *button = button_radio();
    cassert_no_null(sel);
    fradio_synchro(fradio, button);
    flayout_add_radio(sel->flayout, fradio, sel->col, sel->row);
    layout_button(sel->glayout, button, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_tool(FTool *ftool, const DSelect *sel, const char_t *folder_path, const DColors *colors)
{
    Button *button = button_flat();
    const Image *image = NULL;
    cassert_no_null(sel);
    ftool_synchro(ftool, button, folder_path);
    flayout_add_tool(sel->flayout, ftool, sel->col, sel->row);
    layout_button(sel->glayout, button, sel->col, sel->row);
    image = button_get_image(button);
    dlayout_set_image(sel->dlayout, image, sel->col, sel->row, colors);
}

/*---------------------------------------------------------------------------*/

static void i_new_popup(FPopUp *fpopup, const DSelect *sel, const char_t *folder_path, const DColors *colors)
{
    PopUp *popup = popup_create();
    cassert_no_null(sel);
    fpopup_synchro(fpopup, popup, folder_path);
    dlayout_synchro_elems(sel->dlayout, sel->col, sel->row, fpopup->elems, folder_path, colors);
    flayout_add_popup(sel->flayout, fpopup, sel->col, sel->row);
    layout_popup(sel->glayout, popup, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_edit(FEdit *fedit, const DSelect *sel)
{
    Edit *edit = edit_create();
    cassert_no_null(sel);
    fedit_synchro(fedit, edit);
    flayout_add_edit(sel->flayout, fedit, sel->col, sel->row);
    layout_edit(sel->glayout, edit, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_combo(FCombo *fcombo, const DSelect *sel)
{
    Combo *combo = combo_create();
    cassert_no_null(sel);
    fcombo_synchro(fcombo, combo);
    flayout_add_combo(sel->flayout, fcombo, sel->col, sel->row);
    layout_combo(sel->glayout, combo, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_tabs(FTabs *ftabs, const DSelect *sel, const char_t *folder_path, const DColors *colors)
{
    Tabs *tabs = tabs_create(ekGUI_POS_TOP);
    cassert_no_null(sel);
    ftabs_synchro(ftabs, tabs, folder_path);
    dlayout_synchro_elems(sel->dlayout, sel->col, sel->row, ftabs->elems, folder_path, colors);
    flayout_add_tabs(sel->flayout, ftabs, sel->col, sel->row);
    layout_tabs(sel->glayout, tabs, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_listbox(FListBox *flistbox, const DSelect *sel, const char_t *folder_path, const DColors *colors)
{
    ListBox *listbox = listbox_create();
    cassert_no_null(sel);
    flistbox_synchro(flistbox, listbox, folder_path);
    dlayout_synchro_elems(sel->dlayout, sel->col, sel->row, flistbox->elems, folder_path, colors);
    flayout_add_listbox(sel->flayout, flistbox, sel->col, sel->row);
    layout_listbox(sel->glayout, listbox, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_slider(FSlider *fslider, const DSelect *sel)
{
    Slider *slider = slider_create();
    cassert_no_null(sel);
    fslider_synchro(fslider, slider);
    flayout_add_slider(sel->flayout, fslider, sel->col, sel->row);
    layout_slider(sel->glayout, slider, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_vslider(FVSlider *fvslider, const DSelect *sel)
{
    Slider *slider = slider_vertical();
    cassert_no_null(sel);
    fvslider_synchro(fvslider, slider);
    flayout_add_vslider(sel->flayout, fvslider, sel->col, sel->row);
    layout_slider(sel->glayout, slider, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_progress(FProgress *fprogress, const DSelect *sel)
{
    Progress *progress = progress_create();
    cassert_no_null(sel);
    fprogress_synchro(fprogress, progress);
    flayout_add_progress(sel->flayout, fprogress, sel->col, sel->row);
    layout_progress(sel->glayout, progress, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_view(FView *fview, const DSelect *sel, const DColors *colors)
{
    View *view = view_create();
    cassert_no_null(sel);
    fview_synchro(fview, view);
    flayout_add_view(sel->flayout, fview, sel->col, sel->row);
    layout_view(sel->glayout, view, sel->col, sel->row);
    dlayout_set_image(sel->dlayout, nflib_default_view(), sel->col, sel->row, colors);
}

/*---------------------------------------------------------------------------*/

static void i_new_sview(FSView *fsview, const DSelect *sel, const DColors *colors)
{
    View *view = view_scroll();
    cassert_no_null(sel);
    fsview_synchro(fsview, view);
    flayout_add_sview(sel->flayout, fsview, sel->col, sel->row);
    layout_view(sel->glayout, view, sel->col, sel->row);
    dlayout_set_image(sel->dlayout, nflib_default_view(), sel->col, sel->row, colors);
}

/*---------------------------------------------------------------------------*/

static void i_new_text(FText *ftext, const DSelect *sel)
{
    TextView *text = textview_create();
    cassert_no_null(sel);
    ftext_synchro(ftext, text);
    flayout_add_text(sel->flayout, ftext, sel->col, sel->row);
    layout_textview(sel->glayout, text, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_image(FImage *fimage, const DSelect *sel, const char_t *folder_path, const DColors *colors)
{
    ImageView *view = imageview_create();
    cassert_no_null(sel);
    fimage_synchro(fimage, view, folder_path);
    flayout_add_image(sel->flayout, fimage, sel->col, sel->row);
    layout_imageview(sel->glayout, view, sel->col, sel->row);
    dlayout_set_image(sel->dlayout, imageview_get_image(view), sel->col, sel->row, colors);
}

/*---------------------------------------------------------------------------*/

static void i_new_table(FTable *ftable, const DSelect *sel)
{
    TableView *view = tableview_create();
    cassert_no_null(sel);
    ftable_synchro(ftable, view);
    flayout_add_table(sel->flayout, ftable, sel->col, sel->row);
    layout_tableview(sel->glayout, view, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_date(FDate *fdate, const DSelect *sel)
{
    DateView *view = dateview_create();
    cassert_no_null(sel);
    fdate_synchro(fdate, view);
    flayout_add_date(sel->flayout, fdate, sel->col, sel->row);
    layout_dateview(sel->glayout, view, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_panel(FPanel *fpanel, const DSelect *sel)
{
    Panel *panel = panel_create();
    cassert_no_null(sel);
    fpanel_synchro(fpanel, panel);
    flayout_add_panel(sel->flayout, fpanel, sel->col, sel->row);
    layout_panel(sel->glayout, panel, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_hline(FHline *fhline, const DSelect *sel)
{
    Line *line = line_horizontal();
    cassert_no_null(sel);
    fhline_synchro(fhline, line);
    flayout_add_hline(sel->flayout, fhline, sel->col, sel->row);
    layout_line(sel->glayout, line, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_vline(FVline *fvline, const DSelect *sel)
{
    Line *line = line_vertical();
    cassert_no_null(sel);
    fvline_synchro(fvline, line);
    flayout_add_vline(sel->flayout, fvline, sel->col, sel->row);
    layout_line(sel->glayout, line, sel->col, sel->row);
}

/*---------------------------------------------------------------------------*/

static void i_new_sublayout(DForm *form, FLayout *fsublayout, DSelect *sel, const char_t *folder_path, const DColors *colors)
{
    cassert_no_null(form);
    cassert_no_null(sel);
    flayout_add_layout(sel->flayout, fsublayout, sel->col, sel->row);
    if (i_has_embeds(fsublayout) == TRUE)
    {
        i_rebuild(form, sel);
    }
    else
    {
        DLayout *dsublayout = dlayout_from_flayout(fsublayout, NULL, folder_path, colors);
        Layout *gsublayout = flayout_to_gui(fsublayout, NULL, folder_path, i_EMPTY_CELL_WIDTH, i_EMPTY_CELL_HEIGHT);
        dlayout_add_layout(sel->dlayout, dsublayout, sel->col, sel->row);
        layout_layout(sel->glayout, gsublayout, sel->col, sel->row);
    }
}

/*---------------------------------------------------------------------------*/

static void i_new_embed(DForm *form, FEmbed *fembed, DSelect *sel)
{
    cassert_no_null(sel);
    flayout_add_embed(sel->flayout, fembed, sel->col, sel->row);
    i_rebuild(form, sel);
}

/*---------------------------------------------------------------------------*/

static celltype_t i_widget_celltype(const widget_t widget)
{
    switch (widget)
    {
    case ekWIDGET_LABEL:
        return ekCELL_TYPE_LABEL;
    case ekWIDGET_PUSH_BUTTON:
        return ekCELL_TYPE_BUTTON;
    case ekWIDGET_CHECK_BUTTON:
        return ekCELL_TYPE_CHECK;
    case ekWIDGET_RADIO_BUTTON:
        return ekCELL_TYPE_RADIO;
    case ekWIDGET_TOOL_BUTTON:
        return ekCELL_TYPE_TOOL;
    case ekWIDGET_POPUP:
        return ekCELL_TYPE_POPUP;
    case ekWIDGET_EDITBOX:
        return ekCELL_TYPE_EDIT;
    case ekWIDGET_COMBOBOX:
        return ekCELL_TYPE_COMBO;
    case ekWIDGET_TABS:
        return ekCELL_TYPE_TABS;
    case ekWIDGET_LISTBOX:
        return ekCELL_TYPE_LISTBOX;
    case ekWIDGET_HORZ_SLIDER:
        return ekCELL_TYPE_SLIDER;
    case ekWIDGET_VERT_SLIDER:
        return ekCELL_TYPE_VSLIDER;
    case ekWIDGET_PROGRESS:
        return ekCELL_TYPE_PROGRESS;
    case ekWIDGET_CUSTOMVIEW:
        return ekCELL_TYPE_VIEW;
    case ekWIDGET_SCROLLVIEW:
        return ekCELL_TYPE_SCROLL_VIEW;
    case ekWIDGET_TEXTVIEW:
        return ekCELL_TYPE_TEXT;
    case ekWIDGET_IMAGEVIEW:
        return ekCELL_TYPE_IMAGE;
    case ekWIDGET_TABLEVIEW:
        return ekCELL_TYPE_TABLEVIEW;
    case ekWIDGET_DATEVIEW:
        return ekCELL_TYPE_DATEVIEW;
    case ekWIDGET_PANEL:
        return ekCELL_TYPE_PANEL;
    case ekWIDGET_HORZ_LINE:
        return ekCELL_TYPE_HLINE;
    case ekWIDGET_VERT_LINE:
        return ekCELL_TYPE_VLINE;
    case ekWIDGET_VERT_LAYOUT:
    case ekWIDGET_HORZ_LAYOUT:
    case ekWIDGET_GRID_LAYOUT:
        return ekCELL_TYPE_LAYOUT;
    case ekWIDGET_EMBED_LAYOUT:
        return ekCELL_TYPE_EMBED;
    case ekWIDGET_SELECT:
        break;
    default:
        cassert_default(widget);
    }

    return ekCELL_TYPE_EMPTY;
}

/*---------------------------------------------------------------------------*/

static newres_t i_new_widget(DForm *form, Window *window, Panel *inspect, Panel *propedit, const Font *font, const widget_t widget, DSelect *sel)
{
    const char_t *folder_path = NULL;
    const DColors *colors = NULL;
    cassert_no_null(form);
    cassert_no_null(form->dlayout);
    cassert_no_null(sel);
    folder_path = designer_folder_path(form->app);
    colors = designer_colors(form->app);
    switch (widget)
    {
    case ekWIDGET_SELECT:
        break;

    case ekWIDGET_LABEL:
    {
        FLabel *flabel = dialog_new_label(window, font, sel);
        if (flabel != NULL)
        {
            i_new_label(flabel, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_PUSH_BUTTON:
    {
        FButton *fbutton = dialog_new_button(window, font, sel);
        if (fbutton != NULL)
        {
            i_new_button(fbutton, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_CHECK_BUTTON:
    {
        FCheck *fcheck = dialog_new_check(window, font, sel);
        if (fcheck != NULL)
        {
            i_new_check(fcheck, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_RADIO_BUTTON:
    {
        FRadio *fradio = dialog_new_radio(window, font, sel);
        if (fradio != NULL)
        {
            i_new_radio(fradio, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_TOOL_BUTTON:
    {
        FTool *ftool = dialog_new_tool(window, font, sel, folder_path);
        if (ftool != NULL)
        {
            i_new_tool(ftool, sel, folder_path, colors);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_POPUP:
    {
        FPopUp *fpopup = dialog_new_popup(window, font, sel);
        if (fpopup != NULL)
        {
            i_new_popup(fpopup, sel, folder_path, colors);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_EDITBOX:
    {
        FEdit *fedit = dialog_new_edit(window, font, sel);
        if (fedit != NULL)
        {
            i_new_edit(fedit, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_COMBOBOX:
    {
        FCombo *fcombo = dialog_new_combo(window, font, sel);
        if (fcombo != NULL)
        {
            i_new_combo(fcombo, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_TABS:
    {
        FTabs *ftabs = dialog_new_tabs(window, font, sel);
        if (ftabs != NULL)
        {
            i_new_tabs(ftabs, sel, folder_path, colors);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_LISTBOX:
    {
        FListBox *flistbox = dialog_new_listbox(window, font, sel);
        if (flistbox != NULL)
        {
            i_new_listbox(flistbox, sel, folder_path, colors);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_HORZ_SLIDER:
    {
        FSlider *fslider = dialog_new_slider(window, font, sel);
        if (fslider != NULL)
        {
            i_new_slider(fslider, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_VERT_SLIDER:
    {
        FVSlider *fvslider = dialog_new_vslider(window, font, sel);
        if (fvslider != NULL)
        {
            i_new_vslider(fvslider, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_PROGRESS:
    {
        FProgress *fprogress = dialog_new_progress(window, font, sel);
        if (fprogress != NULL)
        {
            i_new_progress(fprogress, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_CUSTOMVIEW:
    {
        FView *fview = dialog_new_view(window, font, sel);
        if (fview != NULL)
        {
            i_new_view(fview, sel, colors);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_SCROLLVIEW:
    {
        FSView *fsview = dialog_new_sview(window, font, sel);
        if (fsview != NULL)
        {
            i_new_sview(fsview, sel, colors);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_TEXTVIEW:
    {
        FText *ftext = dialog_new_text(window, font, sel);
        if (ftext != NULL)
        {
            i_new_text(ftext, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_IMAGEVIEW:
    {
        FImage *fimage = dialog_new_image(window, font, sel, folder_path);
        if (fimage != NULL)
        {
            i_new_image(fimage, sel, folder_path, colors);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_TABLEVIEW:
    {
        FTable *ftable = dialog_new_table(window, font, sel);
        if (ftable != NULL)
        {
            i_new_table(ftable, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_DATEVIEW:
    {
        FDate *fdate = dialog_new_date(window, font, sel);
        if (fdate != NULL)
        {
            i_new_date(fdate, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_PANEL:
    {
        FPanel *fpanel = dialog_new_panel(window, font, sel);
        if (fpanel != NULL)
        {
            i_new_panel(fpanel, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_HORZ_LINE:
    {
        FHline *fhline = dialog_new_hline(window, font, sel);
        if (fhline != NULL)
        {
            i_new_hline(fhline, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_VERT_LINE:
    {
        FVline *fvline = dialog_new_vline(window, font, sel);
        if (fvline != NULL)
        {
            i_new_vline(fvline, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_VERT_LAYOUT:
    case ekWIDGET_HORZ_LAYOUT:
    case ekWIDGET_GRID_LAYOUT:
    {
        FLayout *fsublayout = NULL;
        if (widget == ekWIDGET_VERT_LAYOUT)
            fsublayout = dialog_vertical_layout(window, font, sel);
        else if (widget == ekWIDGET_HORZ_LAYOUT)
            fsublayout = dialog_horizontal_layout(window, font, sel);
        else
            fsublayout = dialog_grid_layout(window, font, sel);

        if (fsublayout != NULL)
        {
            i_layout_obj_names(fsublayout);
            i_new_sublayout(form, fsublayout, sel, folder_path, colors);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    case ekWIDGET_EMBED_LAYOUT:
    {
        ArrPt(String) *forms = designer_embed_forms(form->app);
        FEmbed *fembed = dialog_embed_layout(window, font, sel, forms, NULL);
        arrpt_destroy(&forms, str_destroy, String);
        if (fembed != NULL)
        {
            i_new_embed(form, fembed, sel);
            i_after_new_widget(form, inspect, propedit, sel);
            return ekNEW_ADDED;
        }
        else
        {
            return ekNEW_CANCEL;
        }
    }

    default:
        break;
    }

    return ekNEW_NONE;
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnClick(DForm *form, Window *window, Panel *inspect, Panel *propedit, const Font *font, const widget_t widget, const real32_t mouse_x, const real32_t mouse_y, const gui_mouse_t mbutton)
{
    cassert_no_null(form);
    cassert_no_null(form->fform);
    if (mbutton == ekGUI_MOUSE_LEFT)
    {
        DSelect sel;
        if (i_path_at_mouse(form->dlayout, form->fform->layout, form->embeds, form->glayout, mouse_x, mouse_y, form->temp_path, &sel) == TRUE)
        {
            i_sel_copy_path(form->sel_path, form->temp_path);
            inspect_set(inspect, form);
            if (i_sel_empty_cell(&sel) == TRUE && i_sel_in_embed(form->sel_path, &sel) == FALSE)
            {
                FCell *fcell = flayout_cell(sel.flayout, sel.col, sel.row);
                celltype_t ntype = i_widget_celltype(widget);
                newres_t res = ekNEW_NONE;

                /* The future cell name is shown in the 'New widget' dialog */
                if (ntype != ekCELL_TYPE_EMPTY)
                    i_cell_autoname_as(form, fcell, ntype);

                res = i_new_widget(form, window, inspect, propedit, font, widget, &sel);
                if (res == ekNEW_ADDED)
                    return TRUE;

                /* Dialog canceled: the cell keeps empty */
                i_cell_autoname(form, flayout_cell(sel.flayout, sel.col, sel.row));
                inspect_update(inspect);
                if (res == ekNEW_CANCEL)
                    return FALSE;
            }

            /* No new component added, just select */
            {
                bool_t equ = i_sel_equ(&form->sel, &sel);
                i_propedit_set(form, propedit, &sel);
                form->sel = sel;
                return !equ;
            }
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnExit(DForm *form)
{
    DSelect sel;
    bool_t equ = TRUE;
    sel.dlayout = NULL;
    sel.flayout = NULL;
    sel.glayout = NULL;
    sel.elem = ENUM_MAX(layelem_t);
    sel.col = UINT32_MAX;
    sel.row = UINT32_MAX;
    equ = i_sel_equ(&form->hover, &sel);
    form->hover = sel;
    return !equ;
}

/*---------------------------------------------------------------------------*/

static DCell *i_up_cell(const ArrSt(DSelect) *path, const DSelect *sel)
{
    cassert_no_null(sel);
    cassert(sel->elem == ekLAYELEM_CELL);
    while (sel != NULL)
    {
        if (sel->row > 0)
        {
            DCell *cell = dlayout_cell(sel->dlayout, sel->col, sel->row - 1);
            while (cell->sublayout != NULL)
            {
                uint32_t n = dlayout_nrows(cell->sublayout);
                cell = dlayout_cell(cell->sublayout, 0, n - 1);
            }

            return cell;
        }

        sel = i_parent_sel(path, sel);
    }

    return NULL;
}

/*---------------------------------------------------------------------------*/

static DCell *i_down_cell(const ArrSt(DSelect) *path, const DSelect *sel)
{
    cassert_no_null(sel);
    cassert(sel->elem == ekLAYELEM_CELL);
    while (sel != NULL)
    {
        uint32_t n = dlayout_nrows(sel->dlayout);
        if (sel->row < n - 1)
        {
            DCell *cell = dlayout_cell(sel->dlayout, sel->col, sel->row + 1);
            while (cell->sublayout != NULL)
                cell = dlayout_cell(cell->sublayout, 0, 0);
            return cell;
        }

        sel = i_parent_sel(path, sel);
    }

    return NULL;
}

/*---------------------------------------------------------------------------*/

static DCell *i_left_cell(const ArrSt(DSelect) *path, const DSelect *sel)
{
    cassert_no_null(sel);
    cassert(sel->elem == ekLAYELEM_CELL);
    while (sel != NULL)
    {
        if (sel->col > 0)
        {
            DCell *cell = dlayout_cell(sel->dlayout, sel->col - 1, sel->row);
            while (cell->sublayout != NULL)
            {
                uint32_t n = dlayout_ncols(cell->sublayout);
                cell = dlayout_cell(cell->sublayout, n - 1, 0);
            }

            return cell;
        }

        sel = i_parent_sel(path, sel);
    }

    return NULL;
}

/*---------------------------------------------------------------------------*/

static DCell *i_right_cell(const ArrSt(DSelect) *path, const DSelect *sel)
{
    cassert_no_null(sel);
    cassert(sel->elem == ekLAYELEM_CELL);
    while (sel != NULL)
    {
        uint32_t n = dlayout_ncols(sel->dlayout);
        if (sel->col < n - 1)
        {
            DCell *cell = dlayout_cell(sel->dlayout, sel->col + 1, sel->row);
            while (cell->sublayout != NULL)
                cell = dlayout_cell(cell->sublayout, 0, 0);
            return cell;
        }

        sel = i_parent_sel(path, sel);
    }

    return NULL;
}

/*---------------------------------------------------------------------------*/

static DCell *i_first_cell(DLayout *dlayout)
{
    DCell *cell = dlayout_cell(dlayout, 0, 0);
    while (cell->sublayout != NULL)
        cell = dlayout_cell(cell->sublayout, 0, 0);
    return cell;
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnCursorNav(DForm *form, const vkey_t key, Panel *inspect, Panel *propedit)
{
    const DCell *dcell = NULL;
    cassert_no_null(form);

    if (form->sel.elem == ekLAYELEM_CELL)
    {
        if (key == ekKEY_UP)
            dcell = i_up_cell(form->sel_path, &form->sel);
        else if (key == ekKEY_DOWN)
            dcell = i_down_cell(form->sel_path, &form->sel);
        else if (key == ekKEY_LEFT)
            dcell = i_left_cell(form->sel_path, &form->sel);
        else if (key == ekKEY_RIGHT)
            dcell = i_right_cell(form->sel_path, &form->sel);
    }
    else
    {
        dcell = i_first_cell(form->dlayout);
    }

    if (dcell != NULL)
    {
        DCell *ccell = NULL;

        if (form->sel.elem == ekLAYELEM_CELL)
            ccell = dlayout_cell(form->sel.dlayout, form->sel.col, form->sel.row);

        if (dcell != ccell)
        {
            /* We reuse the click process to create the selection path and update property editor / inspector */
            DSelect sel;
            i_path_at_mouse(form->dlayout, form->fform->layout, form->embeds, form->glayout, dcell->rect.pos.x + 1, dcell->rect.pos.y + 1, form->sel_path, &sel);
            inspect_set(inspect, form);
            i_propedit_set(form, propedit, &sel);
            form->sel = sel;
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnSupr(DForm *form, Panel *inspect, Panel *propedit)
{
    const DSelect *sel = NULL;
    cassert_no_null(form);
    if (form->sel.dlayout != NULL)
    {
        if (form->sel.elem == ekLAYELEM_CELL)
            sel = &form->sel;
        else
            sel = i_parent_sel(form->sel_path, &form->sel);
    }

    if (sel != NULL)
    {
        cassert(sel->elem == ekLAYELEM_CELL);
        cassert_no_null(sel->flayout);
        cassert_no_null(sel->glayout);
        if (i_sel_empty_cell(sel) == FALSE && i_sel_in_embed(form->sel_path, sel) == FALSE)
        {
            /* Remove all inspector path steps after deleted cell */
            {
                uint32_t n = arrst_size(form->sel_path, DSelect);
                while (n > 0)
                {
                    const DSelect *last = arrst_last_const(form->sel_path, DSelect);
                    if (i_sel_equ(sel, last) == TRUE)
                        break;

                    arrst_delete(form->sel_path, n - 1, NULL, DSelect);
                    n -= 1;
                }
            }

            /* Remove the cell itself */
            {
                Cell *cell = layout_cell(sel->glayout, sel->col, sel->row);
                /* Current selection can be inside the removed cell */
                form->sel = *sel;
                i_no_sel(&form->hover);
                i_sel_remove_cell(sel);
                i_cell_autoname(form, flayout_cell(sel->flayout, sel->col, sel->row));
                cell_force_size(cell, i_EMPTY_CELL_WIDTH, i_EMPTY_CELL_HEIGHT);
                i_sel_synchro_cell(sel);
                dform_compose(form);
                dform_need_save(form);
                i_propedit_set(form, propedit, sel);
                inspect_set(inspect, form);
            }

            i_need_save(form, TRUE);
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnCopy(DForm *form, DClipBoard *clipboard)
{
    const DSelect *sel = NULL;
    cassert_no_null(form);
    cassert_no_null(clipboard);

    /* Sublayout node (layout or margin selected): Copy its parent cell */
    if (form->sel.elem == ekLAYELEM_CELL)
        sel = &form->sel;
    else if (form->sel.dlayout != NULL)
        sel = i_parent_sel(form->sel_path, &form->sel);

    if (sel != NULL)
    {
        const FCell *cell = flayout_ccell(sel->flayout, sel->col, sel->row);
        FCell *ccell = dbind_copy(cell, FCell);
        cassert_no_null(ccell);
        dbind_destopt(&clipboard->fcell, FCell);
        dbind_destopt(&clipboard->flayout, FLayout);
        clipboard->fcell = ccell;
        return TRUE;
    }
    else
    {
        FLayout *clayout = dbind_copy(form->sel.flayout, FLayout);
        dbind_destopt(&clipboard->fcell, FCell);
        dbind_destopt(&clipboard->flayout, FLayout);
        clipboard->flayout = clayout;
        return TRUE;
    }
}

/*---------------------------------------------------------------------------*/

static bool_t i_paste_cyclic(const DForm *form, const DClipBoard *clipboard)
{
    ArrPt(String) *paths = arrpt_create(String);
    bool_t cyclic = FALSE;
    cassert_no_null(form);
    cassert_no_null(clipboard);
    if (clipboard->fcell != NULL)
    {
        if (clipboard->fcell->type == ekCELL_TYPE_EMBED)
            arrpt_append(paths, str_copy(clipboard->fcell->widget.embed->path), String);
        else if (clipboard->fcell->type == ekCELL_TYPE_LAYOUT)
            flayout_embed_paths(clipboard->fcell->widget.layout, paths);
    }
    else if (clipboard->flayout != NULL)
    {
        flayout_embed_paths(clipboard->flayout, paths);
    }

    if (arrpt_size(paths, String) > 0)
        cyclic = designer_embed_cyclic(form->app, paths);

    arrpt_destroy(&paths, str_destroy, String);
    return cyclic;
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnPaste(DForm *form, const DClipBoard *clipboard, Panel *inspect, Panel *propedit)
{
    cassert_no_null(form);
    cassert_no_null(clipboard);
    if (i_sel_empty_cell(&form->sel) == TRUE && i_sel_in_embed(form->sel_path, &form->sel) == FALSE)
    {
        const char_t *folder_path = designer_folder_path(form->app);
        const DColors *colors = designer_colors(form->app);

        if (i_paste_cyclic(form, clipboard) == TRUE)
        {
            dialog_embed_cyclic(designer_main_window(form->app), designer_default_font(form->app));
            return FALSE;
        }

        if (clipboard->fcell != NULL)
        {
            switch (clipboard->fcell->type)
            {
            case ekCELL_TYPE_EMPTY:
                break;

            case ekCELL_TYPE_LABEL:
            {
                FLabel *flabel = dbind_copy(clipboard->fcell->widget.label, FLabel);
                i_new_label(flabel, &form->sel);
                break;
            }

            case ekCELL_TYPE_BUTTON:
            {
                FButton *fbutton = dbind_copy(clipboard->fcell->widget.button, FButton);
                i_new_button(fbutton, &form->sel);
                break;
            }

            case ekCELL_TYPE_CHECK:
            {
                FCheck *fcheck = dbind_copy(clipboard->fcell->widget.check, FCheck);
                i_new_check(fcheck, &form->sel);
                break;
            }

            case ekCELL_TYPE_RADIO:
            {
                FRadio *fradio = dbind_copy(clipboard->fcell->widget.radio, FRadio);
                i_new_radio(fradio, &form->sel);
                break;
            }

            case ekCELL_TYPE_TOOL:
            {
                FTool *ftool = dbind_copy(clipboard->fcell->widget.tool, FTool);
                i_new_tool(ftool, &form->sel, folder_path, colors);
                break;
            }

            case ekCELL_TYPE_POPUP:
            {
                FPopUp *fpopup = dbind_copy(clipboard->fcell->widget.popup, FPopUp);
                i_new_popup(fpopup, &form->sel, folder_path, colors);
                break;
            }

            case ekCELL_TYPE_EDIT:
            {
                FEdit *fedit = dbind_copy(clipboard->fcell->widget.edit, FEdit);
                i_new_edit(fedit, &form->sel);
                break;
            }

            case ekCELL_TYPE_COMBO:
            {
                FCombo *fcombo = dbind_copy(clipboard->fcell->widget.combo, FCombo);
                i_new_combo(fcombo, &form->sel);
                break;
            }

            case ekCELL_TYPE_TABS:
            {
                FTabs *ftabs = dbind_copy(clipboard->fcell->widget.tabs, FTabs);
                i_new_tabs(ftabs, &form->sel, folder_path, colors);
                break;
            }

            case ekCELL_TYPE_LISTBOX:
            {
                FListBox *flistbox = dbind_copy(clipboard->fcell->widget.listbox, FListBox);
                i_new_listbox(flistbox, &form->sel, folder_path, colors);
                break;
            }

            case ekCELL_TYPE_SLIDER:
            {
                FSlider *fslider = dbind_copy(clipboard->fcell->widget.slider, FSlider);
                i_new_slider(fslider, &form->sel);
                break;
            }

            case ekCELL_TYPE_VSLIDER:
            {
                FVSlider *fvslider = dbind_copy(clipboard->fcell->widget.vslider, FVSlider);
                i_new_vslider(fvslider, &form->sel);
                break;
            }

            case ekCELL_TYPE_PROGRESS:
            {
                FProgress *fprogress = dbind_copy(clipboard->fcell->widget.progress, FProgress);
                i_new_progress(fprogress, &form->sel);
                break;
            }

            case ekCELL_TYPE_VIEW:
            {
                FView *fview = dbind_copy(clipboard->fcell->widget.view, FView);
                i_new_view(fview, &form->sel, colors);
                break;
            }

            case ekCELL_TYPE_SCROLL_VIEW:
            {
                FSView *fsview = dbind_copy(clipboard->fcell->widget.sview, FSView);
                i_new_sview(fsview, &form->sel, colors);
                break;
            }

            case ekCELL_TYPE_TEXT:
            {
                FText *ftext = dbind_copy(clipboard->fcell->widget.text, FText);
                i_new_text(ftext, &form->sel);
                break;
            }

            case ekCELL_TYPE_IMAGE:
            {
                FImage *fimage = dbind_copy(clipboard->fcell->widget.image, FImage);
                i_new_image(fimage, &form->sel, folder_path, colors);
                break;
            }

            case ekCELL_TYPE_TABLEVIEW:
            {
                FTable *ftable = dbind_copy(clipboard->fcell->widget.table, FTable);
                i_new_table(ftable, &form->sel);
                break;
            }

            case ekCELL_TYPE_DATEVIEW:
            {
                FDate *fdate = dbind_copy(clipboard->fcell->widget.date, FDate);
                i_new_date(fdate, &form->sel);
                break;
            }

            case ekCELL_TYPE_PANEL:
            {
                FPanel *fpanel = dbind_copy(clipboard->fcell->widget.panel, FPanel);
                i_new_panel(fpanel, &form->sel);
                break;
            }

            case ekCELL_TYPE_HLINE:
            {
                FHline *fhline = dbind_copy(clipboard->fcell->widget.hline, FHline);
                i_new_hline(fhline, &form->sel);
                break;
            }

            case ekCELL_TYPE_VLINE:
            {
                FVline *fvline = dbind_copy(clipboard->fcell->widget.vline, FVline);
                i_new_vline(fvline, &form->sel);
                break;
            }

            case ekCELL_TYPE_LAYOUT:
            {
                FLayout *fsublayout = dbind_copy(clipboard->fcell->widget.layout, FLayout);
                i_new_sublayout(form, fsublayout, &form->sel, folder_path, colors);
                break;
            }

            case ekCELL_TYPE_EMBED:
            {
                FEmbed *fembed = dbind_copy(clipboard->fcell->widget.embed, FEmbed);
                i_new_embed(form, fembed, &form->sel);
                break;
            }

            default:
                cassert_default(clipboard->fcell->type);
            }

            i_copy_cell_props(clipboard->fcell, &form->sel);
            i_paste_cell_name(form, flayout_cell(form->sel.flayout, form->sel.col, form->sel.row));
            i_after_new_widget(form, inspect, propedit, &form->sel);
            return TRUE;
        }
        else if (clipboard->flayout != NULL)
        {
            FLayout *fsublayout = dbind_copy(clipboard->flayout, FLayout);
            i_new_sublayout(form, fsublayout, &form->sel, folder_path, colors);
            i_paste_cell_name(form, flayout_cell(form->sel.flayout, form->sel.col, form->sel.row));
            i_after_new_widget(form, inspect, propedit, &form->sel);
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

static void i_apply_undo_frame(DForm *form, const uint32_t pos, Panel *inspect, Panel *propedit)
{
    const UndoFrame *frame = NULL;

    cassert_no_null(form);
    frame = arrst_get_const(form->undo_stack, pos, UndoFrame);
    dbind_destroy(&form->fform, FForm);

    i_destroy_visual(form);

    form->fform = dbind_copy(frame->fform, FForm);
    form->undo_pos = pos;
    dform_compose(form);

    {
        DSelect sel;
        V2Df cpos = frame->cellpos;
        if (cpos.x >= 0)
        {
            cpos.x += form->origin.x + 1;
            cpos.y += form->origin.y + 1;
        }

        i_path_at_mouse(form->dlayout, form->fform->layout, form->embeds, form->glayout, cpos.x, cpos.y, form->sel_path, &sel);
        i_exit_embed(form->sel_path, &sel);
        inspect_set(inspect, form);
        i_propedit_set(form, propedit, &sel);
        form->sel = sel;
    }
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnUndo(DForm *form, Panel *inspect, Panel *propedit)
{
    cassert_no_null(form);
    if (form->undo_pos > 0)
    {
        i_apply_undo_frame(form, form->undo_pos - 1, inspect, propedit);
        return TRUE;
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnRedo(DForm *form, Panel *inspect, Panel *propedit)
{
    uint32_t n = 0;
    cassert_no_null(form);
    n = arrst_size(form->undo_stack, UndoFrame);
    if (n > 0 && form->undo_pos < n - 1)
    {
        i_apply_undo_frame(form, form->undo_pos + 1, inspect, propedit);
        return TRUE;
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnChangeEmbed(DForm *form, Window *window, Panel *inspect, Panel *propedit, const Font *font, const DSelect *sel)
{
    bool_t changed = FALSE;
    FCell *fcell = flayout_cell(sel->flayout, sel->col, sel->row);
    ArrPt(String) *forms = NULL;
    FEmbed *fembed = NULL;
    cassert_no_null(form);
    cassert_no_null(fcell);
    cassert(fcell->type == ekCELL_TYPE_EMBED);
    cassert(i_sel_in_embed(form->sel_path, sel) == FALSE);
    forms = designer_embed_forms(form->app);
    fembed = dialog_embed_layout(window, font, sel, forms, tc(fcell->widget.embed->path));

    if (fembed != NULL && str_equ(fembed->path, tc(fcell->widget.embed->path)) == FALSE)
    {
        DSelect nsel = *sel;
        str_upd(&fcell->widget.embed->path, tc(fembed->path));
        i_rebuild(form, &nsel);
        i_propedit_set(form, propedit, &nsel);
        inspect_set(inspect, form);
        i_need_save(form, TRUE);
        changed = TRUE;
    }

    if (fembed != NULL)
        fembed_destroy(&fembed);

    arrpt_destroy(&forms, str_destroy, String);
    return changed;
}

/*---------------------------------------------------------------------------*/

/*
 * Promote a cell: The cell content (widget, sublayout or empty) and all its properties
 * (name, alignment, padding, ...) are moved to (tcol, trow) cell of 'top_layout'.
 * The original cell is replaced by 'top_layout' and receives a new auto-name.
 * For the user, the promoted cell remains the same cell.
 */
static void i_promote_cell(const DForm *form, FLayout *flayout, const uint32_t col, const uint32_t row, FLayout *top_layout, const uint32_t tcol, const uint32_t trow)
{
    FCell *cell = flayout_cell(flayout, col, row);
    FCell *tcell = flayout_cell(top_layout, tcol, trow);
    FCell swap;
    cassert_no_null(cell);
    cassert_no_null(tcell);
    cassert(tcell->type == ekCELL_TYPE_EMPTY);
    swap = *tcell;
    *tcell = *cell;
    *cell = swap;
    flayout_add_layout(flayout, top_layout, col, row);
    i_cell_autoname(form, cell);
}

/*---------------------------------------------------------------------------*/

/* Remove the path steps after 'flayout' */
static DSelect *i_path_truncate(ArrSt(DSelect) *path, const FLayout *flayout)
{
    DSelect *last = arrst_last(path, DSelect);
    while (last->flayout != flayout)
    {
        arrst_pop(path, NULL, DSelect);
        last = arrst_last(path, DSelect);
    }

    return last;
}

/*---------------------------------------------------------------------------*/

/* Select the layout created by promote, through the cell that contains it */
static void i_select_promoted(ArrSt(DSelect) *path, const FLayout *top_layout, DSelect *sel)
{
    DSelect *last = i_path_truncate(path, top_layout);
    if (arrst_size(path, DSelect) > 1)
    {
        arrst_pop(path, NULL, DSelect);
        last = arrst_last(path, DSelect);
    }
    /* The new main layout is not contained in any cell */
    else
    {
        last->elem = ekLAYELEM_LAYOUT;
        last->col = 0;
        last->row = 0;
    }

    cassert_no_null(sel);
    *sel = *last;
}

/*---------------------------------------------------------------------------*/

static bool_t i_promote(DForm *form, FLayout *top_layout, const uint32_t col, const uint32_t row, const bool_t select_top, const DSelect *sel, Panel *inspect, Panel *propedit)
{
    bool_t is_cell = FALSE;
    cassert_no_null(form);
    cassert_no_null(sel);
    i_layout_obj_names(top_layout);

    /* We are promoting a cell (from Cell Properties) */
    if (sel->elem == ekLAYELEM_CELL)
    {
        i_promote_cell(form, sel->flayout, sel->col, sel->row, top_layout, col, row);
        is_cell = TRUE;
    }
    else
    {
        const DSelect *psel = i_parent_sel(form->sel_path, sel);

        /* We are promoting the top-level layout */
        if (psel == NULL)
        {
            cassert(sel->flayout == form->fform->layout);
            flayout_add_layout(top_layout, sel->flayout, col, row);
            form->fform->layout = top_layout;
            i_cell_autoname(form, flayout_cell(top_layout, col, row));
        }
        /* We are promoting an inner layout: Same as promoting its parent layout-cell */
        else
        {
            cassert(flayout_ccell(psel->flayout, psel->col, psel->row)->type == ekCELL_TYPE_LAYOUT);
            cassert(flayout_ccell(psel->flayout, psel->col, psel->row)->widget.layout == sel->flayout);
            i_promote_cell(form, psel->flayout, psel->col, psel->row, top_layout, col, row);
        }
    }

    /* Update and synchro dlayout and glayout */
    i_destroy_visual(form);

    dform_compose(form);

    /* Update selectors */
    {
        DSelect nsel;
        if (is_cell == TRUE)
        {
            /* Select the promoted cell in its new location */
            R2Df rect = dlayout_fcell_rect(form->dlayout, form->fform->layout, top_layout, col, row);
            i_path_at_mouse(form->dlayout, form->fform->layout, form->embeds, form->glayout, rect.pos.x + rect.size.width / 2, rect.pos.y + rect.size.height / 2, form->sel_path, &nsel);

            i_exit_embed(form->sel_path, &nsel);
        }
        else
        {
            R2Df rect = dlayout_flayout_rect(form->dlayout, form->fform->layout, sel->flayout);
            i_path_at_mouse(form->dlayout, form->fform->layout, form->embeds, form->glayout, rect.pos.x + 1, rect.pos.y + 1, form->sel_path, &nsel);
        }

        if (select_top == TRUE)
            i_select_promoted(form->sel_path, top_layout, &nsel);

        /* form->sel must be updated before i_need_save(): The undo frame reads the selection rect
           and the old dlayout has been destroyed */
        form->sel = nsel;
        inspect_set(inspect, form);
        i_propedit_set(form, propedit, &nsel);
        i_need_save(form, TRUE);
        return TRUE;
    }
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnPromoteLeft(DForm *form, const DSelect *sel, Panel *inspect, Panel *propedit)
{
    FLayout *top_layout = flayout_create(2, 1);
    return i_promote(form, top_layout, 0, 0, FALSE, sel, inspect, propedit);
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnPromoteRight(DForm *form, const DSelect *sel, Panel *inspect, Panel *propedit)
{
    FLayout *top_layout = flayout_create(2, 1);
    return i_promote(form, top_layout, 1, 0, FALSE, sel, inspect, propedit);
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnPromoteTop(DForm *form, const DSelect *sel, Panel *inspect, Panel *propedit)
{
    FLayout *top_layout = flayout_create(1, 2);
    return i_promote(form, top_layout, 0, 0, FALSE, sel, inspect, propedit);
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnPromoteBottom(DForm *form, const DSelect *sel, Panel *inspect, Panel *propedit)
{
    FLayout *top_layout = flayout_create(1, 2);
    return i_promote(form, top_layout, 0, 1, FALSE, sel, inspect, propedit);
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnPromoteCell(DForm *form, const DSelect *sel, Panel *inspect, Panel *propedit)
{
    FLayout *top_layout = flayout_create(1, 1);
    return i_promote(form, top_layout, 0, 0, TRUE, sel, inspect, propedit);
}

/*---------------------------------------------------------------------------*/

/* Only single-cell layouts can be reduced. The main layout can only be replaced by a sublayout */
bool_t dform_can_reduce(const DSelect *sel)
{
    const FLayout *flayout = NULL;
    cassert_no_null(sel);
    if (sel->elem == ekLAYELEM_CELL)
    {
        const FCell *cell = flayout_ccell(sel->flayout, sel->col, sel->row);
        if (cell->type != ekCELL_TYPE_LAYOUT)
            return FALSE;
        flayout = cell->widget.layout;
    }
    else
    {
        flayout = sel->flayout;
    }

    if (flayout_ncols(flayout) != 1 || flayout_nrows(flayout) != 1)
        return FALSE;

    if (sel->elem == ekLAYELEM_CELL)
        return TRUE;

    return (bool_t)(flayout_ccell(flayout, 0, 0)->type == ekCELL_TYPE_LAYOUT);
}

/*---------------------------------------------------------------------------*/

bool_t dform_OnReduceLayout(DForm *form, const DSelect *sel, Panel *inspect, Panel *propedit)
{
    FLayout *flayout = NULL;
    FLayout *reduced = NULL;
    FCell *inner = NULL;
    bool_t is_cell = FALSE;
    uint32_t col = 0, row = 0;
    R2Df rect;
    DSelect *nsel = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    if (dform_can_reduce(sel) == FALSE)
        return FALSE;

    /* The only cell replaces the cell that contains the layout */
    if (sel->elem == ekLAYELEM_CELL)
    {
        FCell *cell = flayout_cell(sel->flayout, sel->col, sel->row);
        FCell swap = *cell;
        is_cell = TRUE;
        flayout = sel->flayout;
        col = sel->col;
        row = sel->row;
        reduced = cell->widget.layout;
        inner = flayout_cell(reduced, 0, 0);
        *cell = *inner;
        *inner = swap;
    }
    /* The only sublayout replaces the main layout */
    else
    {
        cassert(sel->flayout == form->fform->layout);
        reduced = sel->flayout;
        inner = flayout_cell(reduced, 0, 0);
        flayout = inner->widget.layout;
        form->fform->layout = flayout;
    }

    /* The content has been moved. It must not be destroyed with the reduced layout */
    inner->type = ekCELL_TYPE_EMPTY;
    inner->widget.layout = NULL;

    i_destroy_visual(form);
    dform_compose(form);

    if (is_cell == TRUE)
        rect = dlayout_fcell_rect(form->dlayout, form->fform->layout, flayout, col, row);
    else
        rect = dlayout_flayout_rect(form->dlayout, form->fform->layout, flayout);

    i_path_at_mouse(form->dlayout, form->fform->layout, form->embeds, form->glayout, rect.pos.x + rect.size.width / 2, rect.pos.y + rect.size.height / 2, form->sel_path, &form->sel);
    nsel = i_path_truncate(form->sel_path, flayout);
    /* The step can be a margin, without a valid column or row */
    if (is_cell == FALSE)
    {
        nsel->elem = ekLAYELEM_LAYOUT;
        nsel->col = 0;
        nsel->row = 0;
    }

    form->sel = *nsel;
    inspect_set(inspect, form);
    i_propedit_set(form, propedit, &form->sel);
    i_need_save(form, TRUE);

    /* The Property Editor is no longer editing the reduced layout */
    flayout_destroy(&reduced);
    return TRUE;
}

/*---------------------------------------------------------------------------*/

V2Df dform_get_origin(const DForm *form)
{
    cassert_no_null(form);
    return form->origin;
}

/*---------------------------------------------------------------------------*/

DSelect dform_get_sel(const DForm *form)
{
    cassert_no_null(form);
    return form->sel;
}

/*---------------------------------------------------------------------------*/

void dform_origin(DForm *form, const V2Df origin)
{
    cassert_no_null(form);
    form->origin = origin;
    dlayout_synchro_visual(form->dlayout, form->glayout, form->origin, form->origin);
}

/*---------------------------------------------------------------------------*/

/* After adding/removing columns/rows: The selection path ends in the modified layout */
static void i_sel_path_truncate(DForm *form)
{
    uint32_t i, n;
    cassert_no_null(form);
    n = arrst_size(form->sel_path, DSelect);
    for (i = 0; i < n; ++i)
    {
        DSelect *nsel = arrst_get(form->sel_path, i, DSelect);
        if (nsel->dlayout == form->sel.dlayout)
        {
            *nsel = form->sel;
            while (arrst_size(form->sel_path, DSelect) > i + 1)
                arrst_delete(form->sel_path, i + 1, NULL, DSelect);
            return;
        }
    }
}

/*---------------------------------------------------------------------------*/

void dform_insert_col(DForm *form, Panel *inspect, const DSelect *sel, const uint32_t col_id)
{
    uint32_t i, n;
    cassert_no_null(form);
    cassert_no_null(sel);
    flayout_insert_col(sel->flayout, col_id);
    layout_insert_col(sel->glayout, col_id);
    dlayout_insert_col(sel->dlayout, col_id);

    n = layout_nrows(sel->glayout);
    cassert(n == flayout_nrows(sel->flayout));
    cassert(n == dlayout_nrows(sel->dlayout));
    for (i = 0; i < n; ++i)
    {
        Cell *cell = layout_cell(sel->glayout, col_id, i);
        cell_force_size(cell, i_EMPTY_CELL_WIDTH, i_EMPTY_CELL_HEIGHT);
        i_cell_empty_name(sel->flayout, col_id, i);
    }

    dform_compose(form);
    i_need_save(form, TRUE);
    form->sel = *sel;
    form->sel.col = col_id;
    i_sel_path_truncate(form);
    inspect_set(inspect, form);
}

/*---------------------------------------------------------------------------*/

void dform_insert_row(DForm *form, Panel *inspect, const DSelect *sel, const uint32_t row_id)
{
    uint32_t i, n;
    cassert_no_null(form);
    cassert_no_null(sel);
    flayout_insert_row(sel->flayout, row_id);
    layout_insert_row(sel->glayout, row_id);
    dlayout_insert_row(sel->dlayout, row_id);

    n = layout_ncols(sel->glayout);
    cassert(n == flayout_ncols(sel->flayout));
    cassert(n == dlayout_ncols(sel->dlayout));
    for (i = 0; i < n; ++i)
    {
        Cell *cell = layout_cell(sel->glayout, i, row_id);
        cell_force_size(cell, i_EMPTY_CELL_WIDTH, i_EMPTY_CELL_HEIGHT);
        i_cell_empty_name(sel->flayout, i, row_id);
    }

    dform_compose(form);
    i_need_save(form, TRUE);
    form->sel = *sel;
    form->sel.row = row_id;
    i_sel_path_truncate(form);
    inspect_set(inspect, form);
}

/*---------------------------------------------------------------------------*/

void dform_remove_col(DForm *form, Panel *inspect, const DSelect *sel, const uint32_t col_id)
{
    uint32_t n, col = col_id;
    cassert_no_null(form);
    cassert_no_null(sel);
    flayout_remove_col(sel->flayout, col_id);
    layout_remove_col(sel->glayout, col_id);
    dlayout_remove_col(sel->dlayout, col_id);
    n = layout_ncols(sel->glayout);
    cassert(n == flayout_ncols(sel->flayout));
    cassert(n == dlayout_ncols(sel->dlayout));
    cassert(n > 0);

    if (col_id == n)
        col = col_id - 1;

    dform_compose(form);
    i_need_save(form, TRUE);
    form->sel = *sel;
    form->sel.col = col;
    i_sel_path_truncate(form);
    inspect_set(inspect, form);
}

/*---------------------------------------------------------------------------*/

void dform_remove_row(DForm *form, Panel *inspect, const DSelect *sel, const uint32_t row_id)
{
    uint32_t n, row = row_id;
    cassert_no_null(form);
    cassert_no_null(sel);
    flayout_remove_row(sel->flayout, row_id);
    layout_remove_row(sel->glayout, row_id);
    dlayout_remove_row(sel->dlayout, row_id);
    n = layout_nrows(sel->glayout);
    cassert(n == flayout_nrows(sel->flayout));
    cassert(n == dlayout_nrows(sel->dlayout));
    cassert(n > 0);

    if (row_id == n)
        row = row_id - 1;

    dform_compose(form);
    i_need_save(form, TRUE);
    form->sel = *sel;
    form->sel.row = row;
    i_sel_path_truncate(form);
    inspect_set(inspect, form);
}

/*---------------------------------------------------------------------------*/

static FCell *i_sel_fcell(const DSelect *sel)
{
    cassert_no_null(sel);
    if (sel->flayout != NULL)
    {
        cassert_no_null(sel->glayout);
        cassert_no_null(sel->dlayout);
        if (sel->elem == ekLAYELEM_CELL)
        {
            return flayout_cell(sel->flayout, sel->col, sel->row);
        }
    }
    else
    {
        cassert(sel->glayout == NULL);
        cassert(sel->dlayout == NULL);
    }

    return NULL;
}

/*---------------------------------------------------------------------------*/

void dform_synchro_cell_image(DForm *form, const DSelect *sel, const Image *image, const char_t *imgname)
{
    FCell *cell = i_sel_fcell(sel);
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    i_need_save(form, TRUE);
    if (cell->type == ekCELL_TYPE_IMAGE)
    {
        ImageView *imgview = layout_get_imageview(sel->glayout, sel->col, sel->row);
        imageview_image(imgview, image);
        str_upd(&cell->widget.image->path, imgname);
    }
    else
    {
        cassert(FALSE);
    }
}

/*---------------------------------------------------------------------------*/

void dform_synchro_label(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Label *label = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_LABEL);
    i_need_save(form, TRUE);
    label = layout_get_label(sel->glayout, sel->col, sel->row);
    flabel_synchro(cell->widget.label, label);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_button(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Button *button = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_BUTTON);
    i_need_save(form, TRUE);
    button = layout_get_button(sel->glayout, sel->col, sel->row);
    fbutton_synchro(cell->widget.button, button);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_check(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Button *button = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_CHECK);
    i_need_save(form, TRUE);
    button = layout_get_button(sel->glayout, sel->col, sel->row);
    fcheck_synchro(cell->widget.check, button);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_radio(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Button *button = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_RADIO);
    i_need_save(form, TRUE);
    button = layout_get_button(sel->glayout, sel->col, sel->row);
    fradio_synchro(cell->widget.radio, button);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_tool(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Button *button = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_TOOL);
    i_need_save(form, TRUE);
    button = layout_get_button(sel->glayout, sel->col, sel->row);
    ftool_synchro(cell->widget.tool, button, NULL);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_popup(DForm *form, const DSelect *sel, const char_t *resource_path)
{
    FCell *cell = i_sel_fcell(sel);
    PopUp *popup = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_POPUP);
    i_need_save(form, TRUE);
    popup = layout_get_popup(sel->glayout, sel->col, sel->row);
    fpopup_synchro(cell->widget.popup, popup, resource_path);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_edit(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Edit *edit = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_EDIT);
    i_need_save(form, TRUE);
    edit = layout_get_edit(sel->glayout, sel->col, sel->row);
    fedit_synchro(cell->widget.edit, edit);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_combo(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Combo *combo = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_COMBO);
    i_need_save(form, TRUE);
    combo = layout_get_combo(sel->glayout, sel->col, sel->row);
    fcombo_synchro(cell->widget.combo, combo);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_tabs(DForm *form, const DSelect *sel, const char_t *resource_path)
{
    FCell *cell = i_sel_fcell(sel);
    Tabs *tabs = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_TABS);
    i_need_save(form, TRUE);
    tabs = layout_get_tabs(sel->glayout, sel->col, sel->row);
    ftabs_synchro(cell->widget.tabs, tabs, resource_path);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_listbox(DForm *form, const DSelect *sel, const char_t *resource_path)
{
    FCell *cell = i_sel_fcell(sel);
    ListBox *listbox = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_LISTBOX);
    i_need_save(form, TRUE);
    listbox = layout_get_listbox(sel->glayout, sel->col, sel->row);
    flistbox_synchro(cell->widget.listbox, listbox, resource_path);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_slider(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Slider *slider = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_SLIDER);
    i_need_save(form, TRUE);
    slider = layout_get_slider(sel->glayout, sel->col, sel->row);
    fslider_synchro(cell->widget.slider, slider);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_vslider(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Slider *slider = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_VSLIDER);
    i_need_save(form, TRUE);
    slider = layout_get_slider(sel->glayout, sel->col, sel->row);
    fvslider_synchro(cell->widget.vslider, slider);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_progress(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Progress *progress = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_PROGRESS);
    i_need_save(form, TRUE);
    progress = layout_get_progress(sel->glayout, sel->col, sel->row);
    fprogress_synchro(cell->widget.progress, progress);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_view(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    View *view = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_VIEW);
    i_need_save(form, TRUE);
    view = layout_get_view(sel->glayout, sel->col, sel->row);
    fview_synchro(cell->widget.view, view);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_sview(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    View *view = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_SCROLL_VIEW);
    i_need_save(form, TRUE);
    view = layout_get_view(sel->glayout, sel->col, sel->row);
    fsview_synchro(cell->widget.sview, view);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_textview(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    TextView *view = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_TEXT);
    i_need_save(form, TRUE);
    view = layout_get_textview(sel->glayout, sel->col, sel->row);
    ftext_synchro(cell->widget.text, view);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_imageview(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    ImageView *view = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_IMAGE);
    i_need_save(form, TRUE);
    view = layout_get_imageview(sel->glayout, sel->col, sel->row);
    fimage_synchro(cell->widget.image, view, NULL);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_table(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    TableView *view = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_TABLEVIEW);
    i_need_save(form, TRUE);
    view = layout_get_tableview(sel->glayout, sel->col, sel->row);
    ftable_synchro(cell->widget.table, view);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_date(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    DateView *view = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_DATEVIEW);
    i_need_save(form, TRUE);
    view = layout_get_dateview(sel->glayout, sel->col, sel->row);
    fdate_synchro(cell->widget.date, view);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_panel(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Panel *panel = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_PANEL);
    i_need_save(form, TRUE);
    panel = layout_get_panel(sel->glayout, sel->col, sel->row);
    fpanel_synchro(cell->widget.panel, panel);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_hline(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Line *line = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_HLINE);
    i_need_save(form, TRUE);
    line = layout_get_line(sel->glayout, sel->col, sel->row);
    fhline_synchro(cell->widget.hline, line);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_vline(DForm *form, const DSelect *sel)
{
    FCell *cell = i_sel_fcell(sel);
    Line *line = NULL;
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(cell);
    cassert(cell->type == ekCELL_TYPE_VLINE);
    i_need_save(form, TRUE);
    line = layout_get_line(sel->glayout, sel->col, sel->row);
    fvline_synchro(cell->widget.vline, line);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_layout(DForm *form, const DSelect *sel)
{
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(sel->flayout);
    i_need_save(form, TRUE);
    flayout_synchro(sel->flayout, sel->glayout);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_col(DForm *form, const DSelect *sel, const FColumn *fcol, const uint32_t col)
{
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_unref(flayout_column(cast(sel->flayout, FLayout), col) == fcol, fcol);
    i_need_save(form, TRUE);
    flayout_col_synchro(sel->flayout, sel->glayout, col);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_row(DForm *form, const DSelect *sel, const FRow *frow, const uint32_t row)
{
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_no_null(frow);
    cassert_unref(flayout_row(cast(sel->flayout, FLayout), row) == frow, frow);
    i_need_save(form, TRUE);
    flayout_row_synchro(sel->flayout, sel->glayout, row);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_cols_expand(DForm *form, const DSelect *sel)
{
    cassert_no_null(form);
    cassert_no_null(sel);
    i_need_save(form, TRUE);
    flayout_cols_expand(sel->flayout, sel->glayout);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_rows_expand(DForm *form, const DSelect *sel)
{
    cassert_no_null(form);
    cassert_no_null(sel);
    i_need_save(form, TRUE);
    flayout_rows_expand(sel->flayout, sel->glayout);
}

/*---------------------------------------------------------------------------*/

void dform_synchro_cell(DForm *form, const DSelect *sel, const FCell *fcell, const uint32_t col, const uint32_t row)
{
    cassert_no_null(form);
    cassert_no_null(sel);
    cassert_unref(flayout_cell(cast(sel->flayout, FLayout), col, row) == fcell, fcell);
    i_need_save(form, TRUE);
    flayout_cell_synchro(sel->flayout, sel->glayout, col, row);
}

/*---------------------------------------------------------------------------*/

FCell *dform_sel_fcell(const DSelect *sel)
{
    return i_sel_fcell(sel);
}

/*---------------------------------------------------------------------------*/

void dform_draw(const DForm *form, const widget_t swidget, const Font *default_font, const Font *bold_font, const cmode_t cmode, const DColors *colors, const char_t *form_name, const bool_t focus, DCtx *ctx)
{
    cassert_no_null(form);
    const DSelect *colrow = NULL;
    cassert_no_null(form->fform);

    /* Layout node selected (main or sublayout): Highlight the (col, row) of its child cell in the selection path */
    if (form->sel.flayout != NULL)
    {
        const DLayout *dlayout = NULL;
        if (form->sel.elem == ekLAYELEM_CELL)
        {
            /* NULL if the cell doesn't contain a sublayout (own or embedded) */
            const DCell *dcell = dlayout_cell(form->sel.dlayout, form->sel.col, form->sel.row);
            cassert_no_null(dcell);
            dlayout = dcell->sublayout;
        }
        else
        {
            dlayout = form->sel.dlayout;
        }

        if (dlayout != NULL)
        {
            arrst_foreach_const(nsel, form->sel_path, DSelect)
                if (nsel->dlayout == dlayout && nsel->elem == ekLAYELEM_CELL)
                    colrow = nsel;
            arrst_end()
        }
    }

    dlayout_draw(form->dlayout, form->fform->layout, form->embeds, form->glayout, &form->hover, &form->sel, colrow, swidget, default_font, bold_font, cmode, colors, form_name, focus, ctx);
}

/*---------------------------------------------------------------------------*/

static const FCell *i_parent_cell(const FLayout *flayout, const FLayout *sublayout)
{
    cassert_no_null(flayout);
    arrst_foreach_const(fcell, flayout->cells, FCell)
        if (fcell->type == ekCELL_TYPE_LAYOUT)
        {
            const FCell *pcell = NULL;
            if (fcell->widget.layout == sublayout)
                return fcell;

            pcell = i_parent_cell(fcell->widget.layout, sublayout);
            if (pcell != NULL)
                return pcell;
        }
    arrst_end()
    return NULL;
}

/*---------------------------------------------------------------------------*/

void dform_cell_name(const DForm *form, FCell *fcell, const char_t *name)
{
    cassert_no_null(fcell);
    /* Same name: An automatic name doesn't become a user name */
    if (str_equ(fcell->name, name) == TRUE)
        return;

    if (str_empty_c(name) == TRUE)
    {
        /* Empty name: Back to automatic naming */
        fcell->user_name = FALSE;
        i_cell_autoname(form, fcell);
    }
    else
    {
        fcell->user_name = TRUE;
        str_upd(&fcell->name, name);
    }
}

/*---------------------------------------------------------------------------*/

static void i_path_prefix(String **path, const FCell *fcell)
{
    String *npath = NULL;
    cassert_no_null(path);
    cassert_no_null(fcell);
    npath = str_printf("%s.%s", tc(fcell->name), tc(*path));
    str_destroy(path);
    *path = npath;
}

/*---------------------------------------------------------------------------*/

/* Empty cells are skipped at runtime, so they never clash */
static bool_t i_own_dup(const FLayout *flayout, const char_t *name, const FCell *except, String **path)
{
    cassert_no_null(flayout);
    cassert_no_null(path);
    arrst_foreach_const(fcell, flayout->cells, FCell)
        if (fcell != except && fcell->type != ekCELL_TYPE_EMPTY && str_equ(fcell->name, name) == TRUE)
        {
            *path = str_c(name);
            return TRUE;
        }

        if (fcell->type == ekCELL_TYPE_LAYOUT)
        {
            if (i_own_dup(fcell->widget.layout, name, except, path) == TRUE)
            {
                i_path_prefix(path, fcell);
                return TRUE;
            }
        }
    arrst_end()
    return FALSE;
}

/*---------------------------------------------------------------------------*/

/* Same order as the runtime search: Own cells first, then the embedded layouts */
static bool_t i_embed_dup(const FLayout *flayout, const FEmbeds *embeds, const char_t *name, String **path)
{
    cassert_no_null(flayout);
    arrst_foreach_const(fcell, flayout->cells, FCell)
        const FLayout *sublayout = i_sublayout(embeds, fcell);
        if (sublayout != NULL)
        {
            bool_t dup = FALSE;
            if (fcell->type == ekCELL_TYPE_EMBED)
                dup = i_own_dup(sublayout, name, NULL, path);

            if (dup == FALSE)
                dup = i_embed_dup(sublayout, embeds, name, path);

            if (dup == TRUE)
            {
                i_path_prefix(path, fcell);
                return TRUE;
            }
        }
    arrst_end()
    return FALSE;
}

/*---------------------------------------------------------------------------*/

/* 'path' (optional) is the location of the first cell with the same name */
bool_t dform_cell_name_dup(const DForm *form, const FCell *fcell, String **path)
{
    String *dpath = NULL;
    bool_t dup = FALSE;
    cassert_no_null(form);
    cassert_no_null(form->fform);
    cassert_no_null(fcell);
    if (fcell->type == ekCELL_TYPE_EMPTY)
        return FALSE;

    dup = i_own_dup(form->fform->layout, tc(fcell->name), fcell, &dpath);

    /* The other cell is directly in main layout */
    if (dup == TRUE && str_equ(dpath, tc(fcell->name)) == TRUE)
    {
        str_destroy(&dpath);
        dpath = str_printf("%s (%s)", tc(fcell->name), gui_text(TEXT_MAIN_LAYOUT));
    }

    if (dup == FALSE)
        dup = i_embed_dup(form->fform->layout, form->embeds, tc(fcell->name), &dpath);

    if (dup == TRUE && path != NULL)
        *path = dpath;
    else
        str_destopt(&dpath);

    return dup;
}

/*---------------------------------------------------------------------------*/

color_t dform_dup_color(void)
{
    return gui_alt_color(color_rgb(200, 0, 0), color_rgb(255, 100, 100));
}

/*---------------------------------------------------------------------------*/

const char_t *dform_layout_name(const DForm *form, const FLayout *flayout)
{
    cassert_no_null(form);
    cassert_no_null(form->fform);
    if (flayout != form->fform->layout)
    {
        const FCell *pcell = i_parent_cell(form->fform->layout, flayout);
        cassert_no_null(pcell);
        return tc(pcell->name);
    }
    else
    {
        return gui_text(TEXT_MAIN_LAYOUT);
    }
}

/*---------------------------------------------------------------------------*/

/*
 * Object inspector: one row per object.
 * - Row 0: Main layout (sel_path[0])
 * - Row k (k >= 1): Cell (widget or sublayout) selected in sel_path[k - 1]
 * Only the last sel_path element can be a non-cell (margin) selection.
 */
static const DSelect *i_inspect_cellsel(const DForm *form, const uint32_t row)
{
    const DSelect *sel = NULL;
    cassert_no_null(form);
    cassert(row > 0);
    sel = arrst_get_const(form->sel_path, row - 1, DSelect);
    cassert_no_null(sel);
    cassert(sel->elem == ekLAYELEM_CELL);
    return sel;
}

/*---------------------------------------------------------------------------*/

static const char_t *i_layout_type_text(const FLayout *flayout)
{
    uint32_t ncols = flayout_ncols(flayout);
    uint32_t nrows = flayout_nrows(flayout);
    if (ncols == 1 && nrows == 1)
        return gui_text(TEXT_SINGLE_LAYOUT);
    else if (ncols == 1)
        return gui_text(TEXT_VERT_LAYOUT);
    else if (nrows == 1)
        return gui_text(TEXT_HORZ_LAYOUT);
    else
        return gui_text(TEXT_GRID_LAYOUT);
}

/*---------------------------------------------------------------------------*/

static const Image *i_layout_icon(const FLayout *flayout)
{
    uint32_t ncols = flayout_ncols(flayout);
    uint32_t nrows = flayout_nrows(flayout);
    if (ncols == 1 && nrows == 1)
        return gui_image(SLAYOUT16_PNG);
    else if (ncols == 1)
        return gui_image(VLAYOUT16_PNG);
    else if (nrows == 1)
        return gui_image(HLAYOUT16_PNG);
    else
        return gui_image(GLAYOUT16_PNG);
}

/*---------------------------------------------------------------------------*/

uint32_t dform_selpath_size(const DForm *form)
{
    uint32_t n = 0;
    cassert_no_null(form);
    n = arrst_size(form->sel_path, DSelect);
    if (n > 0)
    {
        const DSelect *last = arrst_last_const(form->sel_path, DSelect);
        cassert(last->dlayout != NULL);
        /* Main layout + one row per selected cell */
        if (last->elem == ekLAYELEM_CELL)
            return n + 1;
        else
            return n;
    }

    return 0;
}

/*---------------------------------------------------------------------------*/

const char_t *dform_cell_type(const celltype_t type)
{
    switch (type)
    {
    case ekCELL_TYPE_EMPTY:
        return gui_text(TEXT_CELL_EMPTY);
    case ekCELL_TYPE_LABEL:
        return gui_text(TEXT_CELL_LABEL);
    case ekCELL_TYPE_BUTTON:
        return gui_text(TEXT_CELL_BUTTON);
    case ekCELL_TYPE_CHECK:
        return gui_text(TEXT_CELL_CHECK);
    case ekCELL_TYPE_RADIO:
        return gui_text(TEXT_CELL_RADIO);
    case ekCELL_TYPE_TOOL:
        return gui_text(TEXT_CELL_TOOL);
    case ekCELL_TYPE_POPUP:
        return gui_text(TEXT_CELL_POPUP);
    case ekCELL_TYPE_EDIT:
        return gui_text(TEXT_CELL_EDIT);
    case ekCELL_TYPE_COMBO:
        return gui_text(TEXT_CELL_COMBO);
    case ekCELL_TYPE_TABS:
        return gui_text(TEXT_CELL_TABS);
    case ekCELL_TYPE_LISTBOX:
        return gui_text(TEXT_CELL_LISTBOX);
    case ekCELL_TYPE_SLIDER:
        return gui_text(TEXT_CELL_SLIDER);
    case ekCELL_TYPE_VSLIDER:
        return gui_text(TEXT_CELL_VSLIDER);
    case ekCELL_TYPE_PROGRESS:
        return gui_text(TEXT_CELL_PROGRESS);
    case ekCELL_TYPE_VIEW:
        return gui_text(TEXT_CELL_VIEW);
    case ekCELL_TYPE_SCROLL_VIEW:
        return gui_text(TEXT_CELL_SVIEW);
    case ekCELL_TYPE_TEXT:
        return gui_text(TEXT_CELL_TEXT);
    case ekCELL_TYPE_IMAGE:
        return gui_text(TEXT_CELL_IMAGE);
    case ekCELL_TYPE_TABLEVIEW:
        return gui_text(TEXT_CELL_TABLE);
    case ekCELL_TYPE_DATEVIEW:
        return gui_text(TEXT_CELL_DATEVIEW);
    case ekCELL_TYPE_PANEL:
        return gui_text(TEXT_CELL_PANEL);
    case ekCELL_TYPE_HLINE:
        return gui_text(TEXT_CELL_HLINE);
    case ekCELL_TYPE_VLINE:
        return gui_text(TEXT_CELL_VLINE);
    case ekCELL_TYPE_LAYOUT:
        return gui_text(TEXT_CELL_LAYOUT);
    case ekCELL_TYPE_EMBED:
        return gui_text(TEXT_CELL_EMBED);
    default:
        cassert_default(type);
    }

    return "";
}

/*---------------------------------------------------------------------------*/

const Image *dform_cell_icon(const celltype_t type)
{
    switch (type)
    {
    case ekCELL_TYPE_EMPTY:
        return NULL;
    case ekCELL_TYPE_LABEL:
        return gui_image(LABEL16_PNG);
    case ekCELL_TYPE_BUTTON:
        return gui_image(PUSHBUT16_PNG);
    case ekCELL_TYPE_CHECK:
        return gui_image(CHECBUT16_PNG);
    case ekCELL_TYPE_RADIO:
        return gui_image(RADBUT16_PNG);
    case ekCELL_TYPE_TOOL:
        return gui_image(TOOLBUT16_PNG);
    case ekCELL_TYPE_POPUP:
        return gui_image(POPUP16_PNG);
    case ekCELL_TYPE_EDIT:
        return gui_image(EDITBOX16_PNG);
    case ekCELL_TYPE_COMBO:
        return gui_image(COMBOBOX16_PNG);
    case ekCELL_TYPE_TABS:
        return gui_image(TABS16_PNG);
    case ekCELL_TYPE_LISTBOX:
        return gui_image(LISTVIEW16_PNG);
    case ekCELL_TYPE_SLIDER:
        return gui_image(HORSLIDER16_PNG);
    case ekCELL_TYPE_VSLIDER:
        return gui_image(VERSLIDER16_PNG);
    case ekCELL_TYPE_PROGRESS:
        return gui_image(PROGRESSBAR16_PNG);
    case ekCELL_TYPE_VIEW:
        return gui_image(VIEW16_PNG);
    case ekCELL_TYPE_SCROLL_VIEW:
        return gui_image(SVIEW16_PNG);
    case ekCELL_TYPE_TEXT:
        return gui_image(TEXTVIEW16_PNG);
    case ekCELL_TYPE_IMAGE:
        return gui_image(IMAGEVIEW16_PNG);
    case ekCELL_TYPE_TABLEVIEW:
        return gui_image(TABLEVIEW16_PNG);
    case ekCELL_TYPE_DATEVIEW:
        return gui_image(DATEVIEW16_PNG);
    case ekCELL_TYPE_PANEL:
        return gui_image(PANEL16_PNG);
    case ekCELL_TYPE_HLINE:
        return gui_image(HLINE16_PNG);
    case ekCELL_TYPE_VLINE:
        return gui_image(VLINE16_PNG);
    case ekCELL_TYPE_LAYOUT:
        return gui_image(LCELL16_PNG);
    case ekCELL_TYPE_EMBED:
        return gui_image(ELAYOUT16_PNG);
    default:
        cassert_default(type);
    }

    return NULL;
}

/*---------------------------------------------------------------------------*/

const char_t *dform_selpath_caption(const DForm *form, const uint32_t col, const uint32_t row)
{
    cassert_no_null(form);
    cassert(col <= 1);

    /* Main layout */
    if (row == 0)
    {
        if (col == 0)
            return gui_text(TEXT_MAIN_LAYOUT);
        else
            return i_layout_type_text(form->fform->layout);
    }
    /* Cell: widget or sublayout */
    else
    {
        const FCell *cell = i_sel_fcell(i_inspect_cellsel(form, row));
        if (col == 0)
            return tc(cell->name);
        else if (cell->type == ekCELL_TYPE_LAYOUT)
            return i_layout_type_text(cell->widget.layout);
        else
            return dform_cell_type(cell->type);
    }
}

/*---------------------------------------------------------------------------*/

color_t dform_selpath_color(const DForm *form, const uint32_t col, const uint32_t row)
{
    cassert_no_null(form);
    if (col == 0 && row > 0)
    {
        const DSelect *sel = i_inspect_cellsel(form, row);
        const FCell *cell = i_sel_fcell(sel);
        if (i_sel_in_embed(form->sel_path, sel) == FALSE && dform_cell_name_dup(form, cell, NULL) == TRUE)
            return dform_dup_color();
    }

    return kCOLOR_DEFAULT;
}

/*---------------------------------------------------------------------------*/

const Image *dform_selpath_icon(const DForm *form, const uint32_t col, const uint32_t row)
{
    cassert_no_null(form);
    cassert(col <= 1);
    if (col == 0)
    {
        /* Main layout */
        if (row == 0)
        {
            return i_layout_icon(form->fform->layout);
        }
        /* Cell: widget or sublayout */
        else
        {
            const FCell *cell = i_sel_fcell(i_inspect_cellsel(form, row));
            if (cell->type == ekCELL_TYPE_LAYOUT)
                return i_layout_icon(cell->widget.layout);
            else
                return dform_cell_icon(cell->type);
        }
    }

    return NULL;
}

/*---------------------------------------------------------------------------*/

void dform_inspect_select(DForm *form, Panel *propedit, const uint32_t row)
{
    cassert_no_null(form);

    /* Main layout */
    if (row == 0)
    {
        DSelect laysel = *arrst_first_const(form->sel_path, DSelect);
        cassert(laysel.flayout == form->fform->layout);
        if (laysel.elem == ekLAYELEM_CELL)
            laysel.elem = ekLAYELEM_LAYOUT;
        form->sel = laysel;
        i_propedit_set(form, propedit, &laysel);
    }
    /* Cell: widget or sublayout */
    else
    {
        const DSelect *cellsel = i_inspect_cellsel(form, row);
        form->sel = *cellsel;
        i_propedit_set(form, propedit, cellsel);
    }
}

/*---------------------------------------------------------------------------*/
/* Unify with 'dialogs' code */
static void i_center_window(const Window *parent, Window *window)
{
    V2Df p1 = window_get_origin(parent);
    S2Df s1 = window_get_size(parent);
    S2Df s2 = window_get_size(window);
    V2Df p2;
    p2.x = p1.x + (s1.width - s2.width) / 2;
    p2.y = p1.y + (s1.height - s2.height) / 2;
    window_origin(window, p2);
}

/*---------------------------------------------------------------------------*/

void dform_set_need_save(DForm *form)
{
    i_need_save(form, TRUE);
}

/*---------------------------------------------------------------------------*/

/* The form has changes not yet registered in the undo stack */
bool_t dform_is_changed(const DForm *form)
{
    const UndoFrame *frame = NULL;
    cassert_no_null(form);
    frame = arrst_get_const(form->undo_stack, form->undo_pos, UndoFrame);
    return !dbind_equ(form->fform, frame->fform, FForm);
}

/*---------------------------------------------------------------------------*/

void dform_update_sel(DForm *form, const DSelect *sel)
{
    cassert_no_null(form);
    cassert_no_null(sel);
    form->sel = *sel;
}

/*---------------------------------------------------------------------------*/

void dform_simulate(DForm *form, const char_t *form_name, Window *window)
{
    cassert_no_null(form);
    if (form->window != NULL)
    {
        String *name = str_printf("%s - %s", gui_text(TEXT_FORM), form_name);
        i_center_window(window, form->window);
        window_title(form->window, tc(name));
        window_modal(form->window, window);
        str_destroy(&name);
    }
}

/*---------------------------------------------------------------------------*/

void dform_simulate_resizable(DForm *form, const char_t *form_name, Window *window)
{
    Window *rwindow = window_create(ekWINDOW_TITLE | ekWINDOW_RESIZE | ekWINDOW_CLOSE | ekWINDOW_MAX);
    Panel *panel = panel_create();
    Layout *layout = NULL;
    const char_t *resource_path = NULL;
    String *name = str_printf("%s - %s", gui_text(TEXT_FORM), form_name);
    cassert_no_null(form);
    cassert_no_null(form->fform);
    resource_path = designer_folder_path(form->app);
    layout = flayout_to_gui(form->fform->layout, form->embeds, resource_path, i_EMPTY_CELL_WIDTH, i_EMPTY_CELL_HEIGHT);
    panel_layout(panel, layout);
    window_panel(rwindow, panel);
    i_center_window(window, rwindow);
    window_title(rwindow, tc(name));
    window_modal(rwindow, window);
    window_destroy(&rwindow);
    str_destroy(&name);
}
