/* Designer layout */

#include "dlayout.h"
#include "imgproc.h"
#include "res_designer.h"
#include <nflib/nflib.h>
#include <nflib/flayout.h>
#include <nflib/fembeds.h>
#include <gui/gui.h>
#include <gui/button.h>
#include <gui/label.h>
#include <gui/layout.h>
#include <gui/layouth.h>
#include <gui/listbox.h>
#include <gui/tableviewh.h>
#include <gui/edit.h>
#include <gui/cell.h>
#include <gui/dateview.h>
#include <gui/popup.h>
#include <gui/drawctrl.inl>
#include <draw2d/color.h>
#include <draw2d/dctx.h>
#include <draw2d/draw.h>
#include <draw2d/drawg.h>
#include <draw2d/font.h>
#include <draw2d/image.h>
#include <geom2d/r2d.h>
#include <geom2d/v2d.h>
#include <geom2d/t2d.h>
#include <core/arrpt.h>
#include <core/date.h>
#include <core/arrst.h>
#include <core/heap.h>
#include <core/strings.h>
#include <osbs/btime.h>
#include <sewer/bmath.h>
#include <sewer/bmem.h>
#include <sewer/bstd.h>
#include <sewer/cassert.h>
#include <sewer/ptr.h>
#include <sewer/unicode.h>

/*---------------------------------------------------------------------------*/

void dlayout_global_init(void)
{
}

/*---------------------------------------------------------------------------*/

static void i_destroy_image(Image **image)
{
    cassert_no_null(image);
    if (*image != NULL)
        image_destroy(image);
}

/*---------------------------------------------------------------------------*/

static void i_remove_cell(DCell *cell)
{
    cassert_no_null(cell);
    if (cell->sublayout != NULL)
        dlayout_destroy(&cell->sublayout);
    arrpt_destopt(&cell->nimages, i_destroy_image, Image);
    arrpt_destopt(&cell->simages, i_destroy_image, Image);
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

DLayout *dlayout_from_flayout(const FLayout *flayout, const FEmbeds *embeds, const char_t *resource_path, const DColors *colors)
{
    DLayout *layout = heap_new(DLayout);
    uint32_t i, ncols = flayout_ncols(flayout);
    uint32_t j, nrows = flayout_nrows(flayout);
    DCell *dcell = NULL;
    cassert_no_null(flayout);
    layout->cols = arrst_create(DColumn);
    layout->rows = arrst_create(DRow);
    layout->cells = arrst_create(DCell);
    arrst_new_n0(layout->cols, ncols, DColumn);
    arrst_new_n0(layout->rows, nrows, DRow);
    arrst_new_n0(layout->cells, ncols * nrows, DCell);
    dcell = arrst_all(layout->cells, DCell);
    for (j = 0; j < nrows; ++j)
    {
        for (i = 0; i < ncols; ++i)
        {
            const FCell *fcell = flayout_ccell(flayout, i, j);
            if (fcell->type == ekCELL_TYPE_TOOL)
            {
                Image *image = NULL;
                if (str_empty(fcell->widget.tool->path) == FALSE)
                {
                    String *path = str_printf("%s%s", resource_path, tc(fcell->widget.tool->path));
                    image = image_from_file(tc(path), NULL);
                    str_destroy(&path);
                }

                if (image != NULL)
                {
                    dlayout_set_image(layout, image, i, j, colors);
                    image_destroy(&image);
                }
                else
                {
                    dlayout_set_image(layout, nflib_default_icon(), i, j, colors);
                }
            }
            else if (fcell->type == ekCELL_TYPE_IMAGE)
            {
                Image *image = NULL;
                if (str_empty(fcell->widget.image->path) == FALSE)
                {
                    String *path = str_printf("%s%s", resource_path, tc(fcell->widget.image->path));
                    image = image_from_file(tc(path), NULL);
                    str_destroy(&path);
                }

                if (image != NULL)
                {
                    dlayout_set_image(layout, image, i, j, colors);
                    image_destroy(&image);
                }
                else
                {
                    dlayout_set_image(layout, nflib_default_image(), i, j, colors);
                }
            }
            else if (fcell->type == ekCELL_TYPE_POPUP)
            {
                dlayout_synchro_elems(layout, i, j, fcell->widget.popup->elems, resource_path, colors);
            }
            else if (fcell->type == ekCELL_TYPE_TABS)
            {
                arrst_foreach_const(elem, fcell->widget.tabs->elems, FElem)
                    Image *image = NULL;
                    if (str_empty(elem->iconpath) == FALSE)
                    {
                        String *path = str_printf("%s%s", resource_path, tc(elem->iconpath));
                        image = image_from_file(tc(path), NULL);
                        str_destroy(&path);
                    }
                    dlayout_add_image(layout, image, i, j, colors);
                    ptr_destopt(image_destroy, &image, Image);
                arrst_end()
            }
            else if (fcell->type == ekCELL_TYPE_LISTBOX)
            {
                arrst_foreach_const(elem, fcell->widget.listbox->elems, FElem)
                    Image *image = NULL;
                    if (str_empty(elem->iconpath) == FALSE)
                    {
                        String *path = str_printf("%s%s", resource_path, tc(elem->iconpath));
                        image = image_from_file(tc(path), NULL);
                        str_destroy(&path);
                    }
                    dlayout_add_image(layout, image, i, j, colors);
                    ptr_destopt(image_destroy, &image, Image);
                arrst_end()
            }
            else if (fcell->type == ekCELL_TYPE_VIEW)
            {
                dlayout_set_image(layout, nflib_default_view(), i, j, colors);
            }
            else if (fcell->type == ekCELL_TYPE_SCROLL_VIEW)
            {
                dlayout_set_image(layout, nflib_default_view(), i, j, colors);
            }
            else
            {
                const FLayout *fsublayout = i_sublayout(embeds, fcell);
                if (fsublayout != NULL)
                    dcell->sublayout = dlayout_from_flayout(fsublayout, embeds, resource_path, colors);
            }

            dcell += 1;
        }
    }

    return layout;
}

/*---------------------------------------------------------------------------*/

static ___INLINE DCell *i_cell(DLayout *layout, const uint32_t col, const uint32_t row)
{
    uint32_t ncols = UINT32_MAX;
    uint32_t pos = UINT32_MAX;
    cassert_no_null(layout);
    ncols = arrst_size(layout->cols, DColumn);
    pos = row * ncols + col;
    return arrst_get(layout->cells, pos, DCell);
}

/*---------------------------------------------------------------------------*/

DCell *dlayout_cell(DLayout *layout, const uint32_t col, const uint32_t row)
{
    return i_cell(layout, col, row);
}

/*---------------------------------------------------------------------------*/

const DCell *dlayout_ccell(const DLayout *layout, const uint32_t col, const uint32_t row)
{
    return i_cell(cast(layout, DLayout), col, row);
}

/*---------------------------------------------------------------------------*/

void dlayout_destroy(DLayout **layout)
{
    cassert_no_null(layout);
    cassert_no_null(*layout);
    arrst_destroy(&(*layout)->cols, NULL, DColumn);
    arrst_destroy(&(*layout)->rows, NULL, DRow);
    arrst_destroy(&(*layout)->cells, i_remove_cell, DCell);
    heap_delete(layout, DLayout);
}

/*---------------------------------------------------------------------------*/

uint32_t dlayout_ncols(const DLayout *layout)
{
    cassert_no_null(layout);
    return arrst_size(layout->cols, DColumn);
}

/*---------------------------------------------------------------------------*/

uint32_t dlayout_nrows(const DLayout *layout)
{
    cassert_no_null(layout);
    return arrst_size(layout->rows, DRow);
}

/*---------------------------------------------------------------------------*/

void dlayout_insert_col(DLayout *layout, const uint32_t col)
{
    uint32_t ncols = 0, nrows = 0, i = 0;
    cassert_no_null(layout);
    ncols = arrst_size(layout->cols, DColumn);
    nrows = arrst_size(layout->rows, DRow);

    /* Insert and init (empty) the new cells */
    for (i = 0; i < nrows; ++i)
    {
        uint32_t inspos = ((ncols + 1) * i) + col;
        arrst_insert_n0(layout->cells, inspos, 1, DCell);
    }

    /* Add a new column */
    arrst_insert_n0(layout->cols, col, 1, DColumn);
}

/*---------------------------------------------------------------------------*/

void dlayout_remove_col(DLayout *layout, const uint32_t col)
{
    uint32_t ncols = 0, nrows = 0, i = 0;
    cassert_no_null(layout);
    cassert(arrst_size(layout->cols, DColumn) >= 1);
    cassert(col < arrst_size(layout->cols, DColumn));
    ncols = arrst_size(layout->cols, DColumn);
    nrows = arrst_size(layout->rows, DRow);

    /* Destroy the column cells */
    for (i = 0; i < nrows; ++i)
    {
        uint32_t delrow = nrows - i - 1;
        uint32_t delpos = (ncols * delrow) + col;
        arrst_delete(layout->cells, delpos, i_remove_cell, DCell);
    }

    /* Destroy the column */
    arrst_delete(layout->cols, col, NULL, DColumn);
}

/*---------------------------------------------------------------------------*/

void dlayout_insert_row(DLayout *layout, const uint32_t row)
{
    uint32_t ncols = 0;
    uint32_t inspos = 0;
    cassert_no_null(layout);
    ncols = arrst_size(layout->cols, DColumn);
    /* Cells insert position */
    inspos = row * ncols;
    /* Cells array is in row-major order. All row cells are together in memory */
    arrst_insert_n0(layout->cells, inspos, ncols, DCell);
    /* Add a new row */
    arrst_insert_n0(layout->rows, row, 1, DRow);
}

/*---------------------------------------------------------------------------*/

void dlayout_remove_row(DLayout *layout, const uint32_t row)
{
    uint32_t i, ncols = 0;
    cassert_no_null(layout);
    cassert(arrst_size(layout->rows, DRow) >= 1);
    cassert(row < arrst_size(layout->rows, DRow));
    ncols = arrst_size(layout->cols, DColumn);

    /* Destroy the row cells */
    for (i = 0; i < ncols; ++i)
    {
        uint32_t delcol = ncols - i - 1;
        uint32_t delpos = (ncols * row) + delcol;
        arrst_delete(layout->cells, delpos, i_remove_cell, DCell);
    }

    /* Destroy the row */
    arrst_delete(layout->rows, row, NULL, DRow);
}

/*---------------------------------------------------------------------------*/

void dlayout_remove_cell(DLayout *layout, const uint32_t col, const uint32_t row)
{
    DCell *cell = i_cell(layout, col, row);
    cassert_no_null(cell);
    i_remove_cell(cell);
}

/*---------------------------------------------------------------------------*/

void dlayout_add_layout(DLayout *layout, DLayout *sublayout, const uint32_t col, const uint32_t row)
{
    DCell *cell = i_cell(layout, col, row);
    cassert_no_null(cell);
    cassert_no_null(sublayout);
    cassert(cell->sublayout == NULL);
    cell->sublayout = sublayout;
}

/*---------------------------------------------------------------------------*/

static void i_set_image(DLayout *layout, const Image *image, const uint32_t index, const uint32_t col, const uint32_t row, const DColors *colors)
{
    DCell *cell = i_cell(layout, col, row);
    uint32_t n = UINT32_MAX;
    Image *nimage = NULL;
    Image *simage = NULL;

    cassert_no_null(cell);
    cassert_no_null(colors);
    if (cell->nimages == NULL)
    {
        cassert(cell->simages == NULL);
        cell->nimages = arrpt_create(Image);
        cell->simages = arrpt_create(Image);
    }

    n = arrpt_size(cell->nimages, Image);
    cassert(n == arrpt_size(cell->simages, Image));
    if (image != NULL)
    {
        nimage = imgproc_binarize(image, colors->main, colors->back);
        simage = imgproc_binarize(image, colors->select, colors->back);
    }

    /* Change the current image */
    if (index < n)
    {
        Image **pnimage = arrpt_all(cell->nimages, Image);
        Image **psimage = arrpt_all(cell->simages, Image);
        if (pnimage[index] != NULL)
        {
            image_destroy(&pnimage[index]);
            image_destroy(&psimage[index]);
        }
        else
        {
            cassert(psimage[index] == NULL);
        }

        pnimage[index] = nimage;
        psimage[index] = simage;
    }
    /* Add image at the end */
    else
    {
        cassert(index == n || index == UINT32_MAX);
        arrpt_append(cell->nimages, nimage, Image);
        arrpt_append(cell->simages, simage, Image);
    }
}

/*---------------------------------------------------------------------------*/

void dlayout_set_image(DLayout *layout, const Image *image, const uint32_t col, const uint32_t row, const DColors *colors)
{
    i_set_image(layout, image, 0, col, row, colors);
}

/*---------------------------------------------------------------------------*/

void dlayout_add_image(DLayout *layout, const Image *image, const uint32_t col, const uint32_t row, const DColors *colors)
{
    i_set_image(layout, image, UINT32_MAX, col, row, colors);
}

/*---------------------------------------------------------------------------*/

void dlayout_del_image(DLayout *layout, const uint32_t index, const uint32_t col, const uint32_t row)
{
    DCell *cell = i_cell(layout, col, row);
    cassert_no_null(cell);
    arrpt_delete(cell->nimages, index, i_destroy_image, Image);
    arrpt_delete(cell->simages, index, i_destroy_image, Image);
}

/*---------------------------------------------------------------------------*/

void dlayout_clear_images(DLayout *layout, const uint32_t col, const uint32_t row)
{
    DCell *cell = i_cell(layout, col, row);
    cassert_no_null(cell);
    if (cell->nimages != NULL)
    {
        arrpt_clear(cell->nimages, i_destroy_image, Image);
        arrpt_clear(cell->simages, i_destroy_image, Image);
    }
    else
    {
        cassert(cell->simages == NULL);
    }
}

/*---------------------------------------------------------------------------*/

void dlayout_synchro_elems(DLayout *layout, const uint32_t col, const uint32_t row, const ArrSt(FElem) *elems, const char_t *resource_path, const DColors *colors)
{
    dlayout_clear_images(layout, col, row);
    arrst_foreach_const(elem, elems, FElem)
        Image *image = NULL;
        if (str_empty(elem->iconpath) == FALSE)
        {
            String *path = str_cpath("%s/%s", resource_path, tc(elem->iconpath));
            image = image_from_file(tc(path), NULL);
            str_destroy(&path);
        }

        dlayout_add_image(layout, image, col, row, colors);
        ptr_destopt(image_destroy, &image, Image);
    arrst_end()
}

/*---------------------------------------------------------------------------*/

void dlayout_synchro_visual(DLayout *layout, const Layout *glayout, const V2Df gorigin, const V2Df lorigin)
{
    DColumn *col = NULL;
    DRow *row = NULL;
    DCell *cell = NULL;
    uint32_t ncols, nrows, i, j;
    real32_t total_width = 0, total_height = 0;
    real32_t inner_width = 0, inner_height = 0;
    real32_t mtop = 0, mbottom = 0, mleft = 0, mright = 0;
    real32_t x = 0, y = 0;
    cassert_no_null(layout);
    col = arrst_all(layout->cols, DColumn);
    row = arrst_all(layout->rows, DRow);
    cell = arrst_all(layout->cells, DCell);
    ncols = arrst_size(layout->cols, DColumn);
    nrows = arrst_size(layout->rows, DRow);
    cassert(ncols == layout_ncols(glayout));
    cassert(nrows == layout_nrows(glayout));
    mtop = layout_get_margin_top(glayout);
    mbottom = layout_get_margin_bottom(glayout);
    mleft = layout_get_margin_left(glayout);
    mright = layout_get_margin_right(glayout);

    /* Compute the columns width and total layout widths */
    total_width = 0;
    inner_width = 0;
    for (i = 0; i < ncols; ++i)
    {
        col[i].width = layout_get_hsize(glayout, i);
        col[i].rect.pos.x = lorigin.x + mleft + inner_width;
        col[i].rect.pos.y = lorigin.y + mtop;
        col[i].rect.size.width = col[i].width;
        inner_width += col[i].width;

        if (i < ncols - 1)
            inner_width += layout_get_hmargin(glayout, i);
        else
            total_width = inner_width + mleft + mright;
    }

    /* Compute the rows height and total layout heights */
    total_height = 0;
    inner_height = 0;
    for (j = 0; j < nrows; ++j)
    {
        row[j].height = layout_get_vsize(glayout, j);
        row[j].rect.pos.x = lorigin.x + mleft;
        row[j].rect.pos.y = lorigin.y + mtop + inner_height;
        row[j].rect.size.height = row[j].height;
        inner_height += row[j].height;
        if (j < nrows - 1)
            inner_height += layout_get_vmargin(glayout, j);
        else
            total_height = inner_height + mtop + mbottom;
    }

    /* Global layout rectangle */
    layout->rect = r2df(lorigin.x, lorigin.y, total_width, total_height);

    /* Complete the columns and rows */
    for (i = 0; i < ncols; ++i)
        col[i].rect.size.height = total_height - mtop - mbottom;

    for (j = 0; j < nrows; ++j)
        row[j].rect.size.width = total_width - mleft - mright;

    /* Compute the vertical rectangles */
    layout->rect_left = r2df(lorigin.x, lorigin.y, mleft, total_height);
    x = lorigin.x + mleft;
    for (i = 0; i < ncols; ++i)
    {
        x += col[i].width;
        if (i < ncols - 1)
        {
            real32_t cmright = layout_get_hmargin(glayout, i);
            col[i].margin_rect = r2df(x, lorigin.y, cmright, total_height);
            x += cmright;
        }
        else
        {
            col[i].margin_rect = kR2D_ZEROf;
        }
    }
    layout->rect_right = r2df(x, lorigin.y, mright, total_height);

    /* Compute the horizontal rectangles */
    layout->rect_top = r2df(lorigin.x, lorigin.y, total_width, mtop);
    y = lorigin.y + mtop;
    for (j = 0; j < nrows; ++j)
    {
        y += row[j].height;
        if (j < nrows - 1)
        {
            real32_t cmbottom = layout_get_vmargin(glayout, j);
            row[j].margin_rect = r2df(lorigin.x, y, total_width, cmbottom);
            y += cmbottom;
        }
        else
        {
            row[j].margin_rect = kR2D_ZEROf;
        }
    }
    layout->rect_bottom = r2df(lorigin.x, y, total_width, mbottom);

    /*
     * Compute the cells rectangles.
     * Important! Cell origins come from NAppGUI in global coordinates (no sublayout coordinates)
     */
    {
        DCell *dcell = cell;
        y = lorigin.y + mtop;

        for (j = 0; j < nrows; ++j)
        {
            x = lorigin.x + mleft;
            for (i = 0; i < ncols; ++i)
            {
                const Cell *gcell = layout_cell(cast(glayout, Layout), i, j);
                real32_t hsize = cell_get_hsize(gcell);
                real32_t vsize = cell_get_vsize(gcell);
                real32_t cellx = gorigin.x + cell_get_origin_x(gcell);
                real32_t celly = gorigin.y + cell_get_origin_y(gcell);
                cassert(bmath_floorf(hsize) <= col[i].width);
                cassert(bmath_floorf(vsize) <= row[j].height);

                if (dcell->sublayout != NULL)
                {
                    Layout *subglayout = layout_get_layout(cast(glayout, Layout), i, j);
                    dlayout_synchro_visual(dcell->sublayout, subglayout, gorigin, v2df(cellx, celly));
                }

                dcell->rect = r2df(x, y, col[i].width, row[j].height);
                dcell->content_rect = r2df(cellx, celly, hsize, vsize);
                dcell += 1;

                x += col[i].width;
                if (i < ncols - 1)
                    x += layout_get_hmargin(glayout, i);
            }

            y += row[j].height;
            if (j < nrows - 1)
                y += layout_get_vmargin(glayout, j);
        }
    }
}

/*---------------------------------------------------------------------------*/

void dlayout_path_at_pos(const DLayout *dlayout, const FLayout *flayout, const FEmbeds *embeds, const Layout *glayout, const real32_t x, const real32_t y, ArrSt(DSelect) *path)
{
    cassert_no_null(dlayout);
    if (r2d_containsf(&dlayout->rect, x, y) == TRUE)
    {
        DSelect *sel = arrst_new(path, DSelect);
        sel->dlayout = cast(dlayout, DLayout);
        sel->flayout = cast(flayout, FLayout);
        sel->glayout = cast(glayout, Layout);

        if (r2d_containsf(&dlayout->rect_left, x, y) == TRUE)
        {
            sel->elem = ekLAYELEM_MARGIN_LEFT;
            sel->col = UINT32_MAX;
            sel->row = UINT32_MAX;
            return;
        }

        if (r2d_containsf(&dlayout->rect_top, x, y) == TRUE)
        {
            sel->elem = ekLAYELEM_MARGIN_TOP;
            sel->col = UINT32_MAX;
            sel->row = UINT32_MAX;
            return;
        }

        if (r2d_containsf(&dlayout->rect_right, x, y) == TRUE)
        {
            sel->elem = ekLAYELEM_MARGIN_RIGHT;
            sel->col = UINT32_MAX;
            sel->row = UINT32_MAX;
            return;
        }

        if (r2d_containsf(&dlayout->rect_bottom, x, y) == TRUE)
        {
            sel->elem = ekLAYELEM_MARGIN_BOTTOM;
            sel->col = UINT32_MAX;
            sel->row = UINT32_MAX;
            return;
        }

        arrst_foreach_const(col, dlayout->cols, DColumn)
            if (col_i < col_total - 1)
            {
                if (r2d_containsf(&col->margin_rect, x, y) == TRUE)
                {
                    sel->elem = ekLAYELEM_MARGIN_COLUMN;
                    sel->col = col_i;
                    sel->row = UINT32_MAX;
                    return;
                }
            }
        arrst_end()

        arrst_foreach_const(row, dlayout->rows, DRow)
            if (row_i < row_total - 1)
            {
                if (r2d_containsf(&row->margin_rect, x, y) == TRUE)
                {
                    sel->elem = ekLAYELEM_MARGIN_ROW;
                    sel->col = UINT32_MAX;
                    sel->row = row_i;
                    return;
                }
            }
        arrst_end()

        arrst_foreach_const(cell, dlayout->cells, DCell)
            if (r2d_containsf(&cell->rect, x, y) == TRUE)
            {
                uint32_t ncols = arrst_size(dlayout->cols, DColumn);
                sel->elem = ekLAYELEM_CELL;
                sel->col = cell_i % ncols;
                sel->row = cell_i / ncols;
                if (cell->sublayout != NULL)
                {
                    const FCell *fcell = flayout_ccell(flayout, sel->col, sel->row);
                    Layout *gsublayout = layout_get_layout(cast(glayout, Layout), sel->col, sel->row);
                    dlayout_path_at_pos(cell->sublayout, i_sublayout(embeds, fcell), embeds, gsublayout, x, y, path);
                }

                return;
            }
        arrst_end()
    }
}

/*---------------------------------------------------------------------------*/

static R2Df i_cell_rect(const DLayout *dlayout, const DSelect *sel)
{
    uint32_t ncols, pos;
    const DCell *cell = NULL;
    cassert_no_null(dlayout);
    cassert_no_null(sel);
    cassert(dlayout == sel->dlayout);
    cassert(sel->elem == ekLAYELEM_CELL);
    ncols = arrst_size(dlayout->cols, DColumn);
    pos = sel->row * ncols + sel->col;
    cell = arrst_get_const(dlayout->cells, pos, DCell);
    return cell->rect;
}

/*---------------------------------------------------------------------------*/

static R2Df i_get_rect(const DLayout *dlayout, const DSelect *sel)
{
    cassert_no_null(dlayout);
    cassert_no_null(sel);
    cassert(dlayout == sel->dlayout);
    switch (sel->elem)
    {
    case ekLAYELEM_MARGIN_LEFT:
        return dlayout->rect_left;

    case ekLAYELEM_MARGIN_TOP:
        return dlayout->rect_top;

    case ekLAYELEM_MARGIN_RIGHT:
        return dlayout->rect_right;

    case ekLAYELEM_MARGIN_BOTTOM:
        return dlayout->rect_bottom;

    case ekLAYELEM_MARGIN_COLUMN:
    {
        const DColumn *col = arrst_get_const(dlayout->cols, sel->col, DColumn);
        return col->margin_rect;
    }

    case ekLAYELEM_MARGIN_ROW:
    {
        const DRow *row = arrst_get_const(dlayout->rows, sel->row, DRow);
        return row->margin_rect;
    }

    case ekLAYELEM_LAYOUT:
        return dlayout->rect;

    case ekLAYELEM_CELL:
        return i_cell_rect(dlayout, sel);

    default:
        cassert_default(sel->elem);
    }

    return kR2D_ZEROf;
}

/*---------------------------------------------------------------------------*/

static bool_t i_is_cell_sel(const DSelect *sel, const DLayout *dlayout, const uint32_t col, const uint32_t row)
{
    cassert_no_null(sel);
    if (sel->dlayout != dlayout)
        return FALSE;
    if (sel->elem != ekLAYELEM_CELL)
        return FALSE;
    if (sel->col != col)
        return FALSE;
    if (sel->row != row)
        return FALSE;
    return TRUE;
}

/*---------------------------------------------------------------------------*/

static V2Df i_image_transform(T2Df *t2d, const scale_t scale, const R2Df *cell_rect, const real32_t img_width, const real32_t img_height)
{
    real32_t ratio_x = 1.f;
    real32_t ratio_y = 1.f;
    cassert_no_null(cell_rect);
    switch (scale)
    {
    case ekSCALE_NONE:
    case ekSCALE_FIT:
        ratio_x = 1.f;
        ratio_y = 1.f;
        break;

    case ekSCALE_AUTO:
        ratio_x = cell_rect->size.width / img_width;
        ratio_y = cell_rect->size.height / img_height;
        break;

    case ekSCALE_ASPECT:
        ratio_x = cell_rect->size.width / img_width;
        ratio_y = cell_rect->size.height / img_height;
        if (ratio_x < ratio_y)
            ratio_y = ratio_x;
        else
            ratio_x = ratio_y;
        break;

    default:
        cassert_default(scale);
    }

    {
        real32_t fimg_width = bmath_roundf(ratio_x * img_width);
        real32_t fimg_height = bmath_roundf(ratio_y * img_height);
        real32_t fx = bmath_floorf(.5f * (cell_rect->size.width - fimg_width));
        real32_t fy = bmath_floorf(.5f * (cell_rect->size.height - fimg_height));
        V2Df origin = v2df(-fx, -fy);
        t2d_movef(t2d, kT2D_IDENTf, fx + cell_rect->pos.x, fy + cell_rect->pos.y);
        t2d_scalef(t2d, t2d, ratio_x, ratio_y);
        return origin;
    }
}

/*---------------------------------------------------------------------------*/

static const Image *i_get_image(const DCell *cell, const uint32_t index, const bool_t sel)
{
    cassert_no_null(cell);
    if (sel == TRUE)
        return arrpt_get_const(cell->simages, index, Image);
    else
        return arrpt_get_const(cell->nimages, index, Image);
}

/*---------------------------------------------------------------------------*/

static void i_draw_arrow(DCtx *ctx, const real32_t x, const real32_t y, const real32_t width, const real32_t height)
{
    V2Df points[3];
    points[0].x = x + width - 5;
    points[0].y = y + height / 2 - 4;
    points[1].x = points[0].x - 8;
    points[1].y = points[0].y;
    points[2].x = (points[0].x + points[1].x) / 2;
    points[2].y = points[0].y + 6;
    draw_polygon(ctx, ekFILL, points, 3);
}

/*---------------------------------------------------------------------------*/

static void i_draw_grid(DCtx *ctx, const DColors *colors, const R2Df *rect)
{
    const real32_t sep = 10;
    uint32_t nc, nr, i, j;
    real32_t x, y;
    cassert_no_null(colors);
    cassert_no_null(rect);
    nc = (uint32_t)bmath_ceilf(rect->size.width / sep);
    nr = (uint32_t)bmath_ceilf(rect->size.height / sep);
    x = rect->pos.x;
    draw_fill_color(ctx, colors->main);
    for (i = 0; i < nc; ++i, x += sep)
    {
        y = rect->pos.y;
        for (j = 0; j < nr; ++j, y += sep)
            draw_circle(ctx, ekFILL, x, y, .5f);
    }
}

/*---------------------------------------------------------------------------*/

static void i_draw_frame(DCtx *ctx, const Font *font, const DColors *colors, const char_t *form_name, const R2Df *rect)
{
    const real32_t HEADER = 30;
    const real32_t EDGE = 10;
    color_t c[2];
    real32_t s[2] = {0, 1};
    cassert_no_null(colors);
    cassert_no_null(rect);
    c[0] = colors->title0;
    c[1] = colors->title1;
    draw_fill_color(ctx, c[1]);
    draw_rect(ctx, ekFILL, rect->pos.x - EDGE, rect->pos.y - 2, EDGE, rect->size.height + 4);
    draw_rect(ctx, ekFILL, rect->pos.x + rect->size.width, rect->pos.y - 2, EDGE, rect->size.height + 4);
    draw_rect(ctx, ekFILL, rect->pos.x - EDGE, rect->pos.y + rect->size.height, rect->size.width + EDGE * 2, EDGE);
    draw_fill_linear(ctx, c, s, 2, 0, rect->pos.y - HEADER, 0, rect->pos.y);
    draw_rect(ctx, ekFILL, rect->pos.x - EDGE, rect->pos.y - HEADER, rect->size.width + EDGE * 2, HEADER);
    draw_line_color(ctx, colors->main);
    draw_rect(ctx, ekSTROKE, rect->pos.x - EDGE, rect->pos.y - HEADER, rect->size.width + EDGE * 2, rect->size.height + HEADER + EDGE);

    /* Icon and title */
    {
        real32_t iwidth = (real32_t)image_width(colors->nap_icon);
        real32_t iheight = (real32_t)image_height(colors->nap_icon);
        real32_t xpos = rect->pos.x;
        real32_t ypos = rect->pos.y - iheight - 4;
        String *name = str_printf("%s - %s", gui_text(TEXT_FORM), form_name);
        draw_image(ctx, colors->nap_icon, xpos, ypos);
        draw_text_width(ctx, rect->size.width - (real32_t)iwidth - 5);
        draw_font(ctx, font);
        draw_text_trim(ctx, ekELLIPEND);
        draw_text_color(ctx, colors->main);
        drawctrl_text(ctx, tc(name), (int32_t)(xpos + iwidth + 5), (int32_t)ypos, ekCTRL_STATE_NORMAL);
        str_destroy(&name);
    }
}

/*---------------------------------------------------------------------------*/

static void i_toolbutton_content_size(const real32_t imgwidth, const real32_t imgheight, const real32_t imgsep, const pos_t imgpos, const real32_t twidth, const real32_t theight, real32_t *cwidth, real32_t *cheight)
{
    cassert_no_null(cwidth);
    cassert_no_null(cheight);

    /* Draw text and image */
    if (imgwidth > 0.f && twidth > 0.f)
    {
        switch (imgpos)
        {
        case ekPOS_LEFT:
        case ekPOS_RIGHT:
            *cwidth = imgwidth + imgsep + twidth;
            *cheight = imgheight > theight ? imgheight : theight;
            break;

        case ekPOS_TOP:
        case ekPOS_BOTTOM:
            *cwidth = imgwidth > twidth ? imgwidth : twidth;
            *cheight = imgheight + imgsep + theight;
            break;

        case ekPOS_NONE:
            *cwidth = imgwidth;
            *cheight = imgheight;
            break;

        default:
            cassert_default(imgpos);
        }
    }
    else if (imgwidth > 0.f)
    {
        *cwidth = imgwidth;
        *cheight = imgheight;
    }
    else
    {
        cassert(twidth > 0.f);
        *cwidth = twidth;
        *cheight = theight;
    }
}

/*---------------------------------------------------------------------------*/

static void i_toolbutton_position(const real32_t width, const real32_t height, const real32_t imgwidth, const real32_t imgheight, const real32_t imgsep, const pos_t imgpos, const real32_t twidth, const real32_t theight, real32_t *imgx, real32_t *imgy, real32_t *tx, real32_t *ty)
{
    real32_t cwidth, cheight;
    real32_t ox, oy;
    cassert_no_null(imgx);
    cassert_no_null(imgy);
    cassert_no_null(tx);
    cassert_no_null(ty);

    i_toolbutton_content_size(imgwidth, imgheight, imgsep, imgpos, twidth, theight, &cwidth, &cheight);
    ox = (width - cwidth) / 2.f;
    oy = (height - cheight) / 2.f;

    switch (imgpos)
    {
    case ekPOS_LEFT:
        *imgx = ox;
        *imgy = oy + (cheight - imgheight) / 2.f;
        *tx = ox + imgwidth + imgsep;
        *ty = oy + (cheight - theight) / 2.f;
        break;

    case ekPOS_RIGHT:
        *imgx = ox + twidth + imgsep;
        *imgy = oy + (cheight - imgheight) / 2.f;
        *tx = ox;
        *ty = oy + (cheight - theight) / 2.f;
        break;

    case ekPOS_TOP:
        *imgx = ox + (cwidth - imgwidth) / 2.f;
        *imgy = oy;
        *tx = ox + (cwidth - twidth) / 2.f;
        *ty = oy + imgheight + imgsep;
        break;

    case ekPOS_BOTTOM:
        *imgx = ox + (cwidth - imgwidth) / 2.f;
        *imgy = oy + theight + imgsep;
        *tx = ox + (cwidth - twidth) / 2.f;
        *ty = oy;
        break;

    case ekPOS_NONE:
        *imgx = ox + (cwidth - imgwidth) / 2.f;
        *imgy = oy + (cheight - imgheight) / 2.f;
        *tx = 0.f;
        *ty = 0.f;
        break;

    default:
        cassert_default(imgpos);
    }
}

/*---------------------------------------------------------------------------*/

static color_t i_dim_color(const color_t color, const color_t back)
{
    real32_t r1 = 0, g1 = 0, b1 = 0;
    real32_t r2 = 0, g2 = 0, b2 = 0;
    color_get_rgbf(color, &r1, &g1, &b1);
    color_get_rgbf(back, &r2, &g2, &b2);
    return color_rgbaf((r1 + r2) * .5f, (g1 + g2) * .5f, (b1 + b2) * .5f, 1);
}

/*---------------------------------------------------------------------------*/

static void i_draw_ctext(DCtx *ctx, const Font *font, const char_t *text, const real32_t x, const real32_t y, const real32_t width, const real32_t height)
{
    real32_t twidth, theight;
    font_extents(font, text, -1.f, &twidth, &theight);
    draw_text(ctx, text, x + bmath_floorf((width - twidth) / 2), y + bmath_floorf((height - theight) / 2));
}

/*---------------------------------------------------------------------------*/

static void i_draw_dateview(DCtx *ctx, const DateView *view, const FDate *fdate, const R2Df *rect, const color_t color, const color_t back)
{
    static const real32_t i_MARGIN = 4;
    const Font *font = dateview_get_font(view);
    Font *bfont = font_with_style(font, font_style(font) | ekFBOLD);
    color_t dim = i_dim_color(color, back);
    Date today = date_system();
    week_day_t first_wday = fdate->first_wday == ekFWDAY_LOCALE ? btime_first_wday() : (week_day_t)(fdate->first_wday - 1);
    real32_t theight = bmath_ceilf(font_height(font));
    real32_t pad = bmath_ceilf(theight * .6f);
    real32_t cell_height = theight + pad;
    real32_t header_height = bmath_ceilf(font_height(bfont)) + pad;
    real32_t wdays_height = theight + bmath_floorf(pad / 2);
    real32_t cell_width = 0, title_width = 0, header_width = 0;
    real32_t avail_width = rect->size.width - 2 * i_MARGIN;
    real32_t avail_height = rect->size.height - 2 * i_MARGIN;
    real32_t x0 = 0, y = rect->pos.y + i_MARGIN, w = 0, h = 0;
    bool_t header = FALSE, wdays = FALSE;
    uint32_t ncols = 7, nrows = 0, i, j;
    char_t text[128];

    /* Cell width (same rules than DateView) */
    font_extents(bfont, "OO", -1.f, &cell_width, &h);
    cell_width = bmath_ceilf(cell_width) + pad;
    if (cell_width < cell_height)
        cell_width = cell_height;

    for (i = 0; i < 12; ++i)
    {
        btime_month_name((month_t)(i + 1), text, sizeof(text));
        font_extents(bfont, text, -1.f, &w, &h);
        if (w > title_width)
            title_width = w;
    }

    font_extents(bfont, " 0000", -1.f, &w, &h);
    title_width += w;
    header_width = bmath_ceilf(title_width) + 4 * header_height + 2 * pad;
    if (header_width > 7 * cell_width)
        cell_width = bmath_ceilf(header_width / 7);

    /* Visible elements */
    if (avail_width < cell_width || avail_height < cell_height)
    {
        font_destroy(&bfont);
        return;
    }

    if (7 * cell_width <= avail_width)
    {
        x0 = rect->pos.x + bmath_floorf((rect->size.width - 7 * cell_width) / 2);
    }
    else
    {
        ncols = (uint32_t)(avail_width / cell_width);
        x0 = rect->pos.x + i_MARGIN;
    }

    if (ncols == 7 && avail_height >= header_height + wdays_height + cell_height)
    {
        header = TRUE;
        wdays = TRUE;
        nrows = (uint32_t)((avail_height - header_height - wdays_height) / cell_height);
    }
    else if (avail_height >= wdays_height + cell_height)
    {
        wdays = TRUE;
        nrows = (uint32_t)((avail_height - wdays_height) / cell_height);
    }
    else
    {
        nrows = (uint32_t)(avail_height / cell_height);
    }

    draw_text_width(ctx, -1);
    draw_text_align(ctx, ekLEFT, ekTOP);
    draw_text_color(ctx, color);
    draw_line_color(ctx, color);

    /* Header: << < Month Year > >> */
    if (header == TRUE)
    {
        real32_t total = 7 * cell_width;
        char_t month[128];
        draw_font(ctx, font);
        i_draw_ctext(ctx, font, "<<", x0, y, header_height, header_height);
        i_draw_ctext(ctx, font, "<", x0 + header_height, y, header_height, header_height);
        i_draw_ctext(ctx, font, ">", x0 + total - 2 * header_height, y, header_height, header_height);
        i_draw_ctext(ctx, font, ">>", x0 + total - header_height, y, header_height, header_height);
        btime_month_name((month_t)today.month, month, sizeof(month));
        bstd_sprintf(text, sizeof(text), "%s %d", month, (int)today.year);
        draw_font(ctx, bfont);
        i_draw_ctext(ctx, bfont, text, x0, y, total, header_height);
        y += header_height;
    }

    /* Weekday initials */
    draw_font(ctx, font);
    if (wdays == TRUE)
    {
        for (i = 0; i < ncols; ++i)
        {
            uint32_t codepoint = 0, nbytes = 0;
            btime_wday_name((week_day_t)(((uint32_t)first_wday + i) % 7), text, sizeof(text));
            codepoint = unicode_toupper(unicode_to_u32(text, ekUTF8));
            nbytes = unicode_to_char(codepoint, text, ekUTF8);
            text[nbytes] = '\0';
            i_draw_ctext(ctx, font, text, x0 + (real32_t)i * cell_width, y, cell_width, wdays_height);
        }

        draw_line(ctx, x0, y + wdays_height - 1, x0 + (real32_t)ncols * cell_width, y + wdays_height - 1);
        y += wdays_height;
    }

    /* Days of current month (adjacent months dimmed) */
    {
        Date first = today;
        int32_t start = 0;
        first.mday = 1;
        start = date_to_days(&first) - (int32_t)((7 + (uint32_t)date_weekday(&first) - (uint32_t)first_wday) % 7);
        for (j = 0; j < nrows; ++j)
        {
            for (i = 0; i < ncols; ++i)
            {
                Date day = date_from_days(start + (int32_t)(j * 7 + i));
                real32_t cx = x0 + (real32_t)i * cell_width;
                real32_t cy = y + (real32_t)j * cell_height;
                bool_t current = (bool_t)(day.year == today.year && day.month == today.month);
                bstd_sprintf(text, sizeof(text), "%d", (int)day.mday);
                draw_text_color(ctx, current ? color : dim);
                i_draw_ctext(ctx, font, text, cx, cy, cell_width, cell_height);
                if (current == TRUE && day.mday == today.mday)
                    draw_rect(ctx, ekSTROKE, cx + 1, cy + 1, cell_width - 2, cell_height - 2);
            }
        }
    }

    draw_text_color(ctx, color);
    font_destroy(&bfont);
}

/*---------------------------------------------------------------------------*/

/* The embedded form is missing, unreadable or creates a cycle */
static void i_draw_embed_error(DCtx *ctx, const Font *font, const char_t *path, const R2Df *rect, const bool_t hover, const DColors *colors)
{
    color_t red = gui_alt_color(color_rgb(200, 0, 0), color_rgb(255, 100, 100));
    color_t color = hover ? colors->select : red;
    real32_t twidth, theight;
    font_extents(font, path, -1.f, &twidth, &theight);
    draw_font(ctx, font);
    draw_line_color(ctx, color);
    draw_text_color(ctx, color);
    draw_fill_color(ctx, colors->back);
    draw_line_width(ctx, 2);
    draw_rect(ctx, ekFILLSK, rect->pos.x, rect->pos.y, rect->size.width, rect->size.height);
    draw_line_width(ctx, 1);
    draw_line_color(ctx, colors->main);
    draw_text_width(ctx, rect->size.width);
    draw_text_halign(ctx, ekCENTER);
    draw_text_trim(ctx, ekELLIPEND);
    drawctrl_text(ctx, path, (int32_t)rect->pos.x, (int32_t)(rect->pos.y + (rect->size.height - theight) / 2.f), ekCTRL_STATE_NORMAL);
    draw_text_width(ctx, -1);
    draw_text_halign(ctx, ekLEFT);
}

/*---------------------------------------------------------------------------*/

static void i_draw_layout(const DLayout *dlayout, const FLayout *flayout, const FEmbeds *embeds, const Layout *glayout, const DSelect *hover, const DSelect *sel, const widget_t swidget, const Font *default_font, const DColors *colors, DCtx *ctx)
{
    V2Df laypos;
    S2Df laysize;
    uint32_t ncols, nrows, i, j, radio_i = 0;
    const DCell *dcell = NULL;
    cassert_no_null(dlayout);
    cassert_no_null(flayout);
    cassert_no_null(hover);
    cassert_no_null(colors);
    laypos = dlayout->rect.pos;
    laysize = dlayout->rect.size;
    ncols = arrst_size(dlayout->cols, DColumn);
    nrows = arrst_size(dlayout->rows, DRow);
    dcell = arrst_all_const(dlayout->cells, DCell);
    cassert(ncols == flayout_ncols(flayout));
    cassert(nrows == flayout_nrows(flayout));

    if (flayout->with_background == TRUE)
    {
        color_t c = gui_dark_mode() ? flayout->backgd_dark : flayout->backgd_light;
        draw_fill_color(ctx, c);
        draw_rect(ctx, ekFILL, laypos.x, laypos.y, laysize.width, laysize.height);
    }

    if (flayout->with_border == TRUE)
    {
        color_t c = gui_dark_mode() ? flayout->border_dark : flayout->border_light;
        draw_line_color(ctx, c);
        draw_rect(ctx, ekSTROKE, laypos.x, laypos.y, laysize.width, laysize.height);
        draw_line_color(ctx, colors->main);
    }

    if (flayout->with_group == TRUE)
    {
        color_t c = hover->dlayout == dlayout ? colors->select : colors->main;
        draw_line_color(ctx, c);

        if (str_empty(flayout->group_title) == FALSE)
        {
            static real32_t i_GROUP_TITLE_OFFSET = 8;
            static real32_t i_GROUP_TITLE_CLEAN = 3;
            real32_t height = font_height(default_font);
            real32_t mwidth = laysize.width - i_GROUP_TITLE_OFFSET * 2;
            V2Df line[6];

            {
                real32_t ewidth, eheight;
                font_extents(default_font, tc(flayout->group_title), -1, &ewidth, &eheight);
                if (ewidth > mwidth)
                {
                    draw_text_width(ctx, mwidth);
                    draw_text_trim(ctx, ekELLIPEND);
                }
                else
                {
                    draw_text_width(ctx, -1);
                    mwidth = ewidth;
                }
            }

            line[0].x = laypos.x + i_GROUP_TITLE_OFFSET - i_GROUP_TITLE_CLEAN;
            line[0].y = laypos.y;
            line[1].x = laypos.x;
            line[1].y = line[0].y;
            line[2].x = line[1].x;
            line[2].y = laypos.y + laysize.height;
            line[3].x = laypos.x + laysize.width;
            line[3].y = line[2].y;
            line[4].x = line[3].x;
            line[4].y = line[0].y;
            line[5].x = laypos.x + mwidth + i_GROUP_TITLE_OFFSET + i_GROUP_TITLE_CLEAN;
            line[5].y = line[0].y;
            draw_font(ctx, default_font);
            draw_text_color(ctx, c);
            drawctrl_text(ctx, tc(flayout->group_title), (int32_t)(laypos.x + i_GROUP_TITLE_OFFSET), (int32_t)(laypos.y - height / 2), ekCTRL_STATE_NORMAL);
            draw_polyline(ctx, FALSE, line, 6);
        }
        else
        {
            draw_rect(ctx, ekSTROKE, laypos.x, laypos.y, laysize.width, laysize.height);
        }

        draw_line_color(ctx, colors->main);
    }

    for (j = 0; j < nrows; ++j)
    {
        for (i = 0; i < ncols; ++i)
        {
            const FCell *fcell = flayout_ccell(flayout, i, j);
            Cell *gcell = layout_cell(cast(glayout, Layout), i, j);
            bool_t issel = i_is_cell_sel(hover, dlayout, i, j);
            color_t wcolor = issel ? colors->select : colors->main;
            color_t bcolor = issel ? colors->main : colors->select;
            celltype_t type = fcell->visible == TRUE ? fcell->type : ekCELL_TYPE_EMPTY;

            if (fcell->visible == FALSE && fcell->type == ekCELL_TYPE_RADIO)
                radio_i += 1;

            draw_r2df(ctx, ekSTROKE, &dcell->rect);

            switch (type)
            {
            case ekCELL_TYPE_EMPTY:
                break;

            case ekCELL_TYPE_LABEL:
            {
                const Label *glabel = cell_label(gcell);
                const Font *gfont = label_get_font(glabel);

                if (fcell->widget.label->with_bgcolor == TRUE)
                {
                    if (gui_dark_mode() == TRUE)
                        draw_fill_color(ctx, fcell->widget.label->bgcolor_dark);
                    else
                        draw_fill_color(ctx, fcell->widget.label->bgcolor_light);
                }
                else
                {
                    draw_fill_color(ctx, colors->back);
                }

                if (issel == TRUE)
                {
                    draw_text_color(ctx, wcolor);
                }
                else
                {
                    if (fcell->widget.label->with_color == TRUE)
                    {
                        if (gui_dark_mode() == TRUE)
                            draw_text_color(ctx, fcell->widget.label->color_dark);
                        else
                            draw_text_color(ctx, fcell->widget.label->color_light);
                    }
                    else
                    {
                        draw_text_color(ctx, wcolor);
                    }
                }

                draw_font(ctx, gfont);
                draw_rect(ctx, ekFILL, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_text_width(ctx, dcell->content_rect.size.width);

                switch (fcell->widget.label->align)
                {
                case ekHALIGN_LEFT:
                case ekHALIGN_JUSTIFY:
                    draw_text_halign(ctx, ekLEFT);
                    break;
                case ekHALIGN_CENTER:
                    draw_text_halign(ctx, ekCENTER);
                    break;
                case ekHALIGN_RIGHT:
                    draw_text_halign(ctx, ekRIGHT);
                    break;
                default:
                    cassert_default(fcell->widget.label->align);
                }

                if (fcell->widget.label->multiline == TRUE)
                    draw_text_trim(ctx, ekELLIPMLINE);
                else
                    draw_text_trim(ctx, ekELLIPEND);

                drawctrl_text(ctx, tc(fcell->widget.label->text), (int32_t)dcell->content_rect.pos.x, (int32_t)dcell->content_rect.pos.y, ekCTRL_STATE_NORMAL);
                draw_text_width(ctx, -1);
                draw_text_halign(ctx, ekLEFT);
                break;
            }

            case ekCELL_TYPE_BUTTON:
            {
                const Button *gbutton = cell_button(gcell);
                const Font *gfont = button_get_font(gbutton);
                real32_t twidth, theight;
                real32_t tx, ty;
                draw_font(ctx, gfont);
                draw_line_color(ctx, wcolor);
                draw_text_color(ctx, wcolor);
                draw_fill_color(ctx, colors->back);
                draw_line_width(ctx, 3);
                draw_rect(ctx, ekFILLSK, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_line_width(ctx, 1);
                draw_line_color(ctx, colors->main);
                font_extents(gfont, tc(fcell->widget.button->text), -1.f, &twidth, &theight);
                tx = dcell->content_rect.pos.x;
                ty = dcell->content_rect.pos.y + ((dcell->content_rect.size.height - theight) / 2);
                draw_text_width(ctx, dcell->content_rect.size.width);
                draw_text_halign(ctx, ekCENTER);
                drawctrl_text(ctx, tc(fcell->widget.button->text), (int32_t)tx, (int32_t)ty, ekCTRL_STATE_NORMAL);
                break;
            }

            case ekCELL_TYPE_CHECK:
            {
                const Button *gcheck = cell_button(gcell);
                const Font *gfont = button_get_font(gcheck);
                real32_t cwidth = (real32_t)drawctrl_check_width(ctx);
                real32_t cheight = (real32_t)drawctrl_check_height(ctx);
                real32_t twidth, theight;
                real32_t tx;
                draw_font(ctx, gfont);
                draw_line_color(ctx, wcolor);
                draw_text_color(ctx, wcolor);
                draw_fill_color(ctx, colors->back);
                font_extents(gfont, tc(fcell->widget.check->text), -1.f, &twidth, &theight);
                tx = dcell->content_rect.pos.x + cwidth + 2;
                draw_text_width(ctx, dcell->content_rect.size.width - cwidth - 2);
                draw_text_halign(ctx, ekLEFT);
                draw_rect(ctx, ekFILL, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                drawctrl_text(ctx, tc(fcell->widget.check->text), (int32_t)tx, (int32_t)dcell->content_rect.pos.y, ekCTRL_STATE_NORMAL);
                draw_rect(ctx, ekSTROKE, dcell->content_rect.pos.x, dcell->content_rect.pos.y + 1, cwidth - 2, cheight - 2);
                draw_line_color(ctx, colors->main);
                break;
            }

            case ekCELL_TYPE_RADIO:
            {
                const Button *gradio = cell_button(gcell);
                const Font *gfont = button_get_font(gradio);
                real32_t cwidth = (real32_t)drawctrl_check_width(ctx);
                real32_t cradio = cwidth / 2;
                real32_t twidth, theight;
                real32_t tx;
                draw_font(ctx, gfont);
                draw_line_color(ctx, wcolor);
                draw_text_color(ctx, wcolor);
                draw_fill_color(ctx, colors->back);
                font_extents(gfont, tc(fcell->widget.radio->text), -1.f, &twidth, &theight);
                tx = dcell->content_rect.pos.x + cwidth + 2;
                draw_text_width(ctx, dcell->content_rect.size.width - cwidth - 2);
                draw_text_halign(ctx, ekLEFT);
                draw_rect(ctx, ekFILL, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                drawctrl_text(ctx, tc(fcell->widget.radio->text), (int32_t)tx, (int32_t)dcell->content_rect.pos.y, ekCTRL_STATE_NORMAL);
                draw_circle(ctx, ekSTROKE, dcell->content_rect.pos.x + cradio, dcell->content_rect.pos.y + cradio, cradio - 2);

                if (radio_i == 0)
                {
                    draw_fill_color(ctx, wcolor);
                    draw_circle(ctx, ekFILL, dcell->content_rect.pos.x + cradio, dcell->content_rect.pos.y + cradio, cradio - 4);
                }

                draw_line_color(ctx, colors->main);
                radio_i += 1;
                break;
            }

            case ekCELL_TYPE_TOOL:
            {
                const Image *image = i_get_image(dcell, 0, i_is_cell_sel(hover, dlayout, i, j));
                real32_t x = dcell->content_rect.pos.x;
                real32_t y = dcell->content_rect.pos.y;
                real32_t width = dcell->content_rect.size.width;
                real32_t height = dcell->content_rect.size.height;
                real32_t twidth = 0.f;
                real32_t theight = 0.f;
                real32_t imgwidth = (real32_t)image_width(image);
                real32_t imgheight = (real32_t)image_height(image);
                real32_t imgsep = 0.f;
                real32_t imgx = 0.f, imgy = 0.f;
                real32_t tx = 0.f, ty = 0.f;

                if (str_empty(fcell->widget.tool->text) == FALSE && fcell->widget.tool->imgpos != ekPOS_NONE)
                {
                    font_extents(default_font, tc(fcell->widget.tool->text), -1.f, &twidth, &theight);
                    imgsep = 4.f;
                }

                i_toolbutton_position(width, height, imgwidth, imgheight, imgsep, fcell->widget.tool->imgpos, twidth, theight, &imgx, &imgy, &tx, &ty);
                imgx += x;
                imgy += y;
                tx += x;
                ty += y;

                draw_line_color(ctx, wcolor);
                draw_fill_color(ctx, colors->back);
                draw_line_width(ctx, 2);
                draw_rect(ctx, ekFILLSK, x, y, width, height);
                draw_line_width(ctx, 1);
                draw_line_color(ctx, colors->main);
                drawctrl_image(ctx, image, (int32_t)imgx, (int32_t)imgy);

                if (twidth > 0.f)
                {
                    draw_text_color(ctx, wcolor);
                    drawctrl_text(ctx, tc(fcell->widget.tool->text), (int32_t)tx, (int32_t)ty, ekCTRL_STATE_NORMAL);
                }

                break;
            }

            case ekCELL_TYPE_POPUP:
            {
                draw_line_color(ctx, wcolor);
                draw_fill_color(ctx, colors->back);
                draw_line_width(ctx, 3);
                draw_rect(ctx, ekFILLSK, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_line_width(ctx, 1);

                if (arrst_size(fcell->widget.popup->elems, FElem) > 0)
                {
                    const Image *image = i_get_image(dcell, 0, i_is_cell_sel(hover, dlayout, i, j));
                    const FElem *elem = arrst_first_const(fcell->widget.popup->elems, FElem);
                    real32_t xoffset = 4;
                    real32_t twidth, theight;
                    real32_t tx, ty;

                    if (image != NULL)
                    {
                        real32_t imgwidth = (real32_t)image_width(image);
                        real32_t imgheight = (real32_t)image_height(image);
                        real32_t yoffset = (dcell->content_rect.size.height - imgheight) / 2;
                        draw_image(ctx, image, dcell->content_rect.pos.x + xoffset, dcell->content_rect.pos.y + yoffset);
                        xoffset += imgwidth + 4;
                    }

                    draw_text_color(ctx, wcolor);
                    font_extents(default_font, tc(elem->text), -1.f, &twidth, &theight);
                    tx = dcell->content_rect.pos.x + xoffset;
                    ty = dcell->content_rect.pos.y + ((dcell->content_rect.size.height - theight) / 2);
                    drawctrl_text(ctx, tc(elem->text), (int32_t)tx, (int32_t)ty, ekCTRL_STATE_NORMAL);
                }

                draw_fill_color(ctx, wcolor);
                i_draw_arrow(ctx, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_line_color(ctx, colors->main);
                break;
            }

            case ekCELL_TYPE_EDIT:
            {
                real32_t pattern[2] = {1, 2};
                draw_line_color(ctx, wcolor);
                draw_fill_color(ctx, colors->back);
                draw_line_width(ctx, 2);
                draw_rect(ctx, ekFILLSK, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_line_width(ctx, 1);
                draw_line_dash(ctx, pattern, 2);
                draw_rect(ctx, ekSTROKE, dcell->content_rect.pos.x + 5, dcell->content_rect.pos.y + 5, dcell->content_rect.size.width - 10, dcell->content_rect.size.height - 10);
                draw_line_dash(ctx, NULL, 0);
                draw_line_color(ctx, colors->main);
                break;
            }

            case ekCELL_TYPE_COMBO:
            {
                real32_t pattern[2] = {1, 2};
                draw_line_color(ctx, wcolor);
                draw_fill_color(ctx, colors->back);
                draw_line_width(ctx, 2);
                draw_rect(ctx, ekFILLSK, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_line_width(ctx, 1);
                draw_line_dash(ctx, pattern, 2);
                draw_rect(ctx, ekSTROKE, dcell->content_rect.pos.x + 5, dcell->content_rect.pos.y + 5, dcell->content_rect.size.width - 20, dcell->content_rect.size.height - 10);
                draw_line_dash(ctx, NULL, 0);
                draw_fill_color(ctx, wcolor);
                i_draw_arrow(ctx, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_line_color(ctx, colors->main);
                break;
            }

            case ekCELL_TYPE_TABS:
            {
                draw_line_color(ctx, wcolor);
                draw_fill_color(ctx, colors->back);

                if (arrst_size(fcell->widget.tabs->elems, FElem) > 0)
                {
                    real32_t rheight = dcell->content_rect.size.height;
                    real32_t xpos = 0;

                    draw_text_color(ctx, wcolor);

                    /* TODO: Use clipping when ready */
                    arrst_foreach_const(elem, fcell->widget.tabs->elems, FElem)
                        real32_t twidth = 0, theight = 0;
                        real32_t stx = xpos;
                        real32_t edx = xpos;
                        const Image *image = i_get_image(dcell, elem_i, i_is_cell_sel(hover, dlayout, i, j));
                        font_extents(default_font, tc(elem->text), -1.f, &twidth, &theight);

                        if (image != NULL)
                        {
                            real32_t imgwidth = (real32_t)image_width(image);
                            xpos += 4;
                            if (dcell->content_rect.size.width >= xpos + imgwidth)
                            {
                                real32_t imgheight = (real32_t)image_height(image);
                                real32_t yoffset = (rheight - imgheight) / 2;
                                draw_image(ctx, image, dcell->content_rect.pos.x + xpos, dcell->content_rect.pos.y + yoffset);
                            }

                            xpos += imgwidth + 4;
                        }

                        if (dcell->content_rect.size.width >= xpos + twidth)
                        {
                            real32_t tx = dcell->content_rect.pos.x + xpos;
                            real32_t ty = dcell->content_rect.pos.y + ((rheight - theight) / 2);
                            drawctrl_text(ctx, tc(elem->text), (int32_t)tx, (int32_t)ty, ekCTRL_STATE_NORMAL);
                        }

                        xpos += twidth;
                        xpos += 4;
                        edx = xpos;

                        if (dcell->content_rect.size.width >= stx)
                        {
                            if (dcell->content_rect.size.width < edx)
                                edx = dcell->content_rect.size.width;

                            draw_line_width(ctx, 2);
                            draw_rect(ctx, ekSTROKE, dcell->content_rect.pos.x + stx, dcell->content_rect.pos.y, edx - stx, dcell->content_rect.size.height);
                            draw_line_width(ctx, 1);
                        }

                    arrst_end();
                }

                draw_line_color(ctx, colors->main);
                break;
            }

            case ekCELL_TYPE_LISTBOX:
            {
                draw_line_color(ctx, wcolor);
                draw_fill_color(ctx, colors->back);
                draw_line_width(ctx, 2);
                draw_rect(ctx, ekFILLSK, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_line_width(ctx, 1);

                if (arrst_size(fcell->widget.listbox->elems, FElem) > 0)
                {
                    const ListBox *glistbox = cell_listbox(gcell);
                    real32_t rheight = listbox_get_row_height(glistbox);
                    real32_t ypos = 0;

                    draw_text_color(ctx, wcolor);

                    /* TODO: Use clipping when ready */
                    arrst_foreach_const(elem, fcell->widget.listbox->elems, FElem)
                        if (dcell->content_rect.size.height >= ypos + rheight)
                        {
                            const Image *image = i_get_image(dcell, elem_i, i_is_cell_sel(hover, dlayout, i, j));
                            real32_t xoffset = 4;
                            real32_t twidth, theight;
                            real32_t tx, ty;

                            if (image != NULL)
                            {
                                real32_t imgwidth = (real32_t)image_width(image);
                                real32_t imgheight = (real32_t)image_height(image);
                                real32_t yoffset = (rheight - imgheight) / 2;
                                draw_image(ctx, image, dcell->content_rect.pos.x + xoffset, dcell->content_rect.pos.y + ypos + yoffset);
                                xoffset += imgwidth + 4;
                            }

                            font_extents(default_font, tc(elem->text), -1.f, &twidth, &theight);
                            tx = dcell->content_rect.pos.x + xoffset;
                            ty = dcell->content_rect.pos.y + ypos + ((rheight - theight) / 2);
                            drawctrl_text(ctx, tc(elem->text), (int32_t)tx, (int32_t)ty, ekCTRL_STATE_NORMAL);
                        }

                        ypos += rheight;
                    arrst_end();
                }

                draw_line_color(ctx, colors->main);
                break;
            }

            case ekCELL_TYPE_SLIDER:
            {
                real32_t tickness = 2;
                real32_t knob_width = 8;
                real32_t knob_margin = 2;
                real32_t ly = (dcell->content_rect.size.height - tickness) / 2;
                real32_t knob_x = (dcell->content_rect.size.width - knob_width) / 2;
                real32_t knob_height = dcell->content_rect.size.height - 2 * knob_margin;
                draw_fill_color(ctx, colors->back);
                draw_rect(ctx, ekFILL, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_fill_color(ctx, wcolor);
                draw_rect(ctx, ekFILL, dcell->content_rect.pos.x, dcell->content_rect.pos.y + ly, dcell->content_rect.size.width, tickness);
                draw_rect(ctx, ekFILL, dcell->content_rect.pos.x + knob_x, dcell->content_rect.pos.y + knob_margin, knob_width, knob_height);
                break;
            }

            case ekCELL_TYPE_VSLIDER:
            {
                real32_t tickness = 2;
                real32_t knob_height = 8;
                real32_t knob_margin = 2;
                real32_t lx = (dcell->content_rect.size.width - tickness) / 2;
                real32_t knob_y = (dcell->content_rect.size.height - knob_height) / 2;
                real32_t knob_width = dcell->content_rect.size.width - 2 * knob_margin;
                draw_fill_color(ctx, colors->back);
                draw_rect(ctx, ekFILL, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_fill_color(ctx, wcolor);
                draw_rect(ctx, ekFILL, dcell->content_rect.pos.x + lx, dcell->content_rect.pos.y, tickness, dcell->content_rect.size.height);
                draw_rect(ctx, ekFILL, dcell->content_rect.pos.x + knob_margin, dcell->content_rect.pos.y + knob_y, knob_width, knob_height);
                break;
            }

            case ekCELL_TYPE_PROGRESS:
            {
                real32_t step_width = 8;
                real32_t margin = 2;
                real32_t x = 0;
                uint32_t k, n;
                n = (uint32_t)bmath_floorf(dcell->content_rect.size.width / (step_width + margin));
                draw_fill_color(ctx, colors->back);
                draw_rect(ctx, ekFILL, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_fill_color(ctx, wcolor);
                for (k = 0; k < n; ++k)
                {
                    draw_rect(ctx, ekFILL, dcell->content_rect.pos.x + x, dcell->content_rect.pos.y + margin, step_width, dcell->content_rect.size.height - 2 * margin);
                    x += step_width + margin;
                }
                break;
            }

            case ekCELL_TYPE_VIEW:
            case ekCELL_TYPE_SCROLL_VIEW:
            {
                const Image *image = i_get_image(dcell, 0, i_is_cell_sel(hover, dlayout, i, j));
                if (image != NULL)
                {
                    T2Df t2d;
                    real32_t imgwidth = (real32_t)image_width(image);
                    real32_t imgheight = (real32_t)image_height(image);
                    real32_t scalex = dcell->content_rect.size.width / imgwidth;
                    real32_t scaley = dcell->content_rect.size.height / imgheight;
                    t2d_movef(&t2d, kT2D_IDENTf, dcell->content_rect.pos.x, dcell->content_rect.pos.y);
                    t2d_scalef(&t2d, &t2d, scalex, scaley);
                    draw_matrixf(ctx, &t2d);
                    draw_image(ctx, image, 0, 0);
                    draw_matrixf(ctx, kT2D_IDENTf);
                }

                /* Draw scrollbars*/
                if (fcell->type == ekCELL_TYPE_SCROLL_VIEW)
                {
                    static const real32_t i_SCROLL_WIDTH = 10;
                    static const real32_t i_SCROLL_RADIUS = 2;
                    const real32_t i_RADIUS_OFFSET = i_SCROLL_WIDTH / 2;
                    if (dcell->content_rect.size.width > i_SCROLL_WIDTH)
                    {
                        real32_t x = dcell->content_rect.pos.x + dcell->content_rect.size.width - i_SCROLL_WIDTH;
                        real32_t y = dcell->content_rect.pos.y;
                        real32_t width = i_SCROLL_WIDTH;
                        real32_t height = dcell->content_rect.size.height;
                        draw_fill_color(ctx, bcolor);
                        draw_rect(ctx, ekFILL, x, y, width, height);
                        draw_fill_color(ctx, wcolor);
                        draw_rect(ctx, ekFILL, x, y, i_SCROLL_WIDTH, i_SCROLL_WIDTH);
                        draw_rect(ctx, ekFILL, x, y + height - i_SCROLL_WIDTH, i_SCROLL_WIDTH, i_SCROLL_WIDTH);
                        draw_fill_color(ctx, bcolor);
                        draw_circle(ctx, ekFILL, x + i_RADIUS_OFFSET, y + i_RADIUS_OFFSET, i_SCROLL_RADIUS);
                        draw_circle(ctx, ekFILL, x + i_RADIUS_OFFSET, y + height - i_SCROLL_WIDTH + i_RADIUS_OFFSET, i_SCROLL_RADIUS);
                    }

                    if (dcell->content_rect.size.height > i_SCROLL_WIDTH)
                    {
                        real32_t x = dcell->content_rect.pos.x;
                        real32_t y = dcell->content_rect.pos.y + dcell->content_rect.size.height - i_SCROLL_WIDTH;
                        real32_t height = i_SCROLL_WIDTH;
                        real32_t width = dcell->content_rect.size.width - i_SCROLL_WIDTH;
                        draw_fill_color(ctx, bcolor);
                        draw_rect(ctx, ekFILL, x, y, width, height);
                        draw_fill_color(ctx, wcolor);
                        draw_rect(ctx, ekFILL, x, y, i_SCROLL_WIDTH, i_SCROLL_WIDTH);
                        draw_rect(ctx, ekFILL, x + width - i_SCROLL_WIDTH, y, i_SCROLL_WIDTH, i_SCROLL_WIDTH);
                        draw_fill_color(ctx, bcolor);
                        draw_circle(ctx, ekFILL, x + i_RADIUS_OFFSET, y + i_RADIUS_OFFSET, i_SCROLL_RADIUS);
                        draw_circle(ctx, ekFILL, x + width - i_SCROLL_WIDTH + i_RADIUS_OFFSET, y + i_RADIUS_OFFSET, i_SCROLL_RADIUS);
                    }
                }

                draw_line_color(ctx, bcolor);
                draw_line_width(ctx, 2);
                draw_rect(ctx, ekSTROKE, dcell->content_rect.pos.x + 1, dcell->content_rect.pos.y + 1, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_line_width(ctx, 1);
                break;
            }

            case ekCELL_TYPE_TEXT:
            {
                real32_t pattern[2] = {1, 2};
                draw_line_color(ctx, wcolor);
                draw_fill_color(ctx, colors->back);
                draw_line_width(ctx, 2);
                draw_rect(ctx, ekFILLSK, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_line_width(ctx, 1);
                draw_line_dash(ctx, pattern, 2);
                draw_rect(ctx, ekSTROKE, dcell->content_rect.pos.x + 5, dcell->content_rect.pos.y + 5, dcell->content_rect.size.width - 10, dcell->content_rect.size.height - 10);
                draw_line_dash(ctx, NULL, 0);
                draw_line_color(ctx, colors->main);
                break;
            }

            case ekCELL_TYPE_IMAGE:
            {
                const Image *image = i_get_image(dcell, 0, i_is_cell_sel(hover, dlayout, i, j));
                if (image != NULL)
                {
                    T2Df t2d;
                    V2Df origin;
                    real32_t imgwidth = (real32_t)image_width(image);
                    real32_t imgheight = (real32_t)image_height(image);
                    origin = i_image_transform(&t2d, fcell->widget.image->scale, &dcell->content_rect, imgwidth, imgheight);
                    if (origin.x > 1 || origin.y > 1)
                    {
                        /* TODO!!!!!!! Use 2D drawing context clipping when available */
                        Image *clip = image_trim(image, (uint32_t)origin.x, (uint32_t)origin.y, (uint32_t)dcell->content_rect.size.width, (uint32_t)dcell->content_rect.size.height);
                        t2d_movef(&t2d, &t2d, origin.x, origin.y);
                        draw_matrixf(ctx, &t2d);
                        draw_image(ctx, clip, 0, 0);
                        image_destroy(&clip);
                    }
                    else
                    {
                        draw_matrixf(ctx, &t2d);
                        draw_image(ctx, image, 0, 0);
                    }
                    draw_matrixf(ctx, kT2D_IDENTf);
                }

                draw_line_color(ctx, wcolor);
                draw_line_width(ctx, 2);
                draw_rect(ctx, ekSTROKE, dcell->content_rect.pos.x + 1, dcell->content_rect.pos.y + 1, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_line_width(ctx, 1);
                break;
            }

            case ekCELL_TYPE_TABLEVIEW:
            {
                const TableView *gtable = cell_tableview(gcell);
                const Font *font = tableview_get_font(gtable);
                real32_t head_height = tableview_get_header_height(gtable);
                real32_t fheight = font_height(font);
                uint32_t k, n = tableview_get_num_columns(gtable);
                real32_t x = 0;
                draw_line_color(ctx, wcolor);
                draw_fill_color(ctx, colors->back);
                draw_font(ctx, font);
                draw_text_color(ctx, wcolor);
                for (k = 0; k < n; ++k)
                {
                    real32_t width = tableview_get_column_width(gtable, k);
                    align_t align = tableview_get_header_align(gtable, k);
                    const char_t *text = tableview_get_header_title(gtable, k);

                    if (x + width <= dcell->content_rect.size.width)
                    {
                        real32_t px = dcell->content_rect.pos.x + x;
                        real32_t py = dcell->content_rect.pos.y;
                        real32_t lx = dcell->content_rect.pos.x + x + width;
                        draw_rect(ctx, ekFILLSK, px, py, width, head_height);
                        draw_text_width(ctx, width);
                        draw_text_align(ctx, align, ekTOP);
                        switch (align)
                        {
                        case ekLEFT:
                        case ekJUSTIFY:
                            px += 4;
                            break;
                        case ekCENTER:
                            px += width / 2;
                            break;
                        case ekRIGHT:
                            px += width - 4;
                            break;
                        default:
                            cassert_default(align);
                        }

                        draw_text(ctx, text, px, py + (head_height - fheight) / 2);
                        draw_line(ctx, lx, py, lx, py + dcell->content_rect.size.height);
                    }
                    else
                    {
                        break;
                    }
                    x += width;
                }

                if (x < dcell->content_rect.size.width)
                {
                    real32_t px = dcell->content_rect.pos.x + x;
                    real32_t py = dcell->content_rect.pos.y;
                    real32_t width = dcell->content_rect.size.width - x;
                    draw_rect(ctx, ekFILLSK, px, py, width, head_height);
                }

                draw_line_width(ctx, 2);
                draw_rect(ctx, ekSTROKE, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_line_width(ctx, 1);
                draw_line_color(ctx, colors->main);
                break;
            }

            case ekCELL_TYPE_DATEVIEW:
                i_draw_dateview(ctx, cell_dateview(gcell), fcell->widget.date, &dcell->content_rect, wcolor, colors->back);
                draw_line_color(ctx, wcolor);
                draw_line_width(ctx, 2);
                draw_rect(ctx, ekSTROKE, dcell->content_rect.pos.x + 1, dcell->content_rect.pos.y + 1, dcell->content_rect.size.width, dcell->content_rect.size.height);
                draw_line_width(ctx, 1);
                draw_line_color(ctx, colors->main);
                break;

            case ekCELL_TYPE_PANEL:
            {
                const char_t *text = gui_text(TEXT_RUNTIME_PANEL);
                real32_t x = dcell->content_rect.pos.x;
                real32_t y = dcell->content_rect.pos.y;
                real32_t width = dcell->content_rect.size.width;
                real32_t height = dcell->content_rect.size.height;
                real32_t mark_width = .3f * dcell->content_rect.size.width;
                real32_t mark_height = .3f * dcell->content_rect.size.height;
                real32_t twidth, theight;
                draw_line_color(ctx, wcolor);
                draw_line_width(ctx, 2);
                draw_line(ctx, x, y, x + mark_width, y);
                draw_line(ctx, x + 2.f * mark_width, y, x + width, y);
                draw_line(ctx, x, y, x, y + mark_height);
                draw_line(ctx, x, y + 2.f * mark_height, x, y + height);
                draw_line(ctx, x, y + height, x + mark_width, y + height);
                draw_line(ctx, x + 2.f * mark_width, y + height, x + width, y + height);
                draw_line(ctx, x + width, y, x + width, y + mark_height);
                draw_line(ctx, x + width, y + 2.f * mark_height, x + width, y + height);
                draw_line_width(ctx, 1);
                font_extents(default_font, text, -1.f, &twidth, &theight);

                if (twidth <= width && theight <= height)
                {
                    real32_t tx = x + ((width - twidth) / 2.f);
                    real32_t ty = y + ((height - theight) / 2.f);
                    draw_text_color(ctx, wcolor);
                    drawctrl_text(ctx, text, (int32_t)tx, (int32_t)ty, ekCTRL_STATE_NORMAL);
                    draw_rect(ctx, ekSTROKE, tx - 2, ty - 2, twidth + 4, theight + 4);
                }

                break;
            }

            case ekCELL_TYPE_HLINE:
            case ekCELL_TYPE_VLINE:
                draw_fill_color(ctx, wcolor);
                draw_rect(ctx, ekFILL, dcell->content_rect.pos.x, dcell->content_rect.pos.y, dcell->content_rect.size.width, dcell->content_rect.size.height);
                break;

            case ekCELL_TYPE_LAYOUT:
            {
                Layout *gsublayout = cell_layout(gcell);
                i_draw_layout(dcell->sublayout, fcell->widget.layout, embeds, gsublayout, hover, sel, swidget, default_font, colors, ctx);
                break;
            }

            case ekCELL_TYPE_EMBED:
                if (dcell->sublayout != NULL)
                {
                    /* The embedded cells can be selected, but no new widgets can be added */
                    const FLayout *fsublayout = i_sublayout(embeds, fcell);
                    Layout *gsublayout = cell_layout(gcell);
                    i_draw_layout(dcell->sublayout, fsublayout, embeds, gsublayout, hover, sel, ekWIDGET_SELECT, default_font, colors, ctx);
                }
                else
                {
                    i_draw_embed_error(ctx, default_font, tc(fcell->widget.embed->path), &dcell->content_rect, issel, colors);
                }
                break;

            default:
                cassert_default(fcell->type);
            }

            dcell += 1;
        }
    }

    /* This layout has the hover element */
    if (hover->dlayout == dlayout)
    {
        R2Df rect = i_get_rect(dlayout, hover);
        draw_line_color(ctx, colors->select);
        if (hover->elem != ekLAYELEM_CELL)
        {
            draw_r2df(ctx, ekSTROKE, &rect);
            draw_line_color(ctx, colors->main);
        }
        else
        {
            const FCell *fcell = flayout_ccell(flayout, hover->col, hover->row);
            draw_r2df(ctx, ekSTROKE, &rect);
            if (fcell->type == ekCELL_TYPE_EMPTY && swidget != ekWIDGET_SELECT)
            {
                uint32_t iw = image_width(colors->add_icon);
                uint32_t ih = image_height(colors->add_icon);
                real32_t x = rect.pos.x + (rect.size.width - (real32_t)iw) / 2;
                real32_t y = rect.pos.y + (rect.size.height - (real32_t)ih) / 2;
                draw_image(ctx, colors->add_icon, x, y);
            }
        }
        draw_line_color(ctx, colors->main);
    }
}

/*---------------------------------------------------------------------------*/

static void i_draw_rect_bounds(const R2Df *rect, DCtx *ctx)
{
    real32_t rsize = 5;
    real32_t x1, x2, y1, y2;
    cassert_no_null(rect);
    x1 = rect->pos.x;
    x2 = x1 + rect->size.width;
    y1 = rect->pos.y;
    y2 = y1 + rect->size.height;
    draw_rect(ctx, ekFILL, x1, y1, rsize, rsize);
    draw_rect(ctx, ekFILL, x2 - rsize, y1, rsize, rsize);
    draw_rect(ctx, ekFILL, x1, y2 - rsize, rsize, rsize);
    draw_rect(ctx, ekFILL, x2 - rsize, y2 - rsize, rsize, rsize);
    draw_rect(ctx, ekFILL, (x1 + x2 - rsize) / 2, y1, rsize, rsize);
    draw_rect(ctx, ekFILL, (x1 + x2 - rsize) / 2, y2 - rsize, rsize, rsize);
    draw_rect(ctx, ekFILL, x1, (y1 + y2 - rsize) / 2, rsize, rsize);
    draw_rect(ctx, ekFILL, x2 - rsize, (y1 + y2 - rsize) / 2, rsize, rsize);
}

/*---------------------------------------------------------------------------*/

static void i_draw_bounds(const DSelect *sel, const DColors *colors, DCtx *ctx)
{
    cassert_no_null(sel);
    cassert_no_null(colors);
    /* This layout has the selected element */
    if (sel->dlayout != NULL)
    {
        switch (sel->elem)
        {
        case ekLAYELEM_MARGIN_LEFT:
        case ekLAYELEM_MARGIN_TOP:
        case ekLAYELEM_MARGIN_RIGHT:
        case ekLAYELEM_MARGIN_BOTTOM:
        case ekLAYELEM_MARGIN_COLUMN:
        case ekLAYELEM_MARGIN_ROW:
        case ekLAYELEM_LAYOUT:
            i_draw_rect_bounds(&sel->dlayout->rect, ctx);
            break;

        case ekLAYELEM_CELL:
        {
            R2Df rect = i_cell_rect(sel->dlayout, sel);
            i_draw_rect_bounds(&rect, ctx);
            break;
        }

        default:
            cassert_default(sel->elem);
        }
    }
}

/*---------------------------------------------------------------------------*/

static void i_draw_skeleton(const DLayout *dlayout, const DColors *colors, DCtx *ctx)
{
    cassert_no_null(dlayout);
    cassert_no_null(colors);
    draw_line_color(ctx, colors->main);
    draw_r2df(ctx, ekSTROKE, &dlayout->rect);
    arrst_foreach_const(cell, dlayout->cells, DCell)
        draw_r2df(ctx, ekSTROKE, &cell->rect);
        if (cell->sublayout != NULL)
            i_draw_skeleton(cell->sublayout, colors, ctx);
    arrst_end()
}

/*---------------------------------------------------------------------------*/

static DCell *i_sel_cell(const DSelect *sel)
{
    cassert_no_null(sel);
    if (sel->dlayout == NULL)
        return NULL;

    if (sel->elem != ekLAYELEM_CELL && sel->elem != ekLAYELEM_LAYOUT)
        return NULL;

    {
        uint32_t ncols = arrst_size(sel->dlayout->cols, DColumn);
        uint32_t pos = sel->row * ncols + sel->col;
        return arrst_get(sel->dlayout->cells, pos, DCell);
    }
}

/*---------------------------------------------------------------------------*/

static void i_draw_shading(const DSelect *sel, const DColors *colors, DCtx *ctx)
{
    cassert_no_null(sel);
    cassert_no_null(colors);
    if (sel->dlayout != NULL)
    {
        const DCell *selcell = i_sel_cell(sel);
        arrst_foreach_const(cell, sel->dlayout->cells, DCell)
            if (cell == selcell)
                draw_fill_color(ctx, colors->cellhot);
            else
                draw_fill_color(ctx, colors->cell);
            draw_r2df(ctx, ekFILL, &cell->rect);
        arrst_end()

        /* Selected border */
        draw_fill_color(ctx, colors->cellhot);
        switch (sel->elem)
        {
        case ekLAYELEM_MARGIN_LEFT:
            draw_r2df(ctx, ekFILL, &sel->dlayout->rect_left);
            break;
        case ekLAYELEM_MARGIN_TOP:
            draw_r2df(ctx, ekFILL, &sel->dlayout->rect_top);
            break;
        case ekLAYELEM_MARGIN_RIGHT:
            draw_r2df(ctx, ekFILL, &sel->dlayout->rect_right);
            break;
        case ekLAYELEM_MARGIN_BOTTOM:
            draw_r2df(ctx, ekFILL, &sel->dlayout->rect_bottom);
            break;
        case ekLAYELEM_MARGIN_COLUMN:
        {
            const DColumn *col = arrst_get_const(sel->dlayout->cols, sel->col, DColumn);
            draw_r2df(ctx, ekFILL, &col->margin_rect);
            break;
        }
        case ekLAYELEM_MARGIN_ROW:
        {
            const DRow *row = arrst_get_const(sel->dlayout->rows, sel->row, DRow);
            draw_r2df(ctx, ekFILL, &row->margin_rect);
            break;
        }

        case ekLAYELEM_CELL:
        case ekLAYELEM_LAYOUT:
            break;

        default:
            cassert_default(sel->elem);
        }
    }
}

/*---------------------------------------------------------------------------*/

static void i_draw_col_row(const DSelect *sel, const Font *font, const DColors *colors, DCtx *ctx)
{
    cassert_no_null(colors);
    if (sel != NULL && sel->dlayout != NULL)
    {
        cassert(sel->elem == ekLAYELEM_CELL);
        char_t text[64];
        const real32_t offset = 10;
        cassert_no_null(sel->dlayout);
        draw_line_width(ctx, 2);
        draw_font(ctx, font);

        /* With a single column/row, the rectangle doesn't provide any information */
        if (sel->col != UINT32_MAX && arrst_size(sel->dlayout->cols, DColumn) > 1)
        {
            const DColumn *col = arrst_get_const(sel->dlayout->cols, sel->col, DColumn);
            R2Df rect = col->rect;
            rect.pos.y -= offset / 2;
            rect.size.height += offset;
            draw_line_color(ctx, colors->col);
            draw_text_color(ctx, colors->col);
            draw_r2df(ctx, ekSTROKE, &rect);
            bstd_sprintf(text, sizeof(text), "Col %d", sel->col);
            draw_text_align(ctx, ekCENTER, ekBOTTOM);
            draw_text(ctx, text, rect.pos.x + rect.size.width / 2, rect.pos.y);
        }

        if (sel->row != UINT32_MAX && arrst_size(sel->dlayout->rows, DRow) > 1)
        {
            const DRow *row = arrst_get_const(sel->dlayout->rows, sel->row, DRow);
            R2Df rect = row->rect;
            rect.pos.x -= offset / 2;
            rect.size.width += offset;
            draw_line_color(ctx, colors->row);
            draw_text_color(ctx, colors->row);
            draw_r2df(ctx, ekSTROKE, &rect);
            bstd_sprintf(text, sizeof(text), "Row %d", sel->row);
            draw_text_align(ctx, ekLEFT, ekCENTER);
            draw_text(ctx, text, rect.pos.x + rect.size.width, rect.pos.y + rect.size.height / 2);
        }
        draw_line_width(ctx, 1);
    }
}

/*---------------------------------------------------------------------------*/

static void i_draw_cell_ids(const DSelect *sel, const Font *font, const DColors *colors, DCtx *ctx)
{
    cassert_no_null(sel);
    cassert_no_null(colors);
    if (sel->dlayout != NULL)
    {
        uint32_t i, ncols = arrst_size(sel->dlayout->cols, DColumn);
        uint32_t j, nrows = arrst_size(sel->dlayout->rows, DRow);
        const DCell *cell = arrst_all_const(sel->dlayout->cells, DCell);
        draw_font(ctx, font);
        draw_text_color(ctx, colors->main);
        draw_text_align(ctx, ekLEFT, ekTOP);
        for (j = 0; j < nrows; ++j)
        {
            for (i = 0; i < ncols; ++i, ++cell)
            {
                char_t text[64];
                bstd_sprintf(text, sizeof(text), "(%d,%d)", i, j);
                draw_text(ctx, text, cell->rect.pos.x, cell->rect.pos.y);
            }
        }
    }
}

/*---------------------------------------------------------------------------*/

void dlayout_draw(const DLayout *dlayout, const FLayout *flayout, const FEmbeds *embeds, const Layout *glayout, const DSelect *hover, const DSelect *sel, const DSelect *colrow, const widget_t swidget, const Font *default_font, const Font *bold_font, const cmode_t cmode, const DColors *colors, const char_t *form_name, const bool_t focus, DCtx *ctx)
{
    cassert_no_null(colors);
    cassert_no_null(dlayout);
    switch (cmode)
    {
    case ekCMODE_DETAIL:
        draw_line_color(ctx, colors->main);
        draw_fill_color(ctx, colors->panel);
        draw_r2df(ctx, ekFILLSK, &dlayout->rect);
        i_draw_grid(ctx, colors, &dlayout->rect);
        i_draw_frame(ctx, default_font, colors, form_name, &dlayout->rect);
        i_draw_layout(dlayout, flayout, embeds, glayout, hover, sel, swidget, default_font, colors, ctx);
        draw_fill_color(ctx, (focus == TRUE) ? colors->select : colors->main);
        i_draw_bounds(sel, colors, ctx);
        break;

    case ekCMODE_SKELETON:
        i_draw_shading(sel, colors, ctx);
        i_draw_skeleton(dlayout, colors, ctx);
        i_draw_col_row(colrow, bold_font, colors, ctx);
        draw_fill_color(ctx, colors->main);
        i_draw_cell_ids(sel, default_font, colors, ctx);

        if (hover->dlayout != NULL)
        {
            R2Df hrect = i_get_rect(hover->dlayout, hover);
            draw_line_color(ctx, colors->select);
            draw_line_width(ctx, 2);
            draw_r2df(ctx, ekSTROKE, &hrect);
            draw_line_width(ctx, 1);
        }

        draw_fill_color(ctx, (focus == TRUE) ? colors->select : colors->main);
        i_draw_bounds(sel, colors, ctx);
        break;

    default:
        cassert_default(cmode);
    }
}

/*---------------------------------------------------------------------------*/

R2Df dlayout_sel_rect(const DSelect *sel)
{
    cassert_no_null(sel);
    return i_get_rect(sel->dlayout, sel);
}

/*---------------------------------------------------------------------------*/

static const DLayout *i_find_dlayout(const DLayout *dlayout, const FLayout *flayout, const FLayout *ref_flayout)
{
    cassert_no_null(dlayout);
    if (flayout != ref_flayout)
    {
        uint32_t i, ncols = flayout_ncols(flayout);
        uint32_t j, nrows = flayout_nrows(flayout);
        for (j = 0; j < nrows; ++j)
        {
            for (i = 0; i < ncols; ++i)
            {
                const FCell *fcell = flayout_ccell(flayout, i, j);
                cassert_no_null(fcell);
                if (fcell->type == ekCELL_TYPE_LAYOUT)
                {
                    const DCell *dcell = dlayout_ccell(dlayout, i, j);
                    const DLayout *sdlayout = NULL;
                    cassert_no_null(dcell);
                    cassert_no_null(dcell->sublayout);
                    sdlayout = i_find_dlayout(dcell->sublayout, fcell->widget.layout, ref_flayout);
                    if (sdlayout != NULL)
                        return sdlayout;
                }
            }
        }

        return NULL;
    }
    else
    {
        return dlayout;
    }
}

/*---------------------------------------------------------------------------*/

R2Df dlayout_flayout_rect(const DLayout *dlayout, const FLayout *flayout, const FLayout *ref_flayout)
{
    const DLayout *rdlayout = i_find_dlayout(dlayout, flayout, ref_flayout);
    if (rdlayout != NULL)
        return rdlayout->rect;
    return r2df(0, 0, -1, -1);
}

/*---------------------------------------------------------------------------*/

R2Df dlayout_fcell_rect(const DLayout *dlayout, const FLayout *flayout, const FLayout *ref_flayout, const uint32_t col, const uint32_t row)
{
    const DLayout *rdlayout = i_find_dlayout(dlayout, flayout, ref_flayout);
    if (rdlayout != NULL)
    {
        const DCell *dcell = dlayout_ccell(rdlayout, col, row);
        cassert_no_null(dcell);
        return dcell->rect;
    }

    return r2df(0, 0, -1, -1);
}
